/* Planetographia — imágenes del lado de GTK.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#include "imgio.h"
#include "../core/fits.h"
#include "../core/stats.h"
#include "i18n.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

int imgio_pixbuf_loader(const char *path, PmImage **out, char *msg, size_t msglen)
{
    *out = NULL;
    GError *e = NULL;
    GdkPixbuf *pb = gdk_pixbuf_new_from_file(path, &e);
    if (!pb) {
        snprintf(msg, msglen, _("no se pudo leer %s: %s"), path, e ? e->message : "");
        if (e) g_error_free(e);
        return PM_ERR_FMT;
    }
    int w = gdk_pixbuf_get_width(pb), h = gdk_pixbuf_get_height(pb), nc = gdk_pixbuf_get_n_channels(pb);
    int rs = gdk_pixbuf_get_rowstride(pb);
    const guchar *px = gdk_pixbuf_get_pixels(pb);
    /* ¿Es gris? Entonces un solo plano. */
    int gray = 1;
    for (int y = 0; y < h && gray; y += 3)
        for (int x = 0; x < w; x += 3) {
            const guchar *p = px + (size_t)y * rs + x * nc;
            if (p[0] != p[1] || p[1] != p[2]) { gray = 0; break; }
        }
    PmImage *img = pm_image_new(w, h, gray ? 1 : 3);
    if (!img) { g_object_unref(pb); snprintf(msg, msglen, _("sin memoria")); return PM_ERR_MEM; }
    size_t np = (size_t)w * h;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const guchar *p = px + (size_t)y * rs + x * nc;
            size_t k = (size_t)y * w + x;
            if (gray) img->data[k] = p[0];
            else for (int c = 0; c < 3; c++) img->data[c * np + k] = p[c];
        }
    pm_image_set_path(img, path);
    g_object_unref(pb);
    *out = img;
    return 0;
}

static int cmpf(const void *a, const void *b)
{
    float x = *(const float *)a, y = *(const float *)b;
    return x < y ? -1 : x > y;
}

void imgio_auto_range(const PmImage *img, double *black, double *white)
{
    size_t np = (size_t)img->w * img->h, step = np > 200000 ? np / 200000 : 1, n = 0;
    float *s = malloc(sizeof(float) * (np / step + 1));
    if (!s) { *black = 0; *white = 255; return; }
    for (size_t k = 0; k < np; k += step) {
        double v = -1e30;
        int ok = 1;
        for (int c = 0; c < img->nchan; c++) {
            float x = pm_plane(img, c)[k];
            if (x != x) { ok = 0; break; }
            if (x > v) v = x;
        }
        if (ok) s[n++] = (float)v;
    }
    if (!n) { free(s); *black = 0; *white = 1; return; }
    qsort(s, n, sizeof(float), cmpf);
    *black = s[(size_t)(0.001 * (n - 1))];
    *white = s[(size_t)(0.9995 * (n - 1))];
    if (*white <= *black) *white = *black + 1;
    free(s);
}

GdkPixbuf *imgio_to_pixbuf(const PmImage *img, double black, double white, double gamma, int night)
{
    int w = img->w, h = img->h;
    GdkPixbuf *pb = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, w, h);
    if (!pb) return NULL;
    int rs = gdk_pixbuf_get_rowstride(pb);
    guchar *px = gdk_pixbuf_get_pixels(pb);
    double inv = 1.0 / (white - black), ig = gamma > 0 ? 1.0 / gamma : 1.0;
    guchar lut[1025];
    for (int i = 0; i <= 1024; i++) lut[i] = (guchar)(255.0 * pow(i / 1024.0, ig) + 0.5);
    for (int y = 0; y < h; y++) {
        guchar *row = px + (size_t)y * rs;
        for (int x = 0; x < w; x++) {
            size_t k = (size_t)y * w + x;
            guchar v[3];
            for (int c = 0; c < 3; c++) {
                float f = pm_plane(img, c < img->nchan ? c : 0)[k];
                double t = f != f ? 0 : (f - black) * inv;
                v[c] = lut[t <= 0 ? 0 : t >= 1 ? 1024 : (int)(t * 1024 + 0.5)];
            }
            if (night) {
                guchar l = (guchar)((v[0] * 77 + v[1] * 150 + v[2] * 29) >> 8);
                row[3 * x] = l; row[3 * x + 1] = 0; row[3 * x + 2] = 0;
            } else { row[3 * x] = v[0]; row[3 * x + 1] = v[1]; row[3 * x + 2] = v[2]; }
        }
    }
    return pb;
}

int imgio_write_png(const char *path, const PmImage *img, double black, double white, double gamma, char *msg, size_t msglen)
{
    if (!(white > black)) imgio_auto_range(img, &black, &white);
    GdkPixbuf *pb = imgio_to_pixbuf(img, black, white, gamma, 0);
    if (!pb) { snprintf(msg, msglen, _("sin memoria")); return -1; }
    GError *e = NULL;
    int ok = gdk_pixbuf_save(pb, path, "png", &e, NULL);
    g_object_unref(pb);
    if (!ok) {
        snprintf(msg, msglen, _("no se pudo guardar %s: %s"), path, e ? e->message : "");
        if (e) g_error_free(e);
        return -1;
    }
    return 0;
}

int imgio_write_thumb(const char *path, const PmImage *img, int n)
{
    double b, w;
    imgio_auto_range(img, &b, &w);
    GdkPixbuf *pb = imgio_to_pixbuf(img, b, w, 1.0, 0);
    if (!pb) return -1;
    int iw = img->w, ih = img->h, s = iw > ih ? iw : ih;
    GdkPixbuf *sq = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, n, n);
    gdk_pixbuf_fill(sq, 0x000000ff);
    double sc = (double)n / s;
    int dw = (int)(iw * sc + 0.5), dh = (int)(ih * sc + 0.5);
    gdk_pixbuf_scale(pb, sq, (n - dw) / 2, (n - dh) / 2, dw, dh, (n - dw) / 2.0, (n - dh) / 2.0, sc, sc, GDK_INTERP_BILINEAR);
    int ok = gdk_pixbuf_save(sq, path, "png", NULL, NULL);
    g_object_unref(pb);
    g_object_unref(sq);
    return ok ? 0 : -1;
}
