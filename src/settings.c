/* Planetographia — preferencias y carpeta de los datos del programa.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#include "settings.h"

#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../core/sas_compat.h"

#ifndef DATADIR
#define DATADIR "/usr/local/share/planetographia"
#endif

void settings_default(Settings *s)
{
    memset(s, 0, sizeof *s);
    s->splash = 1;
    s->pixel_um = 1.45;     /* SVBony SV205 */
    s->focal_mm = 1200;     /* refractor 80 mm f/15 */
    s->barlow = 1;
    s->aperture_mm = 80;
    s->resample = 1;
    s->hint_bold = 1;
    pg_params_default(&s->p);
    snprintf(s->observer, sizeof s->observer, "%s", g_get_real_name());
    if (!strcmp(s->observer, "Unknown")) s->observer[0] = 0;
}

static char *ini_path(void)
{
    return g_build_filename(g_get_user_config_dir(), "planetographia", "desktop.ini", NULL);
}

static int geti(GKeyFile *k, const char *g, const char *key, int def)
{
    GError *e = NULL;
    int v = g_key_file_get_integer(k, g, key, &e);
    if (e) { g_error_free(e); return def; }
    return v;
}

static double getd(GKeyFile *k, const char *g, const char *key, double def)
{
    GError *e = NULL;
    double v = g_key_file_get_double(k, g, key, &e);
    if (e) { g_error_free(e); return def; }
    return v;
}

static void getstr(GKeyFile *k, const char *g, const char *key, char *out, size_t n)
{
    char *v = g_key_file_get_string(k, g, key, NULL);
    if (v) { snprintf(out, n, "%s", v); g_free(v); }
}

void settings_load(Settings *s)
{
    settings_default(s);
    char *p = ini_path();
    GKeyFile *k = g_key_file_new();
    if (g_key_file_load_from_file(k, p, G_KEY_FILE_NONE, NULL)) {
        s->splash = geti(k, "app", "splash", s->splash);
        s->classic_theme = geti(k, "app", "theme", s->classic_theme);
        s->night = geti(k, "app", "night", s->night);
        s->group_by = geti(k, "app", "group_by", s->group_by);
        s->graph = geti(k, "app", "graph", s->graph);
        getstr(k, "app", "observer", s->observer, sizeof s->observer);
        getstr(k, "app", "last_dir", s->last_dir, sizeof s->last_dir);
        getstr(k, "equipo", "instrument", s->instrument, sizeof s->instrument);
        getstr(k, "equipo", "camera", s->camera, sizeof s->camera);
        s->pixel_um = getd(k, "equipo", "pixel_um", s->pixel_um);
        s->focal_mm = getd(k, "equipo", "focal_mm", s->focal_mm);
        s->barlow = getd(k, "equipo", "barlow", s->barlow);
        s->aperture_mm = getd(k, "equipo", "aperture_mm", s->aperture_mm);
        PgParams *q = &s->p;
        q->roi = geti(k, "apilado", "roi", q->roi);
        q->track = geti(k, "apilado", "track", q->track);
        q->thresh = getd(k, "apilado", "thresh", q->thresh);
        q->quality = (PgQuality)geti(k, "apilado", "quality", q->quality);
        q->blur = getd(k, "apilado", "blur", q->blur);
        q->align = (PgAlign)geti(k, "apilado", "align", q->align);
        q->ref = (PgRef)geti(k, "apilado", "ref", q->ref);
        q->ref_n = geti(k, "apilado", "ref_n", q->ref_n);
        q->by_count = geti(k, "apilado", "by_count", q->by_count);
        q->keep_pct = getd(k, "apilado", "keep_pct", q->keep_pct);
        q->keep_n = geti(k, "apilado", "keep_n", q->keep_n);
        q->min_q = getd(k, "apilado", "min_q", q->min_q);
        q->weight = geti(k, "apilado", "weight", q->weight);
        q->interp = geti(k, "apilado", "interp", q->interp);
        q->drizzle = getd(k, "apilado", "drizzle", q->drizzle);
        q->drop = getd(k, "apilado", "drop", q->drop);
        s->resample = getd(k, "apilado", "resample", s->resample);
        s->hint_bold = geti(k, "realce", "hint_bold", s->hint_bold);
        char *tg = g_key_file_get_string(k, "apilado", "target", NULL);
        if (tg) { snprintf(s->target, sizeof s->target, "%s", tg); g_free(tg); }
        if (q->drizzle < 1 || q->drizzle > 3) q->drizzle = 1;
        if (s->resample < 1 || s->resample > 3) s->resample = 1;
        if ((unsigned)q->quality >= PG_Q_COUNT) q->quality = PG_Q_LAPLACE;
        if ((unsigned)q->align >= PG_ALIGN_COUNT) q->align = PG_ALIGN_PHASE;
        if ((unsigned)q->ref >= PG_REF_COUNT) q->ref = PG_REF_BEST_N;
    }
    g_key_file_free(k);
    g_free(p);
}

