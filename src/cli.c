/* Planetographia — línea de comandos, sin ventana (para lotes).
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#include "cli.h"
#include "imgio.h"
#include "settings.h"
#include "version.h"
#include "i18n.h"
#include "../core/enhance.h"
#include "../core/fits.h"
#include "../core/habits.h"
#include "../core/load.h"
#include "../core/output.h"
#include "../core/stack.h"
#include "../core/surface.h"
#include "../core/video.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static int g_argc;
static char **g_argv;

static const char *CMDS[] = { "--info", "--stack", "--enhance", "--cards", "--help", "-h", "--version", NULL };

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
             "  --interp I        corrimiento subpíxel: lanczos (por omisión) o bilinear\n"
             "  --drizzle F       drizzle: el apilado sale F veces más grande (1.5, 2, 3)\n"
             "  --drop D          lado de la gota del drizzle, en píxeles del cuadro (0.7)\n"
             "  --target T        parámetros de fábrica del objetivo: Sol y Luna van en superficie (Júpiter, Sol…)\n"
             "  --surface         modo superficie: puntos de alineado, cada zona con sus mejores cuadros\n"
             "  --ap N            lado de cada punto de alineado en px (200; implica --surface)\n"
             "  --min-bright F    superficie: zonas más oscuras que F × la mediana no tienen detalle (0.5)\n"
             "  --mono            apilar solo el brillo (un plano)\n"
             "  --dust, --no-dust superficie: quitar el polvo del sensor (con --target Sol, sí)\n"
             "  --resample F      ampliar el apilado F veces con Lanczos-3 (también con --enhance)\n"
             "  --first N, --last N   solo esos cuadros (en el orden del video)\n"
             "  -o ARCHIVO.fits   el apilado en FITS de 32 bits\n"
             "  --tiff ARCHIVO    TIFF de 16 bits\n"
             "  --png ARCHIVO     PNG de 8 bits\n"
             "  --card PLANETA    guardar también como ficha (Júpiter, Saturno, Marte…)\n"
             "  --tags \"a, b\"     etiquetas de la ficha\n"
             "  --data DIR        carpeta de las fichas\n"));
    printf(_("\nRealce (con --stack, o con --enhance APILADO.fits|.tif):\n"
             "  --recipe \"wl=3,1.8,0.6,0.3,0,0;gamma=0.8\"   la receta (ver docs/DISENO.md)\n"
             "  --auto-rgb        alinear R y B contra G\n"
             "  --auto-wb         balance de blancos sobre el planeta\n"
             "  --auto-levels     negro en el fondo, blanco en el planeta\n"
             "  --auto-wavelets   las wavelets que sugiere la pista (medidas con el ruido del apilado)\n"
             "  --bold            la pista «al límite» (como un final afilado a mano), no la prudente\n"
             "  --hint            mostrar la pista de las wavelets y cómo queda la receta\n"
             "  --noise ARCHIVO   con --stack, guardar el ruido (medio apilado); con --enhance, leerlo\n"
             "  --auto            alinear R y B, wavelets sugeridas y niveles\n"
             "  --planet P        con --enhance, el planeta: fija el brillo de --auto-levels (Saturno 68 %%)\n"
             "  --bright P        lo más brillante del planeta en P %% del blanco (por planeta; 80)\n"
             "  --aperture MM, --focal MM, --pixel UM   el telescopio (si no, el de Preferencias)\n"
             "  Con receta, --png y --tiff guardan la imagen final; -o sigue guardando el apilado.\n"));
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


/* La receta de realce de la línea de comandos: --recipe, y los automáticos. */
static int read_recipe(int argc, char **argv, PgEnhance *e, int *auto_rgb, int *auto_wb, int *auto_lv, int *auto_wl, int *hint)
{
    pg_enhance_default(e);
    *auto_rgb = *auto_wb = *auto_lv = *auto_wl = *hint = 0;
    int any = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--recipe") && i + 1 < argc) {
            if (!pg_enhance_from_text(e, argv[++i])) fprintf(stderr, _("planetographia: receta con algo que no se entiende: %s\n"), argv[i]);
            any = 1;
        } else if (!strcmp(argv[i], "--auto-rgb")) { *auto_rgb = 1; any = 1; }
        else if (!strcmp(argv[i], "--auto-wb")) { *auto_wb = 1; any = 1; }
        else if (!strcmp(argv[i], "--auto-levels")) { *auto_lv = 1; any = 1; }
        else if (!strcmp(argv[i], "--auto-wavelets")) { *auto_wl = 1; any = 1; }
        else if (!strcmp(argv[i], "--hint")) { *hint = 1; any = 1; }
        else if (!strcmp(argv[i], "--bold")) any = 1;
        else if (!strcmp(argv[i], "--auto")) { *auto_rgb = *auto_lv = *auto_wl = 1; any = 1; }
    }
    return any;
}

