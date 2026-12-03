/* Planetographia — íconos propios de la barra de herramientas (24×24, Cairo).
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior.
 *
 * Criterio de la familia (docs de diseño): trazos de 1–1,5 px, tinta casi negra, verde para
 * detección y ajustes, naranja para medir y marcar, azul para catálogo y grilla. La visión
 * nocturna es la misma luna roja de las otras apps. */
#include "pg_icons.h"
#include "sculptor_icons.h"

#include <math.h>

#define INK 0.1, 0.1, 0.15
#define GREEN 0.1, 0.55, 0.2
#define ORANGE 0.95, 0.5, 0.1
#define BLUE 0.2, 0.4, 0.9

static void disk(cairo_t *cr, double x, double y, double r)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x, y, r, 0, 2 * M_PI);
}

/* Júpiter chiquito: disco crema con dos bandas. */
static void jupiter(cairo_t *cr, double x, double y, double r)
{
    cairo_save(cr);
    disk(cr, x, y, r);
    cairo_set_source_rgb(cr, 0.93, 0.85, 0.66);
    cairo_fill_preserve(cr);
    cairo_clip_preserve(cr);
    cairo_new_path(cr);
    cairo_set_source_rgb(cr, 0.62, 0.42, 0.25);
    cairo_rectangle(cr, x - r, y - 0.38 * r, 2 * r, 0.26 * r);
    cairo_rectangle(cr, x - r, y + 0.16 * r, 2 * r, 0.26 * r);
    cairo_fill(cr);
    cairo_restore(cr);
    disk(cr, x, y, r);
    cairo_set_source_rgb(cr, INK);
    cairo_set_line_width(cr, 1);
    cairo_stroke(cr);
}

/* Un cuadro de película con sus perforaciones. */
static void film(cairo_t *cr, double x, double y, double w, double h)
{
    cairo_set_source_rgb(cr, INK);
    cairo_set_line_width(cr, 1.2);
    cairo_rectangle(cr, x + 0.5, y + 0.5, w, h);
    cairo_stroke(cr);
    for (double k = x + 2; k < x + w - 1; k += 3.5) {
        cairo_rectangle(cr, k, y + 1.8, 1.6, 1.4);
        cairo_rectangle(cr, k, y + h - 2.2, 1.6, 1.4);
    }
    cairo_fill(cr);
}

/* Vista Video: el cuadro de película con el planeta adentro. */
static void icon_video(cairo_t *cr)
{
    film(cr, 2, 4, 20, 16);
    jupiter(cr, 12.5, 12.5, 4.2);
}

/* Vista Resultado: Júpiter grande y nítido. */
static void icon_result(cairo_t *cr)
{
    jupiter(cr, 12, 12, 9);
    cairo_set_source_rgb(cr, 0.75, 0.3, 0.15);
    cairo_save(cr);
    cairo_translate(cr, 15, 15);
    cairo_scale(cr, 1.8, 1);
    disk(cr, 0, 0, 1.1);
    cairo_restore(cr);
    cairo_fill(cr);
}

/* Medir la calidad: barras de distinta altura, las mejores en verde. */
static void icon_analyze(cairo_t *cr)
{
    static const double H[] = { 7, 14, 5, 17, 10, 15, 6 };
    for (int i = 0; i < 7; i++) {
        double x = 2.5 + i * 2.8, h = H[i];
        if (h >= 14) cairo_set_source_rgb(cr, GREEN);
        else cairo_set_source_rgb(cr, 0.55, 0.55, 0.6);
        cairo_rectangle(cr, x, 21 - h, 2, h);
        cairo_fill(cr);
    }
    cairo_set_source_rgb(cr, ORANGE);
    cairo_set_line_width(cr, 1.2);
    double dsh[2] = { 2, 1.5 };
    cairo_set_dash(cr, dsh, 2, 0);
    cairo_move_to(cr, 1, 8.5); cairo_line_to(cr, 23, 8.5);
    cairo_stroke(cr);
    cairo_set_dash(cr, NULL, 0, 0);
    cairo_set_source_rgb(cr, INK);
    cairo_set_line_width(cr, 1);
    cairo_move_to(cr, 1.5, 21.5); cairo_line_to(cr, 22.5, 21.5);
    cairo_stroke(cr);
}