void settings_save(const Settings *s)
{
    char *p = ini_path(), *dir = g_path_get_dirname(p);
    g_mkdir_with_parents(dir, 0755);
    GKeyFile *k = g_key_file_new();
    g_key_file_set_integer(k, "app", "splash", s->splash);
    g_key_file_set_integer(k, "app", "theme", s->classic_theme);
    g_key_file_set_integer(k, "app", "night", s->night);
    g_key_file_set_integer(k, "app", "group_by", s->group_by);
    g_key_file_set_integer(k, "app", "graph", s->graph);
    g_key_file_set_string(k, "app", "observer", s->observer);
    g_key_file_set_string(k, "app", "last_dir", s->last_dir);
    g_key_file_set_string(k, "equipo", "instrument", s->instrument);
    g_key_file_set_string(k, "equipo", "camera", s->camera);
    g_key_file_set_double(k, "equipo", "pixel_um", s->pixel_um);
    g_key_file_set_double(k, "equipo", "focal_mm", s->focal_mm);
    g_key_file_set_double(k, "equipo", "barlow", s->barlow);
    g_key_file_set_double(k, "equipo", "aperture_mm", s->aperture_mm);
    const PgParams *q = &s->p;
    g_key_file_set_integer(k, "apilado", "roi", q->roi);
    g_key_file_set_integer(k, "apilado", "track", q->track);
    g_key_file_set_double(k, "apilado", "thresh", q->thresh);
    g_key_file_set_integer(k, "apilado", "quality", q->quality);
    g_key_file_set_double(k, "apilado", "blur", q->blur);
    g_key_file_set_integer(k, "apilado", "align", q->align);
    g_key_file_set_integer(k, "apilado", "ref", q->ref);
    g_key_file_set_integer(k, "apilado", "ref_n", q->ref_n);
    g_key_file_set_integer(k, "apilado", "by_count", q->by_count);
    g_key_file_set_double(k, "apilado", "keep_pct", q->keep_pct);
    g_key_file_set_integer(k, "apilado", "keep_n", q->keep_n);
    g_key_file_set_double(k, "apilado", "min_q", q->min_q);
    g_key_file_set_integer(k, "apilado", "weight", q->weight);
    g_key_file_set_integer(k, "apilado", "interp", q->interp);
    g_key_file_set_double(k, "apilado", "drizzle", q->drizzle);
    g_key_file_set_double(k, "apilado", "drop", q->drop);
    g_key_file_set_double(k, "apilado", "resample", s->resample);
    g_key_file_set_integer(k, "realce", "hint_bold", s->hint_bold);
    g_key_file_set_string(k, "apilado", "target", s->target);
    gsize len;
    char *data = g_key_file_to_data(k, &len, NULL);
    g_file_set_contents(p, data, (gssize)len, NULL);
    g_free(data);
    g_key_file_free(k);
    g_free(dir);
    g_free(p);
}

static int has_data(const char *dir)
{
    char p[1200];
    struct stat st;
    snprintf(p, sizeof p, "%s/themes/night.gtkrc", dir);
    return stat(p, &st) == 0;
}

