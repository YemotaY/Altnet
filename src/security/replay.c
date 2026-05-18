/* src/security/replay.c — 64-entry sliding window */
#include "altnet/security.h"

void altnet_replay_init(altnet_replay_t *r) { r->hi = 0; r->bitmap = 0; }

altnet_err_t altnet_replay_check(altnet_replay_t *r, altnet_seq_t seq) {
    if (seq > r->hi) {
        uint32_t shift = seq - r->hi;
        if (shift >= 64) r->bitmap = 0; else r->bitmap <<= shift;
        r->hi = seq;
        r->bitmap |= 1ULL;
        return AN_OK;
    }
    uint32_t diff = r->hi - seq;
    if (diff >= 64) return AN_ERR_REPLAY;
    uint64_t mask = 1ULL << diff;
    if (r->bitmap & mask) return AN_ERR_REPLAY;
    r->bitmap |= mask;
    return AN_OK;
}
