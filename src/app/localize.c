/* src/app/localize.c — RSSI multilateration (weighted least squares).
 *
 * Inputs: anchors[i] = {x, y, rssi_dbm}; tx_power_dbm; pl_exp n; ref_loss pl0.
 * Distance estimate per anchor: d_i = 10 ^ ((Ptx - Rssi - PL0) / (10 n)).
 * Solve linear system from squared-distance differences (anchor 0 reference):
 *   (xi - x0) X + (yi - y0) Y = 0.5*(xi^2 - x0^2 + yi^2 - y0^2 + d0^2 - di^2)
 * with weights w_i = 1 / (sigma_i^2), sigma ~ 6 dB / (10 n).
 *
 * Limitations:
 *  - RSSI is noisy; multipath kills accuracy beyond ~20% of d.
 *  - Needs 3+ anchors; collinearity degrades results.
 *  - Assumes free-space-ish; calibrate (PL0, n) per environment.
 */
#include <stdint.h>
#include <math.h>

typedef struct { float x, y; int16_t rssi_dbm; } anchor_t;

int altnet_localize(const anchor_t *a, uint8_t n,
                    int8_t tx_power_dbm, float pl_exp, float pl0,
                    float *out_x, float *out_y)
{
    if (n < 3) return -1;
    float d[8];
    if (n > 8) n = 8;
    for (uint8_t i = 0; i < n; i++) {
        float exp_arg = ((float)tx_power_dbm - (float)a[i].rssi_dbm - pl0) / (10.0f * pl_exp);
        d[i] = powf(10.0f, exp_arg);
    }
    /* Build A x = b with row i = (xi-x0, yi-y0), b_i = 0.5 * (...) */
    float x0 = a[0].x, y0 = a[0].y, d0 = d[0];
    float ATA[2][2] = {{0,0},{0,0}};
    float ATb[2] = {0,0};
    for (uint8_t i = 1; i < n; i++) {
        float ax = a[i].x - x0, ay = a[i].y - y0;
        float b = 0.5f * (a[i].x*a[i].x - x0*x0 + a[i].y*a[i].y - y0*y0 + d0*d0 - d[i]*d[i]);
        float w = 1.0f; /* could be 1/sigma_i^2 */
        ATA[0][0] += w*ax*ax; ATA[0][1] += w*ax*ay;
        ATA[1][0] += w*ay*ax; ATA[1][1] += w*ay*ay;
        ATb[0]    += w*ax*b;  ATb[1]    += w*ay*b;
    }
    float det = ATA[0][0]*ATA[1][1] - ATA[0][1]*ATA[1][0];
    if (fabsf(det) < 1e-6f) return -2;
    *out_x = ( ATA[1][1]*ATb[0] - ATA[0][1]*ATb[1]) / det;
    *out_y = (-ATA[1][0]*ATb[0] + ATA[0][0]*ATb[1]) / det;
    return 0;
}
