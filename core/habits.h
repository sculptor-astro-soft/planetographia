/* Planetographia — las recetas de cada equipo: lo que el observador usó, promediado.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior.
 *
 * Cada vez que se guarda una ficha con realce, su receta se anota bajo la clave del equipo
 * («cámara · instrumento»). El promedio de las últimas fichas de ese equipo es una segunda pista,
 * personal: cómo afila y colorea este observador con esta cámara y este telescopio. Una ficha que se
 * vuelve a guardar reemplaza su anotación (no cuenta dos veces).
 * Archivo: <datos>/recetas.json. */
#ifndef PG_HABITS_H
#define PG_HABITS_H

#include <stddef.h>
#include "enhance.h"

#define PG_HABIT_MAX 30   /* fichas que se recuerdan por equipo */

/* La clave del equipo: cámara e instrumento, sin mayúsculas ni espacios de más. */
void pg_habit_key(const char *camera, const char *instrument, char *out, size_t n);
/* Anota (o reemplaza) la receta de la ficha card_id. 0 si se guardó. */
int  pg_habit_add(const char *key, const char *card_id, const PgEnhance *e);
/* El promedio de las recetas del equipo (wavelets, quitar ruido, balance, saturación, gamma; lo demás
 * queda por defecto). Devuelve cuántas fichas promedió (0 si no hay). */
int  pg_habit_average(const char *key, PgEnhance *avg);

#endif
