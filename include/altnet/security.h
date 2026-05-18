/* altnet/security.h — crypto + replay + IDS API */
#ifndef ALTNET_SECURITY_H
#define ALTNET_SECURITY_H

#include "altnet/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* AES-128-CCM. nonce is 13 B, tag len 4 or 8. */
altnet_err_t altnet_ccm_encrypt(const uint8_t key[16],
                                const uint8_t nonce[13],
                                const uint8_t *aad, uint16_t aad_len,
                                const uint8_t *pt,  uint16_t pt_len,
                                uint8_t *ct,
                                uint8_t *tag, uint8_t tag_len);

altnet_err_t altnet_ccm_decrypt(const uint8_t key[16],
                                const uint8_t nonce[13],
                                const uint8_t *aad, uint16_t aad_len,
                                const uint8_t *ct,  uint16_t ct_len,
                                uint8_t *pt,
                                const uint8_t *tag, uint8_t tag_len);

/* Compose nonce from header fields */
void altnet_nonce_build(uint8_t out[13], altnet_node_id_t src,
                        altnet_seq_t seq, uint8_t dir, uint32_t epoch_min);

/* Replay window (64-bit sliding) */
typedef struct {
    altnet_seq_t hi;
    uint64_t     bitmap;
} altnet_replay_t;

void         altnet_replay_init  (altnet_replay_t *r);
altnet_err_t altnet_replay_check (altnet_replay_t *r, altnet_seq_t seq);

/* KDF */
void altnet_kdf(const uint8_t *ikm, uint16_t ikm_len,
                const uint8_t *info, uint16_t info_len,
                uint8_t *out, uint16_t out_len);

/* IDS */
#define ALTNET_IDS_PEERS 16
typedef struct {
    altnet_node_id_t id;
    int8_t   score;
    uint32_t bl_until_ms;
    uint32_t last_event_ms;
} altnet_ids_peer_t;

typedef struct {
    altnet_ids_peer_t peers[ALTNET_IDS_PEERS];
    uint8_t n;
} altnet_ids_t;

void altnet_ids_init(altnet_ids_t *ids);
void altnet_ids_on_event(altnet_ids_t *ids, altnet_node_id_t peer,
                         int8_t delta, const char *reason);
int8_t altnet_ids_score(const altnet_ids_t *ids, altnet_node_id_t peer);
bool   altnet_ids_blacklisted(const altnet_ids_t *ids, altnet_node_id_t peer);

#ifdef __cplusplus
}
#endif
#endif
