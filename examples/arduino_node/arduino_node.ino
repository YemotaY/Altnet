/* examples/arduino_node/arduino_node.ino — minimal AVR endpoint */
#include <Arduino.h>
#include "altnet/altnet.h"

// Allocate context statically — sized at compile time via altnet_ctx_sizeof().
// AVR has no malloc-friendly env; use a fixed buffer big enough.
static uint8_t altnet_ctx_buf[2048];
static altnet_radio_t radio;
static altnet_ctx_t  *ctx;

static void on_msg(void *u, altnet_node_id_t from, altnet_ft_t ft,
                   const uint8_t *data, uint16_t len, int16_t rssi) {
    (void)u; (void)ft;
    Serial.print("RX from "); Serial.print(from, HEX);
    Serial.print(" rssi="); Serial.print(rssi); Serial.print(": ");
    Serial.write(data, len); Serial.println();
}

void setup() {
    Serial.begin(115200);
    altnet_radio_cfg_t rcfg = {
        .freq_hz = 868100000UL,
        .sf = 9, .bw_khz = 125, .cr = 5,
        .tx_power_dbm = 14, .sync_word = 0x34
    };
    if (altnet_radio_init(&radio, &rcfg) != AN_OK) {
        Serial.println("LoRa init failed"); while (1) delay(1000);
    }

    altnet_init_t init = {0};
    init.node_id = 0x00000042;
    init.role    = ROLE_ENDPOINT;
    init.radio   = &radio;
    /* TODO: load keys from EEPROM via altnet_store_read */
    memcpy(init.network_key,  "0123456789ABCDEF", 16);
    memcpy(init.identity_key, "abcdefghijklmnop", 16);

    ctx = (altnet_ctx_t*)altnet_ctx_buf;
    altnet_init(ctx, &init);
    altnet_set_rx_cb(ctx, on_msg, NULL);
    Serial.println("altnet ready");
}

void loop() {
    altnet_loop(ctx);

    static uint32_t last = 0;
    if (millis() - last > 10000) {
        const char *msg = "hello mesh";
        altnet_broadcast(ctx, FT_DATA_TXT, (const uint8_t*)msg, strlen(msg));
        last = millis();
    }
}
