/* Planetographia — un video SER de prueba: Júpiter sintético con bandas, la Gran Mancha Roja,
 * temblor y desenfoque del seeing y ruido, grabado como Bayer RGGB de 8 bits (como una SV205).
 *   tests/mkvideo SALIDA.ser [cuadros]
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#include "../core/video.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned long long rs = 0x9E3779B97F4A7C15ULL;
static double urand(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (rs >> 11) * (1.0 / 9007199254740992.0); }
static double grand(void) { double u = urand() + 1e-12, v = urand(); return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }

/* Color de Júpiter en (dx, dy) normalizados al radio. */
static void jup(double dx, double dy, double *rgb)
{
    double d2 = dx * dx + dy * dy;
    rgb[0] = rgb[1] = rgb[2] = 0;
    if (d2 >= 1) return;
    double mu = sqrt(1 - d2), limb = 0.35 + 0.65 * pow(mu, 0.6);
    double base[3] = { 0.95, 0.88, 0.74 };
    double belt = 0.45 * exp(-pow((dy + 0.24) / 0.09, 2)) + 0.5 * exp(-pow((dy - 0.2) / 0.1, 2)) +
                  0.2 * exp(-pow((dy + 0.5) / 0.05, 2)) + 0.18 * exp(-pow((dy - 0.45) / 0.04, 2));
    belt *= 1 + 0.25 * sin(dx * 23 + dy * 7);
    double grs = exp(-(pow((dx - 0.28) / 0.13, 2) + pow((dy - 0.33) / 0.065, 2)));
    double col[3] = { 0.62, 0.42, 0.28 };
    for (int c = 0; c < 3; c++) {
        double v = base[c] * (1 - belt) + col[c] * belt * 0.9;
        v = v * (1 - grs) + (c == 0 ? 0.80 : c == 1 ? 0.38 : 0.25) * grs;
        rgb[c] = v * limb;
    }
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "uso: mkvideo SALIDA.ser [cuadros]\n"); return 2; }
    int n = argc > 2 ? atoi(argv[2]) : 600, w = 320, h = 240;
    double R = 70;
    PgSerWriter *s = pg_ser_create(argv[1], w, h, PG_CFA_RGGB, 8, "Prueba", "SVBONY SV205", "Refractor 80/1200", NULL, 0);
    if (!s) return 1;
    float *rgb = malloc(sizeof(float) * 3 * w * h), *raw = malloc(sizeof(float) * w * h), *tmp = malloc(sizeof(float) * w * h);
    for (int k = 0; k < n; k++) {
        double cx = 160 + 6 * sin(k * 0.05) + 3 * grand(), cy = 120 + 4 * cos(k * 0.033) + 3 * grand();
        double blur = 0.7 + 2.6 * pow(urand(), 2), gain = 200 * (0.9 + 0.1 * urand());
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                double c[3] = { 0, 0, 0 }, t[3];
                for (int a = 0; a < 2; a++)
                    for (int b = 0; b < 2; b++) {
                        jup((x + 0.25 + 0.5 * a - cx) / R, (y + 0.25 + 0.5 * b - cy) / (R * 0.935), t);
                        for (int q = 0; q < 3; q++) c[q] += t[q] / 4;
                    }
                for (int q = 0; q < 3; q++) rgb[(size_t)q * w * h + (size_t)y * w + x] = (float)c[q];
            }
        /* desenfoque gaussiano separable de cada canal */
        int Rk = (int)ceil(3 * blur);
        double ker[40], ks = 0;
        for (int i = -Rk; i <= Rk; i++) { ker[i + Rk] = exp(-0.5 * i * i / (blur * blur)); ks += ker[i + Rk]; }
        for (int q = 0; q < 3; q++) {
            float *p = rgb + (size_t)q * w * h;
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    double acc = 0;
                    for (int i = -Rk; i <= Rk; i++) { int xx = x + i < 0 ? 0 : x + i >= w ? w - 1 : x + i; acc += ker[i + Rk] * p[y * w + xx]; }
                    tmp[y * w + x] = (float)(acc / ks);
                }
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    double acc = 0;
                    for (int i = -Rk; i <= Rk; i++) { int yy = y + i < 0 ? 0 : y + i >= h ? h - 1 : y + i; acc += ker[i + Rk] * tmp[yy * w + x]; }
                    p[y * w + x] = (float)(acc / ks);
                }
        }
        /* mosaico RGGB, más fondo y ruido */
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int q = (y % 2 == 0) ? (x % 2 == 0 ? 0 : 1) : (x % 2 == 0 ? 1 : 2);
                double v = 8 + gain * rgb[(size_t)q * w * h + (size_t)y * w + x] + 3.5 * grand();
                raw[y * w + x] = (float)v;
            }
        pg_ser_add(s, raw, 2461013.5 + 3.1 / 24 + k / 60.0 / 86400.0);
    }
    pg_ser_finish(s);
    free(rgb); free(raw); free(tmp);
    return 0;
}
