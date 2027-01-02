/* Planetographia — ventana principal.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior.
 *
 * Izquierda: las fichas de los apilados guardados y los cuadros del video ordenados por calidad.
 * Centro: el video (con la ventana de recorte y el centroide encima) o el resultado; abajo, el
 * reproductor y el gráfico de la calidad de cada cuadro (o ordenada, o la deriva del planeta).
 * Derecha: las etapas, en pestañas: Video, Calidad, Apilado, Escala y Ficha.
 */
#include "app.h"
#include "cli.h"
#include "imgio.h"
#include "version.h"
#include "splash.h"
#include "splash_img.h"
#include "app_icon.h"
#include "i18n.h"
#include "sculptor_icons.h"
#include "pg_icons.h"
#include "../core/fits.h"
#include "../core/load.h"
#include "../core/habits.h"

#include <gdk/gdkkeysyms.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include "../core/sas_compat.h"

enum { CARD_PIX, CARD_TEXT, CARD_DIR, CARD_N };
enum { FR_TEXT, FR_INDEX, FR_N };

static const char *MONTHS[] = { N_("ene"), N_("feb"), N_("mar"), N_("abr"), N_("may"), N_("jun"),
                                N_("jul"), N_("ago"), N_("sep"), N_("oct"), N_("nov"), N_("dic") };

static void load_frame(App *a, int i);
static void set_view(App *a, int view);
static void refresh_labels(App *a);
static void reselect(App *a);
static void stop_play(App *a);
static void final_changed(App *a, int now);
static void new_result_hint(App *a);
static void enh_to_ui(App *a);

/* ---------- utilidades ---------- */

static void status(App *a, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void status(App *a, const char *fmt, ...)
{
    char s[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s, sizeof s, fmt, ap);
    va_end(ap);
    gtk_statusbar_pop(GTK_STATUSBAR(a->statusbar), 0);
    gtk_statusbar_push(GTK_STATUSBAR(a->statusbar), 0, s);
}

static void pump(void)
{
    while (gtk_events_pending()) gtk_main_iteration_do(FALSE);
}

static const char *base_name(const char *p)
{
    const char *s = sas_last_sep(p);
    return s ? s + 1 : p;
}

static void spin_set(GtkWidget *w, double v) { gtk_spin_button_set_value(GTK_SPIN_BUTTON(w), v); }
static double spin_get(GtkWidget *w) { return gtk_spin_button_get_value(GTK_SPIN_BUTTON(w)); }
static int toggle_get(GtkWidget *w) { return gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w)); }

static void fmt_date(double jd, char *out, size_t n)
{
    char iso[40];
    pg_jd_iso(jd, iso, sizeof iso);
    if (!iso[0]) { snprintf(out, n, "%s", _("sin fecha")); return; }
    int y, mo, d, h, mi;
    sscanf(iso, "%d-%d-%dT%d:%d", &y, &mo, &d, &h, &mi);
    snprintf(out, n, "%02d %s %04d %02d:%02d", d, _(MONTHS[(mo - 1) % 12]), y, h, mi);
}

/* ---------- tema ---------- */

void app_apply_theme(App *a)
{
    char **files = g_new0(char *, a->n_rc_default + 3);
    int k = 0;
    for (int i = 0; i < a->n_rc_default; i++) files[k++] = g_strdup(a->rc_default[i]);
    if (a->st.classic_theme) files[k++] = g_build_filename(app_datadir(), "themes", "classic.gtkrc", NULL);
    if (a->st.night) files[k++] = g_build_filename(app_datadir(), "themes", "night.gtkrc", NULL);
    gtk_rc_set_default_files(files);
    gtk_rc_reparse_all_for_settings(gtk_settings_get_default(), TRUE);
    gtk_rc_reset_styles(gtk_settings_get_default());
    g_strfreev(files);
    a->shown_dirty = 1;
    if (a->toolbar) sculptor_toolbar_apply(a->toolbar, a->st.night);
    if (a->area) gtk_widget_queue_draw(a->area);
    if (a->graph) gtk_widget_queue_draw(a->graph);
}

/* ---------- ocupado: avance y cancelación ---------- */

static int on_progress(int k, int n, const char *what, void *d)
{
    App *a = d;
    static gint64 last;
    gint64 now = g_get_monotonic_time();
    if (now - last > 80000 || k >= n) {
        last = now;
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(a->progress), n ? (double)k / n : 1);
        char t[160];
        snprintf(t, sizeof t, "%s… %d/%d", what, k, n);
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(a->progress), t);
        pump();
    }
    return a->cancel;
}

static void set_busy(App *a, int on)
{
    a->busy = on;
    a->cancel = 0;
    gtk_widget_set_visible(a->progress, on);
    gtk_widget_set_visible(a->cancel_btn, on);
    gtk_action_group_set_sensitive(a->actions, !on);
    gtk_widget_set_sensitive(a->right_nb, !on);
    gtk_widget_set_sensitive(a->left_nb, !on);
    if (on) gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(a->progress), 0);
    pump();
}

static void on_cancel(GtkWidget *w, App *a) { (void)w; a->cancel = 1; }

/* ---------- parámetros ---------- */

static void read_params(App *a)
{
    PgParams *p = &a->st.p;
    p->roi = (int)spin_get(a->roi_spin);
    p->track = toggle_get(a->track_check);
    p->thresh = spin_get(a->thresh_spin) / 100.0;
    p->quality = (PgQuality)gtk_combo_box_get_active(GTK_COMBO_BOX(a->quality_combo));
    p->blur = spin_get(a->blur_spin);
    p->by_count = toggle_get(a->count_radio);
    p->keep_pct = spin_get(a->pct_spin);
    p->keep_n = (int)spin_get(a->count_spin);
    p->min_q = spin_get(a->minq_spin) / 100.0;
    p->align = (PgAlign)gtk_combo_box_get_active(GTK_COMBO_BOX(a->align_combo));
    p->ref = (PgRef)gtk_combo_box_get_active(GTK_COMBO_BOX(a->ref_combo));
    p->ref_n = (int)spin_get(a->refn_spin);
    p->weight = toggle_get(a->weight_check);
    p->mode = gtk_combo_box_get_active(GTK_COMBO_BOX(a->mode_combo)) == 1 ? PG_MODE_SURFACE : PG_MODE_DISC;
    p->ap_size = (int)spin_get(a->ap_spin);
    p->mono = toggle_get(a->mono_check);
    p->dust = toggle_get(a->dust_check);
    p->interp = gtk_combo_box_get_active(GTK_COMBO_BOX(a->interp_combo)) == 1 ? PG_INTERP_BILINEAR : PG_INTERP_LANCZOS;
    static const double ZF[] = { 1, 1.5, 2, 3 };
    int dzi = gtk_combo_box_get_active(GTK_COMBO_BOX(a->drizzle_combo)), rsi = gtk_combo_box_get_active(GTK_COMBO_BOX(a->resample_combo));
    p->drizzle = ZF[dzi < 0 || dzi > 3 ? 0 : dzi];
    a->st.resample = ZF[rsi < 0 || rsi > 3 ? 0 : rsi];
    if (a->video) {
        p->first = (int)spin_get(a->first_spin) - 1;
        p->last = (int)spin_get(a->last_spin) - 1;
    }
    if (a->ref >= 0) { p->ref = PG_REF_FRAME; p->ref_frame = a->ref; }
    a->st.aperture_mm = spin_get(a->aperture_spin);
    a->st.pixel_um = spin_get(a->pixel_spin);
    a->st.focal_mm = spin_get(a->focal_spin);
    a->st.barlow = spin_get(a->barlow_spin);
}

static void params_to_ui(App *a)
{
    a->filling++;
    const PgParams *p = &a->st.p;
    spin_set(a->roi_spin, p->roi);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->track_check), p->track);
    spin_set(a->thresh_spin, p->thresh * 100);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->quality_combo), p->quality);
    spin_set(a->blur_spin, p->blur);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(p->by_count ? a->count_radio : a->pct_radio), TRUE);
    spin_set(a->pct_spin, p->keep_pct);
    spin_set(a->count_spin, p->keep_n);
    spin_set(a->minq_spin, p->min_q * 100);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->align_combo), p->align);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->ref_combo), p->ref == PG_REF_FRAME ? PG_REF_BEST_N : p->ref);
    spin_set(a->refn_spin, p->ref_n);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->weight_check), p->weight);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->mode_combo), p->mode == PG_MODE_SURFACE);
    spin_set(a->ap_spin, p->ap_size);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->mono_check), p->mono);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->dust_check), p->dust);
    gtk_widget_set_sensitive(a->ap_spin, p->mode == PG_MODE_SURFACE);
    int tk = 0;
    for (int k = 0; k < pg_planet_count(); k++) if (!strcmp(PG_PLANETS[k], a->st.target)) tk = k;
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->target_combo), a->st.target[0] ? tk : pg_planet_count() - 1);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->interp_combo), p->interp == PG_INTERP_BILINEAR ? 1 : 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->drizzle_combo), p->drizzle >= 2.5 ? 3 : p->drizzle >= 1.75 ? 2 : p->drizzle > 1.01 ? 1 : 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->resample_combo),
                             a->st.resample >= 2.5 ? 3 : a->st.resample >= 1.75 ? 2 : a->st.resample > 1.01 ? 1 : 0);
    spin_set(a->aperture_spin, a->st.aperture_mm);
    spin_set(a->pixel_spin, a->st.pixel_um);
    spin_set(a->focal_spin, a->st.focal_mm);
    spin_set(a->barlow_spin, a->st.barlow);
    a->filling--;
}

/* Cambió algo que mide la calidad: el análisis ya no vale. */
static void on_analysis_param(GtkWidget *w, App *a)
{
    (void)w;
    if (a->filling) return;
    read_params(a);
    if (a->analysed) {
        a->analysed = 0;
        for (int i = 0; i < a->nframes; i++) a->fi[i].flags &= PG_F_USER;
        gtk_list_store_clear(a->frames);
        status(a, _("Los parámetros de la calidad cambiaron: hay que volver a medir (A)."));
    }
    refresh_labels(a);
    gtk_widget_queue_draw(a->graph);
    gtk_widget_queue_draw(a->area);
}

/* Cambió la selección: se recalcula al instante. */
static void on_select_param(GtkWidget *w, App *a)
{
    (void)w;
    if (a->filling) return;
    read_params(a);
    gtk_widget_set_sensitive(a->pct_spin, !a->st.p.by_count);
    gtk_widget_set_sensitive(a->count_spin, a->st.p.by_count);
    gtk_widget_set_sensitive(a->refn_spin, a->st.p.ref == PG_REF_BEST_N && a->ref < 0);
    reselect(a);
}

static void on_scale_param(GtkWidget *w, App *a)
{
    (void)w;
    if (a->filling) return;
    read_params(a);
    refresh_labels(a);
    new_result_hint(a);
    final_changed(a, 0);
}

/* ---------- etiquetas ---------- */

static void refresh_labels(App *a)
{
    char s[1024];
    /* Video */
    if (a->video) {
        char d[256], iso[40];
        pg_video_describe(a->video, d, sizeof d);
        pg_jd_iso(pg_video_start_jd(a->video), iso, sizeof iso);
        GString *g = g_string_new("");
        char *e = g_markup_escape_text(base_name(pg_video_path(a->video)), -1);
        g_string_append_printf(g, "<b>%s</b>\n%s", e, d);
        g_free(e);
        if (pg_video_fps(a->video) > 0)
            g_string_append_printf(g, _("\n%.1f cuadros/s, %.1f s"), pg_video_fps(a->video),
                                   pg_video_frames(a->video) / pg_video_fps(a->video));
        if (iso[0]) g_string_append_printf(g, _("\ninicio %s UTC"), iso);
        const char *cam = pg_video_instrument(a->video), *tel = pg_video_telescope(a->video);
        if (cam[0] || tel[0]) {
            e = g_markup_escape_text(cam[0] ? cam : tel, -1);
            g_string_append_printf(g, "\n%s", e);
            g_free(e);
        }
        gtk_label_set_markup(GTK_LABEL(a->video_label), g->str);
        g_string_free(g, TRUE);
    } else gtk_label_set_markup(GTK_LABEL(a->video_label), _("<i>Sin video. Abrir con Ctrl+O.</i>"));
    /* Calidad */
    if (a->analysed) {
        int empty = 0, edge = 0, user = 0;
        for (int i = 0; i < a->nframes; i++) {
            if (a->fi[i].flags & PG_F_EMPTY) empty++;
            else if (a->fi[i].flags & PG_F_EDGE) edge++;
            if (a->fi[i].flags & PG_F_USER) user++;
        }
        snprintf(s, sizeof s, _("Medidos %d cuadros con ventana de %d px.\nSin planeta: %d · en el borde: %d · descartados a mano: %d"),
                 a->nframes, a->roi, empty, edge, user);
    } else snprintf(s, sizeof s, "%s", a->video ? _("Sin medir todavía (A).") : "");
    gtk_label_set_text(GTK_LABEL(a->analyze_label), s);
    /* Apilado */
    if (a->analysed) {
        int used = 0, bad = 0;
        double pk = 0, qmin = 1;
        for (int i = 0; i < a->nframes; i++)
            if (a->fi[i].flags & PG_F_USED) {
                used++;
                pk += a->fi[i].peak;
                if (a->fi[i].qn < qmin) qmin = a->fi[i].qn;
                if (a->fi[i].flags & PG_F_BADALIGN) bad++;
            }
        int n = snprintf(s, sizeof s, _("Entran %d cuadros (calidad ≥ %.2f)."), used, used ? qmin : 0);
        if (a->ref >= 0) n += snprintf(s + n, sizeof s - (size_t)n, _("\nReferencia: el cuadro %d."), a->ref + 1);
        if (a->result && a->have_card == 0 && used && pk > 0)
            n += snprintf(s + n, sizeof s - (size_t)n, _("\nAlineado: pico/lóbulo medio %.0f (más de 8 es firme); %d dudosos."), pk / used, bad);
        double fb, bits = a->result && a->noise ? pg_stack_bits(a->result, a->noise, used, &fb) : -1;
        if (bits > 0 && fb > 0 && n < (int)sizeof s)
            snprintf(s + n, sizeof s - (size_t)n, _("\nRango dinámico útil: %.1f bits (un cuadro solo, %.1f)."), bits, fb);
    } else s[0] = 0;
    gtk_label_set_text(GTK_LABEL(a->stack_label), s);
    /* Escala */
    double sc = pg_plate_scale(a->st.pixel_um, a->st.focal_mm * a->st.barlow);
    int n = snprintf(s, sizeof s, _("Teórica: %.3f″/px (focal efectiva %.0f mm)"), sc, a->st.focal_mm * a->st.barlow);
    if (sc > 0) n += snprintf(s + n, sizeof s - (size_t)n, _("\nMuestreo: %.1f px por segundo de arco"), 1 / sc);
    gtk_label_set_text(GTK_LABEL(a->scale_label), s);
    gtk_widget_set_sensitive(a->cfa_combo, a->video && pg_video_cfa(a->video) != PG_CFA_RGB);
    gtk_widget_set_sensitive(a->debayer_check, a->video && pg_video_cfa(a->video) != PG_CFA_RGB &&
                                                  pg_video_cfa(a->video) != PG_CFA_MONO);
}

/* ---------- cuadros: lista por calidad ---------- */

typedef struct { int i; float q; } IQ;
static int cmp_iq(const void *x, const void *y)
{
    const IQ *p = x, *q = y;
    return p->q < q->q ? 1 : p->q > q->q ? -1 : p->i - q->i;
}

static void fill_frames(App *a)
{
    gtk_list_store_clear(a->frames);
    if (!a->analysed) return;
    IQ *v = malloc(sizeof(IQ) * (size_t)a->nframes);
    int m = 0;
    for (int i = 0; i < a->nframes; i++) {
        v[m].i = i;
        v[m].q = a->fi[i].flags & PG_F_EMPTY ? -1 : a->fi[i].qn;
        m++;
    }
    qsort(v, (size_t)m, sizeof(IQ), cmp_iq);
    GtkTreeIter it;
    for (int k = 0; k < m; k++) {
        const PgFrameInfo *f = &a->fi[v[k].i];
        char t[200];
        const char *mark = f->flags & PG_F_USER ? _("descartado") : f->flags & PG_F_EMPTY ? _("sin planeta")
                         : f->flags & PG_F_EDGE ? _("en el borde") : f->flags & PG_F_USED ? "✓" : "";
        if (f->flags & PG_F_EMPTY) snprintf(t, sizeof t, "<tt>%5d       </tt> %s", v[k].i + 1, mark);
        else snprintf(t, sizeof t, "<tt>%5d  %.3f</tt> %s%s", v[k].i + 1, f->qn,
                      v[k].i == a->ref ? "★ " : "", mark);
        gtk_list_store_append(a->frames, &it);
        gtk_list_store_set(a->frames, &it, FR_TEXT, t, FR_INDEX, v[k].i, -1);
    }
    free(v);
}

static void on_frame_row(GtkTreeView *tv, GtkTreePath *path, GtkTreeViewColumn *col, App *a)
{
    (void)col;
    GtkTreeIter it;
    GtkTreeModel *m = gtk_tree_view_get_model(tv);
    if (!gtk_tree_model_get_iter(m, &it, path)) return;
    int i;
    gtk_tree_model_get(m, &it, FR_INDEX, &i, -1);
    set_view(a, VIEW_VIDEO);
    load_frame(a, i);
}

static void reselect(App *a)
{
    if (!a->analysed) { refresh_labels(a); return; }
    pg_select(&a->st.p, a->fi, a->nframes);
    fill_frames(a);
    refresh_labels(a);
    gtk_widget_queue_draw(a->graph);
    gtk_widget_queue_draw(a->area);
}

/* ---------- el cuadro actual ---------- */

static void load_frame(App *a, int i)
{
    if (!a->video) return;
    if (i < 0) i = 0;
    if (i >= a->nframes) i = a->nframes - 1;
    char msg[512];
    PmImage *img = pg_video_read_image(a->video, i, msg, sizeof msg);
    if (!img) { status(a, _("Cuadro %d: %s"), i + 1, msg); return; }
    pm_image_free(a->frame);
    a->frame = img;
    a->cur = i;
    if (a->view == VIEW_VIDEO) a->shown_dirty = 1;
    a->filling++;
    gtk_range_set_value(GTK_RANGE(a->scale), i + 1);
    a->filling--;
    char t[200];
    snprintf(t, sizeof t, "%d / %d", i + 1, a->nframes);
    gtk_label_set_text(GTK_LABEL(a->frame_label), t);
    /* Información del cuadro abajo. */
    GString *g = g_string_new("");
    double jd = pg_video_frame_jd(a->video, i);
    if (jd == jd) {
        char iso[40];
        pg_jd_iso(jd, iso, sizeof iso);
        g_string_append_printf(g, _("Cuadro %d · %s UTC"), i + 1, iso + 11);
    } else g_string_append_printf(g, _("Cuadro %d"), i + 1);
    if (a->analysed) {
        const PgFrameInfo *f = &a->fi[i];
        if (f->flags & PG_F_EMPTY) g_string_append(g, _(" · sin planeta"));
        else {
            g_string_append_printf(g, _(" · calidad %.3f · centro (%.1f, %.1f) · diámetro %.0f px"), f->qn, f->cx + 1, f->cy + 1, f->diam);
            if (f->flags & PG_F_USED) g_string_append(g, _(" · entra"));
            if (f->flags & PG_F_EDGE) g_string_append(g, _(" · toca el borde"));
            if (f->flags & PG_F_USER) g_string_append(g, _(" · descartado a mano"));
            if (f->dx || f->dy) g_string_append_printf(g, _(" · alineado %+.2f %+.2f px"), f->dx, f->dy);
        }
    }
    if (i == a->ref) g_string_append(g, _(" · referencia"));
    gtk_label_set_text(GTK_LABEL(a->info_label), g->str);
    g_string_free(g, TRUE);
    gtk_widget_queue_draw(a->area);
    gtk_widget_queue_draw(a->graph);
}

/* ---------- vista central ---------- */

static PmImage *view_image(App *a)
{
    if (a->view != VIEW_RESULT) return a->frame;
    return a->final && !a->show_raw ? a->final : a->result;
}

static void rebuild_shown(App *a)
{
    if (a->shown) { g_object_unref(a->shown); a->shown = NULL; }
    a->shown_dirty = 0;
    PmImage *img = view_image(a);
    if (!img) return;
    double b, w;
    double gamma = spin_get(a->gamma_spin);
    if (a->view == VIEW_VIDEO && !toggle_get(a->auto_check) && a->video) { b = 0; w = pg_video_max(a->video); }
    else if (img == a->final) { b = 0; w = 1; gamma = 1; }   /* ya tiene los niveles de la receta */
    else imgio_auto_range(img, &b, &w);
    a->shown = imgio_to_pixbuf(img, b, w, gamma, a->st.night);
}

