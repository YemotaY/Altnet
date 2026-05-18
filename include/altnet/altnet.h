/* altnet/altnet.h — public top-level API */
#ifndef ALTNET_H
#define ALTNET_H

#include "altnet/types.h"
#include "altnet/hal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct altnet_ctx_s altnet_ctx_t;

typedef struct {
    altnet_node_id_t node_id;
    altnet_role_t    role;
    uint8_t          network_key[16];
    uint8_t          identity_key[16];
    uint8_t          admin_pubkey[32]; /* Ed25519 (ESP) or HMAC key (AVR) */
    altnet_radio_t  *radio;
} altnet_init_t;

/* Application receive callback (decrypted, reassembled, deduped). */
typedef void (*altnet_app_rx_cb)(void *ctx,
                                 altnet_node_id_t from,
                                 altnet_ft_t      ft,
                                 const uint8_t   *payload,
                                 uint16_t         len,
                                 int16_t          rssi);

altnet_err_t altnet_init(altnet_ctx_t *ctx, const altnet_init_t *cfg);
altnet_err_t altnet_set_rx_cb(altnet_ctx_t *ctx, altnet_app_rx_cb cb, void *user);

/* Send unicast text/binary. flags: FL_ACK_REQ, FL_EMERG, ... */
altnet_err_t altnet_send(altnet_ctx_t *ctx, altnet_node_id_t dst,
                         altnet_ft_t ft, const uint8_t *data, uint16_t len,
                         uint8_t flags);

/* Broadcast convenience */
static inline altnet_err_t altnet_broadcast(altnet_ctx_t *ctx, altnet_ft_t ft,
                                            const uint8_t *data, uint16_t len)
{
    return altnet_send(ctx, ALTNET_BCAST_ADDR, ft, data, len, FL_BCAST);
}

/* Cooperative scheduler; call from loop() */
void altnet_loop(altnet_ctx_t *ctx);

/* Introspection */
size_t altnet_neighbor_count(const altnet_ctx_t *ctx);
size_t altnet_route_count   (const altnet_ctx_t *ctx);
void   altnet_dump_stats    (const altnet_ctx_t *ctx, void (*emit)(const char*));

/* Required context size — caller allocates. Use ALTNET_CTX_SIZE in user code. */
size_t altnet_ctx_sizeof(void);

#ifdef __cplusplus
}
#endif
#endif /* ALTNET_H */
