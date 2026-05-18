/* src/hal/host/hal_host.c — host implementation for unit tests + simulator */
#if defined(ALTNET_HOST)
#include "altnet/hal.h"
#include <time.h>
#include <stdlib.h>
#include <string.h>

uint32_t altnet_millis(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000ULL + ts.tv_nsec / 1000000ULL);
}
uint32_t altnet_micros(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000000ULL + ts.tv_nsec / 1000ULL);
}
void altnet_delay(uint32_t ms) {
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

static uint32_t g_seed = 0xC0FFEEu;
void altnet_rng_seed(uint32_t s) { g_seed ^= s ? s : 1; }
uint32_t altnet_rng_u32(void) {
    g_seed ^= g_seed << 13; g_seed ^= g_seed >> 17; g_seed ^= g_seed << 5;
    return g_seed;
}
void altnet_rng_bytes(uint8_t *buf, size_t n) {
    while (n--) *buf++ = (uint8_t)altnet_rng_u32();
}

/* In-RAM "store" for tests */
static uint8_t g_store[2048];
altnet_err_t altnet_store_read(uint16_t a, void *b, uint16_t n) {
    if (a + n > sizeof(g_store)) return AN_ERR_BAD_ARG;
    memcpy(b, g_store + a, n); return AN_OK;
}
altnet_err_t altnet_store_write(uint16_t a, const void *b, uint16_t n) {
    if (a + n > sizeof(g_store)) return AN_ERR_BAD_ARG;
    memcpy(g_store + a, b, n); return AN_OK;
}
altnet_err_t altnet_store_commit(void) { return AN_OK; }
void altnet_power_sleep_ms(uint32_t ms) { altnet_delay(ms); }
#endif
