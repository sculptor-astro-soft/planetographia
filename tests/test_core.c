/* Planetographia — pruebas del núcleo (sin GTK).
 * Arma videos sintéticos de un planeta con bandas, movido por el seeing, borroneado en algunos
 * cuadros y con ruido, y comprueba la lectura, la calidad, el alineado y el apilado.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#include "../core/video.h"
#include "../core/stack.h"
#include "../core/surface.h"
#include "../core/output.h"
#include "../core/fits.h"
#include "../core/load.h"
#include "../core/enhance.h"
#include "../core/habits.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FALLA %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned long long rs = 88172645463325252ULL;
static double urand(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (rs >> 11) * (1.0 / 9007199254740992.0); }
static double grand(void) { double u = urand() + 1e-12, v = urand(); return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }

/* Brillo del planeta en (x, y) con centro (cx, cy) y radio r: disco con oscurecimiento al borde y bandas. */
static double planet(double x, double y, double cx, double cy, double r)
{
    double dx = (x - cx) / r, dy = (y - cy) / (r * 0.94), d2 = dx * dx + dy * dy;
    if (d2 >= 1) return 0;
    double mu = sqrt(1 - d2);
    double band = 1 - 0.35 * exp(-pow((dy - 0.25) / 0.08, 2)) - 0.3 * exp(-pow((dy + 0.2) / 0.07, 2))
                    - 0.25 * exp(-(pow((dx - 0.3) / 0.12, 2) + pow((dy - 0.45) / 0.06, 2)));
    return (0.45 + 0.55 * mu) * band;
}

/* Imagen n×n del planeta, supermuestreada 2×2, más un desenfoque gaussiano de σ blur. */
static void render(float *out, int w, int h, double cx, double cy, double r, double blur, double amp, double bg,
                   double noise)
{
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            double s = 0;
            for (int a = 0; a < 2; a++)
                for (int b = 0; b < 2; b++) s += planet(x + 0.25 + 0.5 * a, y + 0.25 + 0.5 * b, cx, cy, r);
            out[(size_t)y * w + x] = (float)(s / 4);
        }
    if (blur > 0.05) {
        int R = (int)ceil(3 * blur);
        float *t = malloc(sizeof(float) * (size_t)w * h);
        double k[64], ks = 0;
        for (int i = -R; i <= R; i++) { k[i + R] = exp(-0.5 * i * i / (blur * blur)); ks += k[i + R]; }
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                double a = 0;
                for (int i = -R; i <= R; i++) { int xx = x + i < 0 ? 0 : x + i >= w ? w - 1 : x + i; a += k[i + R] * out[(size_t)y * w + xx]; }
                t[(size_t)y * w + x] = (float)(a / ks);
            }
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                double a = 0;
                for (int i = -R; i <= R; i++) { int yy = y + i < 0 ? 0 : y + i >= h ? h - 1 : y + i; a += k[i + R] * t[(size_t)yy * w + x]; }
                out[(size_t)y * w + x] = (float)(a / ks);
            }
        free(t);
    }
    for (size_t i = 0; i < (size_t)w * h; i++) out[i] = (float)(bg + amp * out[i] + noise * grand());
}

static void test_ser_roundtrip(const char *dir)
{
    char p[512];
    snprintf(p, sizeof p, "%s/rt16.ser", dir);
    int w = 40, h = 30, n = 5;
    PgSerWriter *s = pg_ser_create(p, w, h, PG_CFA_MONO, 12, "Obs", "SV205", "80/1200", NULL, 0);
    CHECK(s != NULL, "crear SER");
    float *fr = malloc(sizeof(float) * w * h);
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < w * h; i++) fr[i] = (float)((i * 7 + k * 100) % 4000);
        pg_ser_add(s, fr, 2461000.5 + k / 86400.0);
    }
    CHECK(pg_ser_finish(s) == 0, "cerrar SER");
    char msg[256];
    PgVideo *v = pg_video_open(p, msg, sizeof msg);
    CHECK(v != NULL, "abrir SER: %s", msg);
    if (!v) { free(fr); return; }
    CHECK(pg_video_frames(v) == n && pg_video_width(v) == w && pg_video_height(v) == h, "dimensiones del SER");
    CHECK(pg_video_bits(v) == 12 && pg_video_max(v) == 4095, "bits del SER");
    CHECK(!strcmp(pg_video_instrument(v), "SV205"), "instrumento del SER: «%s»", pg_video_instrument(v));
    CHECK(fabs(pg_video_frame_jd(v, 3) - (2461000.5 + 3 / 86400.0)) < 1e-8, "tiempo del cuadro 3");
    CHECK(fabs(pg_video_fps(v) - 1.0) < 1e-3, "fps %.4f", pg_video_fps(v));
    pg_video_read(v, 3, fr, msg, sizeof msg);
    int ok = 1;
    for (int i = 0; i < w * h; i++) if (fr[i] != (float)((i * 7 + 300) % 4000)) ok = 0;
    CHECK(ok, "valores del cuadro 3 (orden de bytes detectado)");
    pg_video_close(v);
    free(fr);
}

