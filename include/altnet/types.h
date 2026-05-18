/* altnet/types.h — shared types */
#ifndef ALTNET_TYPES_H
#define ALTNET_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "altnet/config.h"

typedef uint32_t altnet_node_id_t;
typedef uint32_t altnet_seq_t;

typedef enum {
    AN_OK = 0,
    AN_ERR_GENERIC = -1,
    AN_ERR_NO_MEM = -2,
    AN_ERR_BUSY = -3,
    AN_ERR_TIMEOUT = -4,
    AN_ERR_CRC = -5,
    AN_ERR_MIC = -6,
    AN_ERR_REPLAY = -7,
    AN_ERR_NO_ROUTE = -8,
    AN_ERR_DUTY = -9,
    AN_ERR_BLACKLIST = -10,
    AN_ERR_FRAG = -11,
    AN_ERR_BAD_ARG = -12,
    AN_ERR_UNAUTH = -13,
} altnet_err_t;

typedef enum {
    FT_HELLO        = 0x01,
    FT_RREQ         = 0x02,
    FT_RREP         = 0x03,
    FT_RERR         = 0x04,
    FT_DATA_TXT     = 0x10,
    FT_DATA_VOICE   = 0x11,
    FT_DATA_BIN     = 0x12,
    FT_ACK          = 0x20,
    FT_ADMIN_CMD    = 0x30,
    FT_ADMIN_RSP    = 0x31,
    FT_TIME_BEACON  = 0x40,
    FT_KEY_EXCHANGE = 0x50,
    FT_IDS_REPORT   = 0xF0,
} altnet_ft_t;

#define FL_ENC      (1u << 0)
#define FL_ACK_REQ  (1u << 1)
#define FL_FRAG     (1u << 2)
#define FL_EMERG    (1u << 3)
#define FL_ADMIN    (1u << 4)
#define FL_BCAST    (1u << 5)

typedef enum {
    ROLE_ENDPOINT = 0,
    ROLE_RELAY    = 1,
    ROLE_GATEWAY  = 2,
    ROLE_ADMIN    = 3,
} altnet_role_t;

typedef struct {
    uint8_t  mv;          /* magic|version */
    uint8_t  ft;
    uint8_t  fl;
    altnet_node_id_t src;
    altnet_node_id_t dst;
    uint8_t  ttl;
    altnet_seq_t seq;
    uint8_t  fr;
    uint8_t  nf;
} altnet_hdr_t;

typedef struct {
    altnet_hdr_t hdr;
    const uint8_t *payload;   /* may be ciphertext on-air; plaintext after decrypt */
    uint16_t      payload_len;
    int16_t       rssi;
    int8_t        snr;
} altnet_frame_t;

#endif /* ALTNET_TYPES_H */
