/* tests/test_main.c — minimal host-side unit tests */
#define ALTNET_HOST 1
#include "altnet/altnet.h"
#include "altnet/frame.h"
#include "altnet/security.h"
#include "altnet/util.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(cond) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

static void test_hdr_roundtrip(void) {
    altnet_hdr_t h = {
        .mv = ALTNET_MAGIC | ALTNET_VERSION, .ft = FT_DATA_TXT, .fl = FL_ENC,
        .src = 0x11223344, .dst = 0xDEADBEEF, .ttl = 7, .seq = 0xCAFEBABE,
        .fr = 1, .nf = 3,
    };
    uint8_t buf[ALTNET_HDR_LEN];
    altnet_hdr_pack(&h, buf);
    altnet_hdr_t h2;
    CHECK(altnet_hdr_unpack(&h2, buf, sizeof(buf)) == AN_OK);
    CHECK(h2.src == h.src && h2.dst == h.dst && h2.seq == h.seq);
    CHECK(h2.fr == h.fr && h2.nf == h.nf && h2.ttl == h.ttl);
}

static void test_replay(void) {
    altnet_replay_t r; altnet_replay_init(&r);
    CHECK(altnet_replay_check(&r, 1) == AN_OK);
    CHECK(altnet_replay_check(&r, 2) == AN_OK);
    CHECK(altnet_replay_check(&r, 2) == AN_ERR_REPLAY);
    CHECK(altnet_replay_check(&r, 3) == AN_OK);
    CHECK(altnet_replay_check(&r, 1) == AN_ERR_REPLAY);
    CHECK(altnet_replay_check(&r, 100) == AN_OK);
    CHECK(altnet_replay_check(&r, 30) == AN_ERR_REPLAY);
}

static void test_ccm_roundtrip(void) {
    uint8_t key[16]   = "0123456789ABCDEF";
    uint8_t nonce[13] = {1,2,3,4,5,6,7,8,9,10,11,12,13};
    uint8_t aad[8]    = "header!!";
    uint8_t pt[32];
    for (int i=0;i<32;i++) pt[i] = (uint8_t)i;
    uint8_t ct[32], pt2[32], tag[8];
    CHECK(altnet_ccm_encrypt(key, nonce, aad, sizeof(aad), pt, 32, ct, tag, 8) == AN_OK);
    CHECK(altnet_ccm_decrypt(key, nonce, aad, sizeof(aad), ct, 32, pt2, tag, 8) == AN_OK);
    CHECK(memcmp(pt, pt2, 32) == 0);
    /* Tamper detection */
    ct[5] ^= 1;
    CHECK(altnet_ccm_decrypt(key, nonce, aad, sizeof(aad), ct, 32, pt2, tag, 8) == AN_ERR_MIC);
}

static void test_dedup(void) {
    altnet_dedup_t d; altnet_dedup_init(&d);
    CHECK(!altnet_dedup_seen(&d, 1, 100));
    altnet_dedup_add(&d, 1, 100);
    CHECK(altnet_dedup_seen(&d, 1, 100));
    CHECK(!altnet_dedup_seen(&d, 1, 101));
}

static void test_crc(void) {
    CHECK(altnet_crc16_ccitt((const uint8_t*)"123456789", 9) == 0x29B1);
}

int main(void) {
    test_hdr_roundtrip();
    test_replay();
    test_ccm_roundtrip();
    test_dedup();
    test_crc();
    fprintf(stderr, "tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