/* Apilar: tres cuadros corridos que se juntan en uno. */
static void icon_stack(cairo_t *cr)
{
    cairo_set_line_width(cr, 1);
    for (int k = 2; k >= 0; k--) {
        double o = k * 3;
        cairo_rectangle(cr, 3.5 + o, 3.5 + o, 12, 12);
        cairo_set_source_rgb(cr, 1, 1, 1);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, INK);
        cairo_stroke(cr);
    }
    jupiter(cr, 15.5, 15.5, 4.2);
    cairo_set_source_rgb(cr, GREEN);
    cairo_set_line_width(cr, 1.4);
    cairo_move_to(cr, 3, 21); cairo_line_to(cr, 8, 21);
    cairo_move_to(cr, 6, 19); cairo_line_to(cr, 8, 21); cairo_line_to(cr, 6, 23);
    cairo_stroke(cr);
}

/* Descartar el cuadro: el cuadro con una cruz roja. */
static void icon_reject(cairo_t *cr)
{
    film(cr, 2, 5, 16, 13);
    jupiter(cr, 10.5, 11.5, 3.3);
    cairo_set_source_rgb(cr, 0.85, 0.1, 0.1);
    cairo_set_line_width(cr, 2);
    cairo_move_to(cr, 14, 13); cairo_line_to(cr, 22, 21);
    cairo_move_to(cr, 22, 13); cairo_line_to(cr, 14, 21);
    cairo_stroke(cr);
}

/* Cuadro de referencia: el planeta con la retícula naranja. */
static void icon_ref(cairo_t *cr)
{
    jupiter(cr, 12, 12, 6);
    cairo_set_source_rgb(cr, ORANGE);
    cairo_set_line_width(cr, 1.5);
    cairo_move_to(cr, 12, 1); cairo_line_to(cr, 12, 5);
    cairo_move_to(cr, 12, 19); cairo_line_to(cr, 12, 23);
    cairo_move_to(cr, 1, 12); cairo_line_to(cr, 5, 12);
    cairo_move_to(cr, 19, 12); cairo_line_to(cr, 23, 12);
    cairo_stroke(cr);
    disk(cr, 12, 12, 8.8);
    cairo_set_line_width(cr, 1);
    cairo_stroke(cr);
}

/* Guardar la ficha: una tarjeta con la miniatura y renglones. */
static void icon_card(cairo_t *cr)
{
    cairo_set_source_rgb(cr, 1, 1, 0.97);
    cairo_rectangle(cr, 2.5, 4.5, 19, 15);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, INK);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);
    jupiter(cr, 8, 12, 3.6);
    cairo_set_source_rgb(cr, BLUE);
    cairo_set_line_width(cr, 1.2);
    for (int k = 0; k < 3; k++) { cairo_move_to(cr, 13, 9 + 3 * k); cairo_line_to(cr, 19.5, 9 + 3 * k); }
    cairo_stroke(cr);
}

static void icon_night(cairo_t *cr)
{
    cairo_set_source_rgb(cr, 0.75, 0.05, 0.05);
    disk(cr, 12, 12, 8.5);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.1, 0, 0);
    disk(cr, 15.5, 9.5, 7);
    cairo_fill(cr);
}

/* Reproducir: el triángulo verde dentro del cuadro. */
static void icon_play(cairo_t *cr)
{
    film(cr, 2, 4, 20, 16);
    cairo_set_source_rgb(cr, GREEN);
    cairo_move_to(cr, 9, 8); cairo_line_to(cr, 17, 12); cairo_line_to(cr, 9, 16); cairo_close_path(cr);
    cairo_fill(cr);
}

void pg_icons_init(void)
{
    static const SculptorIcon I[] = {
        { "pg-video", icon_video }, { "pg-result", icon_result }, { "pg-analyze", icon_analyze },
        { "pg-stack", icon_stack }, { "pg-reject", icon_reject }, { "pg-ref", icon_ref }, { "pg-card", icon_card },
        { "pg-night", icon_night }, { "pg-play", icon_play },
    };
    sculptor_icons_add(I, (int)(sizeof I / sizeof *I));
}
