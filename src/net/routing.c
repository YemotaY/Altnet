/* src/net/routing.c — neighbor + route tables */
#include "altnet/net.h"
#include <string.h>

void altnet_rt_init(altnet_rt_t *rt) { memset(rt, 0, sizeof(*rt)); }

altnet_neighbor_t *altnet_rt_find_neighbor(altnet_rt_t *rt, altnet_node_id_t id) {
    for (uint8_t i=0;i<rt->n_neigh;i++)
        if (rt->neigh[i].id == id) return &rt->neigh[i];
    return NULL;
}

altnet_neighbor_t *altnet_rt_touch_neighbor(altnet_rt_t *rt, altnet_node_id_t id,
                                            int16_t rssi, int8_t snr, uint32_t now_ms)
{
    altnet_neighbor_t *n = altnet_rt_find_neighbor(rt, id);
    if (!n) {
        if (rt->n_neigh >= ALTNET_NEIGHBORS) {
            /* Evict oldest */
            uint8_t old = 0; uint32_t oldest = rt->neigh[0].last_seen;
            for (uint8_t i=1;i<rt->n_neigh;i++)
                if (rt->neigh[i].last_seen < oldest) { oldest = rt->neigh[i].last_seen; old = i; }
            n = &rt->neigh[old];
        } else {
            n = &rt->neigh[rt->n_neigh++];
        }
        n->id = id;
        n->rssi_ewma = (int16_t)(rssi * 10);
        n->snr_ewma  = snr;
    } else {
        /* EWMA alpha=0.25 */
        n->rssi_ewma = (int16_t)((n->rssi_ewma * 3 + rssi * 10) / 4);
        n->snr_ewma  = (int8_t) ((n->snr_ewma  * 3 + snr) / 4);
    }
    n->last_seen = now_ms;
    int q = (n->rssi_ewma / 10 + 130) * 1000 / 30;
    if (q < 0) q = 0;
    if (q > 1000) q = 1000;
    n->link_q = (uint16_t)q;
    return n;
}

altnet_route_t *altnet_rt_find_route(altnet_rt_t *rt, altnet_node_id_t dst) {
    for (uint8_t i=0;i<rt->n_routes;i++)
        if (rt->routes[i].dst == dst) return &rt->routes[i];
    return NULL;
}

altnet_err_t altnet_rt_install_route(altnet_rt_t *rt, altnet_node_id_t dst,
                                     altnet_node_id_t next_hop, uint16_t metric,
                                     uint32_t now_ms)
{
    altnet_route_t *r = altnet_rt_find_route(rt, dst);
    if (!r) {
        if (rt->n_routes >= ALTNET_ROUTES) {
            /* Evict route with earliest expiry */
            uint8_t old = 0; uint32_t oldest = rt->routes[0].expiry;
            for (uint8_t i=1;i<rt->n_routes;i++)
                if (rt->routes[i].expiry < oldest) { oldest = rt->routes[i].expiry; old = i; }
            r = &rt->routes[old];
        } else {
            r = &rt->routes[rt->n_routes++];
        }
    }
    if (r->metric && metric > r->metric && r->expiry > now_ms) {
        /* Keep better route */
        return AN_OK;
    }
    r->dst = dst;
    r->next_hop = next_hop;
    r->metric = metric;
    r->expiry = now_ms + ALTNET_T_ROUTE_MS;
    return AN_OK;
}

void altnet_rt_expire(altnet_rt_t *rt, uint32_t now_ms) {
    for (uint8_t i=0;i<rt->n_routes;) {
        if (rt->routes[i].expiry <= now_ms) {
            rt->routes[i] = rt->routes[--rt->n_routes];
        } else i++;
    }
    /* Neighbor expiry: 3 missed HELLOs */
    uint32_t cutoff = now_ms - 3 * (ALTNET_T_HELLO_MS + ALTNET_T_HELLO_JIT_MS);
    for (uint8_t i=0;i<rt->n_neigh;) {
        if ((int32_t)(rt->neigh[i].last_seen - cutoff) < 0) {
            rt->neigh[i] = rt->neigh[--rt->n_neigh];
        } else i++;
    }
}