static void print_hint(const PgWaveletHint *h, const PgCheck *c, const PgEnhance *e)
{
    fprintf(stderr, _("Wavelets — brillo del planeta %.3f%s\n"), h->brightness, h->have_noise ? "" : _(" (ruido estimado, sin medio apilado)"));
    if (h->have_optics)
        fprintf(stderr, _("Telescopio: detalle más fino posible %.1f px (%.2f″); muestreo %.1f veces el de Nyquist\n"), h->cutoff_px,
                h->cutoff_arcsec, h->oversampling);
    fprintf(stderr, _("capa  detalle    ruido    S/R   sugerida  quitar ruido   actual  grano\n"));
    static const char *L[] = { "  ", " !", "!!" };
    for (int k = 0; k < PG_WL_LAYERS; k++)
        fprintf(stderr, "  %d  %8.5f %8.5f %6.1f   %5.1f     %4.1f        %5.1f  %4.2f %% %s\n", k + 1, h->signal[k], h->noise[k],
                h->snr[k], h->gain[k], h->denoise[k], e->gain[k], c->layer_grain[k], L[c->level[k]]);
    fprintf(stderr, _("grano total %.2f %% · quemado %.2f %% · halo %.1f %% · borde %+.1f %% · %s\n"), c->grain, c->clip, c->halo,
            c->rim, c->overall == 0 ? _("bien") : c->overall == 1 ? _("cuidado") : _("se está arruinando"));
}

/* Cuántas veces más grande que el cuadro es el apilado (drizzle, remuestreo): el píxel efectivo es
 * más chico, y la pista lo tiene que saber. */
static double g_upscale = 1;

static double resample_arg(int argc, char **argv)
{
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--resample")) return atof(argv[i + 1]);
    return 1;
}

static void resample_pair(PmImage **img, PmImage **noise, double f)
{
    PmImage *r = pg_resample(*img, f);
    if (r) { pm_image_free(*img); *img = r; }
    if (noise && *noise) {
        PmImage *n = pg_resample(*noise, f);
        if (n) { pm_image_free(*noise); *noise = n; }
    }
}

