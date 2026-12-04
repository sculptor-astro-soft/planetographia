/* Planetographia — guardar el resultado y las fichas de los apilados.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#define _GNU_SOURCE
#include "output.h"
#include "fits.h"
#include "json.h"
#include "gettext.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

const char *PG_PLANETS[] = { N_("Júpiter"), N_("Saturno"), N_("Marte"), N_("Venus"), N_("Mercurio"), N_("Urano"),
                             N_("Neptuno"), N_("Luna"), N_("Sol"), N_("Otro"), NULL };
int pg_planet_count(void) { int n = 0; while (PG_PLANETS[n]) n++; return n; }

static char data_dir[1024];

void pg_set_data_dir(const char *dir) { snprintf(data_dir, sizeof data_dir, "%s", dir); }

const char *pg_data_dir(void)
{
    if (data_dir[0]) return data_dir;
    const char *e = getenv("PLANETOGRAPHIA_DATA");
    if (e && e[0]) { snprintf(data_dir, sizeof data_dir, "%s", e); return data_dir; }
    const char *x = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
    if (x && x[0]) snprintf(data_dir, sizeof data_dir, "%s/planetographia", x);
    else snprintf(data_dir, sizeof data_dir, "%s/.local/share/planetographia", home ? home : "/tmp");
    return data_dir;
}

static int mkdirs(const char *path)
{
    char p[1100];
    snprintf(p, sizeof p, "%s", path);
    for (char *s = p + 1; *s; s++)
        if (*s == '/') {
            *s = 0;
            if (mkdir(p, 0755) && errno != EEXIST) return -1;
            *s = '/';
        }
    if (mkdir(p, 0755) && errno != EEXIST) return -1;
    return 0;
}

/* ------------------------------------------------------------------ fechas */

static double jd_civil(int y, int m, double d)
{
    if (m <= 2) { y--; m += 12; }
    int a = y / 100, b = 2 - a + a / 4;
    return floor(365.25 * (y + 4716)) + floor(30.6001 * (m + 1)) + d + b - 1524.5;
}

void pg_jd_iso(double jd, char *out, size_t n)
{
    if (!(jd == jd)) { snprintf(out, n, "%s", ""); return; }
    double z = floor(jd + 0.5), f = jd + 0.5 - z;
    double a = z;
    if (z >= 2299161) { double al = floor((z - 1867216.25) / 36524.25); a = z + 1 + al - floor(al / 4); }
    double b = a + 1524, c = floor((b - 122.1) / 365.25), d = floor(365.25 * c), e = floor((b - d) / 30.6001);
    int day = (int)(b - d - floor(30.6001 * e));
    int mon = (int)(e < 14 ? e - 1 : e - 13), yr = (int)(mon > 2 ? c - 4716 : c - 4715);
    long secs = lround(f * 86400.0);
    if (secs >= 86400) { secs = 86399; }
    snprintf(out, n, "%04d-%02d-%02dT%02ld:%02ld:%02ld", yr, mon, day, secs / 3600, secs / 60 % 60, secs % 60);
}

int pg_iso_jd(const char *s, double *jd)
{
    int Y, M, D, h = 0, m = 0;
    double sec = 0;
    int k = sscanf(s, "%d-%d-%d%*[T ]%d:%d:%lf", &Y, &M, &D, &h, &m, &sec);
    if (k < 3 || M < 1 || M > 12 || D < 1 || D > 31) return 0;
    *jd = jd_civil(Y, M, D + (h + m / 60.0 + sec / 3600.0) / 24.0);
    return 1;
}

/* ------------------------------------------------------------------ fichas */

void pg_card_init(PgCard *c)
{
    memset(c, 0, sizeof *c);
    c->jd = NAN;
    c->upscale = 1;
    snprintf(c->planet, sizeof c->planet, "%s", PG_PLANETS[0]);
}

void pg_card_path(const PgCard *c, const char *file, char *out, size_t n)
{
    snprintf(out, n, "%s/%s", c->dir, file);
}

