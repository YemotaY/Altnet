/* src/security/ids.c — trust scoring + blacklist */
#include "altnet/security.h"
#include "altnet/util.h"
#include <string.h>

#define IDS_PEERS ALTNET_IDS_PEERS

extern uint32_t altnet_millis(void);

static altnet_ids_peer_t *find(altnet_ids_t *ids, altnet_node_id_t id, bool create) {
    for (uint8_t i=0;i<ids->n;i++) if (ids->peers[i].id == id) return &ids->peers[i];
    if (!create || ids->n >= IDS_PEERS) return NULL;
    altnet_ids_peer_t *p = &ids->peers[ids->n++];
    p->id = id;
    p->score = ALTNET_TRUST_DEFAULT;
    p->bl_until_ms = 0;
    p->last_event_ms = altnet_millis();
    return p;
}

void altnet_ids_init(altnet_ids_t *ids) { memset(ids, 0, sizeof(*ids)); }

void altnet_ids_on_event(altnet_ids_t *ids, altnet_node_id_t peer,
                         int8_t delta, const char *reason)
{
    altnet_ids_peer_t *p = find(ids, peer, true);
    if (!p) return;
    int s = p->score + delta;
    if (s < 0) s = 0;
    if (s > 100) s = 100;
    p->score = (int8_t)s;
    p->last_event_ms = altnet_millis();
    if (p->score < ALTNET_TRUST_DROP) {
        p->bl_until_ms = altnet_millis() + 600000u; /* 10 min */
        ALTNET_LOGE("ids: blacklist node %08lx (%s) score=%d",
                    (unsigned long)peer, reason ? reason : "?", p->score);
    } else {
        ALTNET_LOGD("ids: peer %08lx %+d (%s) -> %d",
                    (unsigned long)peer, delta, reason ? reason : "?", p->score);
    }
}

int8_t altnet_ids_score(const altnet_ids_t *ids, altnet_node_id_t peer) {
    for (uint8_t i=0;i<ids->n;i++) if (ids->peers[i].id == peer) return ids->peers[i].score;
    return ALTNET_TRUST_DEFAULT;
}

bool altnet_ids_blacklisted(const altnet_ids_t *ids, altnet_node_id_t peer) {
    for (uint8_t i=0;i<ids->n;i++)
        if (ids->peers[i].id == peer)
            return ids->peers[i].bl_until_ms > altnet_millis();
    return false;
}