/* Aplica la receta (con los automáticos) a un apilado; devuelve la imagen final en [0, 1]. */
static PmImage *enhance_stack(const PmImage *st, const PmImage *noise, PgEnhance *e, int auto_rgb, int auto_wb, int auto_lv, int auto_wl,
                              int hint)
{
    PgWaveletHint h;
    Settings ss;
    settings_load(&ss);
    PgOptics o = { ss.aperture_mm, ss.focal_mm * ss.barlow, ss.pixel_um, 0.55 };
    for (int i = 1; i + 1 < g_argc; i++) {
        if (!strcmp(g_argv[i], "--aperture")) o.aperture_mm = atof(g_argv[i + 1]);
        if (!strcmp(g_argv[i], "--focal")) o.focal_mm = atof(g_argv[i + 1]);
        if (!strcmp(g_argv[i], "--pixel")) o.pixel_um = atof(g_argv[i + 1]);
    }
    o.pixel_um /= g_upscale;
    int bold = 0;
    for (int i = 1; i < g_argc; i++)
        if (!strcmp(g_argv[i], "--bold")) bold = 1;
    int have_hint = (auto_wl || hint) && !pg_wavelet_hint(st, noise, &o, &e->wl, bold, &h);
    if (auto_wl && have_hint)
    {
        for (int k = 0; k < PG_WL_LAYERS; k++) { e->gain[k] = h.gain[k]; e->denoise[k] = h.denoise[k]; }
        if (e->usm_amount <= 0) { e->usm_radius = h.usm_radius; e->usm_amount = h.usm_amount; e->usm_threshold = 0.004; }
    }
    if (auto_rgb) pg_rgb_measure(st, e->shift);
    if (auto_wb) {
        PmImage *t = pm_image_copy(st);
        for (int c = 0; c < 3 && t->nchan >= 3; c++) pg_shift_channel(t, c, e->shift[c][0], e->shift[c][1]);
        pg_auto_wb(t, e->shift, e->wb);
        pm_image_free(t);
    }
    if (auto_lv) {
        PmImage *t = pg_enhance_pre(st, e);
        double target = 0;
        for (int i = 1; i + 1 < g_argc; i++) {
            if (!strcmp(g_argv[i], "--card") || !strcmp(g_argv[i], "--planet")) target = pg_planet_brightness(g_argv[i + 1]);
            if (!strcmp(g_argv[i], "--bright")) target = atof(g_argv[i + 1]) / 100;
        }
        if (t) { pg_auto_levels(t, target, &e->black, &e->white); pm_image_free(t); }
    }
    char txt[600];
    pg_enhance_to_text(e, txt, sizeof txt);
    fprintf(stderr, _("receta: %s\n"), txt);
    if (have_hint && hint) {
        PgCheck c;
        pg_enhance_check(st, noise, &o, e, &c);
        print_hint(&h, &c, e);
    }
    return pg_enhance_apply(st, e);
}