static void slug(const char *s, char *out, size_t n)
{
    /* minúsculas ASCII; las vocales acentuadas del español se pasan a su vocal */
    size_t k = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p && k + 1 < n; p++) {
        if (*p < 128) {
            if (isalnum(*p)) out[k++] = (char)tolower(*p);
            else if (k && out[k - 1] != '-') out[k++] = '-';
        } else if (*p == 0xC3 && p[1]) {
            static const char *from = "\xa1\xa9\xad\xb3\xba\x81\x89\x8d\x93\x9a\xb1\x91", *to = "aeiouaeiounn";
            const char *f = strchr(from, p[1]);
            if (f) out[k++] = to[f - from];
            p++;
        }
    }
    while (k && out[k - 1] == '-') k--;
    out[k] = 0;
}

static void json_esc(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++) {
        unsigned char ch = (unsigned char)*s;
        if (ch == '"' || ch == '\\') { fputc('\\', f); fputc(ch, f); }
        else if (ch == '\n') fputs("\\n", f);
        else if (ch == '\t') fputs("\\t", f);
        else if (ch < 32) fprintf(f, "\\u%04x", ch);
        else fputc(ch, f);
    }
    fputc('"', f);
}

int pg_card_save(const PgCard *c, char *msg, size_t msglen)
{
    char p[1200], tmp[1210];
    pg_card_path(c, "card.json", p, sizeof p);
    snprintf(tmp, sizeof tmp, "%s.tmp", p);
    FILE *f = fopen(tmp, "w");
    if (!f) { snprintf(msg, msglen, _("no se pudo escribir %s"), p); return -1; }
    char iso[40];
    pg_jd_iso(c->jd, iso, sizeof iso);
    fprintf(f, "{\n  \"format\": \"planetographia-card\",\n  \"version\": 1,\n");
    fprintf(f, "  \"planet\": "); json_esc(f, c->planet);
    fprintf(f, ",\n  \"date\": "); json_esc(f, iso);
    fprintf(f, ",\n  \"instrument\": "); json_esc(f, c->instrument);
    fprintf(f, ",\n  \"camera\": "); json_esc(f, c->camera);
    fprintf(f, ",\n  \"filter\": "); json_esc(f, c->filter);
    fprintf(f, ",\n  \"observer\": "); json_esc(f, c->observer);
    fprintf(f, ",\n  \"source\": "); json_esc(f, c->source);
    fprintf(f, ",\n  \"tags\": [");
    for (int i = 0; i < c->ntags; i++) { if (i) fputs(", ", f); json_esc(f, c->tags[i]); }
    fprintf(f, "],\n  \"notes\": "); json_esc(f, c->notes);
    fprintf(f, ",\n  \"recipe\": "); json_esc(f, c->recipe);
    fprintf(f, ",\n  \"frames_total\": %d,\n  \"frames_used\": %d,\n  \"roi\": %d,\n", c->frames_total, c->frames_used, c->roi);
    fprintf(f, "  \"width\": %d,\n  \"height\": %d,\n  \"channels\": %d,\n", c->width, c->height, c->channels);
    fprintf(f, "  \"quality\": %d,\n  \"align\": %d,\n  \"reference\": %d,\n  \"keep_pct\": %.2f,\n", c->quality, c->align,
            c->ref, c->keep_pct);
    fprintf(f, "  \"scale\": %.5f,\n  \"upscale\": %g,\n  \"seeing\": %.1f\n}\n", c->scale, c->upscale > 0 ? c->upscale : 1,
            c->seeing);
    if (fclose(f) || rename(tmp, p)) { snprintf(msg, msglen, _("no se pudo escribir %s"), p); return -1; }
    return 0;
}

static void jstr(const JVal *o, const char *k, char *out, size_t n)
{
    snprintf(out, n, "%s", json_str(json_get(o, k), ""));
}

