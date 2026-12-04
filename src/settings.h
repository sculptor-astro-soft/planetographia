/* Planetographia — preferencias (~/.config/planetographia/desktop.ini) y carpeta de los datos del programa.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#ifndef PG_SETTINGS_H
#define PG_SETTINGS_H

#include "../core/stack.h"

typedef struct {
    int    splash;          /* mostrar la presentación al iniciar */
    int    classic_theme;   /* tema «Clásico Unix» */
    int    night;
    int    group_by;        /* fichas: 0 noche, 1 planeta, 2 instrumento, 3 etiqueta */
    char   observer[96];
    char   instrument[96];  /* el último usado, para la ficha nueva */
    char   camera[64];
    double pixel_um;        /* tamaño del píxel de la cámara */
    double focal_mm;        /* focal del telescopio */
    double barlow;          /* factor de la barlow o del proyector (1 sin barlow) */
    double aperture_mm;     /* abertura del telescopio (para el corte de la difracción) */
    char   last_dir[1024];
    int    graph;           /* gráfico de abajo: 0 calidad por cuadro, 1 ordenada, 2 deriva */
    PgParams p;             /* los últimos parámetros de apilado */
    double resample;        /* ampliar el apilado con Lanczos (1: no) */
    int    hint_bold;       /* la pista de las wavelets: 0 prudente, 1 al límite */
    char   target[40];      /* el objetivo elegido (Júpiter, Sol…): sus parámetros se recuerdan aparte */
} Settings;

void settings_default(Settings *s);
void settings_load(Settings *s);
void settings_save(const Settings *s);

/* Carpeta de los datos del programa (data/fonts, data/themes): $PLANETOGRAPHIA_SHARE, junto al
 * ejecutable (data/, ../data, ../share/planetographia; por /proc/self/exe en Linux y
 * /proc/curproc/exe en los BSD) o DATADIR. */
const char *app_datadir(void);

/* Los últimos parámetros de apilado usados con un objetivo (grupo «objetivo <nombre>»); si nunca se apiló
 * ese objetivo, los de fábrica (pg_params_for_target). */
void settings_target_load(const char *target, PgParams *p);
void settings_target_save(const char *target, const PgParams *p);
#endif
