/* Planetographia — ventana principal.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#ifndef PG_APP_H
#define PG_APP_H

#include <gtk/gtk.h>
#include "../core/video.h"
#include "../core/stack.h"
#include "../core/surface.h"
#include "../core/output.h"
#include "../core/enhance.h"
#include "settings.h"

enum { VIEW_VIDEO = 0, VIEW_RESULT = 1 };
enum { GRAPH_QUALITY = 0, GRAPH_SORTED = 1, GRAPH_DRIFT = 2, GRAPH_COUNT };

typedef struct {
    GtkWidget *win, *menubar, *toolbar, *statusbar, *info_label, *mode_label;
    GtkWidget *paned_l, *paned_r, *paned_c, *left_nb, *right_nb;
    GtkWidget *area, *graph;
    GtkWidget *scale, *frame_label, *play_btn, *graph_combo;
    GtkWidget *progress, *cancel_btn;
    /* fichas */
    GtkWidget *cards_view, *group_combo, *filter_entry;
    GtkTreeStore *cards;
    /* cuadros ordenados por calidad */
    GtkWidget *frames_view;
    GtkListStore *frames;
    /* derecha: video */
    GtkWidget *video_label, *cfa_combo, *debayer_check, *first_spin, *last_spin;
    /* calidad */
    GtkWidget *roi_spin, *track_check, *thresh_spin, *quality_combo, *blur_spin, *analyze_label;
    /* apilado */
    GtkWidget *pct_radio, *count_radio, *pct_spin, *count_spin, *minq_spin, *align_combo, *ref_combo, *refn_spin,
              *weight_check, *stack_label;
    /* wavelets, color, ajustes */
    GtkWidget *wl_scale[PG_WL_LAYERS], *wl_dn[PG_WL_LAYERS], *wl_dot[PG_WL_LAYERS], *wl_lum_check, *hint_label, *check_label;
    GtkWidget *sh_spin[2][2], *wb_spin[3], *sat_spin;
    GtkWidget *black_spin, *white_spin, *gamma2_spin, *bright_spin, *contrast_spin, *rot_spin, *fliph_check, *flipv_check;
    GtkWidget *hist;
    /* escala */
    GtkWidget *aperture_spin, *pixel_spin, *focal_spin, *barlow_spin, *scale_label, *diam_spin, *measure_label;
    /* presentación */
    GtkWidget *gamma_spin, *auto_check;
    /* ficha */
    GtkWidget *planet_combo, *date_entry, *instr_entry, *camera_entry, *filter_entry2, *tags_entry, *notes_view,
              *card_label;
    GtkActionGroup *actions;
    GtkUIManager *ui;

    Settings st;
    PgVideo *video;
    PgFrameInfo *fi;
    PgSurface surf;                /* modo superficie: las celdas y los puntos de alineado */
    GtkWidget *target_combo, *mode_combo, *ap_spin, *mono_check, *dust_check;
    int    nframes;
    int    analysed;        /* la primera pasada está hecha con los parámetros actuales */
    int    roi;             /* ventana usada en el análisis */
    int    cur;             /* cuadro mostrado */
    int    ref;             /* cuadro de referencia, −1 */
    PmImage *frame;         /* el cuadro actual */
    PmImage *result;        /* el apilado (o la ficha abierta) */
    PmImage *noise;         /* su ruido: medio apilado de pares menos impares (o NULL) */
    PmImage *final;         /* el apilado con la receta de realce */
    PgEnhance enh;
    PgWaveletHint hint;
    int    have_hint;
    PgCheck check;
    PgEnhance habit;        /* el promedio de las recetas de este equipo */
    int    habit_n;
    char   habit_key[200];
    GtkWidget *habit_btn, *disp_label, *alt_spin;
    int hint_bold;                 /* la pista «al límite» */
    GtkWidget *bold_combo, *scheme_combo, *wl_first_spin, *wl_step_spin, *wl_size[PG_WL_LAYERS];
    GtkWidget *interp_combo, *drizzle_combo, *resample_combo;
    GtkWidget *target_spin;
    GtkWidget *usm_r_spin, *usm_a_spin, *usm_t_spin;   /* enfocar al final (máscara de desenfoque) */        /* brillo del planeta para los niveles automáticos */
    double upscale;                /* el resultado, cuántas veces más grande que el cuadro */
    int    show_raw;        /* D: ver el apilado sin realce */
    guint  final_id;
    PgCard card;            /* la ficha del resultado (dir vacío si todavía no se guardó) */
    int    have_card;
    double measured_scale;  /* ″/px medida con el diámetro del planeta, 0 si no */
    int    view;
    double zoom, ox, oy;    /* vista: píxeles de pantalla por píxel, y origen en la imagen */
    int    fit;
    GdkPixbuf *shown;       /* lo que se muestra, a escala 1 */
    int    shown_dirty;
    guint  play_id;
    int    busy, cancel;
    gboolean dragging;
    double drag_x, drag_y, drag_ox, drag_oy;
    int    full;
    int    filling;
    char   rc_default[8][512];
    int    n_rc_default;
} App;

/* dialogs.c */
void pg_message(App *a, GtkMessageType t, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
int  pg_confirm(App *a, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void pg_prefs_dialog(App *a);
void pg_keys_dialog(App *a);
void pg_help_dialog(App *a);
void pg_about_dialog(App *a);

/* app.c */
void app_apply_theme(App *a);
void app_refresh_cards(App *a);

#endif
