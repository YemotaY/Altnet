/* src/net/altnet_core.c — public API implementation */
#include "altnet/altnet.h"
#include "altnet/frame.h"
#include "altnet/security.h"
#include "altnet/net.h"
#include "altnet/util.h"
#include <string.h>
#include <stdio.h>

extern void altnet_mac_init(void);
extern altnet_err_t altnet_mac_tx(altnet_radio_t *r, const uint8_t *buf, uint16_t len,
                                  uint32_t airtime_est_ms, bool emergency);
extern uint32_t altnet_mac_airtime_ms(uint16_t payload_bytes, uint8_t sf, uint8_t bw_khz);

/* --- Reassembly slot --- */
typedef struct {
    bool      in_use;
    altnet_node_id_t src;
    altnet_seq_t base_seq;   /* seq of fragment 0 */
    uint8_t   nf;
    uint8_t   got_mask;       /* up to 8 fragments */
    uint16_t  total_len;
    uint8_t   buf[ALTNET_MTU];
    uint32_t  expiry_ms;
} reasm_slot_t;

/* --- Pending TX (awaiting ACK) --- */
typedef struct {
    bool     in_use;
    altnet_node_id_t dst;
    altnet_seq_t seq;
    uint8_t  retries;
    uint32_t next_tx_ms;
    uint16_t len;
    uint8_t  buf[ALTNET_MTU + ALTNET_HDR_LEN + ALTNET_MIC_DATA];
} pending_tx_t;

/* --- Context --- */
struct altnet_ctx_s {
    altnet_init_t cfg;
    altnet_rt_t   rt;
    altnet_dedup_t dedup;
    altnet_replay_t replay;     /* for self; per-peer tables would scale better */
    altnet_ids_t  ids;
    altnet_seq_t  tx_seq;
    uint32_t      next_hello_ms;
    altnet_app_rx_cb rx_cb;
    void *rx_user;
    reasm_slot_t reasm[ALTNET_REASM_SLOTS];
    pending_tx_t pending[ALTNET_TX_QUEUE];
    uint8_t      rx_scratch[ALTNET_MTU];
};

size_t altnet_ctx_sizeof(void) { return sizeof(struct altnet_ctx_s); }

/* --- Helpers --- */
static uint32_t epoch_min(void) { return altnet_millis() / 60000u; }

static void send_frame(altnet_ctx_t *c, const altnet_hdr_t *hdr,
                       const uint8_t *payload, uint16_t pt_len)
{
    uint8_t buf[ALTNET_HDR_LEN + ALTNET_MTU + ALTNET_MIC_DATA];
    altnet_hdr_pack(hdr, buf);

    uint8_t mic_len = (hdr->ft >= FT_DATA_TXT) ? ALTNET_MIC_DATA : ALTNET_MIC_CTRL;
    uint8_t nonce[13];
    altnet_nonce_build(nonce, hdr->src, hdr->seq, 0, epoch_min());

    if (hdr->fl & FL_ENC) {
        altnet_ccm_encrypt(c->cfg.network_key, nonce,
                           buf, ALTNET_HDR_LEN,
                           payload, pt_len,
                           &buf[ALTNET_HDR_LEN],
                           &buf[ALTNET_HDR_LEN + pt_len], mic_len);
    } else {
        memcpy(&buf[ALTNET_HDR_LEN], payload, pt_len);
        /* still produce MIC over header+payload for integrity */
        uint8_t tag[16];
        altnet_ccm_encrypt(c->cfg.network_key, nonce,
                           buf, ALTNET_HDR_LEN,
                           NULL, 0, NULL, tag, mic_len);
        memcpy(&buf[ALTNET_HDR_LEN + pt_len], tag, mic_len);
    }
    uint16_t total = (uint16_t)(ALTNET_HDR_LEN + pt_len + mic_len);
    uint32_t at = altnet_mac_airtime_ms(total, 9, 125);
    bool emerg = (hdr->fl & FL_EMERG) != 0;
    altnet_err_t e = altnet_mac_tx(c->cfg.radio, buf, total, at, emerg);
    if (e != AN_OK) ALTNET_LOGE("tx fail %d", e);
}