const char *app_datadir(void)
{
    static char dir[1024];
    if (dir[0]) return dir;
    const char *env = getenv("PLANETOGRAPHIA_SHARE");
    if (env && has_data(env)) { snprintf(dir, sizeof dir, "%s", env); return dir; }
    char exe[1024];
#ifdef _WIN32
    ssize_t n = -1;                     /* Windows: share\planetographia junto a bin\, abajo */
#else
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n <= 0) n = readlink("/proc/curproc/exe", exe, sizeof exe - 1);
#endif
    if (n > 0) {
        exe[n] = 0;
        char *d = g_path_get_dirname(exe);
        const char *rel[] = { "data", "../data", "../share/planetographia" };
        for (int i = 0; i < 3; i++) {
            char *c = g_build_filename(d, rel[i], NULL);
            if (has_data(c)) {
                char *r = realpath(c, NULL);
                snprintf(dir, sizeof dir, "%s", r ? r : c);
                free(r);
                g_free(c);
                g_free(d);
                return dir;
            }
            g_free(c);
        }
        g_free(d);
    }
    if (has_data("data")) { snprintf(dir, sizeof dir, "data"); return dir; }
    char top[400];                      /* Windows: …\share\planetographia, junto a bin\ */
    if (sas_prog_dir(top, sizeof top)) snprintf(dir, sizeof dir, "%s\\share\\planetographia", top);
    else snprintf(dir, sizeof dir, "%s", DATADIR);
    return dir;
}

/* ---------- parámetros por objetivo ---------- */

static GKeyFile *target_file(char *path, size_t n)
{
    char *dir = g_build_filename(g_get_user_config_dir(), "planetographia", NULL);
    g_mkdir_with_parents(dir, 0755);
    snprintf(path, n, "%s/objetivos.ini", dir);
    g_free(dir);
    GKeyFile *k = g_key_file_new();
    g_key_file_load_from_file(k, path, G_KEY_FILE_NONE, NULL);
    return k;
}

void settings_target_load(const char *target, PgParams *p)
{
    pg_params_for_target(target, p);
    if (!target || !target[0]) return;
    char path[1024], grp[80];
    GKeyFile *k = target_file(path, sizeof path);
    snprintf(grp, sizeof grp, "objetivo %s", target);
    if (g_key_file_has_group(k, grp)) {
        p->mode = geti(k, grp, "mode", p->mode);
        p->ap_size = geti(k, grp, "ap", p->ap_size);
        p->ap_min_bright = getd(k, grp, "min_bright", p->ap_min_bright);
        p->mono = geti(k, grp, "mono", p->mono);
        p->dust = geti(k, grp, "dust", p->dust);
        p->by_count = geti(k, grp, "by_count", p->by_count);
        p->keep_pct = getd(k, grp, "keep_pct", p->keep_pct);
        p->keep_n = geti(k, grp, "keep_n", p->keep_n);
        p->quality = (PgQuality)geti(k, grp, "quality", p->quality);
        p->ref_n = geti(k, grp, "ref_n", p->ref_n);
        p->interp = geti(k, grp, "interp", p->interp);
        p->drizzle = getd(k, grp, "drizzle", p->drizzle);
        p->weight = geti(k, grp, "weight", p->weight);
        p->blur = getd(k, grp, "blur", p->blur);
        if (p->drizzle < 1 || p->drizzle > 3) p->drizzle = 1;
        if (p->quality < 0 || p->quality >= PG_Q_COUNT) p->quality = PG_Q_LAPLACE;
    }
    g_key_file_free(k);
}

void settings_target_save(const char *target, const PgParams *p)
{
    if (!target || !target[0]) return;
    char path[1024], grp[80];
    GKeyFile *k = target_file(path, sizeof path);
    snprintf(grp, sizeof grp, "objetivo %s", target);
    g_key_file_set_integer(k, grp, "mode", p->mode);
    g_key_file_set_integer(k, grp, "ap", p->ap_size);
    g_key_file_set_double(k, grp, "min_bright", p->ap_min_bright);
    g_key_file_set_integer(k, grp, "mono", p->mono);
    g_key_file_set_integer(k, grp, "dust", p->dust);
    g_key_file_set_integer(k, grp, "by_count", p->by_count);
    g_key_file_set_double(k, grp, "keep_pct", p->keep_pct);
    g_key_file_set_integer(k, grp, "keep_n", p->keep_n);
    g_key_file_set_integer(k, grp, "quality", p->quality);
    g_key_file_set_integer(k, grp, "ref_n", p->ref_n);
    g_key_file_set_integer(k, grp, "interp", p->interp);
    g_key_file_set_double(k, grp, "drizzle", p->drizzle);
    g_key_file_set_integer(k, grp, "weight", p->weight);
    g_key_file_set_double(k, grp, "blur", p->blur);
    gsize len;
    char *data = g_key_file_to_data(k, &len, NULL);
    if (data) g_file_set_contents(path, data, (gssize)len, NULL);
    g_free(data);
    g_key_file_free(k);
}
