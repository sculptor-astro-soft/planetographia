/* Planetographia — diálogos: mensajes, preferencias, teclas, acerca de.
 * Copyright (C) 2026 Sculptor Astro Soft. GPL v3 o posterior. */
#include "about.h"
#include "app.h"
#include "version.h"
#include "i18n.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void pg_message(App *a, GtkMessageType t, const char *fmt, ...)
{
    char s[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s, sizeof s, fmt, ap);
    va_end(ap);
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(a->win), GTK_DIALOG_MODAL, t, GTK_BUTTONS_CLOSE, "%s", s);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

int pg_confirm(App *a, const char *fmt, ...)
{
    char s[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s, sizeof s, fmt, ap);
    va_end(ap);
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(a->win), GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION,
                                          GTK_BUTTONS_OK_CANCEL, "%s", s);
    int r = gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK;
    gtk_widget_destroy(d);
    return r;
}

static GtkWidget *row(GtkWidget *table, int r, const char *label, GtkWidget *w)
{
    GtkWidget *l = gtk_label_new(label);
    gtk_misc_set_alignment(GTK_MISC(l), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table), l, 0, 1, r, r + 1, GTK_FILL, GTK_FILL, 4, 3);
    gtk_table_attach(GTK_TABLE(table), w, 1, 2, r, r + 1, GTK_EXPAND | GTK_FILL, GTK_FILL, 4, 3);
    return w;
}

void pg_prefs_dialog(App *a)
{
    Settings *s = &a->st;
    GtkWidget *dlg = gtk_dialog_new_with_buttons(_("Preferencias"), GTK_WINDOW(a->win), GTK_DIALOG_MODAL,
                                                 GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, GTK_STOCK_OK, GTK_RESPONSE_OK, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);
    GtkWidget *t = gtk_table_new(6, 2, FALSE);
    gtk_container_set_border_width(GTK_CONTAINER(t), 10);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dlg))), t, TRUE, TRUE, 0);
    int r = 0;
    GtkWidget *obs = row(t, r++, _("Observador:"), gtk_entry_new());
    gtk_entry_set_text(GTK_ENTRY(obs), s->observer);
    GtkWidget *spl = row(t, r++, "", gtk_check_button_new_with_mnemonic(_("Mostrar la _presentación al iniciar")));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(spl), s->splash);
    GtkWidget *thm = row(t, r++, "", gtk_check_button_new_with_mnemonic(_("Tema «Clásico _Unix» (Motif / NeXT)")));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(thm), s->classic_theme);
    GtkWidget *lang = row(t, r++, _("Idioma:"), i18n_combo_new());
    char *dd = g_strdup_printf(_("<small>Las fichas de los apilados están en\n%s/stacks\n"
                                 "El idioma es el mismo para todas las apps de Sculptor Astro Soft.</small>"), pg_data_dir());
    GtkWidget *hint = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(hint), dd);
    g_free(dd);
    gtk_misc_set_alignment(GTK_MISC(hint), 0, 0.5);
    gtk_table_attach(GTK_TABLE(t), hint, 0, 2, r, r + 1, GTK_FILL, GTK_FILL, 4, 6);
    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        snprintf(s->observer, sizeof s->observer, "%s", gtk_entry_get_text(GTK_ENTRY(obs)));
        s->splash = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(spl));
        int theme = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(thm));
        int changed = theme != s->classic_theme;
        s->classic_theme = theme;
        settings_save(s);
        if (changed) app_apply_theme(a);
        if (i18n_combo_apply(lang)) i18n_restart_notice(GTK_WINDOW(dlg));
    }
    gtk_widget_destroy(dlg);
}

void pg_keys_dialog(App *a)
{
    static const char *K[][2] = {
        { "Ctrl+O", N_("abrir un video (SER, AVI) o una secuencia de imágenes") },
        { "1 / 2", N_("vista Video / Resultado") },
        { N_("Espacio"), N_("reproducir o pausar el video") },
        { N_("← / →"), N_("cuadro anterior / siguiente") },
        { N_("RePág / AvPág"), N_("50 cuadros atrás / adelante") },
        { N_("Inicio / Fin"), N_("primer / último cuadro") },
        { "B", N_("ir al mejor cuadro") },
        { "A", N_("medir la calidad de todos los cuadros") },
        { "X", N_("descartar o recuperar el cuadro actual") },
        { "R", N_("usar el cuadro actual como referencia") },
        { N_("Intro"), N_("apilar") },
        { "H", N_("aplicar las wavelets sugeridas") },
        { "D", N_("el resultado antes y después del realce") },
        { "L", N_("niveles automáticos") },
        { "U", N_("tu promedio de recetas con este equipo") },
        { "C", N_("ajuste de color visual (variantes lado a lado)") },
        { "G", N_("gráfico: calidad, calidad ordenada, deriva") },
        { "F", N_("guardar el resultado como ficha") },
        { "+ / − / 0", N_("acercar / alejar / todo; la rueda también acerca") },
        { N_("clic en el gráfico"), N_("ir a ese cuadro") },
        { N_("V / F12"), N_("visión nocturna") }, { N_("P / F11"), N_("pantalla completa") },
        { N_("Esc"), N_("cancelar lo que se está calculando, o salir de la pantalla completa") }, { "Ctrl+Q", N_("salir") },
    };
    GString *s = g_string_new("");
    for (size_t i = 0; i < sizeof K / sizeof *K; i++)
        g_string_append_printf(s, "<tt><b>%-18s</b></tt> %s\n", _(K[i][0]), _(K[i][1]));
    g_string_append(s, _("\nLas teclas de una letra no actúan mientras se escribe en un campo."));
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(a->win), GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_CLOSE, NULL);
    gtk_window_set_title(GTK_WINDOW(d), _("Teclas"));
    gtk_message_dialog_set_markup(GTK_MESSAGE_DIALOG(d), s->str);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
    g_string_free(s, TRUE);
}

/* La guía de uso: docs/ayuda/<idioma>.txt, metida en el programa por tools/make_help.sh. */
#include "help_text.h"
void pg_help_dialog(App *a) { help_show(GTK_WINDOW(a->win), HELP_DOCS); }

void pg_about_dialog(App *a)
{
    const AboutText t = { "planetographia", "Planetographia", PG_VERSION,
        "Planetary video stacking, wavelet sharpening and colour processing",
        _("Apilado de videos planetarios: calidad de cada cuadro, descarte de los malos, alineado, apilado, "
                 "wavelets y fichas de los resultados.\n"
                 "\n"
                 "Núcleo FITS y FFT de Photometria.") };
    about_show(GTK_WINDOW(a->win), &t, NULL, NULL, NULL);
}
