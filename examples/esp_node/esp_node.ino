/* examples/esp_node/esp_node.ino — ESP12F endpoint with serial CLI */
#include <Arduino.h>
#include "altnet/altnet.h"

extern "C" void altnet_cli_handle(altnet_ctx_t *c, const char *line, void(*out)(const char*));

static altnet_radio_t radio;
static uint8_t        ctx_buf[4096];
static altnet_ctx_t  *ctx;

static void serial_print(const char *line) { Serial.println(line); }

static void on_msg(void *u, altnet_node_id_t from, altnet_ft_t ft,
                   const uint8_t *data, uint16_t len, int16_t rssi) {
    (void)u; (void)ft;
    Serial.printf("[rx %08X rssi=%d] ", (unsigned)from, rssi);
    Serial.write(data, len); Serial.println();
}

static String linebuf;

void setup() {
    Serial.begin(115200);
    delay(200);

    altnet_radio_cfg_t rcfg = {
        868100000UL, 9, 125, 5, 14, 0x34
    };
    altnet_radio_init(&radio, &rcfg);

    altnet_init_t init = {};
    init.node_id = ESP.getChipId();
    init.role    = ROLE_RELAY;
    init.radio   = &radio;
    memcpy(init.network_key,  "0123456789ABCDEF", 16);
    memcpy(init.identity_key, "abcdefghijklmnop", 16);

    ctx = (altnet_ctx_t*)ctx_buf;
    altnet_init(ctx, &init);
    altnet_set_rx_cb(ctx, on_msg, NULL);
    Serial.printf("altnet ready, node=%08X\n", (unsigned)init.node_id);
}

void loop() {
    altnet_loop(ctx);
    while (Serial.available()) {
        char ch = (char)Serial.read();
        if (ch == '\n' || ch == '\r') {
            if (linebuf.length()) {
                altnet_cli_handle(ctx, linebuf.c_str(), serial_print);
                linebuf = "";
            }
        } else if (linebuf.length() < 120) {
            linebuf += ch;
        }
    }
}
