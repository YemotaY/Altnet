/* altnet/util.h */
#ifndef ALTNET_UTIL_H
#define ALTNET_UTIL_H

#include "altnet/types.h"

#ifdef __cplusplus
extern "C" {
#endif

uint16_t altnet_crc16_ccitt(const uint8_t *buf, uint16_t len);

/* Dedup ring (src, seq) */
typedef struct {
    altnet_node_id_t src[ALTNET_DEDUP_RING];
    altnet_seq_t     seq[ALTNET_DEDUP_RING];
    uint16_t         head;
} altnet_dedup_t;

void  altnet_dedup_init(altnet_dedup_t *d);
bool  altnet_dedup_seen(altnet_dedup_t *d, altnet_node_id_t src, altnet_seq_t seq);
void  altnet_dedup_add (altnet_dedup_t *d, altnet_node_id_t src, altnet_seq_t seq);

/* Logger (compile-time level) */
#ifndef ALTNET_LOG_LEVEL
#define ALTNET_LOG_LEVEL 2  /* 0=off 1=err 2=info 3=dbg */
#endif

void altnet_log(int level, const char *fmt, ...);
#define ALTNET_LOGE(...) do{ if(ALTNET_LOG_LEVEL>=1) altnet_log(1, __VA_ARGS__); }while(0)
#define ALTNET_LOGI(...) do{ if(ALTNET_LOG_LEVEL>=2) altnet_log(2, __VA_ARGS__); }while(0)
#define ALTNET_LOGD(...) do{ if(ALTNET_LOG_LEVEL>=3) altnet_log(3, __VA_ARGS__); }while(0)

#ifdef __cplusplus
}
#endif
#endif