static void fit_view(App *a, int W, int H)
{
    PmImage *img = view_image(a);
    if (!img) return;
    double z = fmin((double)W / img->w, (double)H / img->h) * 0.96;
    /* En el resultado (chico) se agranda en pasos enteros, que se ven más limpios. */
    if (z > 1) z = floor(z);
    a->zoom = z;
    a->ox = img->w / 2.0 - W / 2.0 / z;
    a->oy = img->h / 2.0 - H / 2.0 / z;
}

static void img_to_screen(App *a, double x, double y, double *sx, double *sy)
{
    *sx = (x - a->ox) * a->zoom;
    *sy = (y - a->oy) * a->zoom;
}

static void screen_to_img(App *a, double sx, double sy, double *x, double *y)
{
    *x = sx / a->zoom + a->ox;
    *y = sy / a->zoom + a->oy;
}

static void ink(App *a, cairo_t *cr, double r, double g, double b, double al)
{
    if (a->st.night) cairo_set_source_rgba(cr, fmax(r, fmax(g, b)), 0, 0, al);
    else cairo_set_source_rgba(cr, r, g, b, al);
}

static void draw_text(cairo_t *cr, double x, double y, const char *s, double size)
{
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_move_to(cr, x, y);
    cairo_show_text(cr, s);
}

static gboolean on_expose(GtkWidget *w, GdkEventExpose *e, App *a)
{
    (void)e;
    GtkAllocation al;
    gtk_widget_get_allocation(w, &al);
    cairo_t *cr = gdk_cairo_create(gtk_widget_get_window(w));
    cairo_set_source_rgb(cr, a->st.night ? 0.05 : 0.08, a->st.night ? 0 : 0.08, a->st.night ? 0 : 0.1);
    cairo_paint(cr);
    PmImage *img = view_image(a);
    if (!img) {
        ink(a, cr, 0.6, 0.62, 0.68, 1);
        const char *m = a->view == VIEW_RESULT ? _("Todavía no hay resultado: medir la calidad (A) y apilar (Intro), o abrir una ficha.")
                                               : _("Abrir un video SER o AVI, o una secuencia de imágenes (Ctrl+O).");
        draw_text(cr, 20, 30, m, 13);
        cairo_destroy(cr);
        return TRUE;
    }
    if (a->shown_dirty || !a->shown) rebuild_shown(a);
    if (a->fit) fit_view(a, al.width, al.height);
    if (a->shown) {
        cairo_save(cr);
        cairo_scale(cr, a->zoom, a->zoom);
        gdk_cairo_set_source_pixbuf(cr, a->shown, -a->ox, -a->oy);
        cairo_pattern_set_filter(cairo_get_source(cr), a->zoom >= 2 ? CAIRO_FILTER_NEAREST : CAIRO_FILTER_GOOD);
        cairo_paint(cr);
        cairo_restore(cr);
    }
    char t[200];
    if (a->view == VIEW_VIDEO && a->video && a->analysed && a->surf.nt && a->st.p.mode == PG_MODE_SURFACE) {
        /* Superficie: los puntos de alineado con detalle, corridos con el cuadro. */
        const PgFrameInfo *f = &a->fi[a->cur];
        if (f->flags & PG_F_USER) ink(a, cr, 0.9, 0.2, 0.15, 0.7);
        else if (f->flags & PG_F_USED) ink(a, cr, 0.2, 0.8, 0.3, 0.7);
        else ink(a, cr, 0.4, 0.7, 1.0, 0.6);
        cairo_set_line_width(cr, 1);
        double h = a->surf.ap / 4.0 * a->zoom;
        for (int c = 0; c < a->surf.nc; c++) {
            if (a->surf.cflat[c]) continue;
            int x, y;
            pg_surface_ap(&a->surf, c, &x, &y);
            double sx, sy;
            img_to_screen(a, x + f->dx - a->surf.ox, y + f->dy - a->surf.oy, &sx, &sy);
            cairo_rectangle(cr, sx - h, sy - h, 2 * h, 2 * h);
        }
        cairo_stroke(cr);
        if (f->flags & PG_F_USER) { ink(a, cr, 0.95, 0.25, 0.2, 1); draw_text(cr, 12, al.height - 14, _("DESCARTADO"), 15); }
        snprintf(t, sizeof t, _("cuadro %d de %d"), a->cur + 1, a->nframes);
    } else if (a->view == VIEW_VIDEO && a->video) {
        /* La ventana de recorte y el centroide. */
        const PgFrameInfo *f = a->analysed ? &a->fi[a->cur] : NULL;
        double cx = NAN, cy = NAN;
        if (f && !(f->flags & PG_F_EMPTY)) { cx = f->cx + f->dx; cy = f->cy + f->dy; }
        else if (!a->st.p.track) { cx = a->st.p.roi_x; cy = a->st.p.roi_y; }
        if (cx == cx) {
            int roi = a->analysed ? a->roi : (a->st.p.roi > 0 ? a->st.p.roi : 0);
            double sx, sy;
            img_to_screen(a, cx, cy, &sx, &sy);
            if (f && f->flags & (PG_F_USER | PG_F_EDGE)) ink(a, cr, 0.9, 0.2, 0.15, 0.9);
            else if (f && f->flags & PG_F_USED) ink(a, cr, 0.2, 0.8, 0.3, 0.9);
            else ink(a, cr, 0.75, 0.75, 0.8, 0.8);
            cairo_set_line_width(cr, 1.2);
            if (roi > 0) {
                double h = roi / 2.0 * a->zoom;
                cairo_rectangle(cr, sx - h, sy - h, 2 * h, 2 * h);
                cairo_stroke(cr);
            }
            cairo_move_to(cr, sx - 6, sy); cairo_line_to(cr, sx + 6, sy);
            cairo_move_to(cr, sx, sy - 6); cairo_line_to(cr, sx, sy + 6);
            cairo_stroke(cr);
        }
        if (f && (f->flags & PG_F_USER)) {
            ink(a, cr, 0.95, 0.25, 0.2, 1);
            draw_text(cr, 12, al.height - 14, _("DESCARTADO"), 15);
        }
        if (a->cur == a->ref) {
            ink(a, cr, 0.95, 0.5, 0.1, 1);
            draw_text(cr, al.width - 140, al.height - 14, _("REFERENCIA"), 15);
        }
        snprintf(t, sizeof t, _("cuadro %d de %d"), a->cur + 1, a->nframes);
    } else if (a->view == VIEW_RESULT) {
        if (a->final && a->show_raw) snprintf(t, sizeof t, "%s", _("apilado sin realce (D vuelve al realce)"));
        else if (a->have_card) snprintf(t, sizeof t, "%s · %s", _(a->card.planet), a->card.id);
        else snprintf(t, sizeof t, _("resultado: %d de %d cuadros"), a->card.frames_used, a->card.frames_total);
    } else t[0] = 0;
    ink(a, cr, 0.85, 0.85, 0.9, 0.9);
    draw_text(cr, 12, 20, t, 12);
    snprintf(t, sizeof t, "×%.2g", a->zoom);
    draw_text(cr, al.width - 50, 20, t, 11);
    cairo_destroy(cr);
    return TRUE;
}

static void zoom_at(App *a, double f, double sx, double sy)
{
    if (!view_image(a)) return;
    double x, y;
    screen_to_img(a, sx, sy, &x, &y);
    a->zoom = fmin(fmax(a->zoom * f, 0.05), 40);
    a->ox = x - sx / a->zoom;
    a->oy = y - sy / a->zoom;
    a->fit = 0;
    gtk_widget_queue_draw(a->area);
}

static gboolean on_scroll(GtkWidget *w, GdkEventScroll *e, App *a)
{
    (void)w;
    if (e->direction == GDK_SCROLL_UP) zoom_at(a, 1.25, e->x, e->y);
    else if (e->direction == GDK_SCROLL_DOWN) zoom_at(a, 0.8, e->x, e->y);
    return TRUE;
}

static gboolean on_press(GtkWidget *w, GdkEventButton *e, App *a)
{
    gtk_widget_grab_focus(w);
    if (e->button == 1 && e->type == GDK_BUTTON_PRESS) {
        /* Con la ventana fija, el clic pone su centro. */
        if (a->view == VIEW_VIDEO && a->video && !a->st.p.track && (e->state & GDK_SHIFT_MASK)) {
            double x, y;
            screen_to_img(a, e->x, e->y, &x, &y);
            a->st.p.roi_x = (int)x;
            a->st.p.roi_y = (int)y;
            on_analysis_param(NULL, a);
            return TRUE;
        }
        a->dragging = TRUE;
        a->drag_x = e->x;
        a->drag_y = e->y;
        a->drag_ox = a->ox;
        a->drag_oy = a->oy;
    }
    return TRUE;
}

static gboolean on_motion(GtkWidget *w, GdkEventMotion *e, App *a)
{
    (void)w;
    int x, y;
    GdkModifierType st;
    gdk_window_get_pointer(e->window, &x, &y, &st);
    if (a->dragging && (st & GDK_BUTTON1_MASK)) {
        a->ox = a->drag_ox - (x - a->drag_x) / a->zoom;
        a->oy = a->drag_oy - (y - a->drag_y) / a->zoom;
        a->fit = 0;
        gtk_widget_queue_draw(a->area);
    }
    PmImage *img = view_image(a);
    if (img) {
        double ix, iy;
        screen_to_img(a, x, y, &ix, &iy);
        int px = (int)floor(ix), py = (int)floor(iy);
        if (px >= 0 && py >= 0 && px < img->w && py < img->h) {
            char t[160];
            size_t k = (size_t)py * img->w + px;
            if (img->nchan >= 3)
                snprintf(t, sizeof t, "x %d  y %d   R %.1f  G %.1f  B %.1f", px + 1, py + 1, img->data[k],
                         img->data[(size_t)img->w * img->h + k], img->data[2 * (size_t)img->w * img->h + k]);
            else snprintf(t, sizeof t, "x %d  y %d   %.1f", px + 1, py + 1, img->data[k]);
            gtk_label_set_text(GTK_LABEL(a->mode_label), t);
        }
    }
    return TRUE;
}

static gboolean on_release(GtkWidget *w, GdkEventButton *e, App *a)
{
    (void)w; (void)e;
    a->dragging = FALSE;
    return TRUE;
}

static void set_view(App *a, int view)
{
    if (a->view != view) {
        a->view = view;
        a->shown_dirty = 1;
        a->fit = 1;
    }
    GtkAction *ac = gtk_action_group_get_action(a->actions, view == VIEW_RESULT ? "ViewResult" : "ViewVideo");
    a->filling++;
    gtk_toggle_action_set_active(GTK_TOGGLE_ACTION(ac), TRUE);
    a->filling--;
    gtk_widget_queue_draw(a->area);
}

/* ---------- gráfico ---------- */

static int graph_margin = 34;

static int graph_frame_at(App *a, double x, int W)
{
    int n = a->nframes;
    if (n <= 0) return -1;
    double t = (x - graph_margin) / (W - graph_margin - 8);
    int k = (int)floor(t * n);
    return k < 0 ? 0 : k >= n ? n - 1 : k;
}

static gboolean on_graph_expose(GtkWidget *w, GdkEventExpose *e, App *a)
{
    (void)e;
    GtkAllocation al;
    gtk_widget_get_allocation(w, &al);
    int W = al.width, H = al.height, L = graph_margin, R = 8, T = 8, B = 16;
    cairo_t *cr = gdk_cairo_create(gtk_widget_get_window(w));
    cairo_set_source_rgb(cr, a->st.night ? 0.04 : 0.12, a->st.night ? 0 : 0.12, a->st.night ? 0 : 0.14);
    cairo_paint(cr);
    int n = a->nframes;
    double gw = W - L - R, gh = H - T - B;
    ink(a, cr, 0.4, 0.42, 0.48, 1);
    cairo_set_line_width(cr, 1);
    cairo_rectangle(cr, L + 0.5, T + 0.5, gw, gh);
    cairo_stroke(cr);
    if (!a->analysed || n <= 0) {
        ink(a, cr, 0.6, 0.62, 0.68, 1);
        draw_text(cr, L + 10, T + gh / 2 + 4, a->video ? _("Medir la calidad (A) para ver el gráfico.") : "", 11);
        cairo_destroy(cr);
        return TRUE;
    }
    int mode = a->st.graph;
    ink(a, cr, 0.7, 0.72, 0.78, 1);
    if (mode == GRAPH_DRIFT) {
        /* Deriva: x e y del centro del planeta (más el alineado fino) respecto de su promedio. */
        double mx = 0, my = 0, m = 0, amp = 1;
        for (int i = 0; i < n; i++)
            if (!(a->fi[i].flags & PG_F_EMPTY)) { mx += a->fi[i].cx + a->fi[i].dx; my += a->fi[i].cy + a->fi[i].dy; m++; }
        if (m) { mx /= m; my /= m; }
        for (int i = 0; i < n; i++)
            if (!(a->fi[i].flags & PG_F_EMPTY)) {
                amp = fmax(amp, fabs(a->fi[i].cx + a->fi[i].dx - mx));
                amp = fmax(amp, fabs(a->fi[i].cy + a->fi[i].dy - my));
            }
        char t[64];
        snprintf(t, sizeof t, "±%.0f", amp);
        draw_text(cr, 2, T + 10, t, 9);
        draw_text(cr, 2, H - 4, _("px"), 9);
        for (int c = 0; c < 2; c++) {
            if (c == 0) ink(a, cr, 0.3, 0.6, 1.0, 0.9); else ink(a, cr, 1.0, 0.6, 0.2, 0.9);
            int started = 0;
            for (int i = 0; i < n; i++) {
                if (a->fi[i].flags & PG_F_EMPTY) { started = 0; continue; }
                double v = c == 0 ? a->fi[i].cx + a->fi[i].dx - mx : a->fi[i].cy + a->fi[i].dy - my;
                double x = L + gw * (i + 0.5) / n, y = T + gh / 2 - v / amp * gh / 2 * 0.95;
                if (started) cairo_line_to(cr, x, y); else { cairo_move_to(cr, x, y); started = 1; }
            }
            cairo_set_line_width(cr, 1);
            cairo_stroke(cr);
        }
        ink(a, cr, 0.3, 0.6, 1.0, 1);
        draw_text(cr, L + 6, H - 3, "x", 10);
        ink(a, cr, 1.0, 0.6, 0.2, 1);
        draw_text(cr, L + 20, H - 3, "y", 10);
    } else if (mode == GRAPH_SORTED) {
        /* Calidad ordenada de mayor a menor, con la línea donde termina lo que entra. */
        float *q = malloc(sizeof(float) * (size_t)n);
        int m = 0, used = 0;
        for (int i = 0; i < n; i++) {
            if (!(a->fi[i].flags & PG_F_EMPTY)) q[m++] = a->fi[i].qn;
            if (a->fi[i].flags & PG_F_USED) used++;
        }
        IQ *v = malloc(sizeof(IQ) * (size_t)(m ? m : 1));
        for (int k = 0; k < m; k++) { v[k].i = k; v[k].q = q[k]; }
        qsort(v, (size_t)m, sizeof(IQ), cmp_iq);
        cairo_set_line_width(cr, 1.5);
        for (int k = 0; k < m; k++) {
            double x = L + gw * (k + 0.5) / m, y = T + gh * (1 - v[k].q);
            if (k < used) ink(a, cr, 0.3, 0.85, 0.4, 1); else ink(a, cr, 0.6, 0.6, 0.65, 1);
            if (k == 0 || k == used) cairo_move_to(cr, x, y);
            cairo_line_to(cr, x, y);
            if (k == used - 1 || k == m - 1) cairo_stroke(cr);
        }
        if (used && m) {
            double x = L + gw * used / (double)m;
            ink(a, cr, 0.95, 0.5, 0.1, 1);
            cairo_set_line_width(cr, 1);
            cairo_move_to(cr, x, T); cairo_line_to(cr, x, T + gh);
            cairo_stroke(cr);
            char t[80];
            snprintf(t, sizeof t, _("entran %d"), used);
            draw_text(cr, fmin(x + 4, W - 70), T + 12, t, 10);
        }
        ink(a, cr, 0.7, 0.72, 0.78, 1);
        draw_text(cr, 2, T + 10, "1.0", 9);
        draw_text(cr, 2, T + gh, "0", 9);
        free(q);
        free(v);
    } else {
        /* Calidad de cada cuadro en el orden del video. */
        double bw = gw / n;
        for (int i = 0; i < n; i++) {
            const PgFrameInfo *f = &a->fi[i];
            double x = L + gw * i / (double)n;
            if (f->flags & PG_F_EMPTY) {
                ink(a, cr, 0.8, 0.2, 0.2, 0.5);
                cairo_rectangle(cr, x, T + gh - 3, fmax(bw, 1), 3);
                cairo_fill(cr);
                continue;
            }
            if (f->flags & (PG_F_USER | PG_F_EDGE)) ink(a, cr, 0.9, 0.3, 0.25, 0.9);
            else if (f->flags & PG_F_USED) ink(a, cr, 0.3, 0.85, 0.4, 0.95);
            else ink(a, cr, 0.55, 0.57, 0.62, 0.8);
            double h = fmax(gh * f->qn, 1);
            cairo_rectangle(cr, x, T + gh - h, bw >= 3 ? bw - 1 : fmax(bw, 1), h);
            cairo_fill(cr);
        }
        ink(a, cr, 0.7, 0.72, 0.78, 1);
        draw_text(cr, 2, T + 10, "1.0", 9);
        draw_text(cr, 2, T + gh, "0", 9);
    }
    /* El cuadro actual y la referencia. */
    if (mode != GRAPH_SORTED) {
        double x = L + gw * (a->cur + 0.5) / n;
        ink(a, cr, 1, 1, 1, 0.8);
        cairo_set_line_width(cr, 1);
        cairo_move_to(cr, x, T); cairo_line_to(cr, x, T + gh);
        cairo_stroke(cr);
        if (a->ref >= 0) {
            x = L + gw * (a->ref + 0.5) / n;
            ink(a, cr, 0.95, 0.5, 0.1, 1);
            cairo_move_to(cr, x - 4, T); cairo_line_to(cr, x + 4, T); cairo_line_to(cr, x, T + 6); cairo_close_path(cr);
            cairo_fill(cr);
        }
    }
    cairo_destroy(cr);
    return TRUE;
}

static gboolean on_graph_press(GtkWidget *w, GdkEventButton *e, App *a)
{
    if (!a->analysed || e->button != 1) return TRUE;
    GtkAllocation al;
    gtk_widget_get_allocation(w, &al);
    if (a->st.graph == GRAPH_SORTED) {
        /* El cuadro que está en ese puesto. */
        IQ *v = malloc(sizeof(IQ) * (size_t)a->nframes);
        int m = 0;
        for (int i = 0; i < a->nframes; i++)
            if (!(a->fi[i].flags & PG_F_EMPTY)) { v[m].i = i; v[m].q = a->fi[i].qn; m++; }
        qsort(v, (size_t)m, sizeof(IQ), cmp_iq);
        double t = (e->x - graph_margin) / (al.width - graph_margin - 8);
        int k = (int)floor(t * m);
        if (m && k >= 0 && k < m) { set_view(a, VIEW_VIDEO); load_frame(a, v[k].i); }
        free(v);
    } else {
        set_view(a, VIEW_VIDEO);
        load_frame(a, graph_frame_at(a, e->x, al.width));
    }
    return TRUE;
}

static gboolean on_graph_motion(GtkWidget *w, GdkEventMotion *e, App *a)
{
    if (!(e->state & GDK_BUTTON1_MASK) || a->st.graph == GRAPH_SORTED || !a->analysed) return TRUE;
    GtkAllocation al;
    gtk_widget_get_allocation(w, &al);
    load_frame(a, graph_frame_at(a, e->x, al.width));
    return TRUE;
}

static void on_graph_mode(GtkComboBox *c, App *a)
{
    if (a->filling) return;
    a->st.graph = gtk_combo_box_get_active(c);
    gtk_widget_queue_draw(a->graph);
}

/* ---------- reproductor ---------- */

static gboolean play_tick(gpointer d)
{
    App *a = d;
    if (!a->video || a->cur >= a->nframes - 1) { stop_play(a); return FALSE; }
    load_frame(a, a->cur + 1);
    return TRUE;
}

static void stop_play(App *a)
{
    if (a->play_id) g_source_remove(a->play_id);
    a->play_id = 0;
    gtk_button_set_label(GTK_BUTTON(a->play_btn), "▶");
}

static void toggle_play(App *a)
{
    if (!a->video) return;
    if (a->play_id) { stop_play(a); return; }
    set_view(a, VIEW_VIDEO);
    if (a->cur >= a->nframes - 1) load_frame(a, 0);
    double fps = pg_video_fps(a->video);
    if (fps <= 0 || fps > 25) fps = 25;
    a->play_id = g_timeout_add((guint)(1000 / fps), play_tick, a);
    gtk_button_set_label(GTK_BUTTON(a->play_btn), "❚❚");
}

static void on_play(GtkWidget *w, App *a) { (void)w; toggle_play(a); }

static void on_scale_moved(GtkRange *r, App *a)
{
    if (a->filling) return;
    int i = (int)gtk_range_get_value(r) - 1;
    if (i != a->cur) { set_view(a, VIEW_VIDEO); load_frame(a, i); }
}