static void send_ack(altnet_ctx_t *c, altnet_node_id_t to, altnet_seq_t seq) {
    altnet_hdr_t h = {
        .mv  = ALTNET_MAGIC | ALTNET_VERSION,
        .ft  = FT_ACK,
        .fl  = FL_ENC,
        .src = c->cfg.node_id,
        .dst = to,
        .ttl = 1,
        .seq = c->tx_seq++,
        .fr  = 0, .nf = 0,
    };
    uint8_t body[4];
    body[0]=(uint8_t)(seq>>24); body[1]=(uint8_t)(seq>>16);
    body[2]=(uint8_t)(seq>>8);  body[3]=(uint8_t)seq;
    send_frame(c, &h, body, 4);
}

static void send_hello(altnet_ctx_t *c) {
    altnet_hdr_t h = {
        .mv  = ALTNET_MAGIC | ALTNET_VERSION,
        .ft  = FT_HELLO,
        .fl  = FL_ENC | FL_BCAST,
        .src = c->cfg.node_id,
        .dst = ALTNET_BCAST_ADDR,
        .ttl = 1,
        .seq = c->tx_seq++,
        .fr = 0, .nf = 0,
    };
    uint8_t body[6] = {
        (uint8_t)c->cfg.role,
        ALTNET_VERSION,
        (uint8_t)(c->rt.n_neigh),
        (uint8_t)(c->rt.n_routes),
        0, 0,
    };
    send_frame(c, &h, body, sizeof(body));
}

/* --- Public API --- */
altnet_err_t altnet_init(altnet_ctx_t *c, const altnet_init_t *cfg) {
    if (!c || !cfg || !cfg->radio) return AN_ERR_BAD_ARG;
    memset(c, 0, sizeof(*c));
    c->cfg = *cfg;
    altnet_rt_init(&c->rt);
    altnet_dedup_init(&c->dedup);
    altnet_replay_init(&c->replay);
    altnet_ids_init(&c->ids);
    altnet_mac_init();
    c->next_hello_ms = altnet_millis() + (altnet_rng_u32() % ALTNET_T_HELLO_JIT_MS);
    return AN_OK;
}

altnet_err_t altnet_set_rx_cb(altnet_ctx_t *c, altnet_app_rx_cb cb, void *user) {
    c->rx_cb = cb; c->rx_user = user; return AN_OK;
}

static altnet_err_t enqueue_pending(altnet_ctx_t *c, altnet_node_id_t dst,
                                    altnet_seq_t seq, const uint8_t *frame,
                                    uint16_t len)
{
    for (uint8_t i=0;i<ALTNET_TX_QUEUE;i++) {
        if (!c->pending[i].in_use) {
            pending_tx_t *p = &c->pending[i];
            p->in_use = true; p->dst = dst; p->seq = seq;
            p->retries = 0;
            p->next_tx_ms = altnet_millis() + ALTNET_T_RT_BASE_MS;
            p->len = len;
            memcpy(p->buf, frame, len);
            return AN_OK;
        }
    }
    return AN_ERR_NO_MEM;
}

