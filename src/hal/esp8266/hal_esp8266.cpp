/* src/hal/esp8266/hal_esp8266.cpp — Arduino ESP8266 HAL using LoRa lib */
#if defined(ALTNET_ESP8266) || defined(ESP8266)
#include "altnet/hal.h"
#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <EEPROM.h>

extern "C" {

uint32_t altnet_millis(void) { return (uint32_t)millis(); }
uint32_t altnet_micros(void) { return (uint32_t)micros(); }
void     altnet_delay(uint32_t ms) { delay(ms); }

static uint32_t g_seed = 0;
void altnet_rng_seed(uint32_t s) { g_seed ^= s ? s : 1; }
uint32_t altnet_rng_u32(void) {
    g_seed ^= (uint32_t)micros();
    g_seed ^= (uint32_t)analogRead(A0) << 8;
    g_seed ^= g_seed << 13; g_seed ^= g_seed >> 17; g_seed ^= g_seed << 5;
    return g_seed;
}
void altnet_rng_bytes(uint8_t *buf, size_t n) {
    for (size_t i=0;i<n;i++) buf[i] = (uint8_t)altnet_rng_u32();
}

altnet_err_t altnet_store_read(uint16_t a, void *b, uint16_t n) {
    EEPROM.begin(512);
    uint8_t *p = (uint8_t*)b;
    for (uint16_t i=0;i<n;i++) p[i] = EEPROM.read(a+i);
    return AN_OK;
}
altnet_err_t altnet_store_write(uint16_t a, const void *b, uint16_t n) {
    EEPROM.begin(512);
    const uint8_t *p = (const uint8_t*)b;
    for (uint16_t i=0;i<n;i++) EEPROM.write(a+i, p[i]);
    return AN_OK;
}
altnet_err_t altnet_store_commit(void) { EEPROM.commit(); return AN_OK; }

void altnet_power_sleep_ms(uint32_t ms) {
    /* Light sleep ESP8266 — placeholder: use deep sleep for real saving */
    delay(ms);
}

/* --- Radio (SX127x via arduino-LoRa) --- */
struct altnet_radio_s {
    altnet_radio_cfg_t cfg;
    altnet_radio_rx_cb cb;
    void *cb_ctx;
};

altnet_err_t altnet_radio_init(altnet_radio_t *r, const altnet_radio_cfg_t *cfg) {
    r->cfg = *cfg; r->cb = nullptr; r->cb_ctx = nullptr;
    LoRa.setPins(15, 16, 5);  /* CS, RST, IRQ — adjust per board */
    if (!LoRa.begin(cfg->freq_hz)) return AN_ERR_GENERIC;
    LoRa.setSpreadingFactor(cfg->sf);
    LoRa.setSignalBandwidth((long)cfg->bw_khz * 1000L);
    LoRa.setCodingRate4(cfg->cr);
    LoRa.setTxPower(cfg->tx_power_dbm);
    LoRa.setSyncWord(cfg->sync_word);
    LoRa.enableCrc();
    LoRa.receive();
    return AN_OK;
}
altnet_err_t altnet_radio_send(altnet_radio_t *r, const uint8_t *buf, uint16_t len) {
    LoRa.beginPacket();
    LoRa.write(buf, len);
    int ok = LoRa.endPacket();
    LoRa.receive();
    (void)r;
    return ok ? AN_OK : AN_ERR_GENERIC;
}
altnet_err_t altnet_radio_set_rx(altnet_radio_t *r, altnet_radio_rx_cb cb, void *ctx) {
    r->cb = cb; r->cb_ctx = ctx; return AN_OK;
}
bool altnet_radio_channel_busy(altnet_radio_t *r) {
    (void)r;
    /* Use packet RSSI snapshot as proxy; CAD would be better */
    return LoRa.packetRssi() > -90;
}
altnet_err_t altnet_radio_sleep(altnet_radio_t *r) { (void)r; LoRa.sleep(); return AN_OK; }
altnet_err_t altnet_radio_set_tx_power(altnet_radio_t *r, int8_t dbm) {
    LoRa.setTxPower(dbm); (void)r; return AN_OK;
}
void altnet_radio_poll(altnet_radio_t *r) {
    int sz = LoRa.parsePacket();
    if (sz <= 0 || !r->cb) return;
    static uint8_t buf[ALTNET_MTU + 32];
    int i = 0;
    while (LoRa.available() && i < (int)sizeof(buf)) buf[i++] = (uint8_t)LoRa.read();
    r->cb(r->cb_ctx, buf, (uint16_t)i, (int16_t)LoRa.packetRssi(), (int8_t)LoRa.packetSnr());
}

} // extern "C"
#endif
