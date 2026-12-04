/* Planetographia — guardar el resultado y las fichas de los apilados.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior.
 *
 * Cada apilado es una carpeta en <datos>/stacks/<id>/ con:
 *   card.json    la ficha: planeta, fecha, instrumento, etiquetas, de dónde salió y con qué parámetros
 *   stack.fits   el apilado en float de 32 bits, con los parámetros en la cabecera (HISTORY)
 *   thumb.png    la miniatura de la ficha (la hace la ventana)
 * <datos> es $PLANETOGRAPHIA_DATA, o $XDG_DATA_HOME/planetographia (~/.local/share/planetographia).
 */
#ifndef PG_OUTPUT_H
#define PG_OUTPUT_H

#include <stddef.h>
#include "image.h"
#include "stack.h"

#define PG_MAX_TAGS 12

typedef struct {
    char   id[64];          /* nombre de la carpeta: AAAAMMDD-HHMMSS-planeta */
    char   dir[1024];       /* carpeta completa */
    char   planet[32];      /* Júpiter, Saturno… en español, como clave */
    double jd;              /* instante medio de los cuadros usados (UTC), NAN si no se sabe */
    char   instrument[96];  /* telescopio y accesorios */
    char   camera[64];
    char   filter[32];
    char   observer[96];
    char   source[1024];    /* el video */
    char   tags[PG_MAX_TAGS][32];
    int    ntags;
    char   notes[1024];
    int    frames_total, frames_used, roi, width, height, channels;
    int    quality, align, ref;
    double keep_pct;
    double scale;           /* ″/px del apilado, 0 si no se sabe */
    double upscale;         /* cuántas veces más grande que el cuadro (drizzle, remuestreo); 1 */
    double seeing;          /* nota de seeing (escala 1–10, 0 sin dato) */
    char   recipe[600];     /* la receta del realce (core/enhance), en texto; vacía sin realce */
} PgCard;

const char *pg_data_dir(void);
void pg_set_data_dir(const char *dir);

/* Planetas conocidos (clave en español; _() para mostrarla). */
extern const char *PG_PLANETS[];
int pg_planet_count(void);

void pg_card_init(PgCard *c);
/* Crea la carpeta del apilado (con un id nuevo si c->id está vacío) y guarda card.json y la imagen. */
int  pg_card_create(PgCard *c, const PmImage *stack, char *msg, size_t msglen);
int  pg_card_save(const PgCard *c, char *msg, size_t msglen);
int  pg_card_load(const char *dir, PgCard *c, char *msg, size_t msglen);
/* Las carpetas de todas las fichas; liberar con pg_strv_free. */
char **pg_card_list(int *n);
void pg_strv_free(char **v, int n);
void pg_card_path(const PgCard *c, const char *file, char *out, size_t n);
int  pg_card_has_tag(const PgCard *c, const char *tag);
/* Etiquetas desde un texto separado por comas, y al revés. */
void pg_card_set_tags(PgCard *c, const char *text);
void pg_card_tags_text(const PgCard *c, char *out, size_t n);
/* Borra la carpeta de la ficha (solo los archivos que conoce y la carpeta, si queda vacía). */
int  pg_card_delete(const PgCard *c);

/* Escritura del resultado.
 *   FITS  float de 32 bits, con los valores del apilado; los parámetros en HISTORY.
 *   TIFF  16 bits sin comprimir (gris o RGB), escalado de [0, maxval] a [0, 65535]
 *         (maxval ≤ 0: el máximo de la imagen, para usar todo el rango). */
int pg_write_fits(const char *path, const PmImage *img, const PgCard *c, char *msg, size_t msglen);
int pg_write_tiff16(const char *path, const PmImage *img, double maxval, char *msg, size_t msglen);

/* Fecha ISO (AAAA-MM-DDTHH:MM:SS) de un día juliano, y al revés. */
void pg_jd_iso(double jd, char *out, size_t n);
int  pg_iso_jd(const char *s, double *jd);

#endif