/* ---------- abrir ---------- */

static void card_defaults_from_video(App *a)
{
    PgCard *c = &a->card;
    pg_card_init(c);
    a->have_card = 0;
    snprintf(c->source, sizeof c->source, "%s", pg_video_path(a->video));
    snprintf(c->observer, sizeof c->observer, "%s", pg_video_observer(a->video)[0] ? pg_video_observer(a->video) : a->st.observer);
    snprintf(c->camera, sizeof c->camera, "%s", pg_video_instrument(a->video)[0] ? pg_video_instrument(a->video) : a->st.camera);
    snprintf(c->instrument, sizeof c->instrument, "%s", pg_video_telescope(a->video)[0] ? pg_video_telescope(a->video) : a->st.instrument);
    c->jd = pg_video_start_jd(a->video);
    /* El planeta, si el nombre del archivo lo dice (FireCapture: Jup_…, Sat_…). */
    static const char *K[][2] = { { "jup", "Júpiter" }, { "sat", "Saturno" }, { "mar", "Marte" }, { "ven", "Venus" },
                                  { "mer", "Mercurio" }, { "ura", "Urano" }, { "nep", "Neptuno" }, { "moon", "Luna" },
                                  { "luna", "Luna" }, { "sun", "Sol" }, { "sol", "Sol" } };
    const char *b = base_name(c->source);
    for (size_t k = 0; k < G_N_ELEMENTS(K); k++)
        if (!strncasecmp(b, K[k][0], strlen(K[k][0]))) { snprintf(c->planet, sizeof c->planet, "%s", K[k][1]); break; }
}

static void card_to_ui(App *a)
{
    const PgCard *c = &a->card;
    a->filling++;
    int k = 0;
    for (int i = 0; PG_PLANETS[i]; i++) if (!strcmp(PG_PLANETS[i], c->planet)) k = i;
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->planet_combo), k);
    spin_set(a->target_spin, 100 * pg_planet_brightness(c->planet));
    char iso[40], tags[400];
    pg_jd_iso(c->jd, iso, sizeof iso);
    gtk_entry_set_text(GTK_ENTRY(a->date_entry), iso);
    gtk_entry_set_text(GTK_ENTRY(a->instr_entry), c->instrument);
    gtk_entry_set_text(GTK_ENTRY(a->camera_entry), c->camera);
    gtk_entry_set_text(GTK_ENTRY(a->filter_entry2), c->filter);
    pg_card_tags_text(c, tags, sizeof tags);
    gtk_entry_set_text(GTK_ENTRY(a->tags_entry), tags);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->notes_view)), c->notes, -1);
    char s[600];
    if (a->have_card) {
        char *e = g_markup_escape_text(c->id, -1);
        snprintf(s, sizeof s, _("Ficha guardada: <b>%s</b>\n%d de %d cuadros, %d×%d px%s"), e, c->frames_used, c->frames_total,
                 c->width, c->height, c->scale > 0 ? "" : "");
        g_free(e);
    } else if (a->result) snprintf(s, sizeof s, "%s", _("El resultado todavía no está guardado como ficha (F)."));
    else s[0] = 0;
    gtk_label_set_markup(GTK_LABEL(a->card_label), s);
    a->filling--;
}

static void ui_to_card(App *a)
{
    PgCard *c = &a->card;
    int k = gtk_combo_box_get_active(GTK_COMBO_BOX(a->planet_combo));
    if (k >= 0 && k < pg_planet_count()) snprintf(c->planet, sizeof c->planet, "%s", PG_PLANETS[k]);
    double jd;
    if (pg_iso_jd(gtk_entry_get_text(GTK_ENTRY(a->date_entry)), &jd)) c->jd = jd;
    snprintf(c->instrument, sizeof c->instrument, "%s", gtk_entry_get_text(GTK_ENTRY(a->instr_entry)));
    snprintf(c->camera, sizeof c->camera, "%s", gtk_entry_get_text(GTK_ENTRY(a->camera_entry)));
    snprintf(c->filter, sizeof c->filter, "%s", gtk_entry_get_text(GTK_ENTRY(a->filter_entry2)));
    pg_card_set_tags(c, gtk_entry_get_text(GTK_ENTRY(a->tags_entry)));
    GtkTextBuffer *b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->notes_view));
    GtkTextIter s, e;
    gtk_text_buffer_get_bounds(b, &s, &e);
    char *t = gtk_text_buffer_get_text(b, &s, &e, FALSE);
    snprintf(c->notes, sizeof c->notes, "%s", t);
    g_free(t);
    snprintf(a->st.instrument, sizeof a->st.instrument, "%s", c->instrument);
    snprintf(a->st.camera, sizeof a->st.camera, "%s", c->camera);
}

static void open_video(App *a, const char *path)
{
    stop_play(a);
    char msg[512];
    PgVideo *v = pg_video_open(path, msg, sizeof msg);
    if (!v) { pg_message(a, GTK_MESSAGE_ERROR, _("No se pudo abrir %s:\n%s"), path, msg); return; }
    if (pg_video_frames(v) <= 0) { pg_message(a, GTK_MESSAGE_ERROR, "%s", msg); pg_video_close(v); return; }
    if (a->video) pg_video_close(a->video);
    a->video = v;
    free(a->fi);
    pg_surface_free(&a->surf);
    a->nframes = pg_video_frames(v);
    a->fi = calloc((size_t)a->nframes, sizeof *a->fi);
    a->analysed = 0;
    a->ref = -1;
    a->cur = 0;
    pm_image_free(a->result);
    a->result = NULL;
    a->measured_scale = 0;
    char *d = g_path_get_dirname(path);
    snprintf(a->st.last_dir, sizeof a->st.last_dir, "%s", d);
    g_free(d);
    a->filling++;
    gtk_range_set_range(GTK_RANGE(a->scale), 1, a->nframes > 1 ? a->nframes : 2);
    gtk_spin_button_set_range(GTK_SPIN_BUTTON(a->first_spin), 1, a->nframes);
    gtk_spin_button_set_range(GTK_SPIN_BUTTON(a->last_spin), 1, a->nframes);
    spin_set(a->first_spin, 1);
    spin_set(a->last_spin, a->nframes);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->cfa_combo), pg_video_cfa(v) == PG_CFA_RGB ? 0 : pg_video_cfa(v));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->debayer_check), pg_video_debayer(v));
    a->filling--;
    gtk_list_store_clear(a->frames);
    card_defaults_from_video(a);
    card_to_ui(a);
    a->fit = 1;
    set_view(a, VIEW_VIDEO);
    a->shown_dirty = 1;
    load_frame(a, 0);
    refresh_labels(a);
    char t[256];
    pg_video_describe(v, t, sizeof t);
    status(a, _("%s: %s. Medir la calidad con A."), base_name(path), t);
    char *title = g_strdup_printf("Sculptor Planetographia — %s", base_name(path));
    gtk_window_set_title(GTK_WINDOW(a->win), title);
    g_free(title);
}

static void act_open(GtkAction *x, App *a)
{
    (void)x;
    GtkWidget *d = gtk_file_chooser_dialog_new(_("Abrir un video o una secuencia"), GTK_WINDOW(a->win), GTK_FILE_CHOOSER_ACTION_OPEN,
                                               GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, GTK_STOCK_OPEN, GTK_RESPONSE_ACCEPT, NULL);
    if (a->st.last_dir[0]) gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(d), a->st.last_dir);
    GtkFileFilter *f = gtk_file_filter_new();
    gtk_file_filter_set_name(f, _("Videos y secuencias (SER, AVI, BMP, PNG, TIFF, FITS, lista .txt)"));
    const char *pat[] = { "*.ser", "*.SER", "*.avi", "*.AVI", "*.bmp", "*.BMP", "*.png", "*.PNG", "*.tif", "*.tiff", "*.TIF",
                          "*.fits", "*.fit", "*.fts", "*.FIT", "*.FITS", "*.jpg", "*.JPG", "*.txt", NULL };
    for (int i = 0; pat[i]; i++) gtk_file_filter_add_pattern(f, pat[i]);
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), f);
    GtkFileFilter *all = gtk_file_filter_new();
    gtk_file_filter_set_name(all, _("Todos los archivos"));
    gtk_file_filter_add_pattern(all, "*");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), all);
    GtkWidget *hint = gtk_label_new(_("Una imagen de una secuencia numerada (jup_0001.bmp…) abre toda la secuencia."));
    gtk_file_chooser_set_extra_widget(GTK_FILE_CHOOSER(d), hint);
    if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        char *p = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        gtk_widget_destroy(d);
        open_video(a, p);
        g_free(p);
        return;
    }
    gtk_widget_destroy(d);
}

static void on_cfa(GtkWidget *w, App *a)
{
    if (a->filling || !a->video) return;
    int k = gtk_combo_box_get_active(GTK_COMBO_BOX(a->cfa_combo));
    pg_video_set_cfa(a->video, (PgCfa)k);
    pg_video_set_debayer(a->video, toggle_get(a->debayer_check));
    on_analysis_param(w, a);
    load_frame(a, a->cur);
    a->shown_dirty = 1;
}


/* ---------- realce: wavelets, color y ajustes ---------- */

/* El telescopio de la pestaña Escala; la focal medida con el disco, si la hay. */
static PgOptics app_optics(App *a)
{
    /* Si el resultado está ampliado (drizzle, remuestreo), su píxel es más chico. */
    double up = a->upscale > 0 ? a->upscale : 1;
    PgOptics o = { a->st.aperture_mm, a->st.focal_mm * a->st.barlow, a->st.pixel_um / up, 0.55 };
    if (a->measured_scale > 0) o.focal_mm = 206.264806 * o.pixel_um / a->measured_scale;
    return o;
}

static const char *DOT[] = { "#2fa84f", "#e0a020", "#d83a2a" };

static void set_dot(GtkWidget *l, int level, const char *text)
{
    char m[200];
    snprintf(m, sizeof m, "<span foreground='%s'>●</span>%s", DOT[level < 0 ? 0 : level > 2 ? 2 : level], text ? text : "");
    gtk_label_set_markup(GTK_LABEL(l), m);
}

static void enh_from_ui(App *a)
{
    PgEnhance *e = &a->enh;
    for (int k = 0; k < PG_WL_LAYERS; k++) {
        e->gain[k] = gtk_range_get_value(GTK_RANGE(a->wl_scale[k]));
        e->denoise[k] = spin_get(a->wl_dn[k]);
    }
    e->wl_lum = toggle_get(a->wl_lum_check);
    e->wl.type = gtk_combo_box_get_active(GTK_COMBO_BOX(a->scheme_combo)) == 1 ? PG_WL_LINEAR : PG_WL_DYADIC;
    e->wl.first = spin_get(a->wl_first_spin);
    e->wl.step = spin_get(a->wl_step_spin);
    e->usm_radius = spin_get(a->usm_r_spin);
    e->usm_amount = spin_get(a->usm_a_spin);
    e->usm_threshold = spin_get(a->usm_t_spin) / 100;
    e->shift[0][0] = spin_get(a->sh_spin[0][0]);
    e->shift[0][1] = spin_get(a->sh_spin[0][1]);
    e->shift[2][0] = spin_get(a->sh_spin[1][0]);
    e->shift[2][1] = spin_get(a->sh_spin[1][1]);
    for (int c = 0; c < 3; c++) e->wb[c] = spin_get(a->wb_spin[c]);
    e->saturation = spin_get(a->sat_spin);
    e->black = spin_get(a->black_spin) / 100;
    e->white = spin_get(a->white_spin) / 100;
    e->gamma = spin_get(a->gamma2_spin);
    e->brightness = spin_get(a->bright_spin) / 100;
    e->contrast = spin_get(a->contrast_spin);
    e->rotate = spin_get(a->rot_spin);
    e->flip_h = toggle_get(a->fliph_check);
    e->flip_v = toggle_get(a->flipv_check);
}

static void enh_to_ui(App *a)
{
    const PgEnhance *e = &a->enh;
    a->filling++;
    for (int k = 0; k < PG_WL_LAYERS; k++) {
        gtk_range_set_value(GTK_RANGE(a->wl_scale[k]), e->gain[k]);
        spin_set(a->wl_dn[k], e->denoise[k]);
    }
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->wl_lum_check), e->wl_lum);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->scheme_combo), e->wl.type == PG_WL_LINEAR);
    spin_set(a->wl_first_spin, e->wl.first);
    spin_set(a->wl_step_spin, e->wl.step);
    spin_set(a->usm_r_spin, e->usm_radius);
    spin_set(a->usm_a_spin, e->usm_amount);
    spin_set(a->usm_t_spin, e->usm_threshold * 100);
    gtk_widget_set_sensitive(a->wl_first_spin, e->wl.type == PG_WL_LINEAR);
    gtk_widget_set_sensitive(a->wl_step_spin, e->wl.type == PG_WL_LINEAR);
    spin_set(a->sh_spin[0][0], e->shift[0][0]);
    spin_set(a->sh_spin[0][1], e->shift[0][1]);
    spin_set(a->sh_spin[1][0], e->shift[2][0]);
    spin_set(a->sh_spin[1][1], e->shift[2][1]);
    for (int c = 0; c < 3; c++) spin_set(a->wb_spin[c], e->wb[c]);
    spin_set(a->sat_spin, e->saturation);
    spin_set(a->black_spin, e->black * 100);
    spin_set(a->white_spin, e->white * 100);
    spin_set(a->gamma2_spin, e->gamma);
    spin_set(a->bright_spin, e->brightness * 100);
    spin_set(a->contrast_spin, e->contrast);
    spin_set(a->rot_spin, e->rotate);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->fliph_check), e->flip_h);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->flipv_check), e->flip_v);
    a->filling--;
}

/* La pista: qué sugiere y cómo viene la receta actual. */
static void refresh_hint(App *a)
{
    if (!a->result) {
        gtk_label_set_text(GTK_LABEL(a->hint_label), _("Primero hace falta un apilado."));
        gtk_label_set_text(GTK_LABEL(a->check_label), "");
        for (int k = 0; k < PG_WL_LAYERS; k++) set_dot(a->wl_dot[k], 0, NULL);
        return;
    }
    const PgCheck *c = &a->check;
    for (int k = 0; k < PG_WL_LAYERS; k++) {
        char t[80];
        snprintf(t, sizeof t, " %d · %g px", k + 1, pg_wl_layer_size(&a->enh.wl, k));
        set_dot(a->wl_dot[k], c->level[k], t);
    }
    GString *g = g_string_new("");
    if (a->have_hint) {
        const PgWaveletHint *h = &a->hint;
        if (h->have_optics) {
            g_string_append_printf(g, _("<b>Telescopio</b>: el detalle más fino posible mide %.1f px (%.2f″). "),
                                   h->cutoff_px, h->cutoff_arcsec);
            int nb = 0;
            for (int k = 0; k < PG_WL_LAYERS; k++) if (h->beyond[k] > 0.7) nb = k + 1;
            if (a->hint_bold && nb >= 1)
                g_string_append(g, _("La capa 1 cae casi toda más allá: al límite se realza solo con quitar ruido fuerte (lo poco "
                                     "que queda dentro es lo más atenuado). "));
            else if (nb == 1) g_string_append(g, _("La capa 1 está más allá: es solo ruido, no se realza (se le quita ruido). "));
            else if (nb > 1) g_string_append_printf(g, _("Las capas 1 a %d están más allá: son solo ruido, no se realzan. "), nb);
            if (h->oversampling > 1.5)
                g_string_append_printf(g, _("Muestreo %.1f veces el necesario: la capa 2 es el borde de lo real.\n"), h->oversampling);
            else g_string_append(g, "\n");
            g_string_append_printf(g, _("Lo que la difracción atenuó, por capa: %.1f · %.1f · %.1f · %.1f · %.1f\n"), h->optics_gain[0],
                                   h->optics_gain[1], h->optics_gain[2], h->optics_gain[3], h->optics_gain[4]);
        }
        g_string_append_printf(g, a->hint_bold ? _("<b>Sugerencia al límite</b> (H la aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f, y enfocar al final 1,5 px × 1,2\n")
                                               : _("<b>Sugerencia</b> (H la aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n"), h->gain[0], h->gain[1],
                               h->gain[2], h->gain[3], h->gain[4], h->gain[5]);
        if (a->habit_n)
            g_string_append_printf(g, _("<b>Tu promedio</b> con este equipo (%d fichas, U lo aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n"),
                                   a->habit_n, a->habit.gain[0], a->habit.gain[1], a->habit.gain[2], a->habit.gain[3], a->habit.gain[4],
                                   a->habit.gain[5]);
        g_string_append_printf(g, _("Señal/ruido por capa: %.0f · %.0f · %.0f · %.0f · %.0f · %.0f%s\n"), h->snr[0], h->snr[1], h->snr[2],
                               h->snr[3], h->snr[4], h->snr[5], h->have_noise ? "" : _(" (estimado)"));
        int noisy = h->snr[0] < 3;
        if (!h->have_optics) g_string_append(g, noisy ? _("<small>La capa 1 es casi todo ruido: subirla da grano. Conviene apilar más cuadros, o quitar "
                                     "ruido en la capa 1 y realzar desde la 2.</small>\n")
                                 : _("<small>Las capas 1 a 3 tienen el detalle fino (bandas, divisiones): ahí se realza. "
                                     "Las grandes (4 a 6) casi no se tocan: hacen halos y anillos alrededor del planeta.</small>\n"));
    }
    gtk_label_set_markup(GTK_LABEL(a->hint_label), g->str);
    g_string_free(g, TRUE);
    static const char *OV[] = { N_("bien"), N_("cuidado"), N_("se está arruinando") };
    char t[600];
    snprintf(t, sizeof t, _("<span foreground='%s'>●</span> <b>%s</b>\ngrano %.2f %% · borde %+.0f %% · halo %.1f %% · quemado %.1f %%"),
             DOT[c->overall], _(OV[c->overall]), c->grain, c->rim, c->halo, c->clip);
    GString *w = g_string_new(t);
    if (c->grain > 0.6) g_string_append(w, _("\n<small>· El grano se nota: bajar las capas 1 y 2 o subir «quitar ruido».</small>"));
    if (a->have_hint && a->hint.have_optics) {
        for (int k = 0; k < PG_WL_LAYERS; k++)
            if (a->hint.beyond[k] > 0.7 && a->enh.gain[k] > 0.2 && a->enh.gain[k] > 1.3 * a->hint.gain[k] + 0.2) {
                g_string_append_printf(w, _("\n<small>· La capa %d está más allá de lo que resuelve el telescopio: realzarla inventa "
                                            "detalle que no existe.</small>"), k + 1);
                break;
            }
        for (int k = 0; k < PG_WL_LAYERS; k++)
            if (a->hint.beyond[k] <= 0.7 && (1 + a->enh.gain[k]) > 1.3 * (1 + a->hint.optics_gain[k])) {
                g_string_append_printf(w, _("\n<small>· La capa %d tiene más realce que lo que la difracción atenuó: aparecen anillos "
                                            "junto a los bordes.</small>"), k + 1);
                break;
            }
    }
    if (c->rim > 12) g_string_append(w, _("\n<small>· El borde del planeta queda más brillante que el interior: bajar las capas 3 y 4.</small>"));
    if (c->halo > 2) g_string_append(w, _("\n<small>· Hay un halo oscuro alrededor: bajar las capas grandes.</small>"));
    if (c->clip > 0.5) g_string_append(w, _("\n<small>· Parte del planeta queda quemada: subir el blanco en Ajustes.</small>"));
    gtk_label_set_markup(GTK_LABEL(a->check_label), w->str);
    g_string_free(w, TRUE);
}

static gboolean compute_final(gpointer d)
{
    App *a = d;
    a->final_id = 0;
    pm_image_free(a->final);
    a->final = NULL;
    if (a->result) {
        a->final = pg_enhance_apply(a->result, &a->enh);
        PgOptics o = app_optics(a);
        pg_enhance_check(a->result, a->noise, &o, &a->enh, &a->check);
    }
    refresh_hint(a);
    if (a->view == VIEW_RESULT) a->shown_dirty = 1;
    gtk_widget_queue_draw(a->area);
    gtk_widget_queue_draw(a->hist);
    return FALSE;
}

/* Algo cambió: se recalcula (enseguida, o un momento después para no trabar los deslizadores). */
static void final_changed(App *a, int now)
{
    if (a->final_id) g_source_remove(a->final_id);
    a->final_id = 0;
    if (now) compute_final(a);
    else a->final_id = g_timeout_add(120, compute_final, a);
}

