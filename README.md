# Planetographia

<img src="docs/banner.png" alt="Planetographia: la pantalla con la que arranca" width="600">

*Planetary video stacking, wavelet sharpening and colour processing*

**Planetographia** es la app de imagen planetaria para el escritorio (GNU/Linux, BSD y Windows): lee un video de miles
de cuadros, mide la nitidez de cada uno, descarta los malos, alinea y apila los mejores, y guarda cada resultado en
una ficha por noche, planeta, instrumento y etiquetas. También apila el Sol y la Luna, con puntos de alineado.

Es parte de la suite [Sculptor Observatorium](https://github.com/sculptor-astro-soft/observatorium) de Sculptor Astro
Soft, que reúne los programas de escritorio. Tiene versión para Android: Planetary Stacker. Está pensada
para aficionados y para estudiantes de liceo y de los primeros años de facultad. Está escrita en C con GTK2 y Cairo,
sin otras dependencias. **El video nunca se carga entero en memoria**: anda en una PC con 4 GB.

**Página oficial:** [sculptor-astro.net/escritorio/planetographia.html](https://sculptor-astro.net/escritorio/planetographia.html)

![Planetographia 0.1: un Júpiter sintético de 600 cuadros, apilado con el 25 % mejor](docs/captura.png)

## Qué hace (versión 0.1, en desarrollo)

- **Entrada**: videos **SER** (mono, Bayer o RGB, 8 a 16 bits, también de más de 4 GB, con los tiempos de cada
  cuadro), **AVI sin comprimir** (8 bits gris, 16 bits gris, 24 o 32 bits color, YUV UYVY, YUY2, I420 o YV12;
  también OpenDML de más de 1 GB y los que siguen grabando cuadros pasado el final del RIFF)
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
- **Apilado** pesado por calidad, en un acumulador de doble precisión, en dos pasadas sobre el video, con el
  corrimiento subpíxel por **Lanczos-3** (o bilineal). **Drizzle** 1,5×, 2× o 3× y **ampliar** con Lanczos-3
  (como el «resample» de AutoStakkert): con píxeles chicos a f/15 no agregan detalle (medido en
  [`docs/DISENO.md`](docs/DISENO.md)), pero están.
- **Escala de placa**: la teórica (píxel y focal con la barlow) y la **medida** con el disco del planeta y su
  diámetro aparente, que da la focal efectiva y cuánto aumenta de verdad la barlow.
- **Guardar**: FITS de 32 bits flotante (con los parámetros en `HISTORY`), TIFF de 16 bits y PNG de 8 bits.
- **Fichas** a la izquierda: miniatura, planeta, hora, instrumento, cuadros usados y etiquetas; agrupadas por
  noche, planeta, instrumento o etiqueta, y con un filtro de texto.
- **Realce** (receta guardada en la ficha, el apilado no se toca): wavelets de 6 capas con quitar ruido por capa,
  alinear R y B contra G, balance de blancos, niveles con histograma, gamma, brillo, contraste, giro y espejos. D
  muestra antes y después.
- **Superficie con puntos de alineado** (Sol, Luna): cada zona del campo se alinea por su cuenta y se queda con sus
  mejores cuadros, como el modo «Surface» de AutoStakkert. **Objetivos** con parámetros de fábrica (Sol en
  superficie, un plano, puntos de 200 px, sin el polvo del sensor) que recuerdan lo último que usaste con cada
  uno. Sigue al Sol aunque cruce el campo sin seguimiento y se recentre a mano.
- **Wavelets** en dos esquemas: diádico (capas de 1, 2, 4 … 32 px) o **lineal como RegiStax** (σ = primera,
  primera + paso…, por omisión 1 a 6 px, todas en el detalle fino), con un deslizador y un «quitar ruido» por capa.
- **Pista de las wavelets** (H la aplica), **prudente** o **al límite** (como un final afilado a mano hasta antes de
  ver artefactos): mide el ruido real del apilado (cuadros pares contra impares) y usa el
  telescopio (abertura, focal, píxel) para saber hasta qué detalle llega la difracción. No realza las capas que
  están más allá del corte (solo hay ruido) y no pasa lo que la difracción atenuó (pasarse hace anillos). Un punto
  verde, amarillo o rojo por capa y avisos de grano, borde brillante, halo y quemado.
- **Color**: alinear R y B contra G (automático), con la **dispersión atmosférica** medida en ″ y la altura del
  planeta que le corresponde; **ajuste visual** (C) con una grilla 3 × 3 como la de MaxIm DL: la actual al centro y
  alrededor una variante hacia cada color (rojo, naranja, amarillo, lima, verde, cian, azul, magenta), con cuánto
  cambia cada canal.
- **Mi promedio** (U): cada ficha guardada con realce suma su receta al promedio de ese equipo (cámara + telescopio),
  que queda como segunda pista al lado de la física.
- **Enfocar al final**: máscara de desenfoque como la de GIMP (radio, cantidad, umbral), después de las wavelets.
- **Rango dinámico**: el apilado se guarda en 32 bits flotante; el panel dice cuántos bits útiles ganó (9 a 10 con
  unos cientos de cuadros de 8 bits, contra 5 de un cuadro solo).
- **Niveles automáticos por planeta**: lo más brillante del planeta llega al 68 % en Saturno, 72 % en Júpiter y
  95 % en Venus (lineal), como en un final hecho a mano; se cambia en Ajustes.
- **Una tecla por control** (F1 las lista), **visión nocturna** (V o F12), **pantalla completa** (P o F11).
- Español, inglés, francés y portugués (Preferencias → Idioma, el mismo para todas las apps de la familia).

Lo que viene, en [`docs/DISENO.md`](docs/DISENO.md): puntos de alineado también en planetas grandes, deconvolución y
estabilidad de la toma, `ffmpeg` para videos comprimidos (0.4). El seeing y el star test van en Telescopium.

## Instalar

| Sistema | Cómo |
|---|---|
| **Windows** 7, 8, 8.1, 10 y 11 | [**Bajar el instalador**](https://github.com/sculptor-astro-soft/planetographia/releases/download/windows/planetographia-win7-setup.exe) y abrirlo ([más abajo](#windows-7-8-81-10-y-11)) |
| **GNU/Linux**: Slackware, Debian, Ubuntu, Fedora… | [con la suite](#con-la-suite) (`./install.sh planetographia`) o [compilando](#gnulinux) |
| **BSD**: FreeBSD (y GhostBSD), NetBSD | [con la suite](#con-la-suite) o [compilando con `gmake`](#bsd) |

### Windows 7, 8, 8.1, 10 y 11

Para **Windows 7 en adelante** (7, 8, 8.1, 10 y 11; 32 bits, anda también en los de 64) hay un instalador:

- [**planetographia-win7-setup.exe**](https://github.com/sculptor-astro-soft/planetographia/releases/download/windows/planetographia-win7-setup.exe):
  instala en `Program Files\Sculptor Observatorium\Planetographia` y pone el acceso en el menú Inicio, en la
  carpeta «Sculptor Observatorium» (y, si se deja marcado, en el escritorio). Pide permiso de administrador.
- [**planetographia-win7-i686.zip**](https://github.com/sculptor-astro-soft/planetographia/releases/download/windows/planetographia-win7-i686.zip):
  la misma app sin instalar; se descomprime en cualquier carpeta (también un pendrive) y se abre
  `bin\planetographia.exe`. `pruebas.cmd` corre las pruebas del núcleo.

Los dos se rehacen solos con cada cambio en `main` (la acción [Windows](.github/workflows/windows.yml)), así que
siempre son la última versión en desarrollo; están en el release [`windows`](https://github.com/sculptor-astro-soft/planetographia/releases/tag/windows).
Instalar encima de una versión anterior la reemplaza y conserva tus fichas. Lo que hace falta (GTK, las fuentes,
las traducciones) viene adentro: no hay que instalar nada más.

**Para armarlo desde Linux**, con la pila de GTK2 para Windows 7 de observatorium, MinGW-w64 y NSIS
(Debian/Ubuntu: `sudo apt install gcc-mingw-w64-i686 nsis zip` y lo que pide
[`observatorium/windows`](https://github.com/sculptor-astro-soft/observatorium/tree/main/windows)):

```sh
sh ../observatorium/windows/build-deps.sh     # la pila, una sola vez (unos 8 minutos)
sh windows/instalador.sh ../observatorium     # dist/: el instalador y el zip portable
```

`make windows WINROOT=…` compila solo el programa y las pruebas, en `build-win/`.

Para instalar varias apps de una vez, el instalador de toda la suite (se eligen cuáles):
[**SculptorObservatorium-win7-setup.exe**](https://github.com/sculptor-astro-soft/observatorium/releases/download/windows/SculptorObservatorium-win7-setup.exe).

### Con la suite

En **Linux y FreeBSD**, Planetographia se puede instalar sola o junto con las demás apps con el instalador de
[Sculptor Observatorium](https://github.com/sculptor-astro-soft/observatorium), que baja el código, lo compila y lo
instala (en FreeBSD usa `gmake` y `doas` o `sudo`):

```sh
git clone https://github.com/sculptor-astro-soft/observatorium.git
cd observatorium
./install.sh planetographia          # solo Planetographia; sin nombres, todas las apps
```

### Compilar desde el código

```sh
make            # el programa
make test       # las pruebas del núcleo, sin GTK (lectores, debayer, calidad, alineado, apilado, superficie, realce, fichas)
make asan       # las mismas con AddressSanitizer y UBSan
make install    # en /usr/local; PREFIX=/usr para /usr, DESTDIR para armar paquetes
```

Hace falta GTK 2.24 (con Cairo y Pango), gettext (`msgfmt`) y un compilador de C99.
No usa la red. Para abrir videos comprimidos (celular, MJPEG, H.264) hará falta `ffmpeg` (versión 0.4).

`tests/mkvideo SALIDA.ser [cuadros]` (se compila con `make tests/mkvideo`) genera un video SER de prueba: un
Júpiter sintético con bandas y la Gran Mancha Roja, movido y borroneado por el seeing, con ruido, grabado como
Bayer RGGB de 8 bits.

**Si falta algo**, `make` lo avisa antes de compilar y dice qué paquete instalar. Para comprobarlo a mano:

```sh
pkg-config --modversion gtk+-2.0      # tiene que decir 2.24.x
msgfmt --version                      # viene con gettext
```

Las pruebas (`make test`) no necesitan GTK: alcanza con un compilador de C.

#### GNU/Linux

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

#### BSD

**FreeBSD** (y GhostBSD), con GNU make:

```sh
pkg install gtk2 pkgconf gettext-tools gmake git
git clone https://github.com/sculptor-astro-soft/planetographia.git
cd planetographia
gmake
gmake test
gmake install              # en /usr/local
```

**NetBSD**, con los paquetes de pkgsrc (`pkgin`) y GNU make. GTK y gettext quedan en `/usr/pkg`, y el
Makefile los busca ahí solo:

```sh
pkgin install gtk2+ pkg-config gettext-tools gmake git
git clone https://github.com/sculptor-astro-soft/planetographia.git
cd planetographia
gmake
gmake test
gmake install              # en /usr/local, como root (su, sudo o doas)
```

**OpenBSD y DragonFly:** lo mismo, con GTK 2 de sus paquetes (en OpenBSD, `pkg_add gtk+2 gettext-tools gmake git`) y
`gmake`.

### Desinstalar

```sh
./uninstall.sh                                   # desde el código fuente
/usr/local/share/planetographia/uninstall.sh # sin el código: make install deja una copia
```

Borra **solo Planetographia**: el programa, sus datos, las traducciones, la entrada del menú, el ícono y la documentación.
Después **pregunta si se borran también tus archivos de Planetographia** (`~/.local/share/planetographia`, `~/.config/planetographia`,
`~/.cache/planetographia`); por omisión se conservan. Si hace falta, pide `sudo` (o `doas`) solo; los archivos que borra
son los del usuario que lo llamó.

**Nunca toca lo que comparten todas las apps** (`~/.config/sculptor-astro-soft`: el idioma y el perfil del
observador). Eso se ofrece borrar solo al desinstalar la suite entera, con `observatorium/uninstall.sh`.

Busca solo dónde está instalada (si no, en `/usr/local`); para otro lugar, `--prefix`. Sin preguntas: `--purge` borra
también tus archivos y `--keep-data` los conserva; `--dry-run` muestra lo que borraría. `make uninstall` borra solo
lo instalado.

**En Windows**, desde «Agregar o quitar programas» (*Planetographia*): borra el programa y los accesos, y
pregunta si borra también tus archivos (`%LOCALAPPDATA%\planetographia`); por omisión se conservan. El idioma de la
suite (`%LOCALAPPDATA%\sculptor-astro-soft`) no se toca. La versión portable se borra borrando su carpeta.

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
planetographia --stack Jup_*.bmp --keep 50 --pixel 2.2 --auto --bold --png jupiter.png   # pista al límite
planetographia --stack sol/*.bmp --target Sol -o sol.fits --noise sol_ruido.fits      # Sol: superficie con puntos
planetographia --stack sol.avi --target Sol --ap 160 --keep 40 -o sol.fits          # otro tamaño de punto
planetographia --enhance jupiter.fits --resample 2 --recipe "wls=1,1,1;wl=3,2,1,0.5,0,0" --png j.png
planetographia Jup_031500.ser              # abre la ventana con el video
```

`--data DIR` usa otra carpeta de fichas. `planetographia --help` lista todo.

## Datos y archivos

```
~/.config/planetographia/desktop.ini       preferencias, equipo y últimos parámetros de apilado
~/.config/planetographia/objetivos.ini     los últimos parámetros con cada objetivo (Júpiter, Sol, Luna…)
~/.local/share/planetographia/stacks/
  20261215-031500-jupiter/
    card.json      la ficha: planeta, fecha, instrumento, cámara, filtro, etiquetas, notas, de dónde salió y cómo
    stack.fits     el apilado, en float de 32 bits
    noise.fits     el ruido del apilado (pares contra impares), para la pista
    final.png      la imagen final con la receta
    thumb.png      la miniatura de la ficha
~/.local/share/planetographia/recetas.json  las recetas por equipo, para «Mi promedio»
```

En Windows, todo eso va en `%LOCALAPPDATA%\planetographia` (las preferencias y las fichas, juntas).

Sin base de datos: la lista de fichas se arma recorriendo las carpetas. El video no se copia; la ficha guarda su
ruta.

El idioma se elige una vez para todas las apps de la suite y se guarda en `~/.config/sculptor-astro-soft/`.

## Créditos

- Formato SER: especificación de Grischa Hahn y Heiko Wilkens (LUCAM-RECORDER, versión 3). AVI: RIFF de Microsoft
  con las extensiones OpenDML; YUV a RGB con los coeficientes de ITU-R BT.601.
- Alineado por correlación de fase (Kuglin y Hines, 1975) y Lucas-Kanade (1981); interpolación Lanczos-3 (Duchon,
  1979). El modo superficie sigue la idea de los puntos de alineado de AutoStakkert! (Emil Kraaikamp).
- Wavelets *à trous* con B3-spline (Starck y Murtagh, *Astronomical Image and Data Analysis*); el esquema lineal,
  como el de RegiStax (Cor Berrevoets). La pista usa la MTF de una abertura circular sin obstrucción.
- Dispersión atmosférica con el índice del aire de Edlén (1966), corregido por presión y temperatura.
- Núcleo FITS, estadística, estirado e imagen de Photometria (por Selenographia); FFT 2D de Photometria
  (`core/deconv.c`); lector JSON de Uranographia.
- Fuentes de la presentación: Marcellus SC y EB Garamond (SIL Open Font License, ver `data/fonts`).
- Módulos comunes de la familia: `src/splash.*` y `src/splash_img.h` (el medallón de `art/splash/`, dibujado con
  `tools/planeto_art.py` sobre las funciones de `uranographia/tools/splash_art.py` y compilado con
  `tools/png2c.py`), `src/i18n.*` y `core/gettext.h`, `src/sculptor_icons.*` (la barra de 20 px), y
  `src/app_icon.*` con `src/app_icon_img.h` (el dibujo del medallón sin el anillo, `art/icon/`; se rehacen con
  `make art`), que `make install` pone en el tema hicolor como `planetographia`, y `src/about.*` (el «Acerca de» de
  la suite).
- El motor de apilado (`core/video`, `stack`, `surface`, `fft`, `enhance`) nace acá y lo copian tal cual las otras
  apps de la suite que apilan videos.

## Autor

**MSc. Santiago Roland**, astrónomo, [Sculptor Astro Soft](https://sculptor-astro.net).

Para el desarrollo de esta aplicación se utilizó la asistencia de herramientas de inteligencia artificial.

## Licencia

GNU General Public License, versión 3 o posterior (ver [`LICENSE`](LICENSE)). © 2026 Santiago Roland, Sculptor Astro Soft.
