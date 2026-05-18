/* altnet/hal.h — Hardware Abstraction Layer interfaces */
#ifndef ALTNET_HAL_H
#define ALTNET_HAL_H

#include "altnet/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* --- Radio interface (SX127x or virtual) --- */
typedef struct altnet_radio_s altnet_radio_t;

typedef struct {
    uint32_t freq_hz;
    uint8_t  sf;        /* 7..12 */
    uint8_t  bw_khz;    /* 125, 250, 500 */
    uint8_t  cr;        /* 5..8 -> 4/5..4/8 */
    int8_t   tx_power_dbm;
    uint8_t  sync_word;
} altnet_radio_cfg_t;

/* RX callback: invoked from radio context (or polled). buf valid only during call. */
typedef void (*altnet_radio_rx_cb)(void *ctx, const uint8_t *buf, uint16_t len,
                                   int16_t rssi, int8_t snr);

altnet_err_t altnet_radio_init(altnet_radio_t *r, const altnet_radio_cfg_t *cfg);
altnet_err_t altnet_radio_send(altnet_radio_t *r, const uint8_t *buf, uint16_t len);
altnet_err_t altnet_radio_set_rx(altnet_radio_t *r, altnet_radio_rx_cb cb, void *ctx);
bool         altnet_radio_channel_busy(altnet_radio_t *r); /* CAD / RSSI gate */
altnet_err_t altnet_radio_sleep(altnet_radio_t *r);
altnet_err_t altnet_radio_set_tx_power(altnet_radio_t *r, int8_t dbm);
void         altnet_radio_poll(altnet_radio_t *r); /* call from main loop */

/* --- Time interface --- */
uint32_t altnet_millis(void);
uint32_t altnet_micros(void);
void     altnet_delay(uint32_t ms);

/* --- RNG interface (CSPRNG-grade if possible) --- */
void     altnet_rng_seed(uint32_t s);
uint32_t altnet_rng_u32(void);
void     altnet_rng_bytes(uint8_t *buf, size_t n);

/* --- Persistent storage (EEPROM/LittleFS) --- */
altnet_err_t altnet_store_read (uint16_t addr, void *buf, uint16_t len);
altnet_err_t altnet_store_write(uint16_t addr, const void *buf, uint16_t len);
altnet_err_t altnet_store_commit(void);

/* --- Power / sleep --- */
void altnet_power_sleep_ms(uint32_t ms);

#ifdef __cplusplus
}
#endif
#endif /* ALTNET_HAL_H */