int pg_card_load(const char *dir, PgCard *c, char *msg, size_t msglen)
{
    pg_card_init(c);
    snprintf(c->dir, sizeof c->dir, "%s", dir);
    const char *b = strrchr(dir, '/');
    snprintf(c->id, sizeof c->id, "%s", b ? b + 1 : dir);
    char p[1200];
    pg_card_path(c, "card.json", p, sizeof p);
    JVal *o = json_load(p);
    if (!o || !json_is(o, J_OBJ)) { json_free(o); snprintf(msg, msglen, _("ficha ilegible: %s"), p); return -1; }
    jstr(o, "planet", c->planet, sizeof c->planet);
    char iso[40];
    jstr(o, "date", iso, sizeof iso);
    if (!pg_iso_jd(iso, &c->jd)) c->jd = NAN;
    jstr(o, "instrument", c->instrument, sizeof c->instrument);
    jstr(o, "camera", c->camera, sizeof c->camera);
    jstr(o, "filter", c->filter, sizeof c->filter);
    jstr(o, "observer", c->observer, sizeof c->observer);
    jstr(o, "source", c->source, sizeof c->source);
    jstr(o, "notes", c->notes, sizeof c->notes);
    jstr(o, "recipe", c->recipe, sizeof c->recipe);
    JVal *t = json_get(o, "tags");
    for (int i = 0; i < json_len(t) && c->ntags < PG_MAX_TAGS; i++)
        snprintf(c->tags[c->ntags++], sizeof c->tags[0], "%s", json_str(json_at(t, i), ""));
    c->frames_total = (int)json_num(json_get(o, "frames_total"), 0);
    c->frames_used = (int)json_num(json_get(o, "frames_used"), 0);
    c->roi = (int)json_num(json_get(o, "roi"), 0);
    c->width = (int)json_num(json_get(o, "width"), 0);
    c->height = (int)json_num(json_get(o, "height"), 0);
    c->channels = (int)json_num(json_get(o, "channels"), 1);
    c->quality = (int)json_num(json_get(o, "quality"), 0);
    c->align = (int)json_num(json_get(o, "align"), 0);
    c->ref = (int)json_num(json_get(o, "reference"), 0);
    c->keep_pct = json_num(json_get(o, "keep_pct"), 0);
    c->scale = json_num(json_get(o, "scale"), 0);
    c->upscale = json_num(json_get(o, "upscale"), 1);
    if (c->upscale <= 0) c->upscale = 1;
    c->seeing = json_num(json_get(o, "seeing"), 0);
    json_free(o);
    return 0;
}

int pg_card_create(PgCard *c, const PmImage *stack, char *msg, size_t msglen)
{
    if (!c->id[0]) {
        char iso[40], s[40];
        double jd = c->jd;
        if (!(jd == jd)) jd = (double)time(NULL) / 86400.0 + 2440587.5;
        pg_jd_iso(jd, iso, sizeof iso);
        slug(c->planet, s, sizeof s);
        /* AAAAMMDD-HHMMSS-planeta, y un número si ya existe */
        char base[48];
        snprintf(base, sizeof base, "%.4s%.2s%.2s-%.2s%.2s%.2s-%.24s", iso, iso + 5, iso + 8, iso + 11, iso + 14, iso + 17, s);
        snprintf(c->id, sizeof c->id, "%s", base);
        struct stat st;
        for (int k = 2; k < 1000; k++) {
            snprintf(c->dir, sizeof c->dir, "%s/stacks/%s", pg_data_dir(), c->id);
            if (stat(c->dir, &st)) break;
            snprintf(c->id, sizeof c->id, "%s-%d", base, k);
        }
    }
    snprintf(c->dir, sizeof c->dir, "%s/stacks/%s", pg_data_dir(), c->id);
    if (mkdirs(c->dir)) { snprintf(msg, msglen, _("no se pudo crear la carpeta %s"), c->dir); return -1; }
    if (stack) {
        c->width = stack->w;
        c->height = stack->h;
        c->channels = stack->nchan;
        char p[1200];
        pg_card_path(c, "stack.fits", p, sizeof p);
        if (pg_write_fits(p, stack, c, msg, msglen)) return -1;
    }
    return pg_card_save(c, msg, msglen);
}

void pg_strv_free(char **v, int n)
{
    for (int i = 0; i < n; i++) free(v[i]);
    free(v);
}

char **pg_card_list(int *n)
{
    *n = 0;
    char d[1100];
    snprintf(d, sizeof d, "%s/stacks", pg_data_dir());
    DIR *dir = opendir(d);
    if (!dir) return NULL;
    char **v = NULL;
    int cap = 0;
    struct dirent *e;
    while ((e = readdir(dir))) {
        if (e->d_name[0] == '.') continue;
        char p[1400];
        struct stat st;
        snprintf(p, sizeof p, "%s/%s/card.json", d, e->d_name);
        if (stat(p, &st)) continue;
        if (*n == cap) { cap = cap ? cap * 2 : 32; v = realloc(v, sizeof(char *) * (size_t)cap); }
        snprintf(p, sizeof p, "%s/%s", d, e->d_name);
        v[(*n)++] = strdup(p);
    }
    closedir(dir);
    return v;
}