/* La separación de R y B, y qué dice de la altura del planeta (dispersión de la atmósfera). */
static void refresh_dispersion(App *a)
{
    double dx = a->enh.shift[0][0] - a->enh.shift[2][0], dy = a->enh.shift[0][1] - a->enh.shift[2][1];
    double px = sqrt(dx * dx + dy * dy);
    double sc = a->measured_scale > 0 ? a->measured_scale : pg_plate_scale(a->st.pixel_um, a->st.focal_mm * a->st.barlow);
    double alt = spin_get(a->alt_spin);
    GString *g = g_string_new("");
    if (px < 0.05) g_string_append(g, _("R y B están alineados con G."));
    else {
        double sep = px * sc, est = pg_dispersion_altitude(sep, 1013.25, 15);
        /* en pantalla, y hacia abajo: el ángulo se da desde la derecha, contra reloj */
        double ang = atan2(-dy, dx) * 180 / M_PI;
        g_string_append_printf(g, _("R y B separados %.2f px = %.2f″, hacia %.0f°.\n"), px, sep, ang);
        if (est > 0) g_string_append_printf(g, _("Esa dispersión corresponde a un planeta a ~%.0f° de altura (1013 hPa, 15 °C)."), est);
        if (alt > 0) {
            double exp = pg_dispersion(alt, PG_LAMBDA_B, PG_LAMBDA_R, 1013.25, 15);
            g_string_append_printf(g, _("\nA %.0f° se esperan %.2f″ (%.1f px): medido %+.0f %%."), alt, exp, sc > 0 ? exp / sc : 0,
                                   exp > 0 ? (sep / exp - 1) * 100 : 0);
        }
    }
    char *m = g_markup_printf_escaped("<small>%s</small>", g->str);
    gtk_label_set_markup(GTK_LABEL(a->disp_label), m);
    g_free(m);
    g_string_free(g, TRUE);
}

static void on_enh_param(GtkWidget *w, App *a)
{
    (void)w;
    if (a->filling) return;
    enh_from_ui(a);
    refresh_dispersion(a);
    final_changed(a, 0);
}

static void update_habit(App *a)
{
    pg_habit_key(gtk_entry_get_text(GTK_ENTRY(a->camera_entry)), gtk_entry_get_text(GTK_ENTRY(a->instr_entry)), a->habit_key,
                 sizeof a->habit_key);
    a->habit_n = pg_habit_average(a->habit_key, &a->habit);
    gtk_widget_set_sensitive(a->habit_btn, a->habit_n > 0);
}

static void apply_habit(App *a)
{
    update_habit(a);
    if (!a->habit_n) { status(a, _("Todavía no hay fichas con realce de este equipo.")); return; }
    int other = a->enh.wl.type != a->habit.wl.type || a->enh.wl.first != a->habit.wl.first || a->enh.wl.step != a->habit.wl.step;
    a->enh.wl = a->habit.wl;
    for (int k = 0; k < PG_WL_LAYERS; k++) { a->enh.gain[k] = a->habit.gain[k]; a->enh.denoise[k] = a->habit.denoise[k]; }
    for (int c = 0; c < 3; c++) a->enh.wb[c] = a->habit.wb[c];
    if (other) {
        PgOptics o = app_optics(a);
        a->have_hint = a->result && !pg_wavelet_hint(a->result, a->noise, &o, &a->enh.wl, a->hint_bold, &a->hint);
    }
    a->enh.saturation = a->habit.saturation;
    a->enh.gamma = a->habit.gamma;
    a->enh.usm_radius = a->habit.usm_radius;
    a->enh.usm_amount = a->habit.usm_amount;
    a->enh.usm_threshold = a->habit.usm_threshold;
    enh_to_ui(a);
    final_changed(a, 1);
    status(a, _("Tu promedio con %s (%d fichas): wavelets, color y gamma."), a->habit_key, a->habit_n);
}

static void on_habit(GtkWidget *w, App *a) { (void)w; apply_habit(a); }

static void new_result_hint(App *a)
{
    update_habit(a);
    PgOptics o = app_optics(a);
    a->have_hint = a->result && !pg_wavelet_hint(a->result, a->noise, &o, &a->enh.wl, a->hint_bold, &a->hint);
}

static void suggest_wavelets(App *a)
{
    if (!a->have_hint) { status(a, _("Primero hace falta un apilado.")); return; }
    for (int k = 0; k < PG_WL_LAYERS; k++) { a->enh.gain[k] = a->hint.gain[k]; a->enh.denoise[k] = a->hint.denoise[k]; }
    a->enh.usm_radius = a->hint.usm_radius;
    a->enh.usm_amount = a->hint.usm_amount;
    if (a->enh.usm_threshold <= 0) a->enh.usm_threshold = 0.004;
    enh_to_ui(a);
    final_changed(a, 1);
    status(a, _("Wavelets sugeridas según el ruido del apilado. Mirar el resultado con D (antes y después)."));
}

static void on_suggest(GtkWidget *w, App *a) { (void)w; suggest_wavelets(a); }

/* Otro esquema de capas: son otras capas; la pista y los controles se rehacen. */
static void on_scheme(GtkWidget *w, App *a)
{
    (void)w;
    if (a->filling) return;
    enh_from_ui(a);
    gtk_widget_set_sensitive(a->wl_first_spin, a->enh.wl.type == PG_WL_LINEAR);
    gtk_widget_set_sensitive(a->wl_step_spin, a->enh.wl.type == PG_WL_LINEAR);
    new_result_hint(a);
    final_changed(a, 1);
}

static void on_bold(GtkWidget *w, App *a)
{
    (void)w;
    if (a->filling) return;
    a->hint_bold = a->st.hint_bold = gtk_combo_box_get_active(GTK_COMBO_BOX(a->bold_combo)) == 1;
    new_result_hint(a);
    refresh_hint(a);
    settings_save(&a->st);
}

static void on_wl_reset(GtkWidget *w, App *a)
{
    (void)w;
    memset(a->enh.gain, 0, sizeof a->enh.gain);
    memset(a->enh.denoise, 0, sizeof a->enh.denoise);
    enh_to_ui(a);
    final_changed(a, 1);
}

static void on_auto_rgb(GtkWidget *w, App *a)
{
    (void)w;
    if (!a->result) return;
    pg_rgb_measure(a->result, a->enh.shift);
    enh_to_ui(a);
    final_changed(a, 1);
    refresh_dispersion(a);
    status(a, _("R corrido %+.2f %+.2f px y B %+.2f %+.2f px respecto de G."), a->enh.shift[0][0], a->enh.shift[0][1],
           a->enh.shift[2][0], a->enh.shift[2][1]);
}

static void on_auto_wb(GtkWidget *w, App *a)
{
    (void)w;
    if (!a->result || a->result->nchan < 3) return;
    PmImage *t = pm_image_copy(a->result);
    for (int c = 0; c < 3; c++) pg_shift_channel(t, c, a->enh.shift[c][0], a->enh.shift[c][1]);
    pg_auto_wb(t, a->enh.shift, a->enh.wb);
    pm_image_free(t);
    enh_to_ui(a);
    final_changed(a, 1);
}

static void on_wb_reset(GtkWidget *w, App *a)
{
    (void)w;
    for (int c = 0; c < 3; c++) a->enh.wb[c] = 1;
    a->enh.saturation = 1;
    enh_to_ui(a);
    final_changed(a, 1);
}

static void auto_levels(App *a)
{
    if (!a->result) return;
    PmImage *t = pg_enhance_pre(a->result, &a->enh);
    if (t) { pg_auto_levels(t, spin_get(a->target_spin) / 100, &a->enh.black, &a->enh.white); pm_image_free(t); }
    enh_to_ui(a);
    final_changed(a, 1);
}

static void on_auto_levels(GtkWidget *w, App *a) { (void)w; auto_levels(a); }

/* Otro planeta: otro brillo para los niveles automáticos (Saturno más tenue que Venus). */
static void on_planet_changed(GtkWidget *w, App *a)
{
    (void)w;
    if (a->filling) return;
    int k = gtk_combo_box_get_active(GTK_COMBO_BOX(a->planet_combo));
    if (k >= 0 && k < pg_planet_count()) spin_set(a->target_spin, 100 * pg_planet_brightness(PG_PLANETS[k]));
}

static void on_levels_reset(GtkWidget *w, App *a)
{
    (void)w;
    PgEnhance d;
    pg_enhance_default(&d);
    a->enh.black = d.black; a->enh.white = d.white; a->enh.gamma = d.gamma;
    a->enh.brightness = d.brightness; a->enh.contrast = d.contrast;
    a->enh.rotate = 0; a->enh.flip_h = a->enh.flip_v = 0;
    enh_to_ui(a);
    final_changed(a, 1);
}

/* Histograma de la imagen antes de los niveles, con el negro y el blanco marcados. */
static gboolean on_hist_expose(GtkWidget *w, GdkEventExpose *e, App *a)
{
    (void)e;
    GtkAllocation al;
    gtk_widget_get_allocation(w, &al);
    cairo_t *cr = gdk_cairo_create(gtk_widget_get_window(w));
    cairo_set_source_rgb(cr, a->st.night ? 0.04 : 0.12, a->st.night ? 0 : 0.12, a->st.night ? 0 : 0.14);
    cairo_paint(cr);
    if (a->result) {
        PgEnhance n = a->enh;
        PmImage *pre = pg_enhance_pre(a->result, &n);
        if (pre) {
            /* De 0 a 1,25: lo que pasa de 1 (wavelets) también se ve. */
            enum { NB = 128 };
            unsigned hst[NB];
            for (size_t i = 0; i < (size_t)pre->w * pre->h * pre->nchan; i++) pre->data[i] /= 1.25f;
            pg_histogram(pre, NB, hst);
            pm_image_free(pre);
            double mx = 0;
            for (int k = 1; k < NB; k++) if (hst[k] > mx) mx = hst[k];
            ink(a, cr, 0.7, 0.72, 0.78, 0.9);
            for (int k = 0; k < NB; k++) {
                double hgt = mx > 0 ? (al.height - 4) * log1p(hst[k]) / log1p(mx) : 0;
                if (hgt > al.height - 4) hgt = al.height - 4;
                cairo_rectangle(cr, (double)k * al.width / NB, al.height - hgt, (double)al.width / NB, hgt);
            }
            cairo_fill(cr);
            ink(a, cr, 0.95, 0.5, 0.1, 1);
            cairo_set_line_width(cr, 1.5);
            double xb = a->enh.black / 1.25 * al.width, xw = a->enh.white / 1.25 * al.width;
            cairo_move_to(cr, xb, 0); cairo_line_to(cr, xb, al.height);
            cairo_move_to(cr, xw, 0); cairo_line_to(cr, xw, al.height);
            cairo_stroke(cr);
            /* Hasta dónde llega el planeta con «Automático»: el percentil 99.9 de la entrada. */
            double tg = spin_get(a->target_spin) / 100;
            if (tg > 0) {
                double xt = (a->enh.black + tg * (a->enh.white - a->enh.black)) / 1.25 * al.width;
                double dash[] = { 3, 3 };
                cairo_set_dash(cr, dash, 2, 0);
                ink(a, cr, 0.4, 0.75, 1.0, 1);
                cairo_move_to(cr, xt, 0); cairo_line_to(cr, xt, al.height);
                cairo_stroke(cr);
            }
        }
    }
    cairo_destroy(cr);
    return TRUE;
}

static GtkWidget *small_spin(double lo, double hi, double step, int digits)
{
    GtkWidget *s = gtk_spin_button_new_with_range(lo, hi, step);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(s), (guint)digits);
    gtk_entry_set_width_chars(GTK_ENTRY(s), 5);
    return s;
}


/* ---------- ajuste de color visual (como «Color Adjust» de MaxIm DL) ---------- */

typedef struct {
    App *a;
    GtkWidget *dlg, *btn[9], *lab[9], *rate;
    double cur[3], orig[3];
} ColorGrid;

/* La actual al centro (4) y ocho variantes alrededor, cada una corrida hacia un color en el plano
 * oponente: a = rojo−verde (a la derecha), b = amarillo−azul (arriba). Cada casilla está en la dirección
 * de su color, así el vecino de al lado es un color vecino: rojo, naranja, amarillo, lima, verde, cian,
 * azul y magenta. */
static const char *CG_NAME[9] = { N_("Lima"), N_("Amarillo"), N_("Naranja"), N_("Verde"), N_("Actual"), N_("Rojo"),
                                  N_("Cian"), N_("Azul"), N_("Magenta") };
static const int CG_DIR[9][2] = { { -1, 1 }, { 0, 1 }, { 1, 1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };

static void cg_variant(const ColorGrid *g, int v, double wb[3])
{
    double r = spin_get(g->rate) / 100;
    double da = CG_DIR[v][0], db = CG_DIR[v][1], n = hypot(da, db);
    if (n > 0) { da /= n; db /= n; }
    double d[3] = { da + db / 2, -da + db / 2, -db };
    for (int c = 0; c < 3; c++) wb[c] = g->cur[c] * fmax(1 + r * d[c], 0.05);
    /* El mismo brillo: la suma pesada de las ganancias no cambia. */
    double before = 0.299 * g->cur[0] + 0.587 * g->cur[1] + 0.114 * g->cur[2];
    double after = 0.299 * wb[0] + 0.587 * wb[1] + 0.114 * wb[2];
    if (after > 0) for (int c = 0; c < 3; c++) wb[c] *= before / after;
}

static void cg_refresh(ColorGrid *g)
{
    App *a = g->a;
    for (int v = 0; v < 9; v++) {
        PgEnhance e = a->enh;
        cg_variant(g, v, e.wb);
        e.rotate = 0;
        e.flip_h = e.flip_v = 0;
        char txt[80];
        if (v == 4) snprintf(txt, sizeof txt, "<b>%s</b>", _(CG_NAME[v]));
        else snprintf(txt, sizeof txt, "%s  <small>R%+.0f G%+.0f B%+.0f</small>", _(CG_NAME[v]), 100 * (e.wb[0] / g->cur[0] - 1),
                      100 * (e.wb[1] / g->cur[1] - 1), 100 * (e.wb[2] / g->cur[2] - 1));
        gtk_label_set_markup(GTK_LABEL(g->lab[v]), txt);
        PmImage *img = pg_enhance_apply(a->result, &e);
        if (!img) continue;
        GdkPixbuf *pb = imgio_to_pixbuf(img, 0, 1, 1, 0);
        pm_image_free(img);
        /* El centro (el planeta), un poco ampliado: los colores se juzgan mejor de cerca. */
        int s = 150, w = gdk_pixbuf_get_width(pb), h = gdk_pixbuf_get_height(pb), q = (int)(0.75 * (w < h ? w : h));
        GdkPixbuf *sub = gdk_pixbuf_new_subpixbuf(pb, (w - q) / 2, (h - q) / 2, q, q);
        GdkPixbuf *t = gdk_pixbuf_scale_simple(sub, s, s, GDK_INTERP_BILINEAR);
        g_object_unref(sub);
        g_object_unref(pb);
        GtkWidget *im = g_object_get_data(G_OBJECT(g->btn[v]), "img");
        gtk_image_set_from_pixbuf(GTK_IMAGE(im), t);
        g_object_unref(t);
    }
}

static void cg_set(ColorGrid *g, const double wb[3])
{
    for (int c = 0; c < 3; c++) g->cur[c] = g->a->enh.wb[c] = wb[c];
    cg_refresh(g);
}

static void cg_clicked(GtkWidget *w, ColorGrid *g)
{
    int v = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(w), "v"));
    if (v == 4) return;
    double wb[3];
    cg_variant(g, v, wb);
    cg_set(g, wb);
}

static void cg_original(GtkWidget *w, ColorGrid *g) { (void)w; cg_set(g, g->orig); }
static void cg_rate(GtkWidget *w, ColorGrid *g) { (void)w; cg_refresh(g); }

static void color_grid(App *a)
{
    if (!a->result || a->result->nchan < 3) { status(a, _("Hace falta un resultado en color.")); return; }
    ColorGrid g = { .a = a };
    for (int c = 0; c < 3; c++) g.cur[c] = g.orig[c] = a->enh.wb[c];
    g.dlg = gtk_dialog_new_with_buttons(_("Ajuste de color"), GTK_WINDOW(a->win), GTK_DIALOG_MODAL, GTK_STOCK_CANCEL,
                                        GTK_RESPONSE_CANCEL, GTK_STOCK_OK, GTK_RESPONSE_OK, NULL);
    GtkWidget *box = gtk_hbox_new(FALSE, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 8);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(g.dlg))), box, TRUE, TRUE, 0);
    GtkWidget *left = gtk_vbox_new(FALSE, 4);
    gtk_box_pack_start(GTK_BOX(box), left, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(left), gtk_label_new(_("Ritmo de cambio (%):")), FALSE, FALSE, 0);
    g.rate = gtk_spin_button_new_with_range(0.5, 25, 0.5);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(g.rate), 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(g.rate), 6);
    g_signal_connect(g.rate, "value-changed", G_CALLBACK(cg_rate), &g);
    gtk_box_pack_start(GTK_BOX(left), g.rate, FALSE, FALSE, 0);
    GtkWidget *note = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(note), _("<small>La actual va al centro; alrededor,\ncada variante corrida hacia su\ncolor. Clic en la más natural:\npasa al centro. Bajar el ritmo\npara afinar.</small>"));
    gtk_misc_set_alignment(GTK_MISC(note), 0, 0);
    gtk_box_pack_start(GTK_BOX(left), note, FALSE, FALSE, 6);
    GtkWidget *orig = gtk_button_new_with_label(_("Volver al original"));
    g_signal_connect(orig, "clicked", G_CALLBACK(cg_original), &g);
    gtk_box_pack_start(GTK_BOX(left), orig, FALSE, FALSE, 0);
    GtkWidget *t = gtk_table_new(3, 3, TRUE);
    gtk_table_set_row_spacings(GTK_TABLE(t), 4);
    gtk_table_set_col_spacings(GTK_TABLE(t), 4);
    gtk_box_pack_start(GTK_BOX(box), t, TRUE, TRUE, 0);
    GdkPixbuf *blank = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, 150, 150);
    gdk_pixbuf_fill(blank, 0);
    for (int v = 0; v < 9; v++) {
        g.btn[v] = gtk_button_new();
        if (v == 4) gtk_button_set_relief(GTK_BUTTON(g.btn[v]), GTK_RELIEF_NONE);
        GtkWidget *vb = gtk_vbox_new(FALSE, 2), *im = gtk_image_new_from_pixbuf(blank);
        g.lab[v] = gtk_label_new(NULL);
        gtk_box_pack_start(GTK_BOX(vb), im, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(vb), g.lab[v], FALSE, FALSE, 0);
        gtk_container_add(GTK_CONTAINER(g.btn[v]), vb);
        g_object_set_data(G_OBJECT(g.btn[v]), "img", im);
        g_object_set_data(G_OBJECT(g.btn[v]), "v", GINT_TO_POINTER(v));
        g_signal_connect(g.btn[v], "clicked", G_CALLBACK(cg_clicked), &g);
        gtk_table_attach(GTK_TABLE(t), g.btn[v], v % 3, v % 3 + 1, v / 3, v / 3 + 1, GTK_EXPAND | GTK_FILL,
                         GTK_EXPAND | GTK_FILL, 0, 0);
    }
    g_object_unref(blank);
    cg_refresh(&g);
    gtk_widget_show_all(g.dlg);
    if (gtk_dialog_run(GTK_DIALOG(g.dlg)) != GTK_RESPONSE_OK)
        for (int c = 0; c < 3; c++) a->enh.wb[c] = g.orig[c];
    gtk_widget_destroy(g.dlg);
    enh_to_ui(a);
    final_changed(a, 1);
}

static void on_color_grid(GtkWidget *w, App *a) { (void)w; color_grid(a); }
static gboolean grid_idle(App *a) { color_grid(a); return FALSE; }

/* ---------- medir, apilar ---------- */

/* Otro objetivo: sus parámetros (los últimos usados, o los de fábrica) y el planeta de la ficha. */
static void on_target(GtkWidget *w, App *a)
{
    (void)w;
    if (a->filling) return;
    int k = gtk_combo_box_get_active(GTK_COMBO_BOX(a->target_combo));
    if (k < 0 || k >= pg_planet_count()) return;
    int old_mode = a->st.p.mode;
    read_params(a);
    snprintf(a->st.target, sizeof a->st.target, "%s", PG_PLANETS[k]);
    settings_target_load(a->st.target, &a->st.p);
    params_to_ui(a);
    a->filling++;
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->planet_combo), k);
    a->filling--;
    spin_set(a->target_spin, 100 * pg_planet_brightness(PG_PLANETS[k]));
    if (a->st.p.mode != old_mode) { a->analysed = 0; refresh_labels(a); }
    settings_save(&a->st);
    status(a, _("Objetivo: %s, %s."), _(PG_PLANETS[k]), a->st.p.mode == PG_MODE_SURFACE ? _("superficie con puntos de alineado") : _("disco"));
}

static void on_mode(GtkWidget *w, App *a)
{
    (void)w;
    if (a->filling) return;
    read_params(a);
    gtk_widget_set_sensitive(a->ap_spin, a->st.p.mode == PG_MODE_SURFACE);
    a->analysed = 0;
    refresh_labels(a);
    gtk_widget_queue_draw(a->area);
}