static void test_debayer(void)
{
    /* Un campo gris uniforme pasado por el mosaico tiene que volver gris. */
    int w = 8, h = 6;
    float raw[48], out[3 * 48];
    for (int i = 0; i < 48; i++) raw[i] = 100;
    for (int c = PG_CFA_RGGB; c <= PG_CFA_BGGR; c++) {
        pg_debayer_bilinear(raw, w, h, (PgCfa)c, out);
        int ok = 1;
        for (int i = 0; i < 3 * 48; i++) if (fabsf(out[i] - 100) > 1e-4) ok = 0;
        CHECK(ok, "debayer %s de un campo uniforme", pg_cfa_name((PgCfa)c));
    }
    /* Un rojo puro en RGGB: solo los R valen 200. */
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) raw[y * w + x] = (y % 2 == 0 && x % 2 == 0) ? 200 : 0;
    pg_debayer_bilinear(raw, w, h, PG_CFA_RGGB, out);
    CHECK(fabsf(out[3 * w + 3] - 200) < 1e-3 && fabsf(out[48 + 3 * w + 3]) < 1e-3 && fabsf(out[96 + 3 * w + 3]) < 1e-3,
          "rojo puro en RGGB: R=%.1f G=%.1f B=%.1f", out[3 * w + 3], out[48 + 3 * w + 3], out[96 + 3 * w + 3]);
}

/* AVI de 8 bits con paleta gris, de abajo arriba, a mano. */
static void put32(FILE *f, unsigned v) { for (int i = 0; i < 4; i++) fputc(v >> 8 * i & 255, f); }
static void put16(FILE *f, unsigned v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); }

static void test_avi(const char *dir)
{
    char p[512];
    snprintf(p, sizeof p, "%s/t8.avi", dir);
    int w = 10, h = 7, n = 4, stride = 12;
    FILE *f = fopen(p, "wb");
    unsigned strf = 40 + 1024, strh = 56, avih = 56;
    unsigned strl = 4 + 8 + strh + 8 + strf, hdrl = 4 + 8 + avih + 8 + strl;
    unsigned frame = (unsigned)(stride * h), movi = 4 + n * (8 + frame);
    fputs("RIFF", f); put32(f, 4 + 8 + hdrl + 8 + movi); fputs("AVI ", f);
    fputs("LIST", f); put32(f, hdrl); fputs("hdrl", f);
    fputs("avih", f); put32(f, avih); put32(f, 33333); for (int i = 0; i < 3; i++) put32(f, 0); put32(f, (unsigned)n);
    put32(f, 0); put32(f, 1); put32(f, 0); put32(f, (unsigned)w); put32(f, (unsigned)h); for (int i = 0; i < 4; i++) put32(f, 0);
    fputs("LIST", f); put32(f, strl); fputs("strl", f);
    fputs("strh", f); put32(f, strh); fputs("vids", f); fputs("DIB ", f); for (int i = 0; i < 12; i++) put32(f, 0);
    fputs("strf", f); put32(f, strf); put32(f, 40); put32(f, (unsigned)w); put32(f, (unsigned)h); put16(f, 1); put16(f, 8);
    put32(f, 0); put32(f, frame); put32(f, 0); put32(f, 0); put32(f, 256); put32(f, 0);
    for (int i = 0; i < 256; i++) { fputc(i, f); fputc(i, f); fputc(i, f); fputc(0, f); }
    fputs("LIST", f); put32(f, movi); fputs("movi", f);
    for (int k = 0; k < n; k++) {
        fputs("00db", f); put32(f, frame);
        for (int row = 0; row < h; row++) {
            int y = h - 1 - row;   /* de abajo arriba */
            for (int x = 0; x < stride; x++) fputc(x < w ? (y * 20 + x + k) & 255 : 0, f);
        }
    }
    fclose(f);
    char msg[256];
    PgVideo *v = pg_video_open(p, msg, sizeof msg);
    CHECK(v != NULL, "abrir AVI: %s", msg);
    if (!v) return;
    CHECK(pg_video_frames(v) == n && pg_video_width(v) == w && pg_video_height(v) == h && pg_video_channels(v) == 1,
          "AVI: %d cuadros %d×%d", pg_video_frames(v), pg_video_width(v), pg_video_height(v));
    CHECK(fabs(pg_video_fps(v) - 30.0) < 0.01, "AVI fps %.3f", pg_video_fps(v));
    float fr[70];
    pg_video_read(v, 2, fr, msg, sizeof msg);
    CHECK(fr[0] == 2 && fr[3 * w + 5] == 60 + 5 + 2, "AVI: fila de arriba primero (%.0f, %.0f)", fr[0], fr[3 * w + 5]);
    pg_video_close(v);

    /* UYVY (YUV 4:2:2, como graba SharpCap por DirectShow), con el RIFF que declara solo 2 de 5 cuadros:
     * los demás siguen pegados después, como en el video del Sol del usuario. */
    snprintf(p, sizeof p, "%s/uyvy.avi", dir);
    f = fopen(p, "wb");
    w = 8; h = 4; n = 5;
    frame = (unsigned)(w * 2 * h);
    strf = 40;
    strl = 4 + 8 + strh + 8 + strf; hdrl = 4 + 8 + avih + 8 + strl;
    movi = 4 + 2 * (8 + frame);
    fputs("RIFF", f); put32(f, 4 + 8 + hdrl + 8 + movi); fputs("AVI ", f);
    fputs("LIST", f); put32(f, hdrl); fputs("hdrl", f);
    fputs("avih", f); put32(f, avih); put32(f, 33333); for (int i = 0; i < 3; i++) put32(f, 0); put32(f, 0);
    put32(f, 0); put32(f, 1); put32(f, 0); put32(f, (unsigned)w); put32(f, (unsigned)h); for (int i = 0; i < 4; i++) put32(f, 0);
    fputs("LIST", f); put32(f, strl); fputs("strl", f);
    fputs("strh", f); put32(f, strh); fputs("vids", f); fputs("UYVY", f); for (int i = 0; i < 12; i++) put32(f, 0);
    fputs("strf", f); put32(f, strf); put32(f, 40); put32(f, (unsigned)w); put32(f, (unsigned)h); put16(f, 1); put16(f, 16);
    fputs("UYVY", f); put32(f, frame); put32(f, 0); put32(f, 0); put32(f, 0); put32(f, 0);
    fputs("LIST", f); put32(f, movi); fputs("movi", f);
    for (int k = 0; k < n; k++) {
        fputs("00dc", f); put32(f, frame);
        for (int q = 0; q < w * h / 2; q++) { fputc(128, f); fputc(16 + 20 * k, f); fputc(128, f); fputc(16 + 20 * k, f); }
    }
    fclose(f);
    v = pg_video_open(p, msg, sizeof msg);
    CHECK(v != NULL, "abrir AVI UYVY: %s", msg);
    if (!v) return;
    CHECK(pg_video_frames(v) == 5 && pg_video_channels(v) == 3, "UYVY: %d cuadros (2 declarados + 3 pegados), %d canales",
          pg_video_frames(v), pg_video_channels(v));
    float rgb[3 * 32];
    pg_video_read(v, 4, rgb, msg, sizeof msg);
    CHECK(fabs(rgb[0] - 1.164 * 80) < 0.5 && fabs(rgb[32] - rgb[0]) < 0.01 && fabs(rgb[64] - rgb[0]) < 0.01,
          "UYVY gris: Y=96 → %.1f %.1f %.1f", rgb[0], rgb[32], rgb[64]);
    pg_video_close(v);
}

