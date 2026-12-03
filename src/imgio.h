/* Planetographia — imágenes del lado de GTK: leer PNG, TIFF y JPG para las secuencias, pasar un
 * PmImage a pixbuf para mostrarlo, y guardar PNG de 8 bits y la miniatura de la ficha.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#ifndef PG_IMGIO_H
#define PG_IMGIO_H

#include <gtk/gtk.h>
#include "../core/image.h"

/* Para pg_video_set_loader: cualquier formato que lea gdk-pixbuf (8 bits por canal). */
int imgio_pixbuf_loader(const char *path, PmImage **out, char *msg, size_t msglen);

/* Rango de presentación: negro y blanco. Automático: percentiles 0.1 y 99.95 de la luminancia. */
void imgio_auto_range(const PmImage *img, double *black, double *white);

/* PmImage → pixbuf RGB de 8 bits, lineal entre black y white con gamma (salida = t^(1/gamma)).
 * night: solo el canal rojo, para la visión nocturna. */
GdkPixbuf *imgio_to_pixbuf(const PmImage *img, double black, double white, double gamma, int night);

/* PNG de 8 bits con el rango automático (o el dado si white > black). */
int imgio_write_png(const char *path, const PmImage *img, double black, double white, double gamma, char *msg, size_t msglen);

/* Miniatura cuadrada de lado n en path. */
int imgio_write_thumb(const char *path, const PmImage *img, int n);

#endif