int pg_card_has_tag(const PgCard *c, const char *tag)
{
    for (int i = 0; i < c->ntags; i++)
        if (!strcasecmp(c->tags[i], tag)) return 1;
    return 0;
}

void pg_card_set_tags(PgCard *c, const char *text)
{
    c->ntags = 0;
    const char *s = text;
    while (*s && c->ntags < PG_MAX_TAGS) {
        while (*s == ',' || *s == ';' || isspace((unsigned char)*s)) s++;
        const char *e = s;
        while (*e && *e != ',' && *e != ';') e++;
        const char *t = e;
        while (t > s && isspace((unsigned char)t[-1])) t--;
        if (t > s) {
            char tag[32];
            snprintf(tag, sizeof tag, "%.*s", (int)(t - s), s);
            if (!pg_card_has_tag(c, tag)) snprintf(c->tags[c->ntags++], sizeof c->tags[0], "%s", tag);
        }
        s = e;
    }
}

void pg_card_tags_text(const PgCard *c, char *out, size_t n)
{
    out[0] = 0;
    for (int i = 0; i < c->ntags; i++) {
        size_t L = strlen(out);
        snprintf(out + L, n - L, "%s%s", i ? ", " : "", c->tags[i]);
    }
}

int pg_card_delete(const PgCard *c)
{
    const char *files[] = { "card.json", "stack.fits", "noise.fits", "final.png", "thumb.png", "card.json.tmp", NULL };
    char p[1200];
    for (int i = 0; files[i]; i++) { pg_card_path(c, files[i], p, sizeof p); unlink(p); }
    return rmdir(c->dir);
}

/* ------------------------------------------------------------------ FITS y TIFF */

int pg_write_fits(const char *path, const PmImage *img, const PgCard *c, char *msg, size_t msglen)
{
    PmImage *cp = pm_image_copy(img);
    if (!cp) { snprintf(msg, msglen, _("sin memoria")); return -1; }
    if (!cp->hdr) cp->hdr = pm_header_new();
    /* El video se lee con la fila 0 arriba; en el FITS la fila 1 va abajo (como DS9): se da vuelta. */
    for (int ch = 0; ch < cp->nchan; ch++) {
        float *pl = pm_plane(cp, ch);
        for (int y = 0; y < cp->h / 2; y++)
            for (int x = 0; x < cp->w; x++) {
                float t = pl[(size_t)y * cp->w + x];
                pl[(size_t)y * cp->w + x] = pl[(size_t)(cp->h - 1 - y) * cp->w + x];
                pl[(size_t)(cp->h - 1 - y) * cp->w + x] = t;
            }
    }
    if (c) {
        char iso[40], s[200];
        pg_jd_iso(c->jd, iso, sizeof iso);
        if (iso[0]) pm_header_set_str(cp->hdr, "DATE-OBS", iso, "mid-time of the frames used (UTC)");
        pm_header_set_str(cp->hdr, "OBJECT", c->planet, NULL);
        if (c->instrument[0]) pm_header_set_str(cp->hdr, "TELESCOP", c->instrument, NULL);
        if (c->camera[0]) pm_header_set_str(cp->hdr, "INSTRUME", c->camera, NULL);
        if (c->filter[0]) pm_header_set_str(cp->hdr, "FILTER", c->filter, NULL);
        if (c->observer[0]) pm_header_set_str(cp->hdr, "OBSERVER", c->observer, NULL);
        pm_header_set_int(cp->hdr, "NCOMBINE", c->frames_used, "frames stacked");
        if (c->scale > 0) pm_header_set_double(cp->hdr, "PIXSCALE", c->scale, "arcsec per pixel");
        pm_header_set_str(cp->hdr, "PROGRAM", "Planetographia", NULL);
        const char *src = strrchr(c->source, '/');
        snprintf(s, sizeof s, "Planetographia: %.100s, %d of %d frames (%.1f%%)", src ? src + 1 : c->source, c->frames_used,
                 c->frames_total, c->frames_total ? 100.0 * c->frames_used / c->frames_total : 0);
        pm_header_add_history(cp->hdr, s);
        static const char *Q[] = { "laplacian", "gradient", "Brenner" }, *A[] = { "centroid", "centroid + phase correlation" },
                          *R[] = { "best frame", "mean of the best", "chosen frame" };
        snprintf(s, sizeof s, "quality %s, alignment %s, reference %s, window %d px", Q[c->quality % 3],
                 A[c->align % 2], R[c->ref % 3], c->roi);
        pm_header_add_history(cp->hdr, s);
    }
    int r = pm_fits_write(path, cp, -32, msg, msglen);
    pm_image_free(cp);
    return r;
}