static void test_sequence(const char *dir)
{
    char p[512];
    float d[12 * 9];
    for (int k = 0; k < 3; k++) {
        PmImage *img = pm_image_new(12, 9, 1);
        for (int i = 0; i < 12 * 9; i++) img->data[i] = (float)(i + 1000 * k);
        snprintf(p, sizeof p, "%s/seq_%03d.fits", dir, k + 1);
        pm_fits_write(p, img, -32, NULL, 0);
        pm_image_free(img);
    }
    snprintf(p, sizeof p, "%s/seq_002.fits", dir);
    char msg[256];
    PgVideo *v = pg_video_open(p, msg, sizeof msg);
    CHECK(v && pg_video_frames(v) == 3, "secuencia numerada: %d cuadros (%s)", v ? pg_video_frames(v) : -1, msg);
    if (!v) return;
    pg_video_read(v, 2, d, msg, sizeof msg);
    /* Fila 0 arriba: la primera fila del cuadro es la última del FITS (que va de abajo arriba). */
    CHECK(d[0] == (float)(8 * 12 + 2000), "secuencia FITS con la fila 0 arriba (%.0f)", d[0]);
    double s = 0;
    for (int i = 0; i < 12 * 9; i++) s += d[i];
    CHECK(fabs(s - (2000.0 * 108 + 107 * 108 / 2.0)) < 1, "tercer cuadro de la secuencia (suma %.0f)", s);
    pg_video_close(v);
}

static void test_phase(void)
{
    int n = 128;
    float *a = malloc(sizeof(float) * n * n), *b = malloc(sizeof(float) * n * n);
    double sx[] = { 3.3, -7.6, 0.25, 12.0 }, sy[] = { -2.7, 4.4, -0.4, -9.5 };
    for (int k = 0; k < 4; k++) {
        render(a, n, n, 64, 64, 40, 0.8, 200, 10, 0);
        render(b, n, n, 64 + sx[k], 64 + sy[k], 40, 0.8, 200, 10, 0);
        double dx, dy, pk;
        pg_phase_shift(a, b, n, &dx, &dy, &pk);
        CHECK(fabs(dx - sx[k]) < 0.15 && fabs(dy - sy[k]) < 0.15, "correlación de fase: (%.2f, %.2f) en vez de (%.2f, %.2f)",
              dx, dy, sx[k], sy[k]);
    }
    free(a);
    free(b);
}

static void test_sharpness(void)
{
    int n = 96;
    float *a = malloc(sizeof(float) * n * n);
    double prev = 1e30;
    int mono = 1;
    for (double blur = 0.5; blur <= 3.01; blur += 0.5) {
        render(a, n, n, 48, 48, 30, blur, 200, 5, 1.0);
        for (int q = 0; q < PG_Q_COUNT; q++) {
            double s = pg_sharpness(a, n, (PgQuality)q, 1.0);
            (void)s;
        }
        double s = pg_sharpness(a, n, PG_Q_LAPLACE, 1.0);
        if (s >= prev) mono = 0;
        prev = s;
    }
    CHECK(mono, "la nitidez baja con el desenfoque");
    /* Brillo distinto, misma nitidez. */
    render(a, n, n, 48, 48, 30, 1.0, 200, 0, 0);
    double s1 = pg_sharpness(a, n, PG_Q_LAPLACE, 1.0);
    render(a, n, n, 48, 48, 30, 1.0, 120, 0, 0);
    double s2 = pg_sharpness(a, n, PG_Q_LAPLACE, 1.0);
    CHECK(fabs(s1 / s2 - 1) < 0.01, "la nitidez no depende del brillo (%.4f vs %.4f)", s1, s2);
    free(a);
}

