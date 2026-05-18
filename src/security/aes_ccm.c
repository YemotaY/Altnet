/* src/security/aes128.c — compact AES-128 ECB block (public-domain style).
 * For production prefer mbedtls (ESP) or AVR-Crypto-Lib. This is portable
 * and small enough for AVR fallback.
 */
#include <stdint.h>
#include <string.h>
#include "altnet/security.h"

static const uint8_t sbox[256] = {
0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

static const uint8_t rcon[11] = {
    0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36
};

static uint8_t xtime(uint8_t x){ return (uint8_t)((x<<1) ^ ((x & 0x80) ? 0x1b : 0x00)); }

typedef struct { uint8_t rk[176]; } aes_ctx_t;

static void key_expand(aes_ctx_t *c, const uint8_t key[16]) {
    memcpy(c->rk, key, 16);
    uint8_t *rk = c->rk;
    for (int i = 16, r = 1; i < 176; ) {
        uint8_t t[4] = { rk[i-4], rk[i-3], rk[i-2], rk[i-1] };
        if (i % 16 == 0) {
            uint8_t tmp = t[0]; t[0]=t[1]; t[1]=t[2]; t[2]=t[3]; t[3]=tmp;
            for (int k=0;k<4;k++) t[k] = sbox[t[k]];
            t[0] ^= rcon[r++];
        }
        for (int k=0;k<4;k++) { rk[i] = rk[i-16] ^ t[k]; i++; }
    }
}

static void sub_shift(uint8_t s[16]) {
    for (int i=0;i<16;i++) s[i] = sbox[s[i]];
    uint8_t t;
    t=s[1];  s[1]=s[5];  s[5]=s[9];   s[9]=s[13];  s[13]=t;
    t=s[2];  s[2]=s[10]; s[10]=t; t=s[6]; s[6]=s[14]; s[14]=t;
    t=s[15]; s[15]=s[11]; s[11]=s[7]; s[7]=s[3];  s[3]=t;
}
static void mix_col(uint8_t s[16]) {
    for (int c=0;c<4;c++) {
        uint8_t a0=s[c*4], a1=s[c*4+1], a2=s[c*4+2], a3=s[c*4+3];
        uint8_t t = a0 ^ a1 ^ a2 ^ a3;
        s[c*4]   ^= t ^ xtime(a0 ^ a1);
        s[c*4+1] ^= t ^ xtime(a1 ^ a2);
        s[c*4+2] ^= t ^ xtime(a2 ^ a3);
        s[c*4+3] ^= t ^ xtime(a3 ^ a0);
    }
}
static void add_rk(uint8_t s[16], const uint8_t *rk) {
    for (int i=0;i<16;i++) s[i] ^= rk[i];
}

static void aes128_encrypt(const aes_ctx_t *c, const uint8_t in[16], uint8_t out[16]) {
    uint8_t s[16]; memcpy(s, in, 16);
    add_rk(s, c->rk);
    for (int r=1;r<10;r++) { sub_shift(s); mix_col(s); add_rk(s, c->rk + r*16); }
    sub_shift(s); add_rk(s, c->rk + 160);
    memcpy(out, s, 16);
}

/* --- CCM (RFC 3610) with M ∈ {4,8}, L=2 (max msg 65535 bytes) --- */
static void xor_block(uint8_t *a, const uint8_t *b) { for (int i=0;i<16;i++) a[i] ^= b[i]; }

static void ccm_format_b0(uint8_t b0[16], const uint8_t nonce[13], uint16_t aad_len,
                          uint16_t pt_len, uint8_t M) {
    uint8_t flags = (uint8_t)((aad_len ? 0x40 : 0) | (((M - 2) / 2) << 3) | (2 - 1));
    b0[0] = flags;
    memcpy(&b0[1], nonce, 13);
    b0[14] = (uint8_t)(pt_len >> 8);
    b0[15] = (uint8_t)pt_len;
}
static void ccm_ctr0(uint8_t a[16], const uint8_t nonce[13], uint16_t ctr) {
    a[0] = (2 - 1); /* L-1 */
    memcpy(&a[1], nonce, 13);
    a[14] = (uint8_t)(ctr >> 8);
    a[15] = (uint8_t)ctr;
}

static void ccm_mac(aes_ctx_t *c, const uint8_t nonce[13],
                    const uint8_t *aad, uint16_t aad_len,
                    const uint8_t *pt,  uint16_t pt_len,
                    uint8_t M, uint8_t T[16]) {
    uint8_t blk[16];
    ccm_format_b0(blk, nonce, aad_len, pt_len, M);
    aes128_encrypt(c, blk, T);

    if (aad_len) {
        uint8_t a[16] = {0};
        a[0] = (uint8_t)(aad_len >> 8);
        a[1] = (uint8_t)aad_len;
        uint16_t take = aad_len > 14 ? 14 : aad_len;
        memcpy(&a[2], aad, take);
        xor_block(T, a);
        aes128_encrypt(c, T, T);
        uint16_t off = take;
        while (off < aad_len) {
            uint8_t blk2[16] = {0};
            uint16_t n = (uint16_t)((aad_len - off) > 16 ? 16 : (aad_len - off));
            memcpy(blk2, aad + off, n);
            xor_block(T, blk2);
            aes128_encrypt(c, T, T);
            off += n;
        }
    }
    /* payload */
    uint16_t off = 0;
    while (off < pt_len) {
        uint8_t blk2[16] = {0};
        uint16_t n = (uint16_t)((pt_len - off) > 16 ? 16 : (pt_len - off));
        memcpy(blk2, pt + off, n);
        xor_block(T, blk2);
        aes128_encrypt(c, T, T);
        off += n;
    }
}

altnet_err_t altnet_ccm_encrypt(const uint8_t key[16], const uint8_t nonce[13],
                                const uint8_t *aad, uint16_t aad_len,
                                const uint8_t *pt,  uint16_t pt_len,
                                uint8_t *ct,
                                uint8_t *tag, uint8_t tag_len)
{
    if (tag_len != 4 && tag_len != 8 && tag_len != 16) return AN_ERR_BAD_ARG;
    aes_ctx_t c; key_expand(&c, key);
    uint8_t T[16];
    ccm_mac(&c, nonce, aad, aad_len, pt, pt_len, tag_len, T);

    /* CTR encrypt: S0 used to encrypt tag, S1.. for payload */
    uint8_t S[16], A[16];
    ccm_ctr0(A, nonce, 0); aes128_encrypt(&c, A, S);
    for (uint8_t i=0;i<tag_len;i++) tag[i] = T[i] ^ S[i];

    uint16_t off = 0, ctr = 1;
    while (off < pt_len) {
        ccm_ctr0(A, nonce, ctr++); aes128_encrypt(&c, A, S);
        uint16_t n = (uint16_t)((pt_len - off) > 16 ? 16 : (pt_len - off));
        for (uint16_t i=0;i<n;i++) ct[off+i] = pt[off+i] ^ S[i];
        off += n;
    }
    return AN_OK;
}

altnet_err_t altnet_ccm_decrypt(const uint8_t key[16], const uint8_t nonce[13],
                                const uint8_t *aad, uint16_t aad_len,
                                const uint8_t *ct,  uint16_t ct_len,
                                uint8_t *pt,
                                const uint8_t *tag, uint8_t tag_len)
{
    if (tag_len != 4 && tag_len != 8 && tag_len != 16) return AN_ERR_BAD_ARG;
    aes_ctx_t c; key_expand(&c, key);

    /* Decrypt payload (CTR) */
    uint8_t S[16], A[16];
    uint16_t off = 0, ctr = 1;
    while (off < ct_len) {
        ccm_ctr0(A, nonce, ctr++); aes128_encrypt(&c, A, S);
        uint16_t n = (uint16_t)((ct_len - off) > 16 ? 16 : (ct_len - off));
        for (uint16_t i=0;i<n;i++) pt[off+i] = ct[off+i] ^ S[i];
        off += n;
    }
    /* Verify MAC over plaintext */
    uint8_t T[16];
    ccm_mac(&c, nonce, aad, aad_len, pt, ct_len, tag_len, T);
    ccm_ctr0(A, nonce, 0); aes128_encrypt(&c, A, S);
    uint8_t diff = 0;
    for (uint8_t i=0;i<tag_len;i++) diff |= (uint8_t)((T[i] ^ S[i]) ^ tag[i]);
    if (diff) return AN_ERR_MIC;
    return AN_OK;
}

void altnet_nonce_build(uint8_t out[13], altnet_node_id_t src,
                        altnet_seq_t seq, uint8_t dir, uint32_t epoch_min)
{
    out[0]=(uint8_t)(src>>24); out[1]=(uint8_t)(src>>16);
    out[2]=(uint8_t)(src>>8);  out[3]=(uint8_t)src;
    out[4]=(uint8_t)(seq>>24); out[5]=(uint8_t)(seq>>16);
    out[6]=(uint8_t)(seq>>8);  out[7]=(uint8_t)seq;
    out[8]=dir;
    out[9]=(uint8_t)(epoch_min>>24); out[10]=(uint8_t)(epoch_min>>16);
    out[11]=(uint8_t)(epoch_min>>8); out[12]=(uint8_t)epoch_min;
}

/* --- Simple KDF: AES-CMAC-based PRF (NIST SP 800-108 KDF in counter mode) --- */
/* For brevity we implement a minimal KDF using AES-ECB chaining; production use HKDF. */
void altnet_kdf(const uint8_t *ikm, uint16_t ikm_len,
                const uint8_t *info, uint16_t info_len,
                uint8_t *out, uint16_t out_len)
{
    uint8_t key[16] = {0};
    for (uint16_t i=0;i<ikm_len;i++) key[i & 15] ^= ikm[i];
    aes_ctx_t c; key_expand(&c, key);
    uint8_t blk[16] = {0}, prev[16] = {0};
    uint16_t produced = 0;
    uint8_t ctr = 1;
    while (produced < out_len) {
        memcpy(blk, prev, 16);
        blk[0] ^= ctr;
        for (uint16_t i=0;i<info_len && i<15;i++) blk[1+i] ^= info[i];
        aes128_encrypt(&c, blk, prev);
        uint16_t n = (uint16_t)((out_len - produced) > 16 ? 16 : (out_len - produced));
        memcpy(out + produced, prev, n);
        produced += n; ctr++;
    }
}
