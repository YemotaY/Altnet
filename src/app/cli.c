/* src/app/cli.c — minimal serial CLI parser
 * Commands: send <hex_id> <text>, bcast <text>, peers, routes, stats, blacklist <hex_id>,
 *           rekey, help
 */
#include "altnet/altnet.h"
#include "altnet/util.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

typedef void (*altnet_cli_print_t)(const char *line);

static altnet_node_id_t parse_hex(const char *s) {
    return (altnet_node_id_t)strtoul(s, NULL, 16);
}

void altnet_cli_handle(altnet_ctx_t *c, const char *line, altnet_cli_print_t out) {
    char buf[96];
    if (strncmp(line, "send ", 5) == 0) {
        const char *p = line + 5;
        char idstr[16] = {0};
        int i = 0;
        while (*p && *p != ' ' && i < 15) idstr[i++] = *p++;
        if (*p == ' ') p++;
        altnet_send(c, parse_hex(idstr), FT_DATA_TXT,
                    (const uint8_t*)p, (uint16_t)strlen(p), FL_ACK_REQ);
        out("ok");
    } else if (strncmp(line, "bcast ", 6) == 0) {
        const char *p = line + 6;
        altnet_broadcast(c, FT_DATA_TXT, (const uint8_t*)p, (uint16_t)strlen(p));
        out("ok");
    } else if (strcmp(line, "peers") == 0) {
        snprintf(buf, sizeof(buf), "neighbors: %u", (unsigned)altnet_neighbor_count(c));
        out(buf);
        altnet_dump_stats(c, out);
    } else if (strcmp(line, "routes") == 0) {
        snprintf(buf, sizeof(buf), "routes: %u", (unsigned)altnet_route_count(c));
        out(buf);
    } else if (strcmp(line, "stats") == 0) {
        altnet_dump_stats(c, out);
    } else if (strcmp(line, "help") == 0) {
        out("send <hex_id> <text>");
        out("bcast <text>");
        out("peers | routes | stats | help");
    } else if (*line) {
        out("err: unknown cmd, try 'help'");
    }
}