/* El video del seeing: 300 cuadros con saltos de hasta ±12 px, desenfoque variable y ruido. */
static double rms_error(const PmImage *img, double cx, double cy, double r)
{
    float *ref = malloc(sizeof(float) * (size_t)img->w * img->h);
    render(ref, img->w, img->h, cx, cy, r, 0.8, 180, 12, 0);
    double s = 0;
    size_t m = 0;
    for (int y = 0; y < img->h; y++)
        for (int x = 0; x < img->w; x++) {
            double dx = x - cx, dy = y - cy;
            if (dx * dx + dy * dy > (r - 3) * (r - 3)) continue;
            double e = img->data[(size_t)y * img->w + x] - ref[(size_t)y * img->w + x];
            s += e * e;
            m++;
        }
    free(ref);
    return sqrt(s / m);
}

static void test_pipeline(const char *dir)
{
    char p[512];
    snprintf(p, sizeof p, "%s/seeing.ser", dir);
    int w = 200, h = 160, n = 300;
    double R = 40;
    PgSerWriter *s = pg_ser_create(p, w, h, PG_CFA_MONO, 16, "", "", "", NULL, 0);
    float *fr = malloc(sizeof(float) * w * h);
    double *blur = malloc(sizeof(double) * n);
    for (int k = 0; k < n; k++) {
        double cx = 100 + 12 * (urand() - 0.5) * 2, cy = 80 + 10 * (urand() - 0.5) * 2;
        blur[k] = 0.8 + 3.0 * urand() * urand();
        if (k == 50) cx = 15;   /* uno que toca el borde */
        render(fr, w, h, cx, cy, R, blur[k], 180, 12, 6.0);
        if (k == 77) for (int i = 0; i < w * h; i++) fr[i] = (float)(12 + 6 * grand());   /* una nube */
        pg_ser_add(s, fr, 2461000.5 + k / 30.0 / 86400.0);
    }
    pg_ser_finish(s);
    char msg[256];
    PgVideo *v = pg_video_open(p, msg, sizeof msg);
    CHECK(v != NULL, "abrir el video sintético: %s", msg);
    if (!v) return;
    PgParams pr;
    pg_params_default(&pr);
    PgFrameInfo *fi = calloc((size_t)n, sizeof *fi);
    int roi = pg_analyze(v, &pr, fi, NULL, NULL, msg, sizeof msg);
    CHECK(roi >= 64 && roi <= 160, "ventana automática %d px (diámetro 80)", roi);
    CHECK(fi[77].flags & PG_F_EMPTY, "el cuadro nublado sale vacío");
    CHECK(fi[50].flags & PG_F_EDGE, "el cuadro del borde sale marcado (cx %.1f, flags %d)", fi[50].cx, fi[50].flags);
    CHECK(fabs(fi[10].diam - 2 * R * sqrt(0.94)) < 12, "diámetro estimado %.1f", fi[10].diam);
    /* La calidad sigue al desenfoque: correlación negativa entre q y blur. */
    double mq = 0, mb = 0, sqb = 0, sqq = 0, sbb = 0;
    int m = 0;
    for (int k = 0; k < n; k++) {
        if (fi[k].flags & (PG_F_EMPTY | PG_F_EDGE)) continue;
        mq += fi[k].q; mb += blur[k]; m++;
    }
    mq /= m; mb /= m;
    for (int k = 0; k < n; k++) {
        if (fi[k].flags & (PG_F_EMPTY | PG_F_EDGE)) continue;
        sqb += (fi[k].q - mq) * (blur[k] - mb); sqq += (fi[k].q - mq) * (fi[k].q - mq); sbb += (blur[k] - mb) * (blur[k] - mb);
    }
    double corr = sqb / sqrt(sqq * sbb);
    CHECK(corr < -0.8, "la calidad sigue al desenfoque (correlación %.2f)", corr);
    pr.keep_pct = 20;
    int used = pg_select(&pr, fi, n);
    CHECK(used == (int)ceil((n - 2) * 0.20), "se usan %d cuadros", used);
    CHECK(!(fi[77].flags & PG_F_USED) && !(fi[50].flags & PG_F_USED), "los malos no entran");
    double mblur = 0;
    for (int k = 0; k < n; k++) if (fi[k].flags & PG_F_USED) mblur += blur[k];
    mblur /= used;
    CHECK(mblur < mb, "los elegidos son más nítidos (σ %.2f contra %.2f)", mblur, mb);
    PmImage *st = NULL;
    CHECK(pg_stack(v, &pr, roi, fi, &st, NULL, NULL, msg, sizeof msg) == 0 && st, "apilar: %s", msg);
    if (st) {
        double cx, cy, ma, mi, ang;
        CHECK(pg_disc_measure(st, &cx, &cy, &ma, &mi, &ang) == 0, "medir el disco");
        CHECK(fabs(ma - 2 * R) < 3 && fabs(mi - 2 * R * 0.94) < 3, "ejes del disco %.1f y %.1f (80 y 75.2)", ma, mi);
        CHECK(fabs(ang) < 5 || fabs(fabs(ang) - 180) < 5, "eje mayor horizontal (%.1f°)", ang);
        double e = rms_error(st, cx, cy, R);
        /* Un cuadro solo tiene ruido 6 y además está borroso; el apilado tiene que quedar bastante cerca del modelo nítido. */
        CHECK(e < 6.0, "error del apilado contra el modelo: %.2f", e);
        PgParams pd = pr;
        pd.drizzle = 2;
        PmImage *sd = NULL;
        pg_stack(v, &pd, roi, fi, &sd, NULL, NULL, msg, sizeof msg);
        CHECK(sd && sd->w == 2 * roi, "drizzle ×2: %d px (ventana %d)", sd ? sd->w : 0, roi);
        if (sd) {
            double dcx, dcy, dma, dmi, dang;
            pg_disc_measure(sd, &dcx, &dcy, &dma, &dmi, &dang);
            CHECK(fabs(dma - 4 * R) < 5, "drizzle: el disco mide el doble (%.1f, 160)", dma);
            pm_image_free(sd);
        }
        PgParams pc = pr;
        pc.align = PG_ALIGN_CENTROID;
        PmImage *s2 = NULL;
        pg_stack(v, &pc, roi, fi, &s2, NULL, NULL, msg, sizeof msg);
        if (s2) {
            double c2x, c2y, a2, b2, g2;
            pg_disc_measure(s2, &c2x, &c2y, &a2, &b2, &g2);
            double e2 = rms_error(s2, c2x, c2y, R);
            printf("  error del apilado: centroide %.2f, con correlación de fase %.2f\n", e2, e);
            pm_image_free(s2);
        }
        /* Guardar: ficha, FITS y TIFF. */
        pg_set_data_dir(dir);
        PgCard c;
        pg_card_init(&c);
        snprintf(c.planet, sizeof c.planet, "Júpiter");
        c.jd = 2461000.5;
        snprintf(c.instrument, sizeof c.instrument, "Refractor 80/1200");
        pg_card_set_tags(&c, "prueba, GRS ,  prueba");
        CHECK(c.ntags == 2, "etiquetas sin repetir (%d)", c.ntags);
        c.frames_total = n;
        c.frames_used = used;
        c.roi = roi;
        CHECK(pg_card_create(&c, st, msg, sizeof msg) == 0, "crear la ficha: %s", msg);
        CHECK(strstr(c.id, "20251121-000000-jupiter") != NULL, "id de la ficha: %s", c.id);
        PgCard d;
        CHECK(pg_card_load(c.dir, &d, msg, sizeof msg) == 0, "leer la ficha: %s", msg);
        CHECK(!strcmp(d.planet, "Júpiter") && d.ntags == 2 && !strcmp(d.tags[1], "GRS") && fabs(d.jd - c.jd) < 1e-5,
              "ficha leída: %s %d %s", d.planet, d.ntags, d.tags[1]);
        int nl;
        char **lst = pg_card_list(&nl);
        CHECK(nl == 1, "una ficha en la lista (%d)", nl);
        pg_strv_free(lst, nl);
        char fp[1200];
        pg_card_path(&c, "stack.fits", fp, sizeof fp);
        PmImage *back = NULL;
        CHECK(pm_load(fp, &back, msg, sizeof msg) == 0 && back && back->w == roi, "releer el FITS");
        pm_image_free(back);
        snprintf(fp, sizeof fp, "%s/stack.tif", dir);
        CHECK(pg_write_tiff16(fp, st, 0, msg, sizeof msg) == 0, "TIFF de 16 bits");
        FILE *tf = fopen(fp, "rb");
        fseek(tf, 0, SEEK_END);
        long size = ftell(tf);
        fclose(tf);
        CHECK(size > (long)roi * roi * 2, "tamaño del TIFF %ld", size);
        pm_image_free(st);
    }
    pg_video_close(v);
    free(fi);
    free(fr);
    free(blur);
}

