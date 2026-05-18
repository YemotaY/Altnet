/* tools/sim/altnet_sim.c — host-side mesh simulator (skeleton) */
#define ALTNET_HOST 1
#include "altnet/altnet.h"
#include <stdio.h>
#include <string.h>

extern void altnet_vr_reset(void);
extern void altnet_vr_link(uint8_t a, uint8_t b, bool on);
extern void altnet_vr_attach(altnet_radio_t *r, uint8_t idx);

#define N 3

static altnet_radio_t radios[N];
static uint8_t        ctxbufs[N][8192];
static altnet_ctx_t  *ctxs[N];

static void rxcb(void *u, altnet_node_id_t f, altnet_ft_t ft,
                 const uint8_t *d, uint16_t len, int16_t rssi) {
    int *idx = (int*)u;
    printf("[node %d] rx from %08X: ", *idx, (unsigned)f);
    fwrite(d, 1, len, stdout); putchar('\n');
}

int main(void) {
    altnet_vr_reset();
    altnet_vr_link(0, 1, true);
    altnet_vr_link(1, 2, true); /* line topology: 0 - 1 - 2 */

    static int idx[N] = {0,1,2};
    altnet_radio_cfg_t rcfg = {868100000, 9, 125, 5, 14, 0x34};
    for (int i=0;i<N;i++) {
        altnet_radio_init(&radios[i], &rcfg);
        altnet_vr_attach(&radios[i], (uint8_t)i);
        altnet_init_t init = {0};
        init.node_id = 0x100 + i;
        init.role = ROLE_RELAY;
        init.radio = &radios[i];
        memcpy(init.network_key, "0123456789ABCDEF", 16);
        ctxs[i] = (altnet_ctx_t*)ctxbufs[i];
        altnet_init(ctxs[i], &init);
        altnet_set_rx_cb(ctxs[i], rxcb, &idx[i]);
    }
    /* Send from 0 to 2 — should relay through 1 */
    const char *msg = "hello via mesh";
    altnet_send(ctxs[0], 0x102, FT_DATA_TXT, (const uint8_t*)msg, strlen(msg), 0);

    for (int t=0;t<200;t++) {
        for (int i=0;i<N;i++) altnet_loop(ctxs[i]);
        altnet_delay(10);
    }
    return 0;
}