static int write_final(const PmImage *fin, const char *png, const char *tiff, char *msg, size_t msglen)
{
    int r = 0;
    if (png && imgio_write_png(png, fin, 0, 1, 1.0, msg, msglen)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
    if (tiff && pg_write_tiff16(tiff, fin, 1.0, msg, msglen)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
    return r;
}

static void flip_rows(PmImage *img)
{
    for (int c = 0; c < img->nchan; c++) {
        float *pl = pm_plane(img, c);
        for (int y = 0; y < img->h / 2; y++)
            for (int x = 0; x < img->w; x++) {
                float t = pl[(size_t)y * img->w + x];
                pl[(size_t)y * img->w + x] = pl[(size_t)(img->h - 1 - y) * img->w + x];
                pl[(size_t)(img->h - 1 - y) * img->w + x] = t;
            }
    }
}

static int cmd_enhance(int argc, char **argv, const char *path)
{
    const char *png = NULL, *tiff = NULL;
    for (int i = 1; i + 1 < argc; i++) {
        if (!strcmp(argv[i], "--png")) png = argv[i + 1];
        if (!strcmp(argv[i], "--tiff")) tiff = argv[i + 1];
    }
    char msg[512];
    PmImage *img = NULL;
    if (pm_load(path, &img, msg, sizeof msg) || !img) { fprintf(stderr, "planetographia: %s\n", msg); return 1; }
    /* Los FITS se guardan con la fila 1 abajo: se dan vuelta para trabajar como en el video. */
    if (pm_fits_probe(path)) flip_rows(img);
    PmImage *noise = NULL;
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--noise")) {
            if (pm_load(argv[i + 1], &noise, msg, sizeof msg)) fprintf(stderr, "planetographia: %s\n", msg);
            else flip_rows(noise);
        }
    double rs = resample_arg(argc, argv);
    if (rs > 0 && rs != 1) { resample_pair(&img, &noise, rs); g_upscale = rs; }
    PgEnhance e;
    int ar, aw, al, awl, hint;
    read_recipe(argc, argv, &e, &ar, &aw, &al, &awl, &hint);
    PmImage *fin = enhance_stack(img, noise, &e, ar, aw, al, awl, hint);
    pm_image_free(noise);
    int r = fin ? write_final(fin, png, tiff, msg, sizeof msg) : 1;
    if (!png && !tiff) fprintf(stderr, _("(sin --png ni --tiff: no se guardó nada)\n"));
    pm_image_free(fin);
    pm_image_free(img);
    return r;
}

static int cmd_stack(int argc, char **argv, const char *path)
{
    Settings st;
    settings_load(&st);
    PgParams p = st.p;
    const char *out_fits = NULL, *out_tiff = NULL, *out_png = NULL, *planet = NULL, *tags = NULL;
    int cfa = -1;
    /* --target primero: pone los parámetros de fábrica del objetivo; las demás opciones los cambian. */
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--target")) pg_params_for_target(argv[i + 1], &p);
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
        else if (!strcmp(a, "--target") && b) i++;
        else if (!strcmp(a, "--surface")) p.mode = PG_MODE_SURFACE;
        else if (!strcmp(a, "--ap") && b) { p.ap_size = atoi(b); p.mode = PG_MODE_SURFACE; i++; }
        else if (!strcmp(a, "--min-bright") && b) { p.ap_min_bright = atof(b); i++; }
        else if (!strcmp(a, "--mono")) p.mono = 1;
        else if (!strcmp(a, "--dust")) p.dust = 1;
        else if (!strcmp(a, "--no-dust")) p.dust = 0;
        else if (!strcmp(a, "--interp") && b) { p.interp = !strcasecmp(b, "bilinear") ? PG_INTERP_BILINEAR : PG_INTERP_LANCZOS; i++; }
        else if (!strcmp(a, "--drizzle") && b) { p.drizzle = atof(b); i++; }
        else if (!strcmp(a, "--drop") && b) { p.drop = atof(b); i++; }
        else if (!strcmp(a, "--first") && b) { p.first = atoi(b) - 1; i++; }
        else if (!strcmp(a, "--last") && b) { p.last = atoi(b) - 1; i++; }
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
    PgSurface surf;
    memset(&surf, 0, sizeof surf);
    int roi = p.mode == PG_MODE_SURFACE ? pg_surface_analyze(v, &p, fi, &surf, progress, NULL, msg, sizeof msg)
                                        : pg_analyze(v, &p, fi, progress, NULL, msg, sizeof msg);
    if (roi < 0) { fprintf(stderr, "planetographia: %s\n", msg); pg_video_close(v); free(fi); return 1; }
    int used = pg_select(&p, fi, n), empty = 0, edge = 0;
    for (int i = 0; i < n; i++) { if (fi[i].flags & PG_F_EMPTY) empty++; else if (fi[i].flags & PG_F_EDGE) edge++; }
    if (p.mode == PG_MODE_SURFACE) {
        int flat = 0;
        for (int t = 0; t < surf.nt; t++) flat += surf.flat[t];
        fprintf(stderr, _("%d cuadros, %d vacíos; superficie: %d celdas de %d px (%d sin detalle), cada una con el mejor %.0f %%\n"),
                n, empty, surf.nt, surf.ap, flat, p.by_count ? 100.0 * p.keep_n / n : p.keep_pct);
    } else
        fprintf(stderr, _("%d cuadros, %d sin planeta, %d en el borde; se apilan %d (ventana de %d px)\n"), n, empty, edge, used, roi);
    PmImage *res = NULL, *noise = NULL;
    int sr = p.mode == PG_MODE_SURFACE ? pg_surface_stack(v, &p, fi, &surf, &res, &noise, progress, NULL, msg, sizeof msg)
                                       : pg_stack_noise(v, &p, roi, fi, &res, &noise, progress, NULL, msg, sizeof msg);
    pg_surface_free(&surf);
    if (sr || !res) {
        fprintf(stderr, "planetographia: %s\n", msg);
        pg_video_close(v);
        free(fi);
        return 1;
    }
    double fbits, bits = pg_stack_bits(res, noise, used, &fbits);
    if (bits > 0)
        fprintf(stderr, _("rango dinámico útil: %.1f bits (un cuadro solo, %.1f): guardar en FITS o TIFF de 16 bits para no perderlo\n"),
                bits, fbits);
    double rs = resample_arg(argc, argv);
    if (rs > 0 && rs != 1) resample_pair(&res, &noise, rs);
    g_upscale = (p.drizzle > 1.01 ? p.drizzle : 1) * (rs > 0 ? rs : 1);
    PgCard c;
    pg_card_init(&c);
    c.upscale = g_upscale;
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
    c.scale = pg_plate_scale(st.pixel_um, st.focal_mm * st.barlow) / g_upscale;
    int r = 0;
    if (out_fits && pg_write_fits(out_fits, res, &c, msg, sizeof msg)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--noise") && noise && pg_write_fits(argv[i + 1], noise, NULL, msg, sizeof msg)) r = 1;
    PgEnhance e;
    int ar, aw, al, awl, hint;
    if (read_recipe(argc, argv, &e, &ar, &aw, &al, &awl, &hint)) {
        /* Con receta, el PNG y el TIFF son la imagen final; el FITS sigue siendo el apilado. */
        PmImage *fin = enhance_stack(res, noise, &e, ar, aw, al, awl, hint);
        if (fin) { if (write_final(fin, out_png, out_tiff, msg, sizeof msg)) r = 1; pm_image_free(fin); }
        pg_enhance_to_text(&e, c.recipe, sizeof c.recipe);
    } else {
        if (out_tiff && pg_write_tiff16(out_tiff, res, 0, msg, sizeof msg)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
        if (out_png && imgio_write_png(out_png, res, 0, 0, 1.0, msg, sizeof msg)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
    }
    if (planet) {
        if (pg_card_create(&c, res, msg, sizeof msg)) { fprintf(stderr, "planetographia: %s\n", msg); r = 1; }
        else {
            char tp[1200];
            pg_card_path(&c, "thumb.png", tp, sizeof tp);
            imgio_write_thumb(tp, res, 64);
            if (c.recipe[0]) {
                PgEnhance he;
                pg_enhance_default(&he);
                pg_enhance_from_text(&he, c.recipe);
                char key[200];
                pg_habit_key(c.camera, c.instrument, key, sizeof key);
                pg_habit_add(key, c.id, &he);
            }
            printf(_("ficha %s\n"), c.dir);
        }
    }
    if (!out_fits && !out_tiff && !out_png && !planet) fprintf(stderr, _("(sin -o, --tiff, --png ni --card: no se guardó nada)\n"));
    if (planet && noise) {
        char np_[1200];
        pg_card_path(&c, "noise.fits", np_, sizeof np_);
        pg_write_fits(np_, noise, NULL, msg, sizeof msg);
    }
    pm_image_free(noise);
    pm_image_free(res);
    pg_video_close(v);
    free(fi);
    return r;
}

int pg_cli_run(int argc, char **argv)
{
    g_argc = argc;
    g_argv = argv;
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
        if (!strcmp(argv[i], "--enhance")) {
            if (i + 1 >= argc) { usage(); return 2; }
            return cmd_enhance(argc, argv, argv[i + 1]);
        }
        if (!strcmp(argv[i], "--stack")) {
            if (i + 1 >= argc) { usage(); return 2; }
            return cmd_stack(argc, argv, argv[i + 1]);
        }
    }
    usage();
    return 2;
}
