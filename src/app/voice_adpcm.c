/* src/app/voice_adpcm.c — IMA ADPCM 4-bit codec for voice fragments.
 * 8 kHz mono PCM16 -> 4-bit ADPCM (≈32 kbps -> too fast for LoRa SF9; intended for SF7
 * short range, or as PoC for ESP gateway local audio loopback).
 *
 * For real LoRa-rate voice, swap with Codec2 1.2/1.6 kbps (ESP only).
 */
#include <stdint.h>
#include <stdbool.h>

static const int8_t  ima_idx[16] = {-1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8};
static const int16_t ima_step[89] = {
    7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,
    50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,
    337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,
    1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,
    5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,
    18500,20350,22385,24623,27086,29794,32767
};

typedef struct {
    int16_t pred;
    int8_t  idx;
} ima_state_t;

uint8_t altnet_ima_encode_sample(ima_state_t *s, int16_t sample) {
    int diff = sample - s->pred;
    uint8_t code = 0;
    int step = ima_step[s->idx];
    if (diff < 0) { code = 8; diff = -diff; }
    if (diff >= step)            { code |= 4; diff -= step; }
    if (diff >= step >> 1)       { code |= 2; diff -= step >> 1; }
    if (diff >= step >> 2)       { code |= 1; }
    int diffq = step >> 3;
    if (code & 4) diffq += step;
    if (code & 2) diffq += step >> 1;
    if (code & 1) diffq += step >> 2;
    int p = (code & 8) ? (s->pred - diffq) : (s->pred + diffq);
    if (p < -32768) p = -32768; if (p > 32767) p = 32767;
    s->pred = (int16_t)p;
    int idx = s->idx + ima_idx[code];
    if (idx < 0) idx = 0; if (idx > 88) idx = 88;
    s->idx = (int8_t)idx;
    return code;
}

int16_t altnet_ima_decode_sample(ima_state_t *s, uint8_t code) {
    int step = ima_step[s->idx];
    int diffq = step >> 3;
    if (code & 4) diffq += step;
    if (code & 2) diffq += step >> 1;
    if (code & 1) diffq += step >> 2;
    int p = (code & 8) ? (s->pred - diffq) : (s->pred + diffq);
    if (p < -32768) p = -32768; if (p > 32767) p = 32767;
    s->pred = (int16_t)p;
    int idx = s->idx + ima_idx[code];
    if (idx < 0) idx = 0; if (idx > 88) idx = 88;
    s->idx = (int8_t)idx;
    return s->pred;
}
