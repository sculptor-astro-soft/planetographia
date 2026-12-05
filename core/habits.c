/* Planetographia — las recetas de cada equipo, promediadas.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#include "habits.h"
#include "json.h"
#include "output.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef struct { char key[200], card[64], recipe[600]; } Item;

static void path(char *out, size_t n) { snprintf(out, n, "%s/recetas.json", pg_data_dir()); }

void pg_habit_key(const char *camera, const char *instrument, char *out, size_t n)
{
    char tmp[400];
    snprintf(tmp, sizeof tmp, "%s · %s", camera && camera[0] ? camera : "?", instrument && instrument[0] ? instrument : "?");
    size_t k = 0;
    int sp = 0;
    for (const unsigned char *p = (const unsigned char *)tmp; *p && k + 1 < n; p++) {
        if (isspace(*p)) { sp = k > 0; continue; }
        if (sp) { out[k++] = ' '; sp = 0; if (k + 1 >= n) break; }
        out[k++] = (char)(*p < 128 ? tolower(*p) : *p);
    }
    out[k] = 0;
}

static int load_items(Item **items)
{
    char p[1200];
    path(p, sizeof p);
    *items = NULL;
    JVal *o = json_load(p);
    if (!o) return 0;
    JVal *a = json_get(o, "items");
    int n = json_len(a);
    *items = calloc((size_t)(n ? n : 1), sizeof(Item));
    int m = 0;
    for (int i = 0; i < n && *items; i++) {
        JVal *it = json_at(a, i);
        snprintf((*items)[m].key, sizeof (*items)[m].key, "%s", json_str(json_get(it, "equipo"), ""));
        snprintf((*items)[m].card, sizeof (*items)[m].card, "%s", json_str(json_get(it, "ficha"), ""));
        snprintf((*items)[m].recipe, sizeof (*items)[m].recipe, "%s", json_str(json_get(it, "receta"), ""));
        if ((*items)[m].key[0] && (*items)[m].recipe[0]) m++;
    }
    json_free(o);
    return m;
}

static void esc(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') fputc('\\', f);
        if ((unsigned char)*s < 32) { fprintf(f, "\\u%04x", *s); continue; }
        fputc(*s, f);
    }
    fputc('"', f);
}

int pg_habit_add(const char *key, const char *card_id, const PgEnhance *e)
{
    Item *v;
    int n = load_items(&v);
    Item *w = calloc((size_t)n + 1, sizeof(Item));
    if (!w) { free(v); return -1; }
    /* Se copian todas menos la anotación anterior de esta ficha; de este equipo, las últimas PG_HABIT_MAX − 1. */
    int same = 0;
    for (int i = 0; i < n; i++)
        if (!strcmp(v[i].key, key) && strcmp(v[i].card, card_id)) same++;
    int skip = same - (PG_HABIT_MAX - 1), m = 0;
    for (int i = 0; i < n; i++) {
        if (!strcmp(v[i].key, key) && !strcmp(v[i].card, card_id)) continue;
        if (!strcmp(v[i].key, key) && skip > 0) { skip--; continue; }
        w[m++] = v[i];
    }
    snprintf(w[m].key, sizeof w[m].key, "%s", key);
    snprintf(w[m].card, sizeof w[m].card, "%s", card_id);
    pg_enhance_to_text(e, w[m].recipe, sizeof w[m].recipe);
    m++;
    free(v);
    char p[1200], tmp[1210];
    path(p, sizeof p);
    if (mkdir(pg_data_dir(), 0755) && errno != EEXIST) { free(w); return -1; }
    snprintf(tmp, sizeof tmp, "%s.tmp", p);
    FILE *f = fopen(tmp, "w");
    if (!f) { free(w); return -1; }
    fprintf(f, "{\n  \"format\": \"planetographia-recipes\",\n  \"version\": 1,\n  \"items\": [\n");
    for (int i = 0; i < m; i++) {
        fprintf(f, "    { \"equipo\": ");
        esc(f, w[i].key);
        fprintf(f, ", \"ficha\": ");
        esc(f, w[i].card);
        fprintf(f, ", \"receta\": ");
        esc(f, w[i].recipe);
        fprintf(f, " }%s\n", i + 1 < m ? "," : "");
    }
    fprintf(f, "  ]\n}\n");
    free(w);
    if (fclose(f) || rename(tmp, p)) return -1;
    return 0;
}

int pg_habit_average(const char *key, PgEnhance *avg)
{
    pg_enhance_default(avg);
    Item *v;
    int n = load_items(&v), m = 0;
    PgEnhance s;
    memset(&s, 0, sizeof s);
    /* Las wavelets se promedian solo entre recetas con el mismo esquema de capas que la última (las capas
     * de otro esquema son otras escalas); el color, entre todas. */
    PgWlScheme last = avg->wl;
    for (int i = 0; i < n; i++)
        if (!strcmp(v[i].key, key)) {
            PgEnhance e;
            pg_enhance_default(&e);
            pg_enhance_from_text(&e, v[i].recipe);
            last = e.wl;
        }
    int mw = 0;
    for (int i = 0; i < n; i++) {
        if (strcmp(v[i].key, key)) continue;
        PgEnhance e;
        pg_enhance_default(&e);
        pg_enhance_from_text(&e, v[i].recipe);
        if (e.wl.type == last.type && (last.type != PG_WL_LINEAR || (fabs(e.wl.first - last.first) < 0.05 && fabs(e.wl.step - last.step) < 0.05))) {
            for (int k = 0; k < PG_WL_LAYERS; k++) { s.gain[k] += e.gain[k]; s.denoise[k] += e.denoise[k]; }
            mw++;
        }
        for (int c = 0; c < 3; c++) s.wb[c] += e.wb[c];
        s.saturation += e.saturation;
        s.gamma += e.gamma;
        s.usm_radius += e.usm_radius;
        s.usm_amount += e.usm_amount;
        s.usm_threshold += e.usm_threshold;
        m++;
    }
    free(v);
    if (!m) return 0;
    avg->wl = last;
    for (int k = 0; k < PG_WL_LAYERS && mw; k++) {
        avg->gain[k] = (double)(long)(s.gain[k] / mw * 10 + 0.5) / 10;
        avg->denoise[k] = (double)(long)(s.denoise[k] / mw * 10 + 0.5) / 10;
    }
    for (int c = 0; c < 3; c++) avg->wb[c] = s.wb[c] / m;
    avg->saturation = s.saturation / m;
    avg->gamma = s.gamma / m;
    avg->usm_radius = s.usm_radius / m;
    avg->usm_amount = (double)(long)(s.usm_amount / m * 10 + 0.5) / 10;
    avg->usm_threshold = s.usm_threshold / m;
    return m;
}