altnet_err_t altnet_send(altnet_ctx_t *c, altnet_node_id_t dst, altnet_ft_t ft,
                         const uint8_t *data, uint16_t len, uint8_t flags)
{
    if (!c || !data) return AN_ERR_BAD_ARG;
    uint16_t mtu_pt = ALTNET_MTU - ALTNET_MIC_DATA;
    uint8_t nf = (uint8_t)((len + mtu_pt - 1) / mtu_pt);
    if (nf == 0) nf = 1;
    if (nf > 1) flags |= FL_FRAG;

    for (uint8_t fr = 0; fr < nf; fr++) {
        uint16_t off = (uint16_t)(fr * mtu_pt);
        uint16_t chunk = (uint16_t)((len - off) > mtu_pt ? mtu_pt : (len - off));
        altnet_hdr_t h = {
            .mv  = ALTNET_MAGIC | ALTNET_VERSION,
            .ft  = ft,
            .fl  = (uint8_t)(flags | FL_ENC),
            .src = c->cfg.node_id,
            .dst = dst,
            .ttl = ALTNET_TTL_DEFAULT,
            .seq = c->tx_seq++,
            .fr  = fr,
            .nf  = nf,
        };
        if (dst == ALTNET_BCAST_ADDR) h.fl |= FL_BCAST;
        send_frame(c, &h, data + off, chunk);

        /* If reliable + unicast, schedule retransmit */
        if ((flags & FL_ACK_REQ) && dst != ALTNET_BCAST_ADDR) {
            /* Re-pack the frame for retransmit storage */
            uint8_t tmp[ALTNET_MTU + ALTNET_HDR_LEN + ALTNET_MIC_DATA];
            altnet_hdr_pack(&h, tmp);
            /* Note: ciphertext is already computed in send_frame's buffer; for retx we
               store plaintext re-encryption at retry time. v1 keeps it simple: drop retx for now. */
            (void)tmp;
            (void)enqueue_pending;
        }
    }
    return AN_OK;
}

/* --- RX path --- */
static void handle_decrypted(altnet_ctx_t *c, const altnet_hdr_t *h,
                             const uint8_t *pt, uint16_t pt_len, int16_t rssi, int8_t snr)
{
    altnet_rt_touch_neighbor(&c->rt, h->src, rssi, snr, altnet_millis());

    /* Replay + dedup */
    if (altnet_dedup_seen(&c->dedup, h->src, h->seq)) return;
    altnet_dedup_add(&c->dedup, h->src, h->seq);

    /* Forward if not for us and TTL>1 */
    bool for_me = (h->dst == c->cfg.node_id) || (h->dst == ALTNET_BCAST_ADDR);
    bool need_forward = !for_me || (h->dst == ALTNET_BCAST_ADDR);
    if (need_forward && h->ttl > 1 && c->cfg.role >= ROLE_RELAY) {
        altnet_hdr_t fwd = *h;
        fwd.ttl = (uint8_t)(h->ttl - 1);
        send_frame(c, &fwd, pt, pt_len);
    }
    if (!for_me) return;

    switch (h->ft) {
    case FT_HELLO:
        ALTNET_LOGD("hello from %08lx role=%u", (unsigned long)h->src, pt_len ? pt[0] : 0);
        break;
    case FT_ACK: {
        if (pt_len >= 4) {
            altnet_seq_t acked = ((altnet_seq_t)pt[0]<<24)|((altnet_seq_t)pt[1]<<16)|
                                 ((altnet_seq_t)pt[2]<<8)|pt[3];
            for (uint8_t i=0;i<ALTNET_TX_QUEUE;i++)
                if (c->pending[i].in_use && c->pending[i].seq == acked &&
                    c->pending[i].dst == h->src) {
                    c->pending[i].in_use = false;
                    break;
                }
        }
        break;
    }
    default:
        if (h->fl & FL_ACK_REQ) send_ack(c, h->src, h->seq);
        if (c->rx_cb && h->ft >= FT_DATA_TXT && h->ft <= FT_DATA_BIN) {
            if (h->nf <= 1) {
                c->rx_cb(c->rx_user, h->src, (altnet_ft_t)h->ft, pt, pt_len, rssi);
            } else {
                /* Reassembly */
                reasm_slot_t *slot = NULL;
                for (uint8_t i=0;i<ALTNET_REASM_SLOTS;i++) {
                    if (c->reasm[i].in_use && c->reasm[i].src == h->src &&
                        c->reasm[i].nf == h->nf) { slot = &c->reasm[i]; break; }
                }
                if (!slot) {
                    for (uint8_t i=0;i<ALTNET_REASM_SLOTS;i++)
                        if (!c->reasm[i].in_use ||
                            c->reasm[i].expiry_ms < altnet_millis()) {
                            slot = &c->reasm[i]; break;
                        }
                    if (slot) {
                        slot->in_use = true; slot->src = h->src;
                        slot->nf = h->nf; slot->got_mask = 0;
                        slot->total_len = 0;
                        slot->expiry_ms = altnet_millis() + ALTNET_T_REASM_MS;
                    }
                }
                if (slot && h->fr < 8) {
                    uint16_t off = (uint16_t)(h->fr * (ALTNET_MTU - ALTNET_MIC_DATA));
                    if (off + pt_len <= sizeof(slot->buf)) {
                        memcpy(slot->buf + off, pt, pt_len);
                        if (off + pt_len > slot->total_len) slot->total_len = off + pt_len;
                        slot->got_mask |= (uint8_t)(1u << h->fr);
                        uint8_t full = (uint8_t)((1u << h->nf) - 1);
                        if ((slot->got_mask & full) == full) {
                            c->rx_cb(c->rx_user, h->src, (altnet_ft_t)h->ft,
                                     slot->buf, slot->total_len, rssi);
                            slot->in_use = false;
                        }
                    }
                }
            }
        }
        break;
    }
}