static void analyze(App *a)
{
    if (!a->video || a->busy) return;
    stop_play(a);
    read_params(a);
    set_busy(a, 1);
    char msg[512];
    pg_surface_free(&a->surf);
    int roi = a->st.p.mode == PG_MODE_SURFACE ? pg_surface_analyze(a->video, &a->st.p, a->fi, &a->surf, on_progress, a, msg, sizeof msg)
                                              : pg_analyze(a->video, &a->st.p, a->fi, on_progress, a, msg, sizeof msg);
    set_busy(a, 0);
    if (roi < 0) { status(a, _("Medición: %s"), msg); return; }
    if (a->st.p.mode == PG_MODE_SURFACE) roi = a->surf.ap;
    a->roi = roi;
    a->analysed = 1;
    reselect(a);
    int best = -1;
    for (int i = 0; i < a->nframes; i++)
        if (!(a->fi[i].flags & PG_F_EMPTY) && (best < 0 || a->fi[i].q > a->fi[best].q)) best = i;
    int lost = 0;
    for (int i = 0; i < a->nframes; i++) if (a->fi[i].flags & (PG_F_EMPTY | PG_F_EDGE)) lost++;
    if (a->st.p.mode == PG_MODE_DISC && lost > a->nframes / 2)
        status(a, _("En %d de %d cuadros no hay un disco entero: si el objeto llena el cuadro (Sol, Luna), elegir el modo "
                    "superficie en Calidad."), lost, a->nframes);
    else
        status(a, _("Calidad medida en %d cuadros; el mejor es el %d. Intro apila."), a->nframes, best + 1);
    load_frame(a, a->cur);
    settings_save(&a->st);
}

static void stack(App *a)
{
    if (!a->video || a->busy) return;
    if (!a->analysed) analyze(a);
    if (!a->analysed) return;
    read_params(a);
    pg_select(&a->st.p, a->fi, a->nframes);
    set_busy(a, 1);
    char msg[512];
    PmImage *res = NULL, *noise = NULL;
    clock_t t0 = clock();
    int r = a->st.p.mode == PG_MODE_SURFACE && a->surf.nt
          ? pg_surface_stack(a->video, &a->st.p, a->fi, &a->surf, &res, &noise, on_progress, a, msg, sizeof msg)
          : pg_stack_noise(a->video, &a->st.p, a->roi, a->fi, &res, &noise, on_progress, a, msg, sizeof msg);
    set_busy(a, 0);
    if (!r) settings_target_save(a->st.target, &a->st.p);
    if (r || !res) { status(a, _("Apilado: %s"), msg); return; }
    a->upscale = a->st.p.drizzle > 1.01 ? a->st.p.drizzle : 1;
    if (a->st.resample > 1.01) {
        PmImage *r2 = pg_resample(res, a->st.resample), *n2 = noise ? pg_resample(noise, a->st.resample) : NULL;
        if (r2) { pm_image_free(res); res = r2; a->upscale *= a->st.resample; }
        if (n2) { pm_image_free(noise); noise = n2; }
    }
    pm_image_free(a->result);
    pm_image_free(a->noise);
    a->result = res;
    a->noise = noise;
    a->show_raw = 0;
    a->measured_scale = 0;
    new_result_hint(a);
    final_changed(a, 1);
    /* La ficha nueva, con lo que salió. */
    char keep_planet[32];
    snprintf(keep_planet, sizeof keep_planet, "%s", a->card.planet);
    ui_to_card(a);
    PgCard *c = &a->card;
    c->id[0] = 0;
    c->dir[0] = 0;
    a->have_card = 0;
    double s = 0, m = 0;
    int used = 0;
    for (int i = 0; i < a->nframes; i++)
        if (a->fi[i].flags & PG_F_USED) {
            used++;
            double t = pg_video_frame_jd(a->video, i);
            if (t == t) { s += t; m++; }
        }
    if (m) c->jd = s / m;
    c->frames_total = a->nframes;
    c->frames_used = used;
    c->roi = a->roi;
    c->quality = a->st.p.quality;
    c->align = a->st.p.align;
    c->ref = a->st.p.ref;
    c->keep_pct = 100.0 * used / a->nframes;
    c->upscale = a->upscale;
    c->scale = pg_plate_scale(a->st.pixel_um, a->st.focal_mm * a->st.barlow) / a->upscale;
    card_to_ui(a);
    a->fit = 1;
    a->shown_dirty = 1;
    set_view(a, VIEW_RESULT);
    fill_frames(a);
    refresh_labels(a);
    gtk_widget_queue_draw(a->graph);
    status(a, _("Apilados %d cuadros en %.1f s. F guarda la ficha; Archivo → Exportar guarda FITS, TIFF o PNG."), used,
           (double)(clock() - t0) / CLOCKS_PER_SEC);
    settings_save(&a->st);
}

static void act_analyze(GtkAction *x, App *a) { (void)x; analyze(a); }
static void act_stack(GtkAction *x, App *a) { (void)x; stack(a); }

static void toggle_reject(App *a)
{
    if (!a->video) return;
    a->fi[a->cur].flags ^= PG_F_USER;
    if (a->cur == a->ref && (a->fi[a->cur].flags & PG_F_USER)) a->ref = -1;
    reselect(a);
    load_frame(a, a->cur);
    status(a, a->fi[a->cur].flags & PG_F_USER ? _("Cuadro %d descartado.") : _("Cuadro %d recuperado."), a->cur + 1);
}

static void set_reference(App *a)
{
    if (!a->video) return;
    if (a->ref == a->cur) {
        a->ref = -1;
        status(a, _("Sin cuadro de referencia elegido: se usa %s."), pg_ref_name(a->st.p.ref));
    } else {
        a->ref = a->cur;
        a->fi[a->cur].flags &= (unsigned char)~PG_F_USER;
        status(a, _("El cuadro %d es la referencia del alineado."), a->cur + 1);
    }
    gtk_widget_set_sensitive(a->ref_combo, a->ref < 0);
    read_params(a);
    reselect(a);
    load_frame(a, a->cur);
}

static void goto_best(App *a)
{
    if (!a->analysed) return;
    int best = -1;
    for (int i = 0; i < a->nframes; i++)
        if (!(a->fi[i].flags & PG_F_EMPTY) && (best < 0 || a->fi[i].q > a->fi[best].q)) best = i;
    if (best >= 0) { set_view(a, VIEW_VIDEO); load_frame(a, best); }
}

static void act_reject(GtkAction *x, App *a) { (void)x; toggle_reject(a); }
static void act_ref(GtkAction *x, App *a) { (void)x; set_reference(a); }

/* ---------- escala medida ---------- */

static void on_measure(GtkWidget *w, App *a)
{
    (void)w;
    if (!a->result) { gtk_label_set_text(GTK_LABEL(a->measure_label), _("Primero hace falta un resultado.")); return; }
    double cx, cy, ma, mi, ang;
    if (pg_disc_measure(a->result, &cx, &cy, &ma, &mi, &ang)) {
        gtk_label_set_text(GTK_LABEL(a->measure_label), _("No se encontró el disco del planeta."));
        return;
    }
    double diam = spin_get(a->diam_spin);
    char s[600];
    int n = snprintf(s, sizeof s, _("Disco: %.1f × %.1f px (eje mayor a %.0f°)"), ma, mi, ang);
    if (diam > 0) {
        a->measured_scale = diam / ma;
        double fe = 206.264806 * a->st.pixel_um / a->measured_scale;
        snprintf(s + n, sizeof s - (size_t)n, _("\nEscala medida: %.4f″/px\nFocal efectiva %.0f mm (barlow real ×%.2f)"),
                 a->measured_scale, fe, fe / a->st.focal_mm);
        a->card.scale = a->measured_scale;
        new_result_hint(a);
        final_changed(a, 1);
    } else snprintf(s + n, sizeof s - (size_t)n, "%s", _("\nPara la escala, poner el diámetro ecuatorial aparente del planeta."));
    gtk_label_set_text(GTK_LABEL(a->measure_label), s);
}

/* ---------- fichas ---------- */

typedef struct { char *key, *text, *dir; double jd; GdkPixbuf *pix; } CardRow;

static int cmp_card(const void *x, const void *y)
{
    const CardRow *p = x, *q = y;
    int c = strcmp(q->key, p->key);
    if (c) return c;
    return p->jd < q->jd ? 1 : p->jd > q->jd ? -1 : 0;
}

static int card_matches(const PgCard *c, const char *f)
{
    if (!f || !f[0]) return 1;
    char tags[400];
    pg_card_tags_text(c, tags, sizeof tags);
    const char *fields[] = { c->planet, _(c->planet), c->instrument, c->camera, c->filter, tags, c->notes, c->id };
    for (size_t i = 0; i < G_N_ELEMENTS(fields); i++)
        if (strcasestr(fields[i], f)) return 1;
    return 0;
}

void app_refresh_cards(App *a)
{
    a->filling++;
    gtk_tree_store_clear(a->cards);
    int n;
    char **v = pg_card_list(&n);
    const char *filt = gtk_entry_get_text(GTK_ENTRY(a->filter_entry));
    CardRow *rows = NULL;
    int nr = 0, cap = 0;
    for (int i = 0; i < n; i++) {
        PgCard c;
        char err[256];
        if (pg_card_load(v[i], &c, err, sizeof err) || !card_matches(&c, filt)) continue;
        /* En «por etiqueta» la ficha aparece una vez por etiqueta. */
        int copies = a->st.group_by == 3 && c.ntags ? c.ntags : 1;
        for (int k = 0; k < copies; k++) {
            if (nr == cap) { cap = cap ? cap * 2 : 32; rows = realloc(rows, sizeof *rows * (size_t)cap); }
            CardRow *r = &rows[nr++];
            char iso[40];
            /* La noche: la fecha de 12 h antes (lo de la madrugada va con la tarde anterior). */
            pg_jd_iso(c.jd == c.jd ? c.jd - 0.5 : NAN, iso, sizeof iso);
            switch (a->st.group_by) {
            case 1: r->key = g_strdup(_(c.planet)); break;
            case 2: r->key = g_strdup(c.instrument[0] ? c.instrument : _("(sin instrumento)")); break;
            case 3: r->key = g_strdup(c.ntags ? c.tags[k] : _("(sin etiquetas)")); break;
            default: r->key = g_strdup_printf("%.10s", iso[0] ? iso : "0000-00-00"); break;
            }
            r->jd = c.jd == c.jd ? c.jd : 0;
            char date[64], tags[400];
            /* Agrupadas por noche, la fecha ya está en el título: alcanza la hora. */
            if (a->st.group_by == 0 && c.jd == c.jd) {
                char ci[40];
                pg_jd_iso(c.jd, ci, sizeof ci);
                snprintf(date, sizeof date, _("%.5s UT"), ci + 11);
            } else {
                fmt_date(c.jd, date, sizeof date);
                date[11] = 0;   /* sin la hora */
            }
            pg_card_tags_text(&c, tags, sizeof tags);
            char *pl = g_markup_escape_text(_(c.planet), -1), *in = g_markup_escape_text(c.instrument, -1),
                 *tg = g_markup_escape_text(tags, -1);
            r->text = g_strdup_printf(_("<b>%s</b> · %s\n%s\n<small>%d de %d cuadros%s%s</small>"), pl, date, in,
                                      c.frames_used, c.frames_total, tags[0] ? " · " : "", tg);
            g_free(pl); g_free(in); g_free(tg);
            r->dir = g_strdup(v[i]);
            char tp[1200];
            pg_card_path(&c, "thumb.png", tp, sizeof tp);
            r->pix = gdk_pixbuf_new_from_file_at_size(tp, 48, 48, NULL);
        }
    }
    pg_strv_free(v, n);
    if (nr) qsort(rows, (size_t)nr, sizeof *rows, cmp_card);
    GtkTreeIter parent, it, sel;
    int have_sel = 0;
    const char *last = NULL;
    for (int i = 0; i < nr; i++) {
        if (!last || strcmp(last, rows[i].key)) {
            char title[200];
            if (a->st.group_by == 0) {
                int y = 0, mo = 1, d = 1;
                sscanf(rows[i].key, "%d-%d-%d", &y, &mo, &d);
                if (y) snprintf(title, sizeof title, _("<b>Noche del %d %s %d</b>"), d, _(MONTHS[(mo + 11) % 12]), y);
                else snprintf(title, sizeof title, "%s", _("<b>Sin fecha</b>"));
            } else {
                char *e = g_markup_escape_text(rows[i].key, -1);
                snprintf(title, sizeof title, "<b>%s</b>", e);
                g_free(e);
            }
            gtk_tree_store_append(a->cards, &parent, NULL);
            gtk_tree_store_set(a->cards, &parent, CARD_TEXT, title, CARD_DIR, "", -1);
            last = rows[i].key;
        }
        gtk_tree_store_append(a->cards, &it, &parent);
        gtk_tree_store_set(a->cards, &it, CARD_PIX, rows[i].pix, CARD_TEXT, rows[i].text, CARD_DIR, rows[i].dir, -1);
        if (a->have_card && !strcmp(a->card.dir, rows[i].dir) && !have_sel) { sel = it; have_sel = 1; }
    }
    gtk_tree_view_expand_all(GTK_TREE_VIEW(a->cards_view));
    if (have_sel) {
        GtkTreePath *p = gtk_tree_model_get_path(GTK_TREE_MODEL(a->cards), &sel);
        gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(a->cards_view)), p);
        gtk_tree_view_scroll_to_cell(GTK_TREE_VIEW(a->cards_view), p, NULL, FALSE, 0, 0);
        gtk_tree_path_free(p);
    }
    for (int i = 0; i < nr; i++) {
        g_free(rows[i].dir);
        g_free(rows[i].key);
        g_free(rows[i].text);
        if (rows[i].pix) g_object_unref(rows[i].pix);
    }
    free(rows);
    a->filling--;
}

/* El FITS se guarda con la fila 1 abajo; para mostrarlo como el video, se da vuelta. */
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

static void open_card(App *a, const char *dir)
{
    char msg[512], p[1200];
    PgCard c;
    if (pg_card_load(dir, &c, msg, sizeof msg)) { status(a, "%s", msg); return; }
    pg_card_path(&c, "stack.fits", p, sizeof p);
    PmImage *img = NULL;
    if (pm_load(p, &img, msg, sizeof msg) || !img) { status(a, _("Ficha %s: %s"), c.id, msg); return; }
    flip_rows(img);
    pm_image_free(a->result);
    a->result = img;
    pm_image_free(a->noise);
    a->noise = NULL;
    pg_card_path(&c, "noise.fits", p, sizeof p);
    if (g_file_test(p, G_FILE_TEST_EXISTS) && !pm_load(p, &a->noise, msg, sizeof msg) && a->noise) flip_rows(a->noise);
    pg_enhance_default(&a->enh);
    if (c.recipe[0]) pg_enhance_from_text(&a->enh, c.recipe);
    a->upscale = c.upscale > 0 ? c.upscale : 1;
    a->measured_scale = 0;
    enh_to_ui(a);
    refresh_dispersion(a);
    a->show_raw = 0;
    new_result_hint(a);
    final_changed(a, 1);
    a->card = c;
    a->have_card = 1;
    a->measured_scale = 0;
    card_to_ui(a);
    a->fit = 1;
    a->shown_dirty = 1;
    set_view(a, VIEW_RESULT);
    refresh_labels(a);
    char date[64];
    fmt_date(c.jd, date, sizeof date);
    status(a, _("Ficha %s: %s, %s."), c.id, _(c.planet), date);
}

static void on_card(GtkTreeSelection *s, App *a)
{
    if (a->filling || a->busy) return;
    GtkTreeModel *m;
    GtkTreeIter it;
    if (!gtk_tree_selection_get_selected(s, &m, &it)) return;
    char *dir = NULL;
    gtk_tree_model_get(m, &it, CARD_DIR, &dir, -1);
    if (dir && dir[0] && (!a->have_card || strcmp(a->card.dir, dir) || a->view != VIEW_RESULT)) open_card(a, dir);
    g_free(dir);
}

static void on_group_by(GtkComboBox *c, App *a)
{
    if (a->filling) return;
    a->st.group_by = gtk_combo_box_get_active(c);
    settings_save(&a->st);
    app_refresh_cards(a);
}

static void on_filter(GtkEditable *e, App *a) { (void)e; app_refresh_cards(a); }

static void save_card(App *a)
{
    if (!a->result) { status(a, _("No hay resultado para guardar.")); return; }
    ui_to_card(a);
    char msg[512], tp[1200];
    if (a->final_id) compute_final(a);
    if (pg_enhance_active(&a->enh)) pg_enhance_to_text(&a->enh, a->card.recipe, sizeof a->card.recipe);
    else a->card.recipe[0] = 0;
    int created = !a->have_card;
    if (a->have_card) {
        if (pg_card_save(&a->card, msg, sizeof msg)) { pg_message(a, GTK_MESSAGE_ERROR, "%s", msg); return; }
    } else {
        if (pg_card_create(&a->card, a->result, msg, sizeof msg)) { pg_message(a, GTK_MESSAGE_ERROR, "%s", msg); return; }
        a->have_card = 1;
        if (a->noise) {
            pg_card_path(&a->card, "noise.fits", tp, sizeof tp);
            pg_write_fits(tp, a->noise, NULL, msg, sizeof msg);
        }
    }
    /* La miniatura y final.png salen de la imagen con el realce. */
    const PmImage *shown = a->final ? a->final : a->result;
    pg_card_path(&a->card, "thumb.png", tp, sizeof tp);
    imgio_write_thumb(tp, shown, 64);
    pg_card_path(&a->card, "final.png", tp, sizeof tp);
    if (a->final) imgio_write_png(tp, a->final, 0, 1, 1.0, msg, sizeof msg);
    /* La receta se anota en el promedio de este equipo. */
    if (pg_enhance_active(&a->enh)) {
        char key[200];
        pg_habit_key(a->card.camera, a->card.instrument, key, sizeof key);
        pg_habit_add(key, a->card.id, &a->enh);
        update_habit(a);
        refresh_hint(a);
    }
    status(a, created ? _("Guardada la ficha %s.") : _("Ficha %s actualizada."), a->card.id);
    settings_save(&a->st);
    card_to_ui(a);
    app_refresh_cards(a);
}

static void act_save_card(GtkAction *x, App *a) { (void)x; save_card(a); }
static void btn_save_card(GtkWidget *w, App *a) { (void)w; save_card(a); }

static void act_delete_card(GtkAction *x, App *a)
{
    (void)x;
    if (!a->have_card) { status(a, _("No hay una ficha abierta.")); return; }
    if (!pg_confirm(a, _("¿Borrar la ficha %s y su apilado?\n(El video original no se toca.)"), a->card.id)) return;
    pg_card_delete(&a->card);
    a->have_card = 0;
    pm_image_free(a->result);
    a->result = NULL;
    pm_image_free(a->noise);
    a->noise = NULL;
    a->have_hint = 0;
    final_changed(a, 1);
    a->shown_dirty = 1;
    card_to_ui(a);
    app_refresh_cards(a);
    gtk_widget_queue_draw(a->area);
}

/* ---------- exportar ---------- */

static void act_export(GtkAction *x, App *a)
{
    (void)x;
    if (!a->result) { status(a, _("No hay resultado para exportar.")); return; }
    GtkWidget *d = gtk_file_chooser_dialog_new(_("Exportar el resultado"), GTK_WINDOW(a->win), GTK_FILE_CHOOSER_ACTION_SAVE,
                                               GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, GTK_STOCK_SAVE, GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(d), TRUE);
    if (a->st.last_dir[0]) gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(d), a->st.last_dir);
    char name[200];
    ui_to_card(a);
    char iso[40];
    pg_jd_iso(a->card.jd, iso, sizeof iso);
    snprintf(name, sizeof name, "%s_%.10s.tif", a->card.planet, iso[0] ? iso : "apilado");
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(d), name);
    GtkWidget *hint = gtk_label_new(_("La extensión elige el formato: .tif (16 bits) y .png (8 bits) guardan la imagen con el realce; .fits (32 bits flotante), el apilado."));
    gtk_file_chooser_set_extra_widget(GTK_FILE_CHOOSER(d), hint);
    if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        char *p = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        const char *dot = strrchr(p, '.');
        char msg[512];
        int r;
        if (dot && (!strcasecmp(dot, ".fits") || !strcasecmp(dot, ".fit") || !strcasecmp(dot, ".fts")))
            r = pg_write_fits(p, a->result, &a->card, msg, sizeof msg);
        else if (a->final) {
            /* TIFF y PNG: la imagen final, con el realce. */
            if (dot && !strcasecmp(dot, ".png")) r = imgio_write_png(p, a->final, 0, 1, 1.0, msg, sizeof msg);
            else r = pg_write_tiff16(p, a->final, 1.0, msg, sizeof msg);
        } else if (dot && !strcasecmp(dot, ".png")) {
            double b, w;
            imgio_auto_range(a->result, &b, &w);
            r = imgio_write_png(p, a->result, b, w, spin_get(a->gamma_spin), msg, sizeof msg);
        } else r = pg_write_tiff16(p, a->result, 0, msg, sizeof msg);
        if (r) pg_message(a, GTK_MESSAGE_ERROR, "%s", msg);
        else status(a, _("Exportado %s."), p);
        g_free(p);
    }
    gtk_widget_destroy(d);
}

