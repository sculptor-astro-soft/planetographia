/* Planetographia — línea de comandos, sin ventana.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#ifndef PG_CLI_H
#define PG_CLI_H
int pg_cli_wants(int argc, char **argv);   /* 1 si hay una orden de línea de comandos (--stack, --info…) */
int pg_cli_run(int argc, char **argv);
#endif
