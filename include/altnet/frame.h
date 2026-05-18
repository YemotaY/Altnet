/* altnet/frame.h — wire format codec */
#ifndef ALTNET_FRAME_H
#define ALTNET_FRAME_H

#include "altnet/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Pack header into 12-byte buffer (big-endian for multibyte fields). */
void          altnet_hdr_pack  (const altnet_hdr_t *h, uint8_t out[ALTNET_HDR_LEN]);
altnet_err_t  altnet_hdr_unpack(altnet_hdr_t *h, const uint8_t *in, uint16_t len);

/* Quick magic/version check */
static inline bool altnet_hdr_is_ours(uint8_t mv) {
    return ((mv & 0xF0) == ALTNET_MAGIC) && ((mv & 0x0F) == ALTNET_VERSION);
}

#ifdef __cplusplus
}
#endif
#endif