/* ---------- acciones ---------- */

static void act_quit(GtkAction *x, App *a) { (void)x; (void)a; gtk_main_quit(); }
static void act_prefs(GtkAction *x, App *a) { (void)x; pg_prefs_dialog(a); }
static void act_keys(GtkAction *x, App *a) { (void)x; pg_keys_dialog(a); }
static void act_guide(GtkAction *x, App *a) { (void)x; pg_help_dialog(a); }
static void act_about(GtkAction *x, App *a) { (void)x; pg_about_dialog(a); }

static void act_view(GtkRadioAction *x, GtkRadioAction *cur, App *a)
{
    (void)x;
    if (a->filling) return;
    set_view(a, gtk_radio_action_get_current_value(cur));
}

static void act_zoom_in(GtkAction *x, App *a)
{
    (void)x;
    GtkAllocation al;
    gtk_widget_get_allocation(a->area, &al);
    zoom_at(a, 1.4, al.width / 2.0, al.height / 2.0);
}

static void act_zoom_out(GtkAction *x, App *a)
{
    (void)x;
    GtkAllocation al;
    gtk_widget_get_allocation(a->area, &al);
    zoom_at(a, 1 / 1.4, al.width / 2.0, al.height / 2.0);
}

static void act_zoom_fit(GtkAction *x, App *a)
{
    (void)x;
    a->fit = 1;
    gtk_widget_queue_draw(a->area);
}

static void act_night(GtkToggleAction *t, App *a)
{
    if (a->filling) return;
    a->st.night = gtk_toggle_action_get_active(t);
    settings_save(&a->st);
    app_apply_theme(a);
}

static void set_full(App *a, int on)
{
    a->full = on;
    if (on) {
        gtk_widget_hide(a->left_nb);
        gtk_widget_hide(gtk_widget_get_parent(a->right_nb));
        gtk_window_fullscreen(GTK_WINDOW(a->win));
    } else {
        gtk_widget_show(a->left_nb);
        gtk_widget_show(gtk_widget_get_parent(a->right_nb));
        gtk_window_unfullscreen(GTK_WINDOW(a->win));
    }
    a->fit = 1;
}

static void act_full(GtkAction *x, App *a) { (void)x; set_full(a, !a->full); }

static const GtkActionEntry ACTIONS[] = {
    { "FileMenu", NULL, N_("_Archivo"), NULL, NULL, NULL },
    { "ProcMenu", NULL, N_("_Procesar"), NULL, NULL, NULL },
    { "CardMenu", NULL, N_("_Ficha"), NULL, NULL, NULL },
    { "ViewMenu", NULL, N_("_Ver"), NULL, NULL, NULL },
    { "EditMenu", NULL, N_("P_referencias"), NULL, NULL, NULL },
    { "HelpMenu", NULL, N_("Ay_uda"), NULL, NULL, NULL },
    { "Open", GTK_STOCK_OPEN, N_("_Abrir video…"), "<control>o", N_("Video SER o AVI, o una secuencia de imágenes (Ctrl+O)"), G_CALLBACK(act_open) },
    { "Export", GTK_STOCK_SAVE_AS, N_("_Exportar el resultado…"), "<control>e", N_("TIFF de 16 bits, FITS o PNG (Ctrl+E)"), G_CALLBACK(act_export) },
    { "Quit", NULL, N_("_Salir"), "<control>q", NULL, G_CALLBACK(act_quit) },
    { "Analyze", "pg-analyze", N_("_Medir la calidad"), NULL, N_("Nitidez de todos los cuadros (A)"), G_CALLBACK(act_analyze) },
    { "Stack", "pg-stack", N_("A_pilar"), NULL, N_("Alinear y apilar los cuadros elegidos (Intro)"), G_CALLBACK(act_stack) },
    { "Reject", "pg-reject", N_("_Descartar el cuadro"), NULL, N_("Descartar o recuperar el cuadro actual (X)"), G_CALLBACK(act_reject) },
    { "Ref", "pg-ref", N_("Cuadro de _referencia"), NULL, N_("Usar el cuadro actual como referencia del alineado (R)"), G_CALLBACK(act_ref) },
    { "SaveCard", "pg-card", N_("_Guardar como ficha"), NULL, N_("Guardar el resultado con su ficha (F)"), G_CALLBACK(act_save_card) },
    { "DeleteCard", NULL, N_("_Borrar la ficha…"), NULL, NULL, G_CALLBACK(act_delete_card) },
    { "ZoomIn", GTK_STOCK_ZOOM_IN, N_("_Acercar"), NULL, NULL, G_CALLBACK(act_zoom_in) },
    { "ZoomOut", GTK_STOCK_ZOOM_OUT, N_("A_lejar"), NULL, NULL, G_CALLBACK(act_zoom_out) },
    { "ZoomFit", GTK_STOCK_ZOOM_FIT, N_("_Todo"), NULL, NULL, G_CALLBACK(act_zoom_fit) },
    { "Full", GTK_STOCK_FULLSCREEN, N_("_Pantalla completa"), "F11", N_("P o F11; Esc para salir"), G_CALLBACK(act_full) },
    { "Prefs", NULL, N_("_Preferencias…"), NULL, N_("Observador, tema, idioma"), G_CALLBACK(act_prefs) },
    { "Guide", GTK_STOCK_HELP, N_("_Guía de uso"), NULL, NULL, G_CALLBACK(act_guide) },
    { "Keys", NULL, N_("_Teclas"), "F1", NULL, G_CALLBACK(act_keys) },
    { "About", NULL, N_("_Acerca de Sculptor Planetographia"), NULL, NULL, G_CALLBACK(act_about) },
};

static const GtkToggleActionEntry TOGGLE_ACTIONS[] = {
    { "Night", "pg-night", N_("Visión _nocturna"), "F12", N_("Rojo sobre negro (V o F12)"), G_CALLBACK(act_night), FALSE },
};

static const GtkRadioActionEntry VIEW_ACTIONS[] = {
    { "ViewVideo", "pg-video", N_("_Video"), NULL, N_("El video, cuadro a cuadro (1)"), VIEW_VIDEO },
    { "ViewResult", "pg-result", N_("_Resultado"), NULL, N_("El apilado o la ficha abierta (2)"), VIEW_RESULT },
};

static const char *UI =
    "<ui><menubar name='Menu'>"
    "<menu action='FileMenu'><menuitem action='Open'/><menuitem action='Export'/><separator/><menuitem action='Quit'/></menu>"
    "<menu action='ProcMenu'><menuitem action='Analyze'/><menuitem action='Stack'/><separator/>"
    "<menuitem action='Reject'/><menuitem action='Ref'/></menu>"
    "<menu action='CardMenu'><menuitem action='SaveCard'/><separator/><menuitem action='DeleteCard'/></menu>"
    "<menu action='ViewMenu'><menuitem action='ViewVideo'/><menuitem action='ViewResult'/><separator/>"
    "<menuitem action='ZoomIn'/><menuitem action='ZoomOut'/><menuitem action='ZoomFit'/><separator/>"
    "<menuitem action='Night'/><menuitem action='Full'/></menu>"
    "<menu action='EditMenu'><menuitem action='Prefs'/></menu>"
    "<menu action='HelpMenu'><menuitem action='Guide'/><menuitem action='Keys'/><menuitem action='About'/></menu>"
    "</menubar>"
    "<toolbar name='Tools'><toolitem action='Open'/><separator/>"
    "<toolitem action='ViewVideo'/><toolitem action='ViewResult'/><separator/>"
    "<toolitem action='Analyze'/><toolitem action='Reject'/><toolitem action='Ref'/><toolitem action='Stack'/><separator/>"
    "<toolitem action='SaveCard'/><toolitem action='Export'/><separator/><toolitem action='Night'/></toolbar></ui>";

/* ---------- teclado ---------- */

static gboolean on_key(GtkWidget *w, GdkEventKey *e, App *a)
{
    (void)w;
    if (a->busy) {
        if (e->keyval == GDK_Escape) a->cancel = 1;
        return TRUE;
    }
    GtkWidget *f = gtk_window_get_focus(GTK_WINDOW(a->win));
    if (f && (GTK_IS_ENTRY(f) || GTK_IS_TEXT_VIEW(f))) {
        if (e->keyval == GDK_Escape) { gtk_widget_grab_focus(a->area); return TRUE; }
        return FALSE;   /* mientras se escribe, las letras son letras */
    }
    if (e->state & (GDK_CONTROL_MASK | GDK_MOD1_MASK)) return FALSE;
    switch (e->keyval) {
    case GDK_1: set_view(a, VIEW_VIDEO); return TRUE;
    case GDK_2: set_view(a, VIEW_RESULT); return TRUE;
    case GDK_space: toggle_play(a); return TRUE;
    case GDK_Left: if (a->video) { set_view(a, VIEW_VIDEO); load_frame(a, a->cur - 1); } return TRUE;
    case GDK_Right: if (a->video) { set_view(a, VIEW_VIDEO); load_frame(a, a->cur + 1); } return TRUE;
    case GDK_Page_Up: if (a->video) { set_view(a, VIEW_VIDEO); load_frame(a, a->cur - 50); } return TRUE;
    case GDK_Page_Down: if (a->video) { set_view(a, VIEW_VIDEO); load_frame(a, a->cur + 50); } return TRUE;
    case GDK_Home: if (a->video) { set_view(a, VIEW_VIDEO); load_frame(a, 0); } return TRUE;
    case GDK_End: if (a->video) { set_view(a, VIEW_VIDEO); load_frame(a, a->nframes - 1); } return TRUE;
    case GDK_b: case GDK_B: goto_best(a); return TRUE;
    case GDK_a: case GDK_A: analyze(a); return TRUE;
    case GDK_x: case GDK_X: toggle_reject(a); return TRUE;
    case GDK_r: case GDK_R: set_reference(a); return TRUE;
    case GDK_Return: case GDK_KP_Enter: stack(a); return TRUE;
    case GDK_f: case GDK_F: save_card(a); return TRUE;
    case GDK_h: case GDK_H: suggest_wavelets(a); set_view(a, VIEW_RESULT); return TRUE;
    case GDK_l: case GDK_L: auto_levels(a); return TRUE;
    case GDK_c: case GDK_C: color_grid(a); return TRUE;
    case GDK_u: case GDK_U: apply_habit(a); set_view(a, VIEW_RESULT); return TRUE;
    case GDK_d: case GDK_D:
        a->show_raw = !a->show_raw;
        a->shown_dirty = 1;
        set_view(a, VIEW_RESULT);
        gtk_widget_queue_draw(a->area);
        return TRUE;
    case GDK_g: case GDK_G:
        a->st.graph = (a->st.graph + 1) % GRAPH_COUNT;
        gtk_combo_box_set_active(GTK_COMBO_BOX(a->graph_combo), a->st.graph);
        return TRUE;
    case GDK_plus: case GDK_KP_Add: case GDK_equal: act_zoom_in(NULL, a); return TRUE;
    case GDK_minus: case GDK_KP_Subtract: act_zoom_out(NULL, a); return TRUE;
    case GDK_0: case GDK_KP_0: act_zoom_fit(NULL, a); return TRUE;
    case GDK_p: case GDK_P: case GDK_F11: set_full(a, !a->full); return TRUE;
    case GDK_v: case GDK_V: {
        GtkAction *ac = gtk_action_group_get_action(a->actions, "Night");
        gtk_toggle_action_set_active(GTK_TOGGLE_ACTION(ac), !gtk_toggle_action_get_active(GTK_TOGGLE_ACTION(ac)));
        return TRUE;
    }
    case GDK_Escape: if (a->full) set_full(a, 0); else stop_play(a); return TRUE;
    default: break;
    }
    return FALSE;
}

/* ---------- construcción ---------- */

static GtkWidget *frame_box(const char *title, GtkWidget *child)
{
    GtkWidget *f = gtk_frame_new(title);
    if (GTK_IS_CONTAINER(child)) gtk_container_set_border_width(GTK_CONTAINER(child), 4);
    else if (GTK_IS_MISC(child)) gtk_misc_set_padding(GTK_MISC(child), 4, 4);
    gtk_container_add(GTK_CONTAINER(f), child);
    return f;
}

static GtkWidget *wrap_label(const char *text)
{
    GtkWidget *l = gtk_label_new(text);
    gtk_misc_set_alignment(GTK_MISC(l), 0, 0);
    gtk_label_set_line_wrap(GTK_LABEL(l), TRUE);
    gtk_widget_set_size_request(l, 226, -1);
    return l;
}

static GtkWidget *small_note(const char *markup)
{
    GtkWidget *l = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(l), markup);
    gtk_misc_set_alignment(GTK_MISC(l), 0, 0);
    gtk_label_set_line_wrap(GTK_LABEL(l), TRUE);
    gtk_widget_set_size_request(l, 226, -1);
    return l;
}

static GtkWidget *spin(double lo, double hi, double step, int digits)
{
    GtkWidget *s = gtk_spin_button_new_with_range(lo, hi, step);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(s), (guint)digits);
    gtk_entry_set_width_chars(GTK_ENTRY(s), 7);
    return s;
}

/* Una fila «rótulo  control» en una tabla de dos columnas. */
static GtkWidget *trow(GtkWidget *t, int r, const char *label, GtkWidget *w)
{
    GtkWidget *l = gtk_label_new(label);
    gtk_misc_set_alignment(GTK_MISC(l), 0, 0.5);
    gtk_table_attach(GTK_TABLE(t), l, 0, 1, r, r + 1, GTK_FILL, GTK_FILL, 2, 2);
    gtk_table_attach(GTK_TABLE(t), w, 1, 2, r, r + 1, GTK_EXPAND | GTK_FILL, GTK_FILL, 2, 2);
    return w;
}

static GtkWidget *combo(const char **items, int n, int translate)
{
    GtkWidget *c = gtk_combo_box_new_text();
    for (int i = 0; i < n; i++) gtk_combo_box_append_text(GTK_COMBO_BOX(c), translate ? _(items[i]) : items[i]);
    gtk_widget_set_can_focus(c, FALSE);
    return c;
}

static GtkWidget *page(GtkWidget *nb, const char *title)
{
    GtkWidget *v = gtk_vbox_new(FALSE, 6);
    gtk_container_set_border_width(GTK_CONTAINER(v), 4);
    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_add_with_viewport(GTK_SCROLLED_WINDOW(sc), v);
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), sc, gtk_label_new(title));
    return v;
}

static GtkWidget *action_button(App *a, const char *name)
{
    GtkWidget *b = gtk_button_new();
    gtk_activatable_set_related_action(GTK_ACTIVATABLE(b), gtk_action_group_get_action(a->actions, name));
    gtk_widget_set_can_focus(b, FALSE);
    return b;
}

#define CONNECT(w, sig, cb) g_signal_connect(w, sig, G_CALLBACK(cb), a)