static void w16(FILE *f, unsigned v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); }
static void w32(FILE *f, uint32_t v) { for (int i = 0; i < 4; i++) fputc(v >> 8 * i & 255, f); }
static void tag(FILE *f, unsigned t, unsigned type, uint32_t count, uint32_t val)
{
    w16(f, t); w16(f, type); w32(f, count);
    if (type == 3 && count == 1) { w16(f, val); w16(f, 0); }
    else w32(f, val);
}

int pg_write_tiff16(const char *path, const PmImage *img, double maxval, char *msg, size_t msglen)
{
    int w = img->w, h = img->h, nc = img->nchan >= 3 ? 3 : 1;
    size_t np = (size_t)w * h;
    if (maxval <= 0) {
        maxval = 0;
        for (int c = 0; c < nc; c++)
            for (size_t k = 0; k < np; k++)
                if (pm_plane(img, c)[k] > maxval) maxval = pm_plane(img, c)[k];
        if (maxval <= 0) maxval = 1;
    }
    FILE *f = fopen(path, "wb");
    if (!f) { snprintf(msg, msglen, _("no se pudo crear %s"), path); return -1; }
    uint32_t data_bytes = (uint32_t)(np * nc * 2);
    int ntags = 11;
    uint32_t ifd = 8, ifd_size = 2 + 12 * (uint32_t)ntags + 4;
    uint32_t bps_off = ifd + ifd_size, res_off = bps_off + 8, data_off = res_off + 16;
    fputs("II", f); w16(f, 42); w32(f, ifd);
    w16(f, (unsigned)ntags);
    tag(f, 256, 4, 1, (uint32_t)w);                      /* ImageWidth */
    tag(f, 257, 4, 1, (uint32_t)h);                      /* ImageLength */
    if (nc == 3) tag(f, 258, 3, 3, bps_off);             /* BitsPerSample */
    else tag(f, 258, 3, 1, 16);
    tag(f, 259, 3, 1, 1);                                /* sin compresión */
    tag(f, 262, 3, 1, nc == 3 ? 2 : 1);                  /* RGB o negro = 0 */
    tag(f, 273, 4, 1, data_off);                         /* StripOffsets */
    tag(f, 277, 3, 1, (uint32_t)nc);                     /* SamplesPerPixel */
    tag(f, 278, 4, 1, (uint32_t)h);                      /* RowsPerStrip */
    tag(f, 279, 4, 1, data_bytes);                       /* StripByteCounts */
    tag(f, 282, 5, 1, res_off);                          /* XResolution */
    tag(f, 283, 5, 1, res_off + 8);                      /* YResolution */
    w32(f, 0);
    w16(f, 16); w16(f, 16); w16(f, 16); w16(f, 0);
    w32(f, 72); w32(f, 1); w32(f, 72); w32(f, 1);
    unsigned short *row = malloc(sizeof(unsigned short) * (size_t)w * nc);
    if (!row) { fclose(f); snprintf(msg, msglen, _("sin memoria")); return -1; }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++)
            for (int c = 0; c < nc; c++) {
                double v = pm_plane(img, c)[(size_t)y * w + x];
                if (v != v) v = 0;
                v = v / maxval * 65535.0;
                row[x * nc + c] = (unsigned short)(v < 0 ? 0 : v > 65535 ? 65535 : v + 0.5);
            }
        for (int k = 0; k < w * nc; k++) w16(f, row[k]);
    }
    free(row);
    if (fclose(f)) { snprintf(msg, msglen, _("no se pudo escribir %s"), path); return -1; }
    return 0;
}
