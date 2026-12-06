#!/bin/sh
# Planetographia — desinstalar.
# Copyright (C) 2026 Santiago Roland, Sculptor Astro Soft. GPL v3 o posterior.
#
# Borra el programa instalado (con «make install») y pregunta si borrar también los datos del usuario: las
# fichas con los apilados y las preferencias. No hace falta el código fuente ni make.
#
#   ./uninstall.sh                 busca dónde está instalado (si no, /usr/local)
#   ./uninstall.sh --prefix /usr   en otro PREFIX
#   ./uninstall.sh --keep-data     no pregunta y deja los datos
#   ./uninstall.sh --purge         no pregunta y borra también los datos
#
# Si el programa está en una carpeta del sistema, pide la contraseña con sudo solo para esa parte; los datos
# son los del usuario que lo corre (también con «sudo ./uninstall.sh»: los de quien llamó a sudo).
# No toca ~/.config/sculptor-astro-soft (el idioma y el perfil del observador), que comparten las demás apps
# de la suite. Los videos nunca se copian a las fichas: tampoco se tocan.

set -u
APP=planetographia
PREFIX=
DATA=ask

while [ $# -gt 0 ]; do
    case "$1" in
    --prefix) PREFIX=${2:-}; shift ;;
    --prefix=*) PREFIX=${1#--prefix=} ;;
    --keep-data) DATA=keep ;;
    --purge) DATA=purge ;;
    -h|--help) sed -n '2,17p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) echo "uninstall.sh: opción desconocida: $1" >&2; exit 2 ;;
    esac
    shift
done

# ¿Dónde está instalado? Si este script es el que dejó «make install», ese PREFIX; si no, donde esté el comando.
case "$0" in
*/share/$APP/uninstall.sh) [ -n "$PREFIX" ] || PREFIX=${0%/share/$APP/uninstall.sh} ;;
esac
if [ -z "$PREFIX" ]; then
    bin=$(command -v "$APP" 2>/dev/null || true)
    case "$bin" in
    */bin/$APP) PREFIX=${bin%/bin/$APP} ;;
    *) PREFIX=/usr/local ;;
    esac
fi
SHARE=$PREFIX/share

# Los archivos que pone «make install».
FILES="$PREFIX/bin/$APP $SHARE/applications/$APP.desktop"
for l in en fr pt; do FILES="$FILES $SHARE/locale/$l/LC_MESSAGES/$APP.mo"; done
for s in 16 22 24 32 48 64 128 256; do FILES="$FILES $SHARE/icons/hicolor/${s}x$s/apps/$APP.png"; done
FILES="$FILES $SHARE/icons/hicolor/scalable/apps/$APP.svg"
DIRS="$SHARE/$APP $SHARE/doc/$APP"

found=
for f in $FILES $DIRS; do [ -e "$f" ] && found="$found $f"; done

# Los datos del usuario (el que llamó a sudo, si se corre con sudo).
HOMEDIR=$HOME
if [ "$(id -u)" = 0 ] && [ -n "${SUDO_USER:-}" ]; then
    HOMEDIR=$(getent passwd "$SUDO_USER" 2>/dev/null | cut -d: -f6)
    [ -n "$HOMEDIR" ] || HOMEDIR=$HOME
fi
if [ -n "${XDG_CONFIG_HOME:-}" ] && [ "$HOMEDIR" = "$HOME" ]; then CONF=$XDG_CONFIG_HOME/$APP; else CONF=$HOMEDIR/.config/$APP; fi
if [ -n "${XDG_DATA_HOME:-}" ] && [ "$HOMEDIR" = "$HOME" ]; then USERDATA=$XDG_DATA_HOME/$APP; else USERDATA=$HOMEDIR/.local/share/$APP; fi

if [ -z "$found" ] && [ ! -e "$CONF" ] && [ ! -e "$USERDATA" ]; then
    echo "Planetographia no está instalado en $PREFIX y no hay datos de usuario."
    echo "Si se instaló en otro lado: ./uninstall.sh --prefix CARPETA"
    exit 0
fi

# 1. El programa.
if [ -n "$found" ]; then
    echo "Se borra Planetographia de $PREFIX:"
    for f in $found; do echo "  $f"; done
    SUDO=
    if [ ! -w "$PREFIX/bin" ] && [ "$(id -u)" != 0 ]; then
        if command -v sudo >/dev/null 2>&1; then SUDO=sudo; echo "(hace falta sudo para $PREFIX)"
        else echo "No hay permiso para escribir en $PREFIX: correr como root." >&2; exit 1; fi
    fi
    # shellcheck disable=SC2086
    $SUDO rm -rf $found || { echo "No se pudo borrar todo." >&2; exit 1; }
    # La caché de íconos del menú, si hay una en este PREFIX.
    if [ -f "$SHARE/icons/hicolor/icon-theme.cache" ] && command -v gtk-update-icon-cache >/dev/null 2>&1; then
        $SUDO gtk-update-icon-cache -q -f -t "$SHARE/icons/hicolor" 2>/dev/null || true
    fi
    echo "Programa borrado."
else
    echo "El programa no está en $PREFIX (ya estaba desinstalado)."
fi

# 2. Los datos del usuario.
have=
[ -e "$CONF" ] && have="$have $CONF"
[ -e "$USERDATA" ] && have="$have $USERDATA"
if [ -z "$have" ]; then echo "No hay datos de usuario."; exit 0; fi

echo
echo "Datos de usuario de Planetographia:"
[ -e "$CONF" ] && echo "  $CONF   (preferencias, equipo, parámetros por objetivo)"
if [ -e "$USERDATA" ]; then
    n=$(ls -1 "$USERDATA/stacks" 2>/dev/null | wc -l | tr -d ' ')
    size=$(du -sh "$USERDATA" 2>/dev/null | cut -f1)
    echo "  $USERDATA   (fichas con sus apilados: $n, $size; recetas por equipo)"
fi
echo "Quedan siempre: tus videos, que nunca se copiaron, y ~/.config/sculptor-astro-soft (idioma y perfil"
echo "del observador), que comparten las otras apps de la suite."

case $DATA in
keep) answer=n ;;
purge) answer=s ;;
*)
    if [ -t 0 ]; then
        printf "¿Borrar también estos datos? Las fichas no se pueden recuperar. [s/N] "
        read -r answer || answer=n
    else
        answer=n
        echo "(sin terminal para preguntar: se dejan; --purge los borra)"
    fi
    ;;
esac
case $answer in
s|S|si|sí|SI|Sí|y|Y|yes)
    # shellcheck disable=SC2086
    rm -rf $have && echo "Datos borrados." ;;
*)
    echo "Datos conservados. Si se vuelve a instalar, las fichas siguen ahí." ;;
esac
