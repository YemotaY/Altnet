/* SPDX-License-Identifier: MIT
 * altnet/config.h — compile-time configuration
 */
#ifndef ALTNET_CONFIG_H
#define ALTNET_CONFIG_H

#include <stdint.h>

/* Platform selection (define one in build) */
#if !defined(ALTNET_HOST) && !defined(ALTNET_AVR) && !defined(ALTNET_ESP8266)
#  if defined(ESP8266)
#    define ALTNET_ESP8266 1
#  elif defined(__AVR__)
#    define ALTNET_AVR 1
#  else
#    define ALTNET_HOST 1
#  endif
#endif

/* Protocol */
#define ALTNET_VERSION          1
#define ALTNET_MAGIC            0xA0
#define ALTNET_MTU              200      /* on-air payload cap */
#define ALTNET_HDR_LEN          18       /* mv+ft+fl+src+dst+ttl+seq+fr+nf */
#define ALTNET_MIC_DATA         8
#define ALTNET_MIC_CTRL         4
#define ALTNET_BCAST_ADDR       0xFFFFFFFFu

/* Sizing per platform */
#if ALTNET_AVR
#  define ALTNET_NEIGHBORS      8
#  define ALTNET_ROUTES         8
#  define ALTNET_REASM_SLOTS    1
#  define ALTNET_TX_QUEUE       4
#  define ALTNET_DEDUP_RING     32
#else
#  define ALTNET_NEIGHBORS      32
#  define ALTNET_ROUTES         32
#  define ALTNET_REASM_SLOTS    4
#  define ALTNET_TX_QUEUE       16
#  define ALTNET_DEDUP_RING     128
#endif

/* Timing (ms) */
#define ALTNET_T_HELLO_MS       30000u
#define ALTNET_T_HELLO_JIT_MS   5000u
#define ALTNET_T_ROUTE_MS       300000u   /* route lifetime */
#define ALTNET_T_REASM_MS       30000u
#define ALTNET_T_RT_BASE_MS     400u      /* retransmit base */
#define ALTNET_RETX_MAX         4
#define ALTNET_TTL_DEFAULT      8

/* Duty cycle (1% EU868) */
#define ALTNET_DUTY_PERMIL      10        /* 1.0% = 10 / 1000 */
#define ALTNET_DUTY_WIN_MS      3600000u

/* Trust thresholds */
#define ALTNET_TRUST_DEFAULT    70
#define ALTNET_TRUST_DROP       30
#define ALTNET_TRUST_RELAY      60

#endif /* ALTNET_CONFIG_H */
