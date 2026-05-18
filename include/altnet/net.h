/* altnet/net.h — mesh routing API (internal) */
#ifndef ALTNET_NET_H
#define ALTNET_NET_H

#include "altnet/types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    altnet_node_id_t id;
    int16_t  rssi_ewma;   /* x10 fixed point */
    int8_t   snr_ewma;
    uint32_t last_seen;
    uint16_t link_q;      /* 0..1000 */
    uint8_t  role;
} altnet_neighbor_t;

typedef struct {
    altnet_node_id_t dst;
    altnet_node_id_t next_hop;
    uint16_t metric;
    uint32_t expiry;
} altnet_route_t;

typedef struct {
    altnet_neighbor_t neigh[ALTNET_NEIGHBORS];
    altnet_route_t    routes[ALTNET_ROUTES];
    uint8_t           n_neigh;
    uint8_t           n_routes;
} altnet_rt_t;

void altnet_rt_init(altnet_rt_t *rt);

/* Update neighbor on RX of any frame. Returns pointer or NULL if table full. */
altnet_neighbor_t *altnet_rt_touch_neighbor(altnet_rt_t *rt, altnet_node_id_t id,
                                            int16_t rssi, int8_t snr, uint32_t now_ms);

altnet_neighbor_t *altnet_rt_find_neighbor(altnet_rt_t *rt, altnet_node_id_t id);
altnet_route_t    *altnet_rt_find_route   (altnet_rt_t *rt, altnet_node_id_t dst);
altnet_err_t       altnet_rt_install_route(altnet_rt_t *rt, altnet_node_id_t dst,
                                           altnet_node_id_t next_hop,
                                           uint16_t metric, uint32_t now_ms);
void altnet_rt_expire(altnet_rt_t *rt, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
#endif
