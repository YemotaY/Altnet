/* src/util/frame.c — pack/unpack on-air header (18 B, big-endian) */
#include "altnet/frame.h"
#include <string.h>

static inline void wr_u32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16);
    p[2]=(uint8_t)(v>>8);  p[3]=(uint8_t)v;
}
static inline uint32_t rd_u32(const uint8_t *p) {
    return ((uint32_t)p[0]<<24) | ((uint32_t)p[1]<<16) |
           ((uint32_t)p[2]<<8)  |  (uint32_t)p[3];
}

void altnet_hdr_pack(const altnet_hdr_t *h, uint8_t out[ALTNET_HDR_LEN]) {
    out[0] = h->mv;
    out[1] = h->ft;
    out[2] = h->fl;
    wr_u32(&out[3],  h->src);
    wr_u32(&out[7],  h->dst);
    out[11] = h->ttl;
    wr_u32(&out[12], h->seq);
    out[16] = h->fr;
    out[17] = h->nf;
}

altnet_err_t altnet_hdr_unpack(altnet_hdr_t *h, const uint8_t *in, uint16_t len) {
    if (len < ALTNET_HDR_LEN) return AN_ERR_BAD_ARG;
    h->mv  = in[0];
    if (!altnet_hdr_is_ours(h->mv)) return AN_ERR_GENERIC;
    h->ft  = in[1];
    h->fl  = in[2];
    h->src = rd_u32(&in[3]);
    h->dst = rd_u32(&in[7]);
    h->ttl = in[11];
    h->seq = rd_u32(&in[12]);
    h->fr  = in[16];
    h->nf  = in[17];
    return AN_OK;
}