static void test_scale(void)
{
    CHECK(fabs(pg_plate_scale(1.45, 1200) - 0.2492) < 0.0005, "escala del 80/1200 con la SV205: %.4f", pg_plate_scale(1.45, 1200));
    char iso[40];
    pg_jd_iso(2451545.0, iso, sizeof iso);
    CHECK(!strcmp(iso, "2000-01-01T12:00:00"), "J2000: %s", iso);
    double jd;
    CHECK(pg_iso_jd("2026-12-03T23:15:30", &jd) && (pg_jd_iso(jd, iso, sizeof iso), !strcmp(iso, "2026-12-03T23:15:30")),
          "ida y vuelta de la fecha: %s", iso);
}

static void test_enhance(void)
{
    int n = 128;
    PmImage *img = pm_image_new(n, n, 3);
    float *p = malloc(sizeof(float) * n * n);
    render(p, n, n, 64, 64, 40, 1.2, 200, 10, 0);
    for (int c = 0; c < 3; c++) memcpy(pm_plane(img, c), p, sizeof(float) * n * n);
    /* Receta en cero: solo normaliza. */
    PgEnhance e;
    pg_enhance_default(&e);
    CHECK(!pg_enhance_active(&e), "la receta por defecto no hace nada");
    PmImage *a = pm_image_copy(img);
    double g[6] = { 0 }, d[6] = { 0 };
    pg_wavelets(a, NULL, g, d, 0);
    double md = 0;
    for (int i = 0; i < 3 * n * n; i++) md = fmax(md, fabs(a->data[i] - img->data[i]));
    CHECK(md < 1e-3, "wavelets en cero devuelven la imagen (%.2g)", md);
    /* Con ganancia, la capa 1 crece; la suma de las capas sigue reconstruyendo la imagen. */
    g[0] = 2;
    pg_wavelets(a, NULL, g, d, 1);
    double s0 = pg_sharpness(img->data, n, PG_Q_LAPLACE, 0), s1 = pg_sharpness(a->data, n, PG_Q_LAPLACE, 0);
    CHECK(s1 > s0 * 2, "la capa 1 por 3 sube la nitidez (%.1f → %.1f)", s0, s1);
    pm_image_free(a);
    /* Esquema lineal (como RegiStax): las capas reconstruyen la imagen y la primera realza. */
    PgWlScheme lin = { PG_WL_LINEAR, 1, 1 };
    a = pm_image_copy(img);
    double gz[6] = { 1e-9, 0, 0, 0, 0, 0 };
    pg_wavelets(a, &lin, gz, d, 0);
    md = 0;
    for (int i = 0; i < 3 * n * n; i++) md = fmax(md, fabs(a->data[i] - img->data[i]));
    CHECK(md < 1e-3, "esquema lineal en cero devuelve la imagen (%.2g)", md);
    pg_wavelets(a, &lin, g, d, 1);
    s1 = pg_sharpness(a->data, n, PG_Q_LAPLACE, 0);
    CHECK(s1 > s0 * 1.5, "lineal: la capa de σ 1 px sube la nitidez (%.1f → %.1f)", s0, s1);
    CHECK(fabs(pg_wl_layer_size(&lin, 5) - 6) < 1e-9 && pg_wl_layer_size(NULL, 5) == 32, "tamaños de capa: lineal 6 px, diádico 32 px");
    PgEnhance et;
    pg_enhance_default(&et);
    et.wl = lin;
    et.wl.first = 0.7;
    char tx[600];
    pg_enhance_to_text(&et, tx, sizeof tx);
    PgEnhance eb;
    pg_enhance_default(&eb);
    pg_enhance_from_text(&eb, tx);
    CHECK(eb.wl.type == PG_WL_LINEAR && fabs(eb.wl.first - 0.7) < 1e-9, "el esquema va en la receta («%.40s»)", tx);
    pm_image_free(a);
    /* Enfocar al final: sube la nitidez y va en la receta. */
    a = pm_image_copy(img);
    pg_unsharp(a, 2, 1, 0, 1);
    s1 = pg_sharpness(a->data, n, PG_Q_LAPLACE, 0);
    CHECK(s1 > s0 * 1.3, "máscara de desenfoque sube la nitidez (%.1f → %.1f)", s0, s1);
    pm_image_free(a);
    et.usm_amount = 0.8;
    pg_enhance_to_text(&et, tx, sizeof tx);
    pg_enhance_default(&eb);
    pg_enhance_from_text(&eb, tx);
    CHECK(fabs(eb.usm_amount - 0.8) < 1e-9 && fabs(eb.usm_radius - 1.5) < 1e-9, "el enfoque va en la receta");
    /* Bits útiles: planeta de 100 con ruido 0,1 → log2(1000) ≈ 10; un cuadro solo de 100 apilados, 3,3 bits menos. */
    {
        PmImage *pl = pm_image_new(64, 64, 1), *nzz = pm_image_new(64, 64, 1);
        unsigned st = 7;
        for (int i = 0; i < 64 * 64; i++) {
            pl->data[i] = 100;
            double u = 0;
            for (int j = 0; j < 12; j++) { st = st * 1103515245u + 12345u; u += (st >> 8) / 16777216.0; }
            nzz->data[i] = (float)(0.1 * (u - 6));
        }
        double fb, bb = pg_stack_bits(pl, nzz, 100, &fb);
        CHECK(fabs(bb - log2(1000)) < 0.1 && fabs(bb - fb - log2(10)) < 0.01, "bits útiles %.2f (cuadro solo %.2f)", bb, fb);
        pm_image_free(pl);
        pm_image_free(nzz);
    }
    /* Remuestreo Lanczos: una imagen pareja sigue pareja, y el tamaño se multiplica. */
    PmImage *r2 = pg_resample(img, 2);
    CHECK(r2 && r2->w == 2 * n && r2->h == 2 * n, "remuestrear ×2: %d px", r2 ? r2->w : 0);
    if (r2) {
        double f0 = 0, f1 = 0;
        for (int i = 0; i < n * n; i++) f0 += img->data[i];
        for (int i = 0; i < 4 * n * n; i++) f1 += r2->data[i];
        CHECK(fabs(f1 / 4 / f0 - 1) < 0.01, "remuestrear conserva el brillo (%.4f)", f1 / 4 / f0);
        pm_image_free(r2);
    }
    /* Canales corridos: R 1.3 px a la derecha, B 0.7 px arriba. */
    a = pm_image_copy(img);
    render(pm_plane(a, 0), n, n, 64 + 1.3, 64, 40, 1.2, 200, 10, 0);
    render(pm_plane(a, 2), n, n, 64, 64 - 0.7, 40, 1.2, 200, 10, 0);
    pg_rgb_measure(a, e.shift);
    CHECK(fabs(e.shift[0][0] - 1.3) < 0.1 && fabs(e.shift[0][1]) < 0.1 && fabs(e.shift[2][0]) < 0.1 && fabs(e.shift[2][1] + 0.7) < 0.1,
          "corrimiento de los canales: R (%.2f, %.2f) B (%.2f, %.2f)", e.shift[0][0], e.shift[0][1], e.shift[2][0], e.shift[2][1]);
    pm_image_free(a);
    /* Texto de la receta, ida y vuelta. */
    e.gain[0] = 3; e.gain[2] = 0.6; e.denoise[0] = 1; e.gamma = 1.2; e.rotate = -12.5; e.flip_h = 1; e.wb[2] = 0.8;
    char t[600];
    pg_enhance_to_text(&e, t, sizeof t);
    PgEnhance f;
    pg_enhance_default(&f);
    CHECK(pg_enhance_from_text(&f, t) && f.gain[0] == 3 && f.gain[2] == 0.6 && f.denoise[0] == 1 && f.gamma == 1.2 && f.rotate == -12.5 &&
          f.flip_h == 1 && fabs(f.wb[2] - 0.8) < 1e-4 && fabs(f.shift[0][0] - e.shift[0][0]) < 1e-3, "receta en texto: %s", t);
    /* Pista: con ruido bajo sugiere realzar las capas finas y no las grandes; con mucho ruido, menos. */
    PmImage *nz = pm_image_new(n, n, 1);
    for (int i = 0; i < n * n; i++) nz->data[i] = (float)(0.2 * grand());
    PgWaveletHint h1, h2;
    pg_wavelet_hint(img, nz, NULL, NULL, 0, &h1);
    for (int i = 0; i < n * n; i++) nz->data[i] = (float)(3 * grand());
    pg_wavelet_hint(img, nz, NULL, NULL, 0, &h2);
    CHECK(h1.gain[0] > 1 && h1.gain[5] == 0 && h1.gain[0] >= h1.gain[3], "pista con poco ruido: %.1f %.1f %.1f %.1f %.1f %.1f",
          h1.gain[0], h1.gain[1], h1.gain[2], h1.gain[3], h1.gain[4], h1.gain[5]);
    CHECK(h2.gain[0] < h1.gain[0], "con más ruido, menos realce en la capa 1 (%.1f contra %.1f)", h2.gain[0], h1.gain[0]);
    /* Control: una receta exagerada se marca como mala. */
    PgEnhance bad;
    pg_enhance_default(&bad);
    double big[6] = { 15, 10, 5, 3, 2, 0 };
    memcpy(bad.gain, big, sizeof big);
    PgCheck c;
    pg_enhance_check(img, nz, NULL, &bad, &c);
    /* Con el telescopio (80 mm f/15, píxel 1.45 µm): el corte está en 5.7 px, la capa 1 queda toda
     * más allá (no se realza, se le quita ruido) y las capas 3 y 4 se realzan lo que atenuó la difracción. */
    PgOptics o = { 80, 1200, 1.45, 0.55 };
    PgWaveletHint h3;
    for (int i = 0; i < n * n; i++) nz->data[i] = (float)(0.05 * grand());
    pg_wavelet_hint(img, nz, &o, NULL, 0, &h3);
    CHECK(fabs(h3.cutoff_px - 5.69) < 0.05 && fabs(h3.oversampling - 2.84) < 0.02, "corte %.2f px, sobremuestreo %.2f", h3.cutoff_px, h3.oversampling);
    CHECK(h3.beyond[0] > 0.9 && h3.gain[0] == 0 && h3.denoise[0] > 0, "capa 1 más allá del corte (%.2f): ganancia %.1f, ruido %.1f",
          h3.beyond[0], h3.gain[0], h3.denoise[0]);
    CHECK(h3.optics_gain[2] > h3.optics_gain[3] && h3.optics_gain[3] > h3.optics_gain[4] && h3.optics_gain[2] < 2,
          "realce de la difracción: %.2f %.2f %.2f %.2f %.2f", h3.optics_gain[0], h3.optics_gain[1], h3.optics_gain[2], h3.optics_gain[3],
          h3.optics_gain[4]);
    PgEnhance l1;
    pg_enhance_default(&l1);
    l1.gain[0] = 3;
    pg_enhance_check(img, nz, &o, &l1, &c);
    CHECK(c.level[0] >= 1, "realzar la capa 1 más allá del corte se avisa (amarillo o rojo)");
    /* Dispersión: a 30° de altura, R y B quedan separados ~1″; y al revés. */
    double d30 = pg_dispersion(30, PG_LAMBDA_B, PG_LAMBDA_R, 1013.25, 15);
    CHECK(d30 > 0.8 && d30 < 1.3 && fabs(pg_dispersion_altitude(d30, 1013.25, 15) - 30) < 0.01, "dispersión a 30°: %.2f″", d30);
    CHECK(c.overall == 2, "receta exagerada: se está arruinando (%d, grano %.2f, borde %.1f)", c.overall, c.grain, c.rim);
    pm_image_free(nz);
    pm_image_free(img);
    free(p);
}

