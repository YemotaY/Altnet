/* examples/esp_gateway/esp_gateway.ino — gateway: mesh <-> WiFi JSON.
 * Exposes:
 *   GET  /api/topology -> JSON of neighbors + routes
 *   GET  /api/stats    -> traffic counters
 *   POST /api/send     -> {"to":"hex","msg":"..."}  (admin auth via shared header)
 *   WS   /ws           -> live event stream
 */
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "altnet/altnet.h"

static const char *WIFI_SSID = "altnet-gw";
static const char *WIFI_PASS = "changeme123";
static const char *ADMIN_TOKEN = "REPLACE_ME";  /* set via provisioning */

static altnet_radio_t radio;
static uint8_t        ctx_buf[8192];
static altnet_ctx_t  *ctx;
static ESP8266WebServer server(80);

static String last_events;

static void emit_line(const char *line) {
    last_events += line; last_events += "\n";
    if (last_events.length() > 4096) last_events.remove(0, last_events.length() - 4096);
}

static void on_msg(void *u, altnet_node_id_t from, altnet_ft_t ft,
                   const uint8_t *data, uint16_t len, int16_t rssi) {
    (void)u;
    char buf[64]; snprintf(buf, sizeof(buf), "rx %08X ft=%02X rssi=%d len=%u",
                           (unsigned)from, ft, rssi, len);
    emit_line(buf);
}

static void api_topology() {
    String j = "{\"neighbors\":[";
    /* Walk via dump callback into a string */
    extern void altnet_dump_stats(const altnet_ctx_t *c, void (*emit)(const char*));
    static String accum;
    accum = "";
    altnet_dump_stats(ctx, [](const char *l){ accum += "\""; accum += l; accum += "\","; });
    if (accum.endsWith(",")) accum.remove(accum.length() - 1);
    j += accum; j += "]}";
    server.send(200, "application/json", j);
}

static void api_send() {
    if (server.header("X-Admin-Token") != ADMIN_TOKEN) { server.send(401, "text/plain", "auth"); return; }
    if (!server.hasArg("to") || !server.hasArg("msg")) { server.send(400, "text/plain", "args"); return; }
    altnet_node_id_t to = strtoul(server.arg("to").c_str(), NULL, 16);
    String msg = server.arg("msg");
    altnet_send(ctx, to, FT_DATA_TXT, (const uint8_t*)msg.c_str(), msg.length(), FL_ACK_REQ);
    server.send(200, "text/plain", "ok");
}

static void api_events() { server.send(200, "text/plain", last_events); }

void setup() {
    Serial.begin(115200);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) { delay(250); Serial.print('.'); }
    Serial.println();
    Serial.println(WiFi.localIP());

    altnet_radio_cfg_t rcfg = { 868100000UL, 9, 125, 5, 14, 0x34 };
    altnet_radio_init(&radio, &rcfg);

    altnet_init_t init = {};
    init.node_id = ESP.getChipId();
    init.role    = ROLE_GATEWAY;
    init.radio   = &radio;
    memcpy(init.network_key,  "0123456789ABCDEF", 16);
    memcpy(init.identity_key, "abcdefghijklmnop", 16);
    ctx = (altnet_ctx_t*)ctx_buf;
    altnet_init(ctx, &init);
    altnet_set_rx_cb(ctx, on_msg, NULL);

    const char *headers[] = {"X-Admin-Token"};
    server.collectHeaders(headers, 1);
    server.on("/api/topology", api_topology);
    server.on("/api/send", HTTP_POST, api_send);
    server.on("/api/events", api_events);
    server.begin();
}

void loop() {
    altnet_loop(ctx);
    server.handleClient();
}