static void build_right(App *a)
{
    a->right_nb = gtk_notebook_new();
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(a->right_nb), TRUE);
    GtkWidget *v, *t;

    /* Video */
    v = page(a->right_nb, _("Video"));
    a->video_label = wrap_label("");
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Archivo"), a->video_label), FALSE, FALSE, 0);
    t = gtk_table_new(4, 2, FALSE);
    static const char *CFA[] = { "mono", "RGGB", "GRBG", "GBRG", "BGGR" };
    a->cfa_combo = trow(t, 0, _("Mosaico:"), combo(CFA, 5, 0));
    a->debayer_check = gtk_check_button_new_with_label(_("Pasar a color (debayer bilineal)"));
    gtk_widget_set_can_focus(a->debayer_check, FALSE);
    gtk_table_attach(GTK_TABLE(t), a->debayer_check, 0, 2, 1, 2, GTK_FILL, GTK_FILL, 2, 2);
    a->first_spin = trow(t, 2, _("Desde el cuadro:"), spin(1, 1, 1, 0));
    a->last_spin = trow(t, 3, _("Hasta el cuadro:"), spin(1, 1, 1, 0));
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Color y rango"), t), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), small_note(_("<small>Algunas cámaras graban mal el mosaico: si los colores salen "
                                              "cambiados, probar otro. Un video en blanco y negro de una cámara color "
                                              "muestra una trama fina: elegir su mosaico.</small>")), FALSE, FALSE, 0);
    t = gtk_table_new(2, 2, FALSE);
    a->gamma_spin = trow(t, 0, _("Gamma:"), spin(0.2, 5, 0.05, 2));
    spin_set(a->gamma_spin, 1.0);
    a->auto_check = gtk_check_button_new_with_label(_("Estirar el brillo de cada cuadro"));
    gtk_widget_set_can_focus(a->auto_check, FALSE);
    gtk_table_attach(GTK_TABLE(t), a->auto_check, 0, 2, 1, 2, GTK_FILL, GTK_FILL, 2, 2);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Presentación"), t), FALSE, FALSE, 0);

    /* Calidad */
    v = page(a->right_nb, _("Calidad"));
    t = gtk_table_new(5, 2, FALSE);
    a->target_combo = trow(t, 0, _("Objetivo:"), combo(PG_PLANETS, pg_planet_count(), 1));
    gtk_widget_set_tooltip_text(a->target_combo, _("Cada objetivo recuerda los últimos parámetros con que se apiló. "
                                                   "Sol y Luna empiezan en superficie, con puntos de alineado"));
    static const char *MD[] = { N_("disco (planeta)"), N_("superficie (puntos)") };
    a->mode_combo = trow(t, 1, _("Modo:"), combo(MD, 2, 1));
    gtk_widget_set_tooltip_text(a->mode_combo, _("Disco: se centra el planeta y se alinea entero. Superficie: el objeto llena "
                                                 "el cuadro (Sol, Luna); cada zona se alinea por su cuenta con puntos de "
                                                 "alineado y se queda con sus mejores cuadros, como AutoStakkert"));
    a->ap_spin = trow(t, 2, _("Punto de alineado (px):"), spin(48, 600, 8, 0));
    a->mono_check = gtk_check_button_new_with_label(_("Solo el brillo (un plano)"));
    gtk_widget_set_tooltip_text(a->mono_check, _("Apilar solo la luminancia: el Sol en continuo o en luz blanca, la Luna. "
                                                 "Gasta un tercio de memoria"));
    gtk_widget_set_can_focus(a->mono_check, FALSE);
    gtk_table_attach(GTK_TABLE(t), a->mono_check, 0, 2, 3, 4, GTK_FILL, GTK_FILL, 2, 2);
    a->dust_check = gtk_check_button_new_with_label(_("Quitar el polvo del sensor"));
    gtk_widget_set_tooltip_text(a->dust_check, _("Superficie: mide las motas de polvo en el promedio de los cuadros y las divide. "
                                                 "Hace falta cuando el Sol cruza el cuadro sin seguimiento: si no, el polvo, que "
                                                 "no se mueve, atrae el alineado"));
    gtk_widget_set_can_focus(a->dust_check, FALSE);
    gtk_table_attach(GTK_TABLE(t), a->dust_check, 0, 2, 4, 5, GTK_FILL, GTK_FILL, 2, 2);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Objetivo"), t), FALSE, FALSE, 0);
    t = gtk_table_new(5, 2, FALSE);
    a->roi_spin = trow(t, 0, _("Ventana (px, 0 auto):"), spin(0, 4096, 16, 0));
    a->track_check = gtk_check_button_new_with_label(_("Seguir al planeta en cada cuadro"));
    gtk_widget_set_can_focus(a->track_check, FALSE);
    gtk_table_attach(GTK_TABLE(t), a->track_check, 0, 2, 1, 2, GTK_FILL, GTK_FILL, 2, 2);
    a->thresh_spin = trow(t, 2, _("Umbral del disco (%):"), spin(2, 90, 1, 0));
    static const char *Q[] = { N_("laplaciano"), N_("gradiente"), N_("Brenner") };
    a->quality_combo = trow(t, 3, _("Nitidez por:"), combo(Q, 3, 1));
    a->blur_spin = trow(t, 4, _("Suavizado contra ruido (σ px):"), spin(0, 4, 0.1, 1));
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Recorte y medida"), t), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), action_button(a, "Analyze"), FALSE, FALSE, 0);
    a->analyze_label = wrap_label("");
    gtk_box_pack_start(GTK_BOX(v), a->analyze_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), small_note(_("<small>La ventana es el recorte alrededor del planeta que se mide y "
                                              "se apila (automática: 1,6 veces el disco). Sin seguir al planeta queda fija: "
                                              "Mayús+clic en el video pone su centro. Con video ruidoso, subir el suavizado "
                                              "para que la nota no premie el ruido.</small>")), FALSE, FALSE, 0);
    GtkWidget *hb = gtk_hbox_new(TRUE, 2);
    gtk_box_pack_start(GTK_BOX(hb), action_button(a, "Reject"), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hb), action_button(a, "Ref"), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("El cuadro actual"), hb), FALSE, FALSE, 0);

    /* Apilado */
    v = page(a->right_nb, _("Apilado"));
    t = gtk_table_new(4, 2, FALSE);
    a->pct_radio = gtk_radio_button_new_with_label(NULL, _("Mejores (%):"));
    a->count_radio = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(a->pct_radio), _("Mejores (cuadros):"));
    gtk_widget_set_can_focus(a->pct_radio, FALSE);
    gtk_widget_set_can_focus(a->count_radio, FALSE);
    a->pct_spin = spin(0.1, 100, 1, 1);
    a->count_spin = spin(1, 100000, 50, 0);
    gtk_table_attach(GTK_TABLE(t), a->pct_radio, 0, 1, 0, 1, GTK_FILL, GTK_FILL, 2, 2);
    gtk_table_attach(GTK_TABLE(t), a->pct_spin, 1, 2, 0, 1, GTK_EXPAND | GTK_FILL, GTK_FILL, 2, 2);
    gtk_table_attach(GTK_TABLE(t), a->count_radio, 0, 1, 1, 2, GTK_FILL, GTK_FILL, 2, 2);
    gtk_table_attach(GTK_TABLE(t), a->count_spin, 1, 2, 1, 2, GTK_EXPAND | GTK_FILL, GTK_FILL, 2, 2);
    a->minq_spin = trow(t, 2, _("Y con calidad ≥ (%):"), spin(0, 100, 1, 0));
    a->weight_check = gtk_check_button_new_with_label(_("Pesar por calidad"));
    gtk_widget_set_can_focus(a->weight_check, FALSE);
    gtk_table_attach(GTK_TABLE(t), a->weight_check, 0, 2, 3, 4, GTK_FILL, GTK_FILL, 2, 2);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Cuadros que entran"), t), FALSE, FALSE, 0);
    t = gtk_table_new(3, 2, FALSE);
    static const char *AL[] = { N_("centroide"), N_("+ correlación de fase") };
    a->align_combo = trow(t, 0, _("Alineado:"), combo(AL, 2, 1));
    static const char *RF[] = { N_("el mejor cuadro"), N_("promedio de mejores") };
    a->ref_combo = trow(t, 1, _("Referencia:"), combo(RF, 2, 1));
    a->refn_spin = trow(t, 2, _("Cuántos promediar:"), spin(2, 200, 1, 0));
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Alineado"), t), FALSE, FALSE, 0);
    t = gtk_table_new(3, 2, FALSE);
    static const char *IP[] = { N_("Lanczos-3"), N_("bilineal") };
    a->interp_combo = trow(t, 0, _("Corrimiento:"), combo(IP, 2, 1));
    gtk_widget_set_tooltip_text(a->interp_combo, _("Cómo se corre cada cuadro una fracción de píxel. Lanczos-3 conserva el detalle "
                                                   "fino; el bilineal lo suaviza un poco"));
    static const char *DZ[] = { N_("no"), "1,5×", "2×", "3×" };
    a->drizzle_combo = trow(t, 1, _("Drizzle:"), combo(DZ, 4, 1));
    gtk_widget_set_tooltip_text(a->drizzle_combo, _("Sirve cuando el píxel es grande para el telescopio (submuestreado). Con "
                                                    "f/15 y píxeles chicos no agrega detalle: solo agranda y suma ruido"));
    a->resample_combo = trow(t, 2, _("Ampliar (Lanczos):"), combo(DZ, 4, 1));
    gtk_widget_set_tooltip_text(a->resample_combo, _("Agranda el apilado antes del realce: no agrega detalle, pero las "
                                                     "wavelets trabajan en pasos más finos y se ve más grande"));
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Resultado"), t), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), action_button(a, "Stack"), FALSE, FALSE, 0);
    a->stack_label = wrap_label("");
    gtk_box_pack_start(GTK_BOX(v), a->stack_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), small_note(_("<small>El centroide alinea el disco entero; la correlación de fase "
                                              "afina con el detalle (bandas, manchas) hasta una fracción de píxel. Un cuadro "
                                              "elegido con R pasa a ser la referencia. El gráfico de abajo, en «deriva», "
                                              "muestra cuánto se movió el planeta.</small>")), FALSE, FALSE, 0);

    /* Wavelets */
    v = page(a->right_nb, _("Wavelets"));
    t = gtk_table_new(PG_WL_LAYERS + 1, 3, FALSE);
    GtkWidget *hl = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(hl), _("<small>capa</small>"));
    gtk_table_attach(GTK_TABLE(t), hl, 0, 1, 0, 1, GTK_FILL, GTK_FILL, 2, 0);
    hl = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(hl), _("<small>realce</small>"));
    gtk_table_attach(GTK_TABLE(t), hl, 1, 2, 0, 1, GTK_FILL, GTK_FILL, 2, 0);
    hl = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(hl), _("<small>ruido</small>"));
    gtk_table_attach(GTK_TABLE(t), hl, 2, 3, 0, 1, GTK_FILL, GTK_FILL, 2, 0);
    for (int k = 0; k < PG_WL_LAYERS; k++) {
        a->wl_dot[k] = gtk_label_new("");
        gtk_misc_set_alignment(GTK_MISC(a->wl_dot[k]), 0, 0.5);
        gtk_table_attach(GTK_TABLE(t), a->wl_dot[k], 0, 1, k + 1, k + 2, GTK_FILL, GTK_FILL, 2, 0);
        a->wl_scale[k] = gtk_hscale_new_with_range(0, 15, 0.1);
        gtk_scale_set_digits(GTK_SCALE(a->wl_scale[k]), 1);
        gtk_scale_set_value_pos(GTK_SCALE(a->wl_scale[k]), GTK_POS_RIGHT);
        gtk_widget_set_can_focus(a->wl_scale[k], FALSE);
        gtk_widget_set_size_request(a->wl_scale[k], 80, -1);
        gtk_table_attach(GTK_TABLE(t), a->wl_scale[k], 1, 2, k + 1, k + 2, GTK_EXPAND | GTK_FILL, GTK_FILL, 2, 0);
        a->wl_dn[k] = small_spin(0, 3, 0.1, 1);
        gtk_widget_set_tooltip_text(a->wl_dn[k], _("Quitar ruido de la capa: umbral en desviaciones del ruido (0 nada, 1 suave, 2 fuerte)"));
        gtk_table_attach(GTK_TABLE(t), a->wl_dn[k], 2, 3, k + 1, k + 2, GTK_FILL, GTK_FILL, 2, 0);
    }
    GtkWidget *lv = gtk_vbox_new(FALSE, 2);
    gtk_box_pack_start(GTK_BOX(lv), t, FALSE, FALSE, 0);
    GtkWidget *st = gtk_table_new(3, 2, FALSE);
    static const char *SCH[] = { N_("diádico"), N_("lineal") };
    a->scheme_combo = trow(st, 0, _("Esquema:"), combo(SCH, 2, 1));
    gtk_widget_set_tooltip_text(a->scheme_combo, _("Diádico: capas de 1, 2, 4, 8, 16 y 32 px, cada una el doble de la anterior. "
                                                   "Lineal: capas de σ = primera, primera + paso…, todas en el detalle fino, como "
                                                   "el esquema lineal de RegiStax"));
    a->wl_first_spin = trow(st, 1, _("Primera capa (σ, px):"), small_spin(0.5, 4, 0.1, 1));
    a->wl_step_spin = trow(st, 2, _("Paso (px):"), small_spin(0.2, 4, 0.1, 1));
    gtk_widget_set_tooltip_text(a->wl_first_spin, _("σ de la capa 1 en px (RegiStax: «initial layer»)"));
    gtk_widget_set_tooltip_text(a->wl_step_spin, _("Cuánto crece σ de una capa a la siguiente (RegiStax: «step increment»)"));
    gtk_box_pack_start(GTK_BOX(lv), st, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Capas (1 la más fina)"), lv), FALSE, FALSE, 0);
    a->wl_lum_check = gtk_check_button_new_with_label(_("Realzar solo el brillo"));
    gtk_widget_set_tooltip_text(a->wl_lum_check, _("Las wavelets van sobre la luminancia: no levantan el ruido de color"));
    gtk_widget_set_can_focus(a->wl_lum_check, FALSE);
    gtk_box_pack_start(GTK_BOX(v), a->wl_lum_check, FALSE, FALSE, 0);
    hb = gtk_hbox_new(FALSE, 4);
    gtk_box_pack_start(GTK_BOX(hb), gtk_label_new(_("Pista:")), FALSE, FALSE, 0);
    static const char *BD[] = { N_("prudente"), N_("al límite") };
    a->bold_combo = combo(BD, 2, 1);
    gtk_widget_set_tooltip_text(a->bold_combo, _("Prudente: sin grano visible. Al límite: como un final afilado a mano hasta "
                                                 "antes de ver artefactos (algo de grano, controles en amarillo)"));
    gtk_box_pack_start(GTK_BOX(hb), a->bold_combo, FALSE, FALSE, 0);
    GtkWidget *zero = gtk_button_new_with_label(_("En cero"));
    gtk_widget_set_can_focus(zero, FALSE);
    CONNECT(zero, "clicked", on_wl_reset);
    gtk_box_pack_end(GTK_BOX(hb), zero, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), hb, FALSE, FALSE, 0);
    hb = gtk_hbox_new(TRUE, 2);
    GtkWidget *bt = gtk_button_new_with_label(_("Sugerir (H)"));
    gtk_widget_set_can_focus(bt, FALSE);
    CONNECT(bt, "clicked", on_suggest);
    gtk_box_pack_start(GTK_BOX(hb), bt, TRUE, TRUE, 0);
    a->habit_btn = gtk_button_new_with_label(_("Mi promedio (U)"));
    gtk_widget_set_can_focus(a->habit_btn, FALSE);
    gtk_widget_set_tooltip_text(a->habit_btn, _("El promedio de las recetas que guardaste con esta cámara y este telescopio"));
    CONNECT(a->habit_btn, "clicked", on_habit);
    gtk_box_pack_start(GTK_BOX(hb), a->habit_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(v), hb, FALSE, FALSE, 0);
    a->check_label = wrap_label("");
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Cómo viene"), a->check_label), FALSE, FALSE, 0);
    a->hint_label = wrap_label("");
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Pista"), a->hint_label), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), small_note(_("<small>Cada capa es el detalle de un tamaño: la 1 de un píxel, la 2 de dos, la 3 de cuatro… "
                                              "El realce multiplica ese detalle por 1 + el valor. Ir de a poco y comparar con D "
                                              "(antes y después). El punto de cada capa se pone amarillo o rojo cuando empieza a "
                                              "levantar grano o halos.</small>")), FALSE, FALSE, 0);

    /* Color */
    v = page(a->right_nb, _("Color"));
    t = gtk_table_new(3, 3, FALSE);
    static const char *CH[] = { N_("R (x, y):"), N_("B (x, y):") };
    for (int c = 0; c < 2; c++) {
        GtkWidget *l = gtk_label_new(_(CH[c]));
        gtk_misc_set_alignment(GTK_MISC(l), 0, 0.5);
        gtk_table_attach(GTK_TABLE(t), l, 0, 1, c, c + 1, GTK_FILL, GTK_FILL, 2, 2);
        for (int j = 0; j < 2; j++) {
            a->sh_spin[c][j] = small_spin(-20, 20, 0.05, 2);
            gtk_table_attach(GTK_TABLE(t), a->sh_spin[c][j], 1 + j, 2 + j, c, c + 1, GTK_FILL, GTK_FILL, 2, 2);
        }
    }
    GtkWidget *cv = gtk_vbox_new(FALSE, 3);
    gtk_box_pack_start(GTK_BOX(cv), t, FALSE, FALSE, 0);
    bt = gtk_button_new_with_label(_("Alinear R y B con G"));
    gtk_widget_set_can_focus(bt, FALSE);
    CONNECT(bt, "clicked", on_auto_rgb);
    gtk_box_pack_start(GTK_BOX(cv), bt, FALSE, FALSE, 0);
    t = gtk_table_new(1, 2, FALSE);
    a->alt_spin = trow(t, 0, _("Altura del planeta (°, 0 no sé):"), spin(0, 90, 1, 0));
    gtk_box_pack_start(GTK_BOX(cv), t, FALSE, FALSE, 0);
    a->disp_label = wrap_label("");
    gtk_box_pack_start(GTK_BOX(cv), a->disp_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Corrimiento de los canales (px)"), cv), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), small_note(_("<small>La atmósfera separa los colores: cerca del horizonte el planeta tiene "
                                              "un borde azul de un lado y rojo del otro. Alinear los canales lo corrige, a "
                                              "fracciones de píxel.</small>")), FALSE, FALSE, 0);
    t = gtk_table_new(4, 2, FALSE);
    static const char *WB[] = { N_("Rojo (×):"), N_("Verde (×):"), N_("Azul (×):") };
    for (int c = 0; c < 3; c++) a->wb_spin[c] = trow(t, c, _(WB[c]), spin(0.1, 4, 0.01, 2));
    a->sat_spin = trow(t, 3, _("Saturación (×):"), spin(0, 3, 0.05, 2));
    cv = gtk_vbox_new(FALSE, 3);
    gtk_box_pack_start(GTK_BOX(cv), t, FALSE, FALSE, 0);
    hb = gtk_hbox_new(TRUE, 2);
    bt = gtk_button_new_with_label(_("Planeta neutro"));
    gtk_widget_set_can_focus(bt, FALSE);
    gtk_widget_set_tooltip_text(bt, _("Ganancias para que el planeta salga gris en promedio"));
    CONNECT(bt, "clicked", on_auto_wb);
    gtk_box_pack_start(GTK_BOX(hb), bt, TRUE, TRUE, 0);
    bt = gtk_button_new_with_label(_("Como la cámara"));
    gtk_widget_set_can_focus(bt, FALSE);
    CONNECT(bt, "clicked", on_wb_reset);
    gtk_box_pack_start(GTK_BOX(hb), bt, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(cv), hb, FALSE, FALSE, 0);
    bt = gtk_button_new_with_label(_("Ajuste visual de color… (C)"));
    gtk_widget_set_can_focus(bt, FALSE);
    gtk_widget_set_tooltip_text(bt, _("Variantes de color lado a lado: elegir la más natural"));
    CONNECT(bt, "clicked", on_color_grid);
    gtk_box_pack_start(GTK_BOX(cv), bt, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Balance de blancos"), cv), FALSE, FALSE, 0);

    /* Ajustes */
    v = page(a->right_nb, _("Ajustes"));
    a->hist = gtk_drawing_area_new();
    gtk_widget_set_size_request(a->hist, -1, 70);
    CONNECT(a->hist, "expose-event", on_hist_expose);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Histograma"), a->hist), FALSE, FALSE, 0);
    t = gtk_table_new(6, 2, FALSE);
    a->black_spin = trow(t, 0, _("Negro (%):"), spin(-20, 100, 0.5, 1));
    a->white_spin = trow(t, 1, _("Blanco (%):"), spin(1, 300, 0.5, 1));
    a->gamma2_spin = trow(t, 2, _("Gamma:"), spin(0.2, 5, 0.05, 2));
    a->bright_spin = trow(t, 3, _("Brillo (%):"), spin(-50, 50, 1, 0));
    a->contrast_spin = trow(t, 4, _("Contraste (×):"), spin(0.2, 3, 0.05, 2));
    a->target_spin = trow(t, 5, _("Planeta hasta (%):"), spin(20, 100, 1, 0));
    spin_set(a->target_spin, 80);
    gtk_widget_set_tooltip_text(a->target_spin, _("Para «Automático»: hasta dónde llega lo más brillante del planeta (lineal). "
                                                  "Cambia con el planeta de la ficha: Saturno 68 %, Júpiter 72 %, Venus 95 %"));
    cv = gtk_vbox_new(FALSE, 3);
    gtk_box_pack_start(GTK_BOX(cv), t, FALSE, FALSE, 0);
    hb = gtk_hbox_new(TRUE, 2);
    bt = gtk_button_new_with_label(_("Automático (L)"));
    gtk_widget_set_can_focus(bt, FALSE);
    CONNECT(bt, "clicked", on_auto_levels);
    gtk_box_pack_start(GTK_BOX(hb), bt, TRUE, TRUE, 0);
    bt = gtk_button_new_with_label(_("Sin ajustes"));
    gtk_widget_set_can_focus(bt, FALSE);
    CONNECT(bt, "clicked", on_levels_reset);
    gtk_box_pack_start(GTK_BOX(hb), bt, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(cv), hb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Niveles"), cv), FALSE, FALSE, 0);
    t = gtk_table_new(3, 2, FALSE);
    a->usm_r_spin = trow(t, 0, _("Radio (px):"), spin(0.3, 10, 0.1, 1));
    a->usm_a_spin = trow(t, 1, _("Cantidad:"), spin(0, 5, 0.05, 2));
    a->usm_t_spin = trow(t, 2, _("Umbral (%):"), spin(0, 10, 0.1, 1));
    gtk_widget_set_tooltip_text(a->usm_a_spin, _("Máscara de desenfoque, como «Enfocar» de GIMP, después de las wavelets. "
                                                 "0 nada; 0,5 suave; 1 fuerte. El umbral deja quieto el ruido"));
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Enfocar al final"), t), FALSE, FALSE, 0);
    t = gtk_table_new(2, 2, FALSE);
    a->rot_spin = trow(t, 0, _("Girar (°):"), spin(-180, 180, 0.5, 1));
    hb = gtk_hbox_new(FALSE, 4);
    a->fliph_check = gtk_check_button_new_with_label(_("Espejo ↔"));
    a->flipv_check = gtk_check_button_new_with_label(_("Espejo ↕"));
    gtk_widget_set_can_focus(a->fliph_check, FALSE);
    gtk_widget_set_can_focus(a->flipv_check, FALSE);
    gtk_box_pack_start(GTK_BOX(hb), a->fliph_check, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hb), a->flipv_check, FALSE, FALSE, 0);
    gtk_table_attach(GTK_TABLE(t), hb, 0, 2, 1, 2, GTK_FILL, GTK_FILL, 2, 2);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Orientación"), t), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), small_note(_("<small>Los niveles se aplican después de las wavelets: el negro y el blanco "
                                              "son porcentajes del apilado normalizado (lo más brillante = 100). Las marcas "
                                              "naranjas del histograma los muestran.</small>")), FALSE, FALSE, 0);

    /* Escala */
    v = page(a->right_nb, _("Escala"));
    t = gtk_table_new(4, 2, FALSE);
    a->aperture_spin = trow(t, 0, _("Abertura del telescopio (mm):"), spin(20, 2000, 1, 0));
    a->pixel_spin = trow(t, 1, _("Píxel de la cámara (µm):"), spin(0.5, 30, 0.01, 2));
    a->focal_spin = trow(t, 2, _("Focal del telescopio (mm):"), spin(50, 20000, 10, 0));
    a->barlow_spin = trow(t, 3, _("Barlow (×):"), spin(0.3, 10, 0.1, 2));
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Equipo"), t), FALSE, FALSE, 0);
    a->scale_label = wrap_label("");
    gtk_box_pack_start(GTK_BOX(v), a->scale_label, FALSE, FALSE, 0);
    t = gtk_table_new(1, 2, FALSE);
    a->diam_spin = trow(t, 0, _("Diámetro del planeta (″):"), spin(0, 2000, 0.1, 2));
    GtkWidget *mv = gtk_vbox_new(FALSE, 3);
    gtk_box_pack_start(GTK_BOX(mv), t, FALSE, FALSE, 0);
    GtkWidget *mb = gtk_button_new_with_label(_("Medir el disco en el resultado"));
    gtk_widget_set_can_focus(mb, FALSE);
    CONNECT(mb, "clicked", on_measure);
    gtk_box_pack_start(GTK_BOX(mv), mb, FALSE, FALSE, 0);
    a->measure_label = wrap_label("");
    gtk_box_pack_start(GTK_BOX(mv), a->measure_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Escala medida"), mv), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), small_note(_("<small>Con el diámetro ecuatorial aparente del planeta en la fecha "
                                              "(de una efeméride), el disco medido da la escala real, la focal efectiva y "
                                              "cuánto aumenta de verdad la barlow.</small>")), FALSE, FALSE, 0);

    /* Ficha */
    v = page(a->right_nb, _("Ficha"));
    t = gtk_table_new(6, 2, FALSE);
    a->planet_combo = trow(t, 0, _("Planeta:"), combo(PG_PLANETS, pg_planet_count(), 1));
    CONNECT(a->planet_combo, "changed", on_planet_changed);
    a->date_entry = trow(t, 1, _("Fecha (UTC):"), gtk_entry_new());
    a->instr_entry = trow(t, 2, _("Instrumento:"), gtk_entry_new());
    a->camera_entry = trow(t, 3, _("Cámara:"), gtk_entry_new());
    a->filter_entry2 = trow(t, 4, _("Filtro:"), gtk_entry_new());
    a->tags_entry = trow(t, 5, _("Etiquetas:"), gtk_entry_new());
    gtk_widget_set_tooltip_text(a->tags_entry, _("Separadas por comas: GRS, tránsito de Ío, buen seeing…"));
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Datos"), t), FALSE, FALSE, 0);
    a->notes_view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(a->notes_view), GTK_WRAP_WORD);
    GtkWidget *ns = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(ns), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(ns), GTK_SHADOW_IN);
    gtk_widget_set_size_request(ns, -1, 80);
    gtk_container_add(GTK_CONTAINER(ns), a->notes_view);
    gtk_box_pack_start(GTK_BOX(v), frame_box(_("Notas"), ns), FALSE, FALSE, 0);
    GtkWidget *sb = gtk_button_new_with_label(_("Guardar la ficha (F)"));
    gtk_widget_set_can_focus(sb, FALSE);
    CONNECT(sb, "clicked", btn_save_card);
    gtk_box_pack_start(GTK_BOX(v), sb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(v), action_button(a, "Export"), FALSE, FALSE, 0);
    a->card_label = gtk_label_new("");
    gtk_misc_set_alignment(GTK_MISC(a->card_label), 0, 0);
    gtk_label_set_line_wrap(GTK_LABEL(a->card_label), TRUE);
    gtk_widget_set_size_request(a->card_label, 226, -1);
    gtk_box_pack_start(GTK_BOX(v), a->card_label, FALSE, FALSE, 0);

    params_to_ui(a);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->bold_combo), a->hint_bold);
    g_signal_connect_swapped(a->camera_entry, "changed", G_CALLBACK(update_habit), a);
    g_signal_connect_swapped(a->instr_entry, "changed", G_CALLBACK(update_habit), a);
    pg_enhance_default(&a->enh);
    enh_to_ui(a);
    for (int k = 0; k < PG_WL_LAYERS; k++) {
        CONNECT(a->wl_scale[k], "value-changed", on_enh_param);
        if (k == 0) {
            CONNECT(a->target_combo, "changed", on_target);
            CONNECT(a->mode_combo, "changed", on_mode);
            CONNECT(a->ap_spin, "value-changed", on_mode);
            CONNECT(a->mono_check, "toggled", on_select_param);
            CONNECT(a->dust_check, "toggled", on_mode);
            CONNECT(a->usm_r_spin, "value-changed", on_enh_param);
            CONNECT(a->usm_a_spin, "value-changed", on_enh_param);
            CONNECT(a->usm_t_spin, "value-changed", on_enh_param);
            CONNECT(a->scheme_combo, "changed", on_scheme);
            CONNECT(a->wl_first_spin, "value-changed", on_scheme);
            CONNECT(a->wl_step_spin, "value-changed", on_scheme);
            CONNECT(a->bold_combo, "changed", on_bold);
            CONNECT(a->interp_combo, "changed", on_select_param);
            CONNECT(a->drizzle_combo, "changed", on_select_param);
            CONNECT(a->resample_combo, "changed", on_select_param);
        }
        CONNECT(a->wl_dn[k], "value-changed", on_enh_param);
    }
    CONNECT(a->wl_lum_check, "toggled", on_enh_param);
    for (int c = 0; c < 2; c++)
        for (int j = 0; j < 2; j++) CONNECT(a->sh_spin[c][j], "value-changed", on_enh_param);
    for (int c = 0; c < 3; c++) CONNECT(a->wb_spin[c], "value-changed", on_enh_param);
    GtkWidget *ew[] = { a->sat_spin, a->black_spin, a->white_spin, a->gamma2_spin, a->bright_spin, a->contrast_spin, a->rot_spin };
    for (size_t i = 0; i < G_N_ELEMENTS(ew); i++) CONNECT(ew[i], "value-changed", on_enh_param);
    CONNECT(a->fliph_check, "toggled", on_enh_param);
    CONNECT(a->alt_spin, "value-changed", on_enh_param);
    CONNECT(a->flipv_check, "toggled", on_enh_param);
    CONNECT(a->cfa_combo, "changed", on_cfa);
    CONNECT(a->debayer_check, "toggled", on_cfa);
    CONNECT(a->first_spin, "value-changed", on_analysis_param);
    CONNECT(a->last_spin, "value-changed", on_analysis_param);
    CONNECT(a->roi_spin, "value-changed", on_analysis_param);
    CONNECT(a->track_check, "toggled", on_analysis_param);
    CONNECT(a->thresh_spin, "value-changed", on_analysis_param);
    CONNECT(a->quality_combo, "changed", on_analysis_param);
    CONNECT(a->blur_spin, "value-changed", on_analysis_param);
    CONNECT(a->pct_radio, "toggled", on_select_param);
    CONNECT(a->pct_spin, "value-changed", on_select_param);
    CONNECT(a->count_spin, "value-changed", on_select_param);
    CONNECT(a->minq_spin, "value-changed", on_select_param);
    CONNECT(a->align_combo, "changed", on_select_param);
    CONNECT(a->ref_combo, "changed", on_select_param);
    CONNECT(a->refn_spin, "value-changed", on_select_param);
    CONNECT(a->weight_check, "toggled", on_select_param);
    CONNECT(a->aperture_spin, "value-changed", on_scale_param);
    CONNECT(a->pixel_spin, "value-changed", on_scale_param);
    CONNECT(a->focal_spin, "value-changed", on_scale_param);
    CONNECT(a->barlow_spin, "value-changed", on_scale_param);
}

