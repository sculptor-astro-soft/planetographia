#!/bin/sh
# windows/instalador.sh — el zip portable y el instalador de Planetographia para Windows 7 en adelante.
# © 2026 Santiago Roland, Sculptor Astro Soft. GNU General Public License, versión 3 o posterior.
#
#   sh windows/instalador.sh ../observatorium        (la carpeta de la suite, con la pila de windows/ ya armada)
#
# Desde Linux: necesita la pila de GTK2 para Windows de observatorium (sh windows/build-deps.sh), MinGW-w64 y
# NSIS (Debian/Ubuntu: apt install gcc-mingw-w64-i686 nsis zip). Deja en dist/:
#   planetographia-win7-setup.exe   instala en Program Files, menú Inicio «Sculptor Observatorium»
#   planetographia-win7-i686.zip    se descomprime en cualquier lugar; no instala nada
# La acción de GitHub (.github/workflows/windows.yml) hace lo mismo con cada cambio, solo para comprobar que
# compila: no publica nada. Los instaladores que se venden en sculptor-astro.net se arman aparte.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
APPDIR=$(cd "$HERE/.." && pwd)
OBS=${1:-$APPDIR/../observatorium}
[ -f "$OBS/windows/make-app.sh" ] || { echo "Uso: sh windows/instalador.sh CARPETA-DE-OBSERVATORIUM"; exit 1; }
OBS=$(cd "$OBS" && pwd)
command -v makensis >/dev/null || { echo "Falta makensis (Debian/Ubuntu: apt install nsis)"; exit 1; }
ARCH=${ARCH:-i686}

# La versión, de src/version.h («0.1-dev»), y la de cuatro números que pide Windows («0.1.0.0»)
VERSION=$(sed -n 's/.*PG_VERSION "\(.*\)".*/\1/p' "$APPDIR/src/version.h")
VERNUM=$(echo "$VERSION" | sed 's/[^0-9.].*//; s/\.$//')
while [ "$(echo "$VERNUM" | tr -cd . | wc -c)" -lt 3 ]; do VERNUM=$VERNUM.0; done

ARCH=$ARCH sh "$OBS/windows/make-app.sh" planetographia "$APPDIR"
ZIPDIR=$OBS/windows/build/$ARCH/planetographia-win7-$ARCH
ARCH=$ARCH sh "$OBS/windows/check-dlls.sh" "$ZIPDIR"

mkdir -p "$APPDIR/dist"
cp "$ZIPDIR.zip" "$APPDIR/dist/planetographia-win7-$ARCH.zip"
( cd "$HERE" && makensis -V2 -DSRC="$ZIPDIR" -DVERSION="$VERSION" -DVERNUM="$VERNUM" \
      -DOUT="$APPDIR/dist/planetographia-win7-setup.exe" planetographia.nsi )
ls -l "$APPDIR/dist"