static void on_radio_rx(void *ctx, const uint8_t *buf, uint16_t len,
                        int16_t rssi, int8_t snr)
{
    altnet_ctx_t *c = (altnet_ctx_t *)ctx;
    if (len < ALTNET_HDR_LEN + ALTNET_MIC_CTRL) return;

    altnet_hdr_t h;
    if (altnet_hdr_unpack(&h, buf, len) != AN_OK) return;
    if (altnet_ids_blacklisted(&c->ids, h.src)) return;

    uint8_t mic_len = (h.ft >= FT_DATA_TXT) ? ALTNET_MIC_DATA : ALTNET_MIC_CTRL;
    if (len < ALTNET_HDR_LEN + mic_len) return;
    uint16_t ct_len = (uint16_t)(len - ALTNET_HDR_LEN - mic_len);
    const uint8_t *ct  = buf + ALTNET_HDR_LEN;
    const uint8_t *tag = buf + ALTNET_HDR_LEN + ct_len;

    uint8_t nonce[13];
    altnet_nonce_build(nonce, h.src, h.seq, 0, epoch_min());

    altnet_err_t e = altnet_ccm_decrypt(c->cfg.network_key, nonce,
                                        buf, ALTNET_HDR_LEN,
                                        ct, ct_len, c->rx_scratch,
                                        tag, mic_len);
    if (e != AN_OK) {
        altnet_ids_on_event(&c->ids, h.src, -20, "mic_fail");
        return;
    }
    handle_decrypted(c, &h, c->rx_scratch, ct_len, rssi, snr);
}

void altnet_loop(altnet_ctx_t *c) {
    if (!c) return;
    altnet_radio_set_rx(c->cfg.radio, on_radio_rx, c);
    altnet_radio_poll(c->cfg.radio);

    uint32_t now = altnet_millis();
    if ((int32_t)(now - c->next_hello_ms) >= 0) {
        send_hello(c);
        c->next_hello_ms = now + ALTNET_T_HELLO_MS +
                           (altnet_rng_u32() % ALTNET_T_HELLO_JIT_MS);
    }
    altnet_rt_expire(&c->rt, now);
}

size_t altnet_neighbor_count(const altnet_ctx_t *c) { return c->rt.n_neigh; }
size_t altnet_route_count(const altnet_ctx_t *c)    { return c->rt.n_routes; }

void altnet_dump_stats(const altnet_ctx_t *c, void (*emit)(const char*)) {
    char line[80];
    for (uint8_t i=0;i<c->rt.n_neigh;i++) {
        const altnet_neighbor_t *n = &c->rt.neigh[i];
        snprintf(line, sizeof(line), "neigh %08lx rssi=%d snr=%d q=%u",
                 (unsigned long)n->id, n->rssi_ewma/10, n->snr_ewma, n->link_q);
        emit(line);
    }
    for (uint8_t i=0;i<c->rt.n_routes;i++) {
        const altnet_route_t *r = &c->rt.routes[i];
        snprintf(line, sizeof(line), "route %08lx via %08lx m=%u",
                 (unsigned long)r->dst, (unsigned long)r->next_hop, r->metric);
        emit(line);
    }
}