static void on_display_changed(GtkWidget *w, App *a) { (void)w; a->shown_dirty = 1; gtk_widget_queue_draw(a->area); }

static void build(App *a)
{
    a->win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(a->win), "Sculptor Planetographia");
    gtk_window_set_default_size(GTK_WINDOW(a->win), 1380, 880);
    g_signal_connect(a->win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    g_signal_connect(a->win, "key-press-event", G_CALLBACK(on_key), a);

    pg_icons_init();
    a->actions = gtk_action_group_new("main");
    gtk_action_group_set_translation_domain(a->actions, GETTEXT_PACKAGE);
    gtk_action_group_add_actions(a->actions, ACTIONS, G_N_ELEMENTS(ACTIONS), a);
    gtk_action_group_add_toggle_actions(a->actions, TOGGLE_ACTIONS, G_N_ELEMENTS(TOGGLE_ACTIONS), a);
    gtk_action_group_add_radio_actions(a->actions, VIEW_ACTIONS, G_N_ELEMENTS(VIEW_ACTIONS), VIEW_VIDEO, G_CALLBACK(act_view), a);
    a->ui = gtk_ui_manager_new();
    gtk_ui_manager_insert_action_group(a->ui, a->actions, 0);
    gtk_ui_manager_add_ui_from_string(a->ui, UI, -1, NULL);
    gtk_window_add_accel_group(GTK_WINDOW(a->win), gtk_ui_manager_get_accel_group(a->ui));
    static const char *SHORT[][2] = { { "Open", N_("Abrir") }, { "Export", N_("Exportar") }, { "Analyze", N_("Medir") },
                                      { "Stack", N_("Apilar") }, { "Reject", N_("Descartar") }, { "Ref", N_("Referencia") },
                                      { "SaveCard", N_("Ficha") }, { "Night", N_("Noche") }, { "ViewVideo", N_("Video") },
                                      { "ViewResult", N_("Resultado") } };
    for (size_t i = 0; i < G_N_ELEMENTS(SHORT); i++)
        gtk_action_set_short_label(gtk_action_group_get_action(a->actions, SHORT[i][0]), _(SHORT[i][1]));

    GtkWidget *vbox = gtk_vbox_new(FALSE, 0);
    gtk_container_add(GTK_CONTAINER(a->win), vbox);
    a->menubar = gtk_ui_manager_get_widget(a->ui, "/Menu");
    a->toolbar = gtk_ui_manager_get_widget(a->ui, "/Tools");
    sculptor_toolbar_apply(a->toolbar, a->st.night);   /* 20 px, solo íconos: criterio de la familia */
    gtk_box_pack_start(GTK_BOX(vbox), a->menubar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), a->toolbar, FALSE, FALSE, 0);

    a->paned_l = gtk_hpaned_new();
    gtk_box_pack_start(GTK_BOX(vbox), a->paned_l, TRUE, TRUE, 0);

    /* Izquierda: fichas y cuadros. */
    a->left_nb = gtk_notebook_new();
    gtk_widget_set_size_request(a->left_nb, 210, -1);
    GtkWidget *cbox = gtk_vbox_new(FALSE, 2);
    GtkWidget *gh = gtk_hbox_new(FALSE, 4);
    gtk_box_pack_start(GTK_BOX(gh), gtk_label_new(_("Agrupar:")), FALSE, FALSE, 2);
    static const char *G[] = { N_("por noche"), N_("por planeta"), N_("por instrumento"), N_("por etiqueta") };
    a->group_combo = combo(G, 4, 1);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->group_combo), a->st.group_by);
    CONNECT(a->group_combo, "changed", on_group_by);
    gtk_box_pack_start(GTK_BOX(gh), a->group_combo, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(cbox), gh, FALSE, FALSE, 2);
    a->filter_entry = gtk_entry_new();
    gtk_widget_set_tooltip_text(a->filter_entry, _("Filtrar por planeta, instrumento, etiqueta o notas"));
    CONNECT(a->filter_entry, "changed", on_filter);
    gtk_box_pack_start(GTK_BOX(cbox), a->filter_entry, FALSE, FALSE, 0);
    a->cards = gtk_tree_store_new(CARD_N, GDK_TYPE_PIXBUF, G_TYPE_STRING, G_TYPE_STRING);
    a->cards_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(a->cards));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(a->cards_view), FALSE);
    gtk_tree_view_set_show_expanders(GTK_TREE_VIEW(a->cards_view), FALSE);
    gtk_tree_view_set_level_indentation(GTK_TREE_VIEW(a->cards_view), 0);
    GtkTreeViewColumn *col = gtk_tree_view_column_new();
    GtkCellRenderer *rp = gtk_cell_renderer_pixbuf_new(), *rt = gtk_cell_renderer_text_new();
    g_object_set(rt, "ellipsize", PANGO_ELLIPSIZE_END, NULL);
    gtk_tree_view_column_pack_start(col, rp, FALSE);
    gtk_tree_view_column_pack_start(col, rt, TRUE);
    gtk_tree_view_column_add_attribute(col, rp, "pixbuf", CARD_PIX);
    gtk_tree_view_column_add_attribute(col, rt, "markup", CARD_TEXT);
    gtk_tree_view_append_column(GTK_TREE_VIEW(a->cards_view), col);
    CONNECT(gtk_tree_view_get_selection(GTK_TREE_VIEW(a->cards_view)), "changed", on_card);
    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(sc), a->cards_view);
    gtk_box_pack_start(GTK_BOX(cbox), sc, TRUE, TRUE, 0);
    gtk_notebook_append_page(GTK_NOTEBOOK(a->left_nb), cbox, gtk_label_new(_("Fichas")));

    a->frames = gtk_list_store_new(FR_N, G_TYPE_STRING, G_TYPE_INT);
    a->frames_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(a->frames));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(a->frames_view), TRUE);
    rt = gtk_cell_renderer_text_new();
    gtk_tree_view_append_column(GTK_TREE_VIEW(a->frames_view),
                                gtk_tree_view_column_new_with_attributes(_("cuadro · calidad"), rt, "markup", FR_TEXT, NULL));
    CONNECT(a->frames_view, "row-activated", on_frame_row);
    gtk_tree_view_set_fixed_height_mode(GTK_TREE_VIEW(a->frames_view), FALSE);
    sc = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(sc), a->frames_view);
    gtk_notebook_append_page(GTK_NOTEBOOK(a->left_nb), sc, gtk_label_new(_("Cuadros")));
    gtk_paned_pack1(GTK_PANED(a->paned_l), a->left_nb, FALSE, FALSE);

    a->paned_r = gtk_hpaned_new();
    gtk_paned_pack2(GTK_PANED(a->paned_l), a->paned_r, TRUE, FALSE);

    /* Centro: la vista, el reproductor y el gráfico. */
    a->paned_c = gtk_vpaned_new();
    a->area = gtk_drawing_area_new();
    gtk_widget_set_can_focus(a->area, TRUE);
    gtk_widget_add_events(a->area, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK |
                                   GDK_POINTER_MOTION_HINT_MASK | GDK_SCROLL_MASK | GDK_KEY_PRESS_MASK);
    CONNECT(a->area, "expose-event", on_expose);
    CONNECT(a->area, "button-press-event", on_press);
    CONNECT(a->area, "button-release-event", on_release);
    CONNECT(a->area, "motion-notify-event", on_motion);
    CONNECT(a->area, "scroll-event", on_scroll);
    gtk_paned_pack1(GTK_PANED(a->paned_c), a->area, TRUE, FALSE);
    GtkWidget *bottom = gtk_vbox_new(FALSE, 2);
    GtkWidget *pl = gtk_hbox_new(FALSE, 4);
    a->play_btn = gtk_button_new_with_label("▶");
    gtk_widget_set_can_focus(a->play_btn, FALSE);
    gtk_widget_set_tooltip_text(a->play_btn, _("Reproducir o pausar (Espacio)"));
    CONNECT(a->play_btn, "clicked", on_play);
    gtk_box_pack_start(GTK_BOX(pl), a->play_btn, FALSE, FALSE, 0);
    a->scale = gtk_hscale_new_with_range(1, 2, 1);
    gtk_scale_set_draw_value(GTK_SCALE(a->scale), FALSE);
    gtk_widget_set_can_focus(a->scale, FALSE);
    CONNECT(a->scale, "value-changed", on_scale_moved);
    gtk_box_pack_start(GTK_BOX(pl), a->scale, TRUE, TRUE, 0);
    a->frame_label = gtk_label_new("—");
    gtk_widget_set_size_request(a->frame_label, 110, -1);
    gtk_box_pack_start(GTK_BOX(pl), a->frame_label, FALSE, FALSE, 0);
    static const char *GM[] = { N_("calidad por cuadro"), N_("calidad ordenada"), N_("deriva del planeta") };
    a->graph_combo = combo(GM, 3, 1);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->graph_combo), a->st.graph);
    CONNECT(a->graph_combo, "changed", on_graph_mode);
    gtk_box_pack_start(GTK_BOX(pl), a->graph_combo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bottom), pl, FALSE, FALSE, 0);
    a->graph = gtk_drawing_area_new();
    gtk_widget_set_size_request(a->graph, -1, 120);
    gtk_widget_add_events(a->graph, GDK_BUTTON_PRESS_MASK | GDK_BUTTON1_MOTION_MASK);
    CONNECT(a->graph, "expose-event", on_graph_expose);
    CONNECT(a->graph, "button-press-event", on_graph_press);
    CONNECT(a->graph, "motion-notify-event", on_graph_motion);
    gtk_box_pack_start(GTK_BOX(bottom), a->graph, TRUE, TRUE, 0);
    gtk_paned_pack2(GTK_PANED(a->paned_c), bottom, FALSE, FALSE);
    gtk_paned_pack1(GTK_PANED(a->paned_r), a->paned_c, TRUE, FALSE);

    /* Derecha. */
    build_right(a);
    GtkWidget *rbox = gtk_vbox_new(FALSE, 0);
    gtk_box_pack_start(GTK_BOX(rbox), a->right_nb, TRUE, TRUE, 0);
    gtk_widget_set_size_request(rbox, 300, -1);
    gtk_paned_pack2(GTK_PANED(a->paned_r), rbox, FALSE, FALSE);
    CONNECT(a->gamma_spin, "value-changed", on_display_changed);
    CONNECT(a->auto_check, "toggled", on_display_changed);

    /* Abajo: información, avance y estado. */
    GtkWidget *bot = gtk_hbox_new(FALSE, 6);
    a->info_label = gtk_label_new("");
    gtk_misc_set_alignment(GTK_MISC(a->info_label), 0, 0.5);
    gtk_label_set_ellipsize(GTK_LABEL(a->info_label), PANGO_ELLIPSIZE_END);
    gtk_box_pack_start(GTK_BOX(bot), a->info_label, TRUE, TRUE, 6);
    a->progress = gtk_progress_bar_new();
    gtk_widget_set_size_request(a->progress, 260, -1);
    gtk_box_pack_start(GTK_BOX(bot), a->progress, FALSE, FALSE, 0);
    a->cancel_btn = gtk_button_new_with_label(_("Cancelar (Esc)"));
    gtk_widget_set_can_focus(a->cancel_btn, FALSE);
    CONNECT(a->cancel_btn, "clicked", on_cancel);
    gtk_box_pack_start(GTK_BOX(bot), a->cancel_btn, FALSE, FALSE, 0);
    a->mode_label = gtk_label_new("");
    gtk_box_pack_end(GTK_BOX(bot), a->mode_label, FALSE, FALSE, 6);
    gtk_box_pack_start(GTK_BOX(vbox), frame_box(NULL, bot), FALSE, FALSE, 0);
    a->statusbar = gtk_statusbar_new();
    gtk_box_pack_start(GTK_BOX(vbox), a->statusbar, FALSE, FALSE, 0);
    gtk_paned_set_position(GTK_PANED(a->paned_l), 230);
    gtk_paned_set_position(GTK_PANED(a->paned_c), 600);
}

/* ---------- main ---------- */

int main(int argc, char **argv)
{
    sas_crash_handler("planetographia"); /* Windows: si se cae, dice dónde */
    sas_args_utf8(&argc, &argv);      /* Windows: los nombres de archivo con tildes, en UTF-8 */
    i18n_init(LOCALEDIR);
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--data")) pg_set_data_dir(argv[i + 1]);
    if (pg_cli_wants(argc, argv)) { sas_attach_console(); return pg_cli_run(argc, argv); }   /* sin pantalla: gdk-pixbuf no la necesita */

    App *a = g_new0(App, 1);
    a->cur = 0;
    a->ref = -1;
    a->fit = 1;
    a->zoom = 1;
    settings_load(&a->st);
    if (a->st.target[0]) settings_target_load(a->st.target, &a->st.p);
    a->hint_bold = a->st.hint_bold;
    a->upscale = 1;
    gtk_init(&argc, &argv);
    app_icon_init();                 /* antes de la primera ventana, la presentación incluida */
    {
        char **def = gtk_rc_get_default_files();
        for (int i = 0; def && def[i] && i < 8; i++) snprintf(a->rc_default[a->n_rc_default++], 512, "%s", def[i]);
    }
    app_apply_theme(a);
    const SplashText st = { "Planetographia", "Planetary video stacking, wavelet sharpening and colour processing", PG_VERSION };
    if (a->st.splash) splash_show(splash_png, sizeof splash_png, &st);
    splash_step(0.2, _("Leyendo las preferencias…"));
    pg_video_set_loader(imgio_pixbuf_loader);
    pg_card_init(&a->card);
    splash_step(0.5, _("Armando la ventana…"));
    build(a);
    {
        GtkAction *ac = gtk_action_group_get_action(a->actions, "Night");
        a->filling++;
        gtk_toggle_action_set_active(GTK_TOGGLE_ACTION(ac), a->st.night);
        a->filling--;
    }
    splash_step(0.8, _("Leyendo las fichas de los apilados…"));
    app_refresh_cards(a);
    splash_close();
    gtk_widget_show_all(a->win);
    gtk_widget_hide(a->progress);
    gtk_widget_hide(a->cancel_btn);
    refresh_labels(a);
    card_to_ui(a);
    refresh_hint(a);
    gtk_widget_grab_focus(a->area);
    status(a, _("Planetographia %s — F1 muestra las teclas"), PG_VERSION);
    const char *open = NULL, *view = NULL;
    int frame = 0, do_analyze = 0, do_stack = 0, tab = -1, do_suggest = 0, do_grid = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--data") || !strcmp(argv[i], "--card")) { i++; continue; }
        if (!strcmp(argv[i], "--view") && i + 1 < argc) { view = argv[++i]; continue; }
        if (!strcmp(argv[i], "--frame") && i + 1 < argc) { frame = atoi(argv[++i]); continue; }
        if (!strcmp(argv[i], "--tab") && i + 1 < argc) { tab = atoi(argv[++i]); continue; }
        if (!strcmp(argv[i], "--analyze")) { do_analyze = 1; continue; }
        if (!strcmp(argv[i], "--stack-now")) { do_stack = 1; continue; }
        if (!strcmp(argv[i], "--suggest")) { do_suggest = 1; continue; }
        if (!strcmp(argv[i], "--color-grid")) { do_grid = 1; continue; }
        if (argv[i][0] != '-') open = argv[i];
    }
    if (open) open_video(a, open);
    if (do_analyze) analyze(a);
    if (do_stack) stack(a);
    if (do_suggest) { on_auto_rgb(NULL, a); suggest_wavelets(a); auto_levels(a); }
    if (frame > 0) load_frame(a, frame - 1);
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--card")) {
            char dir[1200];
            if (g_file_test(argv[i + 1], G_FILE_TEST_IS_DIR)) snprintf(dir, sizeof dir, "%s", argv[i + 1]);
            else snprintf(dir, sizeof dir, "%s/stacks/%s", pg_data_dir(), argv[i + 1]);
            open_card(a, dir);
            app_refresh_cards(a);
        }
    if (view) set_view(a, !strcmp(view, "result") ? VIEW_RESULT : VIEW_VIDEO);
    if (tab >= 0) gtk_notebook_set_current_page(GTK_NOTEBOOK(a->right_nb), tab);
    if (do_grid) g_idle_add((GSourceFunc)grid_idle, a);
    gtk_main();
    settings_save(&a->st);
    return 0;
}
