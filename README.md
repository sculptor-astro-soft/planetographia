# Planetographia

*Planetary video stacking, wavelet sharpening and colour processing*

**Planetographia** es la app de imagen planetaria para el escritorio (Linux y otros Unix): lee un video de miles de
cuadros, mide la nitidez de cada uno, descarta los malos, alinea y apila los mejores, y guarda cada resultado en una
ficha por noche, planeta, instrumento y etiquetas.

Es parte de la suite [Sculptor Observatorium](https://github.com/sculptor-astro-soft/observatorium) de Sculptor Astro
Soft, que reúne los programas de escritorio. Es la hermana de escritorio de Planetary Stacker (Android). Está pensada
para aficionados y para estudiantes de liceo y de los primeros años de facultad. Está escrita en C con GTK2 y Cairo,
sin otras dependencias. **El video nunca se carga entero en memoria**: anda en una PC con 4 GB.

**Página oficial:** [sculptor-astro.net/escritorio/planetographia.html](https://sculptor-astro.net/escritorio/planetographia.html)

![Planetographia 0.1: un Júpiter sintético de 600 cuadros, apilado con el 25 % mejor](docs/captura.png)

## Qué hace (versión 0.1, en desarrollo)

- **Entrada**: videos **SER** (mono, Bayer o RGB, 8 a 16 bits, también de más de 4 GB, con los tiempos de cada
  cuadro), **AVI sin comprimir** (8 bits gris, 16 bits gris, 24 o 32 bits color, también OpenDML de más de 1 GB)
  y **secuencias** de BMP, PNG, TIFF, JPG o FITS (una imagen numerada abre toda la secuencia; también una lista
  `.txt`). El orden de bytes de los SER de 16 bits se decide mirando los datos, porque muchos programas de
  captura graban mal ese campo.
- **Color**: debayer bilineal RGGB, GRBG, GBRG y BGGR, con el mosaico que dice el archivo o el que se elija.
- **Reproductor** con barra, ← →, RePág/AvPág, Inicio/Fin, y la ventana de recorte y el centroide encima.
- **Recorte**: una ventana cuadrada alrededor del planeta (automática, 1,6 veces el disco) que lo sigue en cada
  cuadro, o fija donde se ponga (Mayús+clic).
- **Calidad de cada cuadro**: laplaciano, gradiente (Sobel) o Brenner, sobre la ventana suavizada contra el
  ruido y dividida por el brillo (una nube fina no cambia la nota). Se marcan solos los cuadros **sin planeta**
  (nubes, cuadros negros) y los que **tocan el borde**; cualquiera se descarta o recupera a mano (X).
- **Gráfico** abajo: la calidad cuadro a cuadro (verde lo que entra, rojo lo descartado), la calidad ordenada con
  el corte, o la **deriva** del planeta en x e y. Un clic va a ese cuadro. A la izquierda, los cuadros ordenados
  por calidad.
- **Selección**: el mejor N % o los N mejores, con un mínimo de calidad opcional.
- **Referencia**: el mejor cuadro, el promedio de los mejores N, o uno elegido a mano (R).
- **Alineado**: por centroide, o centroide más **correlación de fase** (FFT, con precisión de subpíxel). Para
  cada cuadro se ve cuánto se corrigió y la relación pico/lóbulo, que dice si el alineado es firme.
- **Apilado** pesado por calidad, en un acumulador de doble precisión, en dos pasadas sobre el video.
- **Escala de placa**: la teórica (píxel y focal con la barlow) y la **medida** con el disco del planeta y su
  diámetro aparente, que da la focal efectiva y cuánto aumenta de verdad la barlow.
- **Guardar**: FITS de 32 bits flotante (con los parámetros en `HISTORY`), TIFF de 16 bits y PNG de 8 bits.
- **Fichas** a la izquierda: miniatura, planeta, hora, instrumento, cuadros usados y etiquetas; agrupadas por
  noche, planeta, instrumento o etiqueta, y con un filtro de texto.
- **Realce** (receta guardada en la ficha, el apilado no se toca): wavelets de 6 capas con quitar ruido por capa,
  alinear R y B contra G, balance de blancos, niveles con histograma, gamma, brillo, contraste, giro y espejos. D
  muestra antes y después.
- **Pista de las wavelets** (H la aplica): mide el ruido real del apilado (cuadros pares contra impares) y usa el
  telescopio (abertura, focal, píxel) para saber hasta qué detalle llega la difracción. No realza las capas que
  están más allá del corte (solo hay ruido) y no pasa lo que la difracción atenuó (pasarse hace anillos). Un punto
  verde, amarillo o rojo por capa y avisos de grano, borde brillante, halo y quemado.
- **Color**: alinear R y B contra G (automático), con la **dispersión atmosférica** medida en ″ y la altura del
  planeta que le corresponde; **ajuste visual** (C) con una grilla de variantes de color como la de MaxIm DL.
- **Mi promedio** (U): cada ficha guardada con realce suma su receta al promedio de ese equipo (cámara + telescopio),
  que queda como segunda pista al lado de la física.
- **Una tecla por control** (F1 las lista), **visión nocturna** (V o F12), **pantalla completa** (P o F11).
- Español, inglés, francés y portugués (Preferencias → Idioma, el mismo para todas las apps de la familia).

Lo que viene, en [`docs/DISENO.md`](docs/DISENO.md): puntos de alineado (0.2), deconvolución y estabilidad de la toma,
`ffmpeg` para videos comprimidos (0.4). El seeing y el star test van en Telescopium.

## Instalar

### Con la suite

Planetographia se puede instalar sola o junto con las demás apps con el instalador de
[Sculptor Observatorium](https://github.com/sculptor-astro-soft/observatorium):

```sh
git clone https://github.com/sculptor-astro-soft/observatorium.git
cd observatorium
./install.sh planetographia          # solo Planetographia; sin nombres, todas las apps
```

### Compilar desde el código

```sh
make            # el programa
make test       # las pruebas del núcleo, sin GTK (lectores, debayer, calidad, correlación de fase, apilado, fichas)
make asan       # las mismas con AddressSanitizer y UBSan
make install    # en /usr/local; PREFIX=/usr para /usr, DESTDIR para armar paquetes
```

Hace falta GTK 2.24 (con Cairo y Pango), gettext (`msgfmt`) y un compilador de C99.
No usa la red. Para abrir videos comprimidos (celular, MJPEG, H.264) hará falta `ffmpeg` (versión 0.4).

`tests/mkvideo SALIDA.ser [cuadros]` (se compila con `make tests/mkvideo`) genera un video SER de prueba: un
Júpiter sintético con bandas y la Gran Mancha Roja, movido y borroneado por el seeing, con ruido, grabado como
Bayer RGGB de 8 bits.

**Slackware 15.0** (también de 32 bits): en una instalación completa está todo.

**Debian y Ubuntu:** GTK 2 sigue en los repositorios (Debian 12 y 13, Ubuntu 22.04 y 24.04).

```sh
sudo apt install build-essential pkg-config libgtk2.0-dev gettext git
git clone https://github.com/sculptor-astro-soft/planetographia.git
cd planetographia
make
make test
sudo make install          # o ./planetographia sin instalar
```

**Fedora:** `sudo dnf install gcc make pkgconf-pkg-config gtk2-devel gettext git`

**Otros Unix:** NetBSD, FreeBSD y OpenBSD, con GTK 2 de pkgsrc o de ports y GNU make (`gmake`, porque el
Makefile usa `$(shell …)`).

**Si falta algo**, `make` lo avisa antes de compilar y dice qué paquete instalar. Para comprobarlo a mano:

```sh
pkg-config --modversion gtk+-2.0      # tiene que decir 2.24.x
msgfmt --version                      # viene con gettext
```

Las pruebas (`make test`) no necesitan GTK: alcanza con un compilador de C.

## Uso

### Línea de comandos

Todo lo que se hace en lote también funciona sin ventana (y sin DISPLAY):

```
planetographia --info Jup_031500.ser
planetographia --stack Jup_031500.ser --keep 20 --tiff jupiter.tif -o jupiter.fits
planetographia --stack Sat_*.ser --frames 400 --align phase --ref mean --png saturno.png
planetographia --stack Jup_031500.ser --cfa RGGB --card Júpiter --tags "GRS, buen seeing"
planetographia --cards                     # las fichas guardadas
planetographia --stack Sat_*.bmp --keep 25 --auto --hint --tiff saturno.tif   # con la pista de las wavelets
planetographia Jup_031500.ser              # abre la ventana con el video
```

`--data DIR` usa otra carpeta de fichas. `planetographia --help` lista todo.

## Datos y archivos

```
~/.config/planetographia/desktop.ini       preferencias, equipo y últimos parámetros de apilado
~/.local/share/planetographia/stacks/
  20261215-031500-jupiter/
    card.json      la ficha: planeta, fecha, instrumento, cámara, filtro, etiquetas, notas, de dónde salió y cómo
    stack.fits     el apilado, en float de 32 bits
    noise.fits     el ruido del apilado (pares contra impares), para la pista
    final.png      la imagen final con la receta
    thumb.png      la miniatura de la ficha
~/.local/share/planetographia/recetas.json  las recetas por equipo, para «Mi promedio»
```

Sin base de datos: la lista de fichas se arma recorriendo las carpetas. El video no se copia; la ficha guarda su
ruta.

El idioma se elige una vez para todas las apps de la suite y se guarda en `~/.config/sculptor-astro-soft/`.

## Créditos

- Formato SER: especificación de Grischa Hahn y Heiko Wilkens (LUCAM-RECORDER, versión 3).
- Núcleo FITS, estadística, estirado e imagen de Photometria (por Selenographia); FFT 2D de Photometria
  (`core/deconv.c`); lector JSON de Uranographia.
- Fuentes de la presentación: Marcellus SC y EB Garamond (SIL Open Font License, ver `data/fonts`).
- Módulos comunes de la familia: `src/splash.*` y `src/splash_img.h` (el medallón de `art/splash/`, dibujado con
  `tools/planeto_art.py` sobre las funciones de `uranographia/tools/splash_art.py` y compilado con
  `tools/png2c.py`), `src/i18n.*` y `core/gettext.h`, `src/sculptor_icons.*` (la barra de 20 px), y
  `src/app_icon.*` con `src/app_icon_img.h` (el dibujo del medallón sin el anillo, `art/icon/`; se rehacen con
  `make art`), que `make install` pone en el tema hicolor como `planetographia`.

## Autor

**MSc. Santiago Roland**, astrónomo, [Sculptor Astro Soft](https://sculptor-astro.net).

Para el desarrollo de esta aplicación se utilizó la asistencia de herramientas de inteligencia artificial.

## Licencia

GNU General Public License, versión 3 o posterior (ver [`LICENSE`](LICENSE)). © 2026 Santiago Roland, Sculptor Astro Soft.