static void test_habits(const char *dir)
{
    pg_set_data_dir(dir);
    char key[200];
    pg_habit_key("SVBONY  SV205", " Refractor 80/1200 ", key, sizeof key);
    CHECK(!strcmp(key, "svbony sv205 · refractor 80/1200"), "clave del equipo: «%s»", key);
    PgEnhance e, avg;
    pg_enhance_default(&e);
    e.gain[0] = 2; e.gain[1] = 1; e.wb[0] = 1.2;
    pg_habit_add(key, "ficha-1", &e);
    e.gain[0] = 4; e.gain[1] = 2; e.wb[0] = 1.0;
    pg_habit_add(key, "ficha-2", &e);
    e.gain[0] = 10;
    pg_habit_add("otra cámara · otro", "ficha-3", &e);
    int n = pg_habit_average(key, &avg);
    CHECK(n == 2 && fabs(avg.gain[0] - 3) < 1e-9 && fabs(avg.gain[1] - 1.5) < 1e-9 && fabs(avg.wb[0] - 1.1) < 1e-4,
          "promedio de 2 fichas: %d, %.1f %.1f %.2f", n, avg.gain[0], avg.gain[1], avg.wb[0]);
    e.gain[0] = 6;
    pg_habit_add(key, "ficha-2", &e);   /* la misma ficha guardada de nuevo: reemplaza */
    n = pg_habit_average(key, &avg);
    CHECK(n == 2 && fabs(avg.gain[0] - 4) < 1e-9, "ficha vuelta a guardar no cuenta dos veces (%d, %.1f)", n, avg.gain[0]);
}


