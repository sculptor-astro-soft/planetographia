/* Planetographia — línea de comandos, sin ventana (para lotes).
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#include "cli.h"
#include "imgio.h"
#include "settings.h"
#include "version.h"
#include "i18n.h"
#include "../core/output.h"
#include "../core/stack.h"
#include "../core/video.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static const char *CMDS[] = { "--info", "--stack", "--cards", "--help", "-h", "--version", NULL };

int pg_cli_wants(int argc, char **argv)
{
    for (int i = 1; i < argc; i++)
        for (int k = 0; CMDS[k]; k++)
            if (!strcmp(argv[i], CMDS[k])) return 1;
    return 0;
}

static void usage(void)
{
    printf(_("Uso:\n"
             "  planetographia [VIDEO]                 la ventana (y abre el video)\n"
             "  planetographia --info VIDEO            qué es el video\n"
             "  planetographia --stack VIDEO [opciones] apilar sin ventana\n"
             "  planetographia --cards                 lista de las fichas guardadas\n"
             "\nOpciones de --stack:\n"
             "  --keep P          quedarse con el P %% de los mejores cuadros (25)\n"
             "  --frames N        o con los N mejores\n"
             "  --roi N           lado de la ventana en px (automático)\n"
             "  --quality Q       laplace, gradient o brenner\n"
             "  --align A         centroid o phase (centroide + correlación de fase)\n"
             "  --ref R           best, mean (promedio de los 10 mejores) o el número de un cuadro\n"
             "  --cfa M           mosaico: mono, RGGB, GRBG, GBRG, BGGR\n"
             "  --no-weight       sin pesar por calidad\n"
             "  -o ARCHIVO.fits   el apilado en FITS de 32 bits\n"
             "  --tiff ARCHIVO    TIFF de 16 bits\n"
             "  --png ARCHIVO     PNG de 8 bits\n"
             "  --card PLANETA    guardar también como ficha (Júpiter, Saturno, Marte…)\n"
             "  --tags \"a, b\"     etiquetas de la ficha\n"
             "  --data DIR        carpeta de las fichas\n"));
}

static int progress(int k, int n, const char *what, void *d)
{
    (void)d;
    static int last = -1;
    int pc = n ? 100 * k / n : 100;
    if (pc / 10 != last / 10 || pc == 100) { fprintf(stderr, "\r%s… %3d %%", what, pc); last = pc; }
    if (k >= n) { fprintf(stderr, "\n"); last = -1; }
    return 0;
}

static int cmd_info(const char *path)
{
    char msg[512];
    PgVideo *v = pg_video_open(path, msg, sizeof msg);
    if (!v) { fprintf(stderr, "planetographia: %s\n", msg); return 1; }
    char d[256], iso[40];
    pg_video_describe(v, d, sizeof d);
    printf("%s\n%s\n", path, d);
    if (pg_video_fps(v) > 0) printf(_("%.2f cuadros por segundo, %.1f s\n"), pg_video_fps(v), pg_video_frames(v) / pg_video_fps(v));
    pg_jd_iso(pg_video_start_jd(v), iso, sizeof iso);
    if (iso[0]) printf(_("inicio: %s UTC\n"), iso);
    if (pg_video_observer(v)[0]) printf(_("observador: %s\n"), pg_video_observer(v));
    if (pg_video_instrument(v)[0]) printf(_("cámara: %s\n"), pg_video_instrument(v));
    if (pg_video_telescope(v)[0]) printf(_("telescopio: %s\n"), pg_video_telescope(v));
    pg_video_close(v);
    return 0;
}

static int cmd_cards(void)
{
    int n;
    char **v = pg_card_list(&n);
    for (int i = 0; i < n; i++) {
        PgCard c;
        char msg[256], iso[40], tags[400];
        if (pg_card_load(v[i], &c, msg, sizeof msg)) continue;
        pg_jd_iso(c.jd, iso, sizeof iso);
        pg_card_tags_text(&c, tags, sizeof tags);
        printf("%-32s %-10s %s  %d/%d  %s  [%s]\n", c.id, c.planet, iso, c.frames_used, c.frames_total, c.instrument, tags);
    }
    pg_strv_free(v, n);
    return 0;
}

static int cmd_stack(int argc, char **argv, const char *path)
{
    Settings st;
    settings_load(&st);
    PgParams p = st.p;
    const char *out_fits = NULL, *out_tiff = NULL, *out_png = NULL, *planet = NULL, *tags = NULL;
    int cfa = -1;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i], *b = i + 1 < argc ? argv[i + 1] : NULL;
        if (!strcmp(a, "--keep") && b) { p.by_count = 0; p.keep_pct = atof(b); i++; }
        else if (!strcmp(a, "--frames") && b) { p.by_count = 1; p.keep_n = atoi(b); i++; }
        else if (!strcmp(a, "--roi") && b) { p.roi = atoi(b); i++; }
        else if (!strcmp(a, "--quality") && b) {
            p.quality = !strcasecmp(b, "gradient") ? PG_Q_GRADIENT : !strcasecmp(b, "brenner") ? PG_Q_BRENNER : PG_Q_LAPLACE;
            i++;
        } else if (!strcmp(a, "--align") && b) { p.align = !strcasecmp(b, "centroid") ? PG_ALIGN_CENTROID : PG_ALIGN_PHASE; i++; }
        else if (!strcmp(a, "--ref") && b) {
            if (!strcasecmp(b, "best")) p.ref = PG_REF_BEST;
            else if (!strcasecmp(b, "mean")) p.ref = PG_REF_BEST_N;
            else { p.ref = PG_REF_FRAME; p.ref_frame = atoi(b) - 1; }
            i++;
        } else if (!strcmp(a, "--cfa") && b) { cfa = pg_cfa_parse(b); i++; }
        else if (!strcmp(a, "--no-weight")) p.weight = 0;
        else if (!strcmp(a, "-o") && b) { out_fits = b; i++; }
        else if (!strcmp(a, "--tiff") && b) { out_tiff = b; i++; }
        else if (!strcmp(a, "--png") && b) { out_png = b; i++; }
        else if (!strcmp(a, "--card") && b) { planet = b; i++; }
        else if (!strcmp(a, "--tags") && b) { tags = b; i++; }
    }
    char msg[512];
    PgVideo *v = pg_video_open(path, msg, sizeof msg);
    if (!v) { fprintf(stderr, "planetographia: %s\n", msg); return 1; }
    if (cfa >= 0) pg_video_set_cfa(v, (PgCfa)cfa);
    int n = pg_video_frames(v);
    PgFrameInfo *fi = calloc((size_t)n, sizeof *fi);
    int roi = pg_analyze(v, &p, fi, progress, NULL, msg, sizeof msg);
    if (roi < 0) { fprintf(stderr, "planetographia: %s\n", msg); pg_video_close(v); free(fi); return 1; }
    int used = pg_select(&p, fi, n), empty = 0, edge = 0;
    for (int i = 0; i < n; i++) { if (fi[i].flags & PG_F_EMPTY) empty++; else if (fi[i].flags & PG_F_EDGE) edge++; }
    fprintf(stderr, _("%d cuadros, %d sin planeta, %d en el borde; se apilan %d (ventana de %d px)\n"), n, empty, edge, used, roi);
    PmImage *res = NULL;
    if (pg_stack(v, &p, roi, fi, &res, progress, NULL, msg, sizeof msg) || !res) {
        fprintf(stderr, "planetographia: %s\n", msg);
        pg_video_close(v);
        free(fi);
        return 1;
    }
    PgCard c;
    pg_card_init(&c);
    if (planet) snprintf(c.planet, sizeof c.planet, "%s", planet);
    double s = 0, m = 0;
    for (int i = 0; i < n; i++)
        if (fi[i].flags & PG_F_USED) { double t = pg_video_frame_jd(v, i); if (t == t) { s += t; m++; } }
    c.jd = m ? s / m : NAN;
    snprintf(c.source, sizeof c.source, "%s", path);
    snprintf(c.observer, sizeof c.observer, "%s", pg_video_observer(v)[0] ? pg_video_observer(v) : st.observer);
    snprintf(c.camera, sizeof c.camera, "%s", pg_video_instrument(v)[0] ? pg_video_instrument(v) : st.camera);
    snprintf(c.instrument, sizeof c.instrument, "%s", pg_video_telescope(v)[0] ? pg_video_telescope(v) : st.instrument);
    if (tags) pg_card_set_tags(&c, tags);
    c.frames_total = n;
    c.frames_used = used;
    c.roi = roi;
    c.quality = p.quality;
    c.align = p.align;
    c.ref = p.ref;
    c.keep_pct = 100.0 * used / (n ? n : 1);
    c.scale = pg_plate_scale(st.pixel_um, st.focal_mm * st.barlow);
    int r = 0;
    if (out_fits && pg_write_fits(out_fits, res, &c, msg, sizeof msg)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
    if (out_tiff && pg_write_tiff16(out_tiff, res, 0, msg, sizeof msg)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
    if (out_png && imgio_write_png(out_png, res, 0, 0, 1.0, msg, sizeof msg)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
    if (planet) {
        if (pg_card_create(&c, res, msg, sizeof msg)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
        else {
            char tp[1200];
            pg_card_path(&c, "thumb.png", tp, sizeof tp);
            imgio_write_thumb(tp, res, 64);
            printf(_("ficha %s\n"), c.dir);
        }
    }
    if (!out_fits && !out_tiff && !out_png && !planet) fprintf(stderr, _("(sin -o, --tiff, --png ni --card: no se guardó nada)\n"));
    pm_image_free(res);
    pg_video_close(v);
    free(fi);
    return r;
}

int pg_cli_run(int argc, char **argv)
{
    pg_video_set_loader(imgio_pixbuf_loader);
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--data")) pg_set_data_dir(argv[i + 1]);
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { usage(); return 0; }
        if (!strcmp(argv[i], "--version")) { printf("Planetographia %s\n", PG_VERSION); return 0; }
        if (!strcmp(argv[i], "--cards")) return cmd_cards();
        if (!strcmp(argv[i], "--info")) {
            if (i + 1 >= argc) { usage(); return 2; }
            return cmd_info(argv[i + 1]);
        }
        if (!strcmp(argv[i], "--stack")) {
            if (i + 1 >= argc) { usage(); return 2; }
            return cmd_stack(argc, argv, argv[i + 1]);
        }
    }
    usage();
    return 2;
}
