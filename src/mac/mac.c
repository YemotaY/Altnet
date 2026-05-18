/* src/mac/mac.c — CSMA-CA / Listen-Before-Talk + duty cycle accountant */
#include "altnet/types.h"
#include "altnet/hal.h"
#include "altnet/util.h"

typedef struct {
    uint32_t window_start_ms;
    uint32_t airtime_ms_used;
    uint16_t cw_current_ms;
} altnet_mac_t;

static altnet_mac_t g_mac;

void altnet_mac_init(void) {
    g_mac.window_start_ms = altnet_millis();
    g_mac.airtime_ms_used = 0;
    g_mac.cw_current_ms = 50;
}

static void duty_advance(uint32_t now) {
    if (now - g_mac.window_start_ms >= ALTNET_DUTY_WIN_MS) {
        g_mac.window_start_ms = now;
        g_mac.airtime_ms_used = 0;
    }
}

bool altnet_mac_can_tx(uint32_t airtime_ms, bool emergency) {
    duty_advance(altnet_millis());
    uint32_t budget = (ALTNET_DUTY_WIN_MS / 1000u) * ALTNET_DUTY_PERMIL; /* ms */
    if (emergency) return true;
    return (g_mac.airtime_ms_used + airtime_ms) <= budget;
}

void altnet_mac_account(uint32_t airtime_ms) {
    duty_advance(altnet_millis());
    g_mac.airtime_ms_used += airtime_ms;
}

altnet_err_t altnet_mac_tx(altnet_radio_t *r, const uint8_t *buf, uint16_t len,
                           uint32_t airtime_est_ms, bool emergency)
{
    if (!altnet_mac_can_tx(airtime_est_ms, emergency)) return AN_ERR_DUTY;
    /* LBT: poll channel busy with random backoff */
    for (uint8_t tries = 0; tries < 5; tries++) {
        if (!altnet_radio_channel_busy(r)) break;
        uint32_t bo = (altnet_rng_u32() % g_mac.cw_current_ms) + 5;
        altnet_delay(bo);
        if (g_mac.cw_current_ms < 1024) g_mac.cw_current_ms *= 2;
    }
    g_mac.cw_current_ms = 50;
    altnet_err_t e = altnet_radio_send(r, buf, len);
    if (e == AN_OK) altnet_mac_account(airtime_est_ms);
    return e;
}

/* Rough LoRa airtime estimator (SF, BW) — pessimistic */
uint32_t altnet_mac_airtime_ms(uint16_t payload_bytes, uint8_t sf, uint8_t bw_khz) {
    /* T_sym = 2^SF / BW (us); preamble 8+4.25 sym; header etc. */
    uint32_t tsym_us = (1UL << sf) * 1000UL / (uint32_t)bw_khz;
    uint32_t n_sym = 8 + 8 + 5 + (uint32_t)payload_bytes * 2; /* heuristic */
    uint32_t us = (12u + n_sym) * tsym_us;
    return us / 1000u + 1;
}
