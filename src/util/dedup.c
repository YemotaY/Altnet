/* src/util/dedup.c */
#include "altnet/util.h"
#include <string.h>

void altnet_dedup_init(altnet_dedup_t *d) { memset(d, 0, sizeof(*d)); }

bool altnet_dedup_seen(altnet_dedup_t *d, altnet_node_id_t src, altnet_seq_t seq) {
    for (uint16_t i = 0; i < ALTNET_DEDUP_RING; i++)
        if (d->src[i] == src && d->seq[i] == seq) return true;
    return false;
}

void altnet_dedup_add(altnet_dedup_t *d, altnet_node_id_t src, altnet_seq_t seq) {
    d->src[d->head] = src;
    d->seq[d->head] = seq;
    d->head = (uint16_t)((d->head + 1) % ALTNET_DEDUP_RING);
}