/* Superficie: un campo con textura (granulación y una mancha) que el seeing deforma distinto en cada zona.
 * Con puntos de alineado chicos el apilado sale más nítido que con uno solo para todo el campo. */
static void test_surface(const char *dir)
{
    char p[512];
    snprintf(p, sizeof p, "%s/sol.ser", dir);
    int w = 384, h = 256, n = 60, W = 448, H = 320;
    float *T = malloc(sizeof(float) * W * H), *fr = malloc(sizeof(float) * w * h);
    for (int i = 0; i < W * H; i++) T[i] = 1000;
    for (int b = 0; b < 900; b++) {
        double bx = urand() * W, by = urand() * H, s2 = 2 + 3 * urand(), amp = 120 * (urand() - 0.5);
        for (int y = (int)(by - 3 * s2); y <= by + 3 * s2; y++)
            for (int x = (int)(bx - 3 * s2); x <= bx + 3 * s2; x++)
                if (x >= 0 && y >= 0 && x < W && y < H) T[y * W + x] += (float)(amp * exp(-((x - bx) * (x - bx) + (y - by) * (y - by)) / (2 * s2 * s2)));
    }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            double r2 = (x - 260.0) * (x - 260.0) + (y - 150.0) * (y - 150.0);
            T[y * W + x] *= (float)(1 - 0.7 * exp(-r2 / (2 * 12.0 * 12.0)));
        }
    PgSerWriter *s = pg_ser_create(p, w, h, PG_CFA_MONO, 16, "", "", "", NULL, 0);
    for (int k = 0; k < n; k++) {
        double gx = k ? 6 * (urand() - 0.5) * 2 : 0, gy = k ? 6 * (urand() - 0.5) * 2 : 0;
        double ph = urand() * 6.283, amp = k ? 4.0 : 0;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                double sx = 32 + x + gx + amp * sin(6.283 * x / 384.0 + ph), sy = 32 + y + gy + amp * cos(6.283 * y / 256.0 + ph);
                int x0 = (int)floor(sx), y0 = (int)floor(sy);
                double fx = sx - x0, fy = sy - y0;
                const float *q = T + y0 * W + x0;
                fr[y * w + x] = (float)((1 - fy) * ((1 - fx) * q[0] + fx * q[1]) + fy * ((1 - fx) * q[W] + fx * q[W + 1]) + 8 * grand());
            }
        pg_ser_add(s, fr, 2461000.5 + k / 30.0 / 86400.0);
    }
    pg_ser_finish(s);
    char msg[256];
    PgVideo *v = pg_video_open(p, msg, sizeof msg);
    CHECK(v != NULL, "abrir el video de superficie: %s", msg);
    if (!v) { free(T); free(fr); return; }
    PgParams pr;
    pg_params_default(&pr);
    pg_params_for_target("Sol", &pr);
    CHECK(pr.mode == PG_MODE_SURFACE && pr.mono && pr.ap_size == 200, "el Sol viene en superficie, solo brillo, puntos de 200 px");
    pr.ap_size = 64;
    PgFrameInfo *fi = calloc((size_t)n, sizeof *fi);
    PgSurface sf;
    int nt = pg_surface_analyze(v, &pr, fi, &sf, NULL, NULL, msg, sizeof msg);
    CHECK(nt > 0 && sf.nc == 6 * 4, "superficie: %d celdas, %d puntos de alineado (%s)", nt, sf.nc, nt < 0 ? msg : "");
    double emax = 0;
    for (int k = 1; k < n; k++) emax = fmax(emax, fabs(fi[k].dx) + fabs(fi[k].dy));
    CHECK(emax > 1 && emax < 22, "corrimiento global medido (hasta %.1f px)", emax);
    PmImage *a = NULL, *nz = NULL, *b = NULL;
    int r1 = pg_surface_stack(v, &pr, fi, &sf, &a, &nz, NULL, NULL, msg, sizeof msg);
    pg_surface_free(&sf);
    pr.ap_size = 248;   /* un solo punto: casi como alinear todo junto */
    nt = pg_surface_analyze(v, &pr, fi, &sf, NULL, NULL, msg, sizeof msg);
    int r2 = pg_surface_stack(v, &pr, fi, &sf, &b, NULL, NULL, NULL, msg, sizeof msg);
    pg_surface_free(&sf);
    CHECK(!r1 && !r2 && a && b && nz && a->nchan == 1, "apilado de superficie (%s)", msg);
    if (a && b) {
        int m = 120;
        double sa = 0, sb = 0;
        for (int y = 0; y < m; y++)
            for (int x = 0; x < m; x++) {
                const float *pa = a->data + (size_t)(y + 60) * a->w + x + 120, *pb = b->data + (size_t)(y + 60) * b->w + x + 120;
                double la = 4 * pa[0] - pa[-1] - pa[1] - pa[-a->w] - pa[a->w], lb = 4 * pb[0] - pb[-1] - pb[1] - pb[-b->w] - pb[b->w];
                sa += la * la; sb += lb * lb;
            }
        CHECK(sa > 0.95 * sb, "puntos de alineado chicos: no menos nítido que uno solo (%.3g contra %.3g)", sa, sb);
    }
    pm_image_free(a); pm_image_free(b); pm_image_free(nz);
    free(fi); free(T); free(fr);
    pg_video_close(v);
}

int main(void)
{
    char dir[] = "/tmp/pgtestXXXXXX";
    if (!mkdtemp(dir)) return 1;
    test_debayer();
    test_ser_roundtrip(dir);
    test_avi(dir);
    test_sequence(dir);
    test_phase();
    test_sharpness();
    test_scale();
    test_enhance();
    test_pipeline(dir);
    test_surface(dir);
    test_habits(dir);
    printf("%d comprobaciones, %d fallas\n", checks, fails);
    char cmd[600];
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir);
    if (system(cmd)) {}
    return fails ? 1 : 0;
}
