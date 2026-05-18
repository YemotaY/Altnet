/* src/hal/host/virtual_radio.c — in-process radio for simulator/tests */
#if defined(ALTNET_HOST)
#include "altnet/hal.h"
#include <string.h>
#include <stdlib.h>

#define VR_MAX_NODES 16
#define VR_QUEUE     32

typedef struct {
    uint8_t  buf[ALTNET_MTU + 32];
    uint16_t len;
    int16_t  rssi;
    int8_t   snr;
    uint8_t  to_mask;       /* bitmask of recipient nodes (bit i = node i) */
} vr_pkt_t;

struct altnet_radio_s {
    uint8_t node_idx;
    altnet_radio_rx_cb cb;
    void *cb_ctx;
    bool busy;
};

static struct {
    vr_pkt_t q[VR_QUEUE];
    uint8_t  head, tail;
    uint16_t adj[VR_MAX_NODES]; /* adjacency: bit j set => i sees j */
} g_vr;

void altnet_vr_reset(void) { memset(&g_vr, 0, sizeof(g_vr)); }
void altnet_vr_link(uint8_t a, uint8_t b, bool on) {
    if (on) { g_vr.adj[a] |= (uint16_t)(1u<<b); g_vr.adj[b] |= (uint16_t)(1u<<a); }
    else    { g_vr.adj[a] &= (uint16_t)~(1u<<b); g_vr.adj[b] &= (uint16_t)~(1u<<a); }
}

altnet_err_t altnet_radio_init(altnet_radio_t *r, const altnet_radio_cfg_t *cfg) {
    (void)cfg; /* node index assigned externally via r->node_idx */
    r->cb = NULL; r->cb_ctx = NULL; r->busy = false;
    return AN_OK;
}
altnet_err_t altnet_radio_send(altnet_radio_t *r, const uint8_t *buf, uint16_t len) {
    uint8_t nxt = (uint8_t)((g_vr.tail + 1) % VR_QUEUE);
    if (nxt == g_vr.head) return AN_ERR_BUSY;
    vr_pkt_t *p = &g_vr.q[g_vr.tail];
    if (len > sizeof(p->buf)) return AN_ERR_BAD_ARG;
    memcpy(p->buf, buf, len); p->len = len;
    p->rssi = -60; p->snr = 8;
    p->to_mask = (uint8_t)g_vr.adj[r->node_idx];
    g_vr.tail = nxt;
    return AN_OK;
}
altnet_err_t altnet_radio_set_rx(altnet_radio_t *r, altnet_radio_rx_cb cb, void *ctx) {
    r->cb = cb; r->cb_ctx = ctx; return AN_OK;
}
bool altnet_radio_channel_busy(altnet_radio_t *r) { (void)r; return false; }
altnet_err_t altnet_radio_sleep(altnet_radio_t *r) { (void)r; return AN_OK; }
altnet_err_t altnet_radio_set_tx_power(altnet_radio_t *r, int8_t dbm) { (void)r; (void)dbm; return AN_OK; }

void altnet_radio_poll(altnet_radio_t *r) {
    /* Deliver any pending packets destined for this node */
    uint8_t i = g_vr.head;
    while (i != g_vr.tail) {
        vr_pkt_t *p = &g_vr.q[i];
        if (p->to_mask & (uint8_t)(1u << r->node_idx)) {
            if (r->cb) r->cb(r->cb_ctx, p->buf, p->len, p->rssi, p->snr);
            p->to_mask &= (uint8_t)~(1u << r->node_idx);
        }
        i = (uint8_t)((i + 1) % VR_QUEUE);
    }
    /* Advance head past fully-consumed packets */
    while (g_vr.head != g_vr.tail && g_vr.q[g_vr.head].to_mask == 0)
        g_vr.head = (uint8_t)((g_vr.head + 1) % VR_QUEUE);
}

/* Helper for tests */
void altnet_vr_attach(altnet_radio_t *r, uint8_t idx) { r->node_idx = idx; }
#endif
