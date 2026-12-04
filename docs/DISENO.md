# Planetographia — diseño (3-dic-2026)

App de escritorio de Sculptor Astro Soft para imagen planetaria. De la familia de escritorio: Uranographia (mapas
y SkyView), Photometria (procesamiento y fotometría), Astrographia (astrometría), Heliographia (manchas solares),
Selenographia (Luna), Ephemerides, Mechanica y Planetographia. Hermana de escritorio de Planetary Stacker (Android).

## 1. Decisiones

- **Nombre**: Planetographia; de producto, **Sculptor Planetographia** (título de la ventana, menú del escritorio,
  «Acerca de» y paquete `sculptor-planetographia`), de la suite Sculptor Observatorium. El comando, el repo y las
  carpetas siguen siendo `planetographia`. Debajo del título, en la presentación: *Planetary video stacking, wavelet sharpening
  and colour processing* (dos renglones, como las demás). Resumen del sitio: «Apilado de videos planetarios,
  selección de los mejores cuadros, realce con wavelets y procesamiento de color».
- **Medallón**: Júpiter adelante (bandas, festones, óvalos blancos, Gran Mancha Roja, Ío) y Saturno con anillos
  atrás, en el aro de astrolabio dorado de la familia (`tools/planeto_art.py`, sobre `splash_art.py` de Uranographia).
- **Una app aparte, no dentro de Photometria**: lo planetario son videos de miles de cuadros que nunca se cargan
  enteros, con otra interfaz (reproductor, gráfico de calidad, puntos de alineado, vista previa de wavelets). El
  resultado (FITS o TIFF) sirve después a Selenographia, Heliographia y Photometria.
- **Memoria**: dos pasadas. La primera solo deja números por cuadro (centro, diámetro, brillo, nitidez); la
  segunda lee otra vez los cuadros elegidos y los suma en un acumulador. Un cuadro a la vez en memoria.

## 2. Ventana

- **Izquierda**: *Fichas* (miniatura, planeta, hora, instrumento, cuadros usados y etiquetas; agrupadas por noche,
  planeta, instrumento o etiqueta; filtro de texto) y *Cuadros* (ordenados por calidad, doble clic va al cuadro).
- **Centro**: el video (con la ventana de recorte: verde si entra, rojo si está descartado o toca el borde, gris si
  no entra; y el centroide) o el resultado. Abajo, el reproductor y el gráfico: calidad por cuadro, calidad
  ordenada con el corte, o deriva del planeta.
- **Derecha**, en pestañas por etapa: *Video* (archivo, mosaico, debayer, rango de cuadros, presentación),
  *Calidad* (ventana, seguimiento, umbral, método, suavizado), *Apilado* (cuántos entran, alineado, referencia),
  *Escala* (equipo, escala teórica y medida) y *Ficha* (planeta, fecha, instrumento, cámara, filtro, etiquetas,
  notas, guardar, exportar). Las de wavelets, color y ajustes se suman en la 0.3.
- **Teclas**: 1/2 vistas, Espacio reproduce, ← → cuadro a cuadro, RePág/AvPág de a 50, B el mejor, A mide,
  X descarta, R referencia, Intro apila, F guarda la ficha, G cambia el gráfico, V visión nocturna, P pantalla
  completa, Esc cancela lo que se está calculando.

## 3. Lectores (core/video.c)

- **SER** (LUCAM-RECORDER v3): cabecera de 178 bytes; ColorID 0 mono, 8–11 Bayer, 100 RGB, 101 BGR; 1 o 2 bytes
  por muestra según PixelDepthPerPlane. Cuadro a cuadro con `fseeko` (`-D_FILE_OFFSET_BITS=64`: más de 4 GB
  también en 32 bits). Los tiempos (ticks de .NET, 100 ns desde el año 1) del final del archivo dan el instante de
  cada cuadro y los cuadros por segundo. Un SER cortado a medio grabar dice más cuadros de los que tiene: se
  cuentan por el tamaño. **El campo LittleEndian lo escriben al revés muchos programas**: con 16 bits se mira el
  primer cuadro leído en los dos órdenes y se queda el más suave (con el orden equivocado el byte bajo pasa a ser
  el alto y la imagen se vuelve ruido).
- **AVI** sin comprimir: se recorren los trozos RIFF y LIST (también los segmentos AVIX de OpenDML) y se anotan los
  `00db`/`00dc` del tamaño de un cuadro. BI_RGB de 8 bits con paleta (gris si la paleta es gris), Y800/GREY/Y8,
  Y16, 24 y 32 bits BGR; de abajo arriba si biHeight > 0. Comprimidos: mensaje claro (`ffmpeg` en la 0.4).
- **Secuencias**: una imagen numerada arrastra a las de su carpeta con el mismo prefijo y extensión, en orden
  numérico; o una lista `.txt`. BMP y FITS los lee el núcleo; PNG, TIFF y JPG, gdk-pixbuf (se registra desde la
  ventana y desde la línea de comandos).
- **Debayer** bilineal: cada color que falta es el promedio de sus vecinos del 3×3 (dos o cuatro, según el lugar),
  que es exactamente la interpolación bilineal. VNG o AHD más adelante.

## 4. Calidad, alineado y apilado (core/stack.c)

- **Planeta**: fondo y ruido con la mediana y la MAD del borde del cuadro (robustos aunque el planeta toque un
  borde); máximo con promedios 3×3 (un píxel caliente no lo mueve); centroide pesado de lo que pasa
  fondo + 25 % (máximo − fondo); diámetro del área. Sin señal sobre 5σ: cuadro vacío.
- **Nitidez** en la ventana, suavizada con una gaussiana (σ 1 px por defecto) contra el ruido: media del
  laplaciano al cuadrado (por defecto), gradiente de Sobel o Brenner, **dividida por el brillo al cuadrado** para que
  la transparencia no cambie la nota. Las pruebas comprueban que baja con el desenfoque (correlación < −0,8) y que
  no depende del brillo.
- **Selección**: los mejores N % o N, sin los vacíos, los del borde ni los descartados a mano, con un mínimo de
  calidad relativa opcional.
- **Referencia**: el mejor, el promedio de los N mejores (por centroide), o el elegido.
- **Correlación de fase**: ventanas sin la media y con Hann, rellenadas a potencia de 2; espectro cruzado
  normalizado con exponente 0,85 (correlación «suave», que da algo de peso a las frecuencias con señal); pico con
  ajuste parabólico en x e y (subpíxel). Confianza: relación pico/lóbulo (PSR) fuera de 11×11; menos de 6 se marca
  dudoso. Las pruebas recuperan desplazamientos de hasta 12 px con error < 0,15 px.
- **Apilado**: recorte bilineal en (centroide + corrección), promedio pesado por la calidad relativa (mínimo 0,05)
  en doble precisión; los píxeles fuera del cuadro no cuentan (peso por píxel).
- **Escala**: teórica 206,265 × píxel / focal; medida con los momentos del disco sobre la mitad del brillo
  (elipse llena: semieje = 2√λ) contra el diámetro aparente ecuatorial que pone el usuario. En la 0.2, el diámetro
  sale de la efeméride (núcleo de Ephemerides).

### Superficie con puntos de alineado (core/surface.c, 4-dic-2026)

Para el Sol a f/15 (un cuadro de la SV205 cubre ~13′ × 9′ de un disco de 32′), la Luna o un planeta grande: no
hay disco que centrar y el seeing deforma cada zona distinto. Como el modo «Surface» de AutoStakkert:

1. **Primera pasada** (`pg_surface_analyze`): por cuadro, el corrimiento global contra el primero (correlación
   de fase en la luminancia reducida ×4, ventana de hasta 512, siguiendo la deriva) y la nitidez de cada celda
   de una grilla de paso ap/2 (energía del gradiente sobre el brillo², en la reducida ×2). Las celdas más oscuras
   que `ap_min_bright` × la mediana (fuera del limbo) quedan «sin detalle».
2. **Referencia**: el promedio de los 20 mejores cuadros globales, corridos por su desplazamiento.
3. **Segunda pasada** (`pg_surface_stack`): en cada cuadro, el corrimiento de cada punto de alineado (paso ap):
   correlación de fase en la reducida ×4 (ventana de 64 para ap 200) y después Lucas-Kanade a resolución completa
   (128 × 128, tres vueltas); si el pico es flojo, el global. Cada celda toma solo los cuadros donde ella está
   entre el mejor `keep_pct` %, corta su ventana ap × ap con Lanczos-3 en el corrimiento interpolado entre los
   puntos, y la suma pesada con un coseno² (las de celdas vecinas suman 1: sin costuras). Pares e impares por
   separado para el ruido, como en el modo disco.
4. Se recorta al rectángulo donde todo recibió peso.

Memoria con 3264 × 2160 en un plano (`mono`): ~350 MB. Tiempo: 609 cuadros BMP de 21 MB en ~5,5 min (AutoStakkert
tardó ~7 min en el mismo video del usuario).

**Video del usuario: Sol en continuo de Baader** (609 cuadros, 50 %, puntos de 200 px como los suyos):

- En la mancha, la potencia por banda contra AutoStakkert (mismo 50 %, 6 puntos) da 1,08 · 1,15 · 0,97 de 0,02 a
  0,15 c/px: lo mismo. Más arriba (0,15–0,3), AutoStakkert tiene más potencia, pero es ruido (la S/R medida ahí es
  < 1) y, en las zonas quietas, los escalones de su PNG: AutoStakkert deja la fotósfera en planos de pocos
  niveles, nuestro apilado conserva 11,4 bits útiles (un cuadro: 7,2).
- Puntos de 200 px contra uno de 800 (casi alinear todo junto), 200 cuadros: +12 a +40 % de amplitud de 0,05 a
  0,15 c/px en la mancha, +15 a +20 % en las zonas quietas. Puntos de 100 px dan lo mismo que 200.
- Realce: las capas lineales de 1–6 px del final de RegiStax del usuario dan 3,1 · 2,8 · 2,2 · 1,8 · 1,6 · 1,5 sobre
  el apilado; la pista al límite (con el enfoque final) da 1,6 · 2,4 · 2,2 · 1,9 · 1,7 · 1,6: igual de la capa 2 a
  la 6, la capa 1 más baja (su S/R es 1,8).
- Los niveles automáticos dejan el negro en 0 cuando el «fondo» es brillante (el objeto llena la imagen): antes
  subían el negro hasta la fotósfera y las manchas quedaban en negro puro.

**Video del usuario: Sol en luz blanca con filtro atenuador** (AVI de 5,8 GB, 571 cuadros UYVY de 2592 × 1944, sin
seguimiento: el Sol cruza el campo a ~13 px por cuadro y el usuario lo recentra varias veces, saltos de ~1000 px):

- **AVI UYVY**: SharpCap por DirectShow graba YUV 4:2:2 sin comprimir. Ahora se leen UYVY, YUY2, I420 y YV12
  (BT.601, rango 16–235).
- **AVI más allá del RIFF**: el archivo declaraba un RIFF de 1,46 GB (145 cuadros) y seguía con 426 cuadros «00dc»
  pegados sin abrir un RIFF AVIX: por eso AutoStakkert y RegiStax no lo abren. Se recuperan los cuadros del mismo
  tamaño que siguen al último indexado.
- **Corrimiento global para cruces grandes**: correlación de fase de la imagen entera reducida ×8 y suavizada
  (rellenada a un cuadrado, bordes apagados) contra el cuadro anterior, corregida contra el primero a menos de
  3 px reducidos (si el pico pasa de 8) y afinada reducida ×4. El lienzo es la mediana de las posiciones (donde
  más estuvo el campo), y la nitidez de las celdas se mide en la grilla fija del cuadro y se traduce al lienzo
  (interpolada entre las cuatro vecinas).
- **Polvo del sensor**: las motas no se mueven con el Sol y atraían la correlación a «corrimiento cero» (100
  cuadros pegados en 0). Se mide en el promedio de 48 cuadros repartidos, cada uno llevado a su brillo, sobre su
  versión suavizada (σ 6 px), y cada cuadro se divide por eso antes de alinear. Al apilar se divide solo si el
  Sol recorrió más del 30 % del cuadro: si se movió poco (el video en continuo), el promedio todavía tiene las
  manchas y dividir les sacaba un 6–8 % de contraste. El apilado sale sin polvo.
- **Brillo por cuadro**: bruma y el limbo que entra y sale cambian el brillo; cada cuadro se lleva a la mediana
  antes de sumar (si no, quedaban parches entre celdas).
- Resultado: 9,6 bits útiles (un cuadro: 5,5), el par de manchas y las fáculas junto al limbo. Sin AutoStakkert
  ni RegiStax para comparar (no abren el archivo). ~5,5 min.

**Objetivos**: cada objetivo (los de la lista de planetas de la ficha, con Sol y Luna) tiene parámetros de fábrica
(`pg_params_for_target`: Sol en superficie, puntos de 200 px, un plano, quitar el polvo, 50 %; Luna en superficie, 150 px, 25 %;
planetas en disco, 25 %) y la ventana recuerda los últimos usados con cada uno (`objetivos.ini`, grupo
`objetivo <nombre>`). En la línea de comandos: `--target Sol`, `--surface`, `--ap`, `--mono`, `--min-bright`.

**Para Heliographia**: el motor de apilado no depende de la ventana. Copiar tal cual `core/video.{c,h}`,
`core/stack.{c,h}`, `core/surface.{c,h}`, `core/fft.{c,h}` y, para el realce, `core/enhance.{c,h}` (con el núcleo
de imágenes que ya comparten: `image`, `fits`, `bmp`, `load`, `stats`). Uso: `pg_video_open` →
`pg_params_default` + `pg_params_for_target("Sol")` → `pg_surface_analyze` → `pg_surface_stack` → `pg_wavelet_hint`
/ `pg_enhance_apply`. Las mejoras se hacen en Planetographia y se vuelven a copiar.

## 5. Realce y la pista de las wavelets (core/enhance.c)

El apilado no se toca: el realce es una **receta** (texto `wl=…;dn=…;gamma=…`) que se guarda en la ficha y se
rehace. Orden: alinear R y B contra G (correlación de fase, subpíxel) → wavelets à trous B3-spline (6 capas de 1 a
32 px; cada capa por 1 + ganancia, con umbral suave de ruido en σ de la capa; por defecto solo sobre la luminancia)
→ balance de blancos y saturación → niveles (negro, blanco, gamma, brillo, contraste) → giro y espejos.

**El objetivo es sacar toda la resolución del telescopio sin artefactos.** La pista se apoya en tres medidas:

- **El ruido de verdad del apilado**: durante el apilado se suman aparte los cuadros pares y los impares; la mitad
  de su diferencia tiene el mismo ruido que el apilado y casi nada de señal (`noise.fits` en la ficha). Con eso,
  cada capa tiene su señal/ruido medida en el planeta, no adivinada.
- **El telescopio**: con abertura, focal efectiva y píxel, la frecuencia de corte de la difracción es
  D/(λ·f) ciclos por unidad de largo; en píxeles, el detalle más fino posible mide λ·F/píxel (5,7 px con 80 mm f/15 y
  1,45 µm; 2,8 veces el muestreo de Nyquist). Se calcula, para la respuesta de cada capa, qué parte cae **más allá
  del corte** (en la capa 1, el 97 %: solo ruido) y la **MTF** media de una abertura circular en lo que queda.
- **La regla**: una capa más allá del corte no se realza (se le quita ruido); las demás se realzan hasta devolver lo
  que la difracción atenuó (1/MTF, con tope ×3), sin pasar el presupuesto de grano (0,6 % del brillo del planeta
  por capa) y nada si la señal/ruido es menor que 1.

**Controles («Cómo viene»)**, recalculados con cada cambio: grano total (el ruido realzado, en % del brillo),
borde (cuánto pasa el limbo al interior, comparado con la misma receta sin wavelets), halo oscuro afuera (en la
imagen final, solo el fondo conectado con el borde de la imagen) y quemado. Umbrales calibrados con los finales
del usuario (afilados «hasta antes de ver artefactos»), que tienen que quedar en verde o amarillo, nunca en rojo:

| control | amarillo | rojo |
|---|---|---|
| grano de una capa | > 0,6 % | > 1,2 % |
| grano total | > 0,9 % | > 1,5 % |
| capa más allá del corte con ganancia > 0,5 | siempre | — |
| ganancia sobre lo que la difracción atenuó | > 1,5 veces | > 2,2 veces |
| halo | > 2 % | > 4 % |
| borde | > 12 % | > 16 % |

La capa 1 va solo en amarillo: el usuario la sube mucho en Júpiter (×6 a ×9) sin artefactos visibles, porque el
umbral de ruido la limpia; la pista la sigue dejando en 0.

### Calibración contra RegiStax (3-dic-2026)

Apilados de AutoStakkert sin afilar contra los nuestros (Saturno con puntos de alineado, Venus y Júpiter con cajas
de 100 y 200): la potencia por capa da AS/nuestro ≈ 1,01–1,10 en las capas 2 a 6. **Nuestro apilado sin puntos de
alineado iguala al de AutoStakkert con este equipo**: los puntos de alineado no son urgentes (un disco de 40–60 ″
con 80 mm casi no se deforma por el seeing dentro del cuadro).

Factor efectivo de los finales de RegiStax del usuario sobre el apilado (potencia de capa, raíz):

| | capa 1 | capa 2 | capa 3 | capa 4 |
|---|---|---|---|---|
| Saturno (SV205) | 2,79 | 2,12 | 1,48 | 1,20 |
| Júpiter v3 (NexImage 5) | 9,25 | 2,87 | 1,88 | 1,27 |
| Júpiter v8 (NexImage 5) | 7,09 | 2,39 | 1,62 | 1,15 |
| Venus (SV205) | 2,23 | 1,20 | 1,12 | 1,04 |

Pista contra el usuario (ganancias): Júpiter con píxel 2,2 µm → pista 0 · 1,9 · 0,6 · 0,2, usuario ~6–8 · 1,4–1,9 ·
0,6–0,9 · 0,15–0,27: las capas 2 a 4 coinciden. Saturno → pista 0 · 1,1 · 1,3 · 0,4, usuario 1,8 · 1,1 · 0,5 · 0,2: la
capa 3 de la pista queda alta (los anillos hacen anillado antes que el disco); a revisar. RegiStax usa capas
lineales (1, 2, 3… px, filtro gaussiano), no diádicas: la comparación se hace sobre la potencia, no sobre los números
de los deslizadores.

### Esquemas de capas (4-dic-2026)

- **Diádico** (el de siempre): à trous B3-spline, capas de 1, 2, 4, 8, 16 y 32 px. Con 80 mm f/15 la capa 1 cae
  casi toda más allá del corte (SV205: 99 %; NexImage 5: 89 %) y las 5 y 6 casi no tienen nada que realzar.
- **Lineal** (como RegiStax): diferencias de gaussianas de σ = primera, primera + paso…, cada nivel suavizado
  desde el original. Por omisión 1, 2, 3, 4, 5 y 6 px: los seis deslizadores caen donde está el detalle. La
  primera puede bajar a 0,5 px; con «Ampliar ×2» la capa de 1 px es medio píxel de la cámara.
- La receta lleva el esquema (`wls=1,primera,paso`); la pista, los controles y «Mi promedio» trabajan con el
  esquema de la receta (los promedios de wavelets solo mezclan recetas del mismo esquema).

### Pista «al límite»

La pista prudente (sin grano visible) quedaba muy por debajo de los finales del usuario. «Al límite» (por
omisión en la ventana; `--bold` en la línea de comandos):

- quitar ruido 1,0 donde la S/R de la capa es < 4 (0,5 hasta 10) y subir hasta un grano de 1,4 % del brillo por capa
  y 1,9 % en total (el usuario pidió más: su procesamiento «es conservador»);
- tope de la difracción: 1/MTF hasta ×8 (×3 en la prudente), y ×1,25 en la capa que toca el corte (ahí el seeing
  residual y el apilado atenúan más que la difracción sola);
- la capa que cae más allá del corte se realza (con quitar ruido) en proporción a la raíz de lo que le queda
  dentro: 1 + (1/MTF − 1)·4·√(1 − fracción afuera);
- después baja todo de a 15 % mientras el halo pase de 3,8 % o el borde brillante de 15,5 %: justo antes del rojo.

Los controles se aflojaron en la misma medida: grano de una capa amarillo > 0,7 %, rojo > 1,8 %; total amarillo
> 1,0 %, rojo > 2,2 %. Los deslizadores van de 0 a 15.

Factor efectivo por capa (desviación de la capa en el planeta, final sobre apilado), contra los finales del
usuario:

| | al límite | RegiStax del usuario |
|---|---|---|
| Júpiter v3 | 5,2 · 2,6 · 1,9 · 1,3 | 9,3 · 2,9 · 1,9 · 1,3 |
| Júpiter v8 | 7,3 · 2,5 · 1,8 · 1,3 | 7,1 · 2,4 · 1,6 · 1,1 |
| Saturno | 2,4 · 2,0 · 1,6 · 1,3 | 2,8 · 2,1 · 1,5 · 1,2 |
| Venus | 3,1 · 2,1 · 1,5 · 1,1 | 2,2 · 1,2 · 1,1 · 1,0 |

Las capas 2 a 4 quedan cerca; la capa 1 de Júpiter, por debajo (el JPEG de RegiStax infla esa capa, y el usuario
acepta más grano que el presupuesto). En Venus el usuario casi no afila (no hay detalle); la pista sí, porque el
terminador da S/R alta: queda para la receta propia y «Mi promedio». Con la capa 1 muy alta aparece el patrón fijo
del sensor (rayas verticales en Júpiter v8): el medio apilado no lo ve porque es igual en todos los cuadros.

### Brillo del planeta en los niveles automáticos

Comparando la curva de tonos (percentiles de la luminancia del planeta) del apilado con los finales del usuario:
no hay gamma (la relación es lineal), cambia el blanco. Lo más brillante del planeta (percentil 99,5) queda en su
Saturno al 56 %, en su Júpiter al 68 % y en su Venus al 95 %; los niveles automáticos lo ponían siempre al 80 %,
y Saturno se veía demasiado brillante. Ahora el blanco depende del planeta de la ficha («Planeta hasta (%)» en
Ajustes, `--planet` o `--bright` en la línea de comandos): Saturno 68 % y Júpiter 72 % (el intermedio que pidió el
usuario: su Saturno le quedó algo oscuro), Venus 95 %, Marte 80 %. El histograma marca con una línea punteada
hasta dónde llega el planeta.

### Enfocar al final

Máscara de desenfoque como «Enfocar» de GIMP (radio σ, cantidad, umbral), después de las wavelets y sobre la
luminancia si «Realzar solo el brillo» está marcado (`usm=radio,cantidad,umbral` en la receta). Con la grilla de
radio 1–3 px y cantidad 0–1,6 sobre Saturno y Júpiter, el usuario eligió **radio 1,5 px y cantidad 1,2** (umbral
0,4 %): la pista al límite lo sugiere junto con las wavelets (la prudente, cantidad 0,6). Va al final porque el
quitar ruido de las capas y el umbral de la máscara no son lineales: enfocar antes agranda el ruido que después
hay que quitar; sin esos umbrales el orden daría igual. El halo y el borde de «Cómo viene» lo incluyen (el grano
no). «Mi promedio» también promedia el enfoque.

### Bits del apilado

Ya se apila en un acumulador `double` y se guarda en FITS de 32 bits flotante (y TIFF de 16 bits): el promedio de
cuadros de 8 bits toma valores entre los niveles enteros porque el ruido de cada cuadro hace de «dither», y el
ruido baja con √N. Medido: Saturno (314 cuadros de 8 bits, máximo 124 ADU) da 9,2 bits útiles contra 5,1 de un
cuadro solo; Júpiter v3, 9,5. El panel Apilado y la línea de comandos lo informan (`pg_stack_bits`: brillo máximo
del planeta sobre el ruido del medio apilado). Lo que se pierde es al exportar en PNG de 8 bits; y en la captura,
si la ganancia es tan baja que el ruido de un cuadro queda por debajo de ~0,5 ADU (sin dither, el promedio no
recupera los niveles intermedios). Capturar en 12 o 16 bits (SER) ayuda cuando la cámara lo permite.

### Corrimiento, drizzle y remuestreo (4-dic-2026)

Medido con el espectro de potencia (luminancia, ventana de Hann, en ciclos por píxel de la cámara), contra el
apilado con corrimiento bilineal, y la S/R con el medio apilado:

| Júpiter v3 (NexImage, corte 0,27) | 0,10–0,15 | 0,15–0,20 | 0,20–0,26 | S/R en esas bandas |
|---|---|---|---|---|
| Lanczos-3 | 1,08 | 1,19 | 1,36 | igual |
| drizzle ×1,5 (gota 0,7) | 1,04 | 1,07 | 1,13 | igual |
| drizzle ×2 | 1,06 | 1,10 | 1,18 | igual |
| apilado Lanczos + ampliar ×2 | 1,11 | 1,21 | 1,41 | igual |

Saturno (SV205) da lo mismo. Conclusiones:

- **Corrimiento Lanczos-3** al apilar (ahora por omisión): el bilineal con medio píxel deja pasar solo el 71 % a un
  período de 4 px; Lanczos devuelve un 4–17 % de amplitud en lo fino sin cambiar la S/R. Gratis.
- **Drizzle**: no agrega información con estos equipos (sobremuestreados 1,9 y 2,8 veces): la S/R por banda es la
  misma y la gota suaviza. Sirve con píxeles grandes para el telescopio (f/5 a f/7 sin barlow) o para no
  interpolar el mosaico Bayer. Queda como opción (1,5×, 2×, 3×; gota `--drop`).
- **Ampliar (Lanczos-3)**: tampoco agrega detalle, pero da capas de wavelets más finas que el píxel y una imagen
  más grande; es lo que hacen el «resample» de AutoStakkert y RegiStax. La pista usa el píxel efectivo (el de la
  cámara dividido por la ampliación, guardada en la ficha como `upscale`).
- Las ondas por encima del corte en Saturno (S/R 4 a 0,2–0,26 c/px) no son detalle: patrón fijo del debayer y del
  sensor, que el medio apilado no ve.

### Color: dispersión atmosférica y ajuste visual

**Alinear R y B**: correlación cruzada simple de cada canal umbralizado sobre el planeta. La correlación de fase no
sirve aquí: los canales salen del mismo debayer y comparten el ruido a desplazamiento cero, que gana. En Venus da R
(1,72; 2,59) y B (−0,88; −0,19) px, lo mismo que el usuario corrigió a mano en RegiStax (R −2,−3; B +1,0).

**Dispersión**: índice del aire de Edlén (1966) corregido por presión y temperatura, refracción ≈ (n−1)·tan z, con
longitudes efectivas de los canales R 0,60, G 0,53 y B 0,47 µm. R–B ≈ 1,0″ a 30° de altura. La página Color dice
cuánto están separados R y B en ″, hacia dónde, a qué altura corresponde esa separación y, si se da la altura, cuánto
se esperaba (`pg_dispersion`, `pg_dispersion_altitude`). Venus: 3,77 px = 0,94″ → ~32°.

**Ajuste visual** (C): una grilla 3 × 3 como «Color Adjust» de MaxIm DL, con la actual al centro y ocho variantes
alrededor, cada una en la dirección de su color en el plano oponente (rojo–verde a lo ancho, amarillo–azul a lo
alto): lima, amarillo, naranja / verde, actual, rojo / cian, azul, magenta. Cada una dice cuánto cambian R, G y B
(%), a un ritmo de cambio elegible (6 % por defecto), con ganancias que no cambian la luminancia. Un clic la pasa al
centro; «Volver al original»; Aceptar la deja, Cancelar vuelve.

### Promedios por equipo (`recetas.json`)

Al guardar una ficha con realce, su receta se anota bajo la clave «cámara · instrumento» (minúsculas, espacios
colapsados) en `<datos>/recetas.json` (formato `planetographia-recipes`), hasta 30 por equipo; volver a guardar la
misma ficha la reemplaza. «Mi promedio» (U) aplica el promedio de ganancias, quitar ruido, balance de blancos,
saturación y gamma; la página Wavelets lo muestra junto a la pista física, así el usuario ve su costumbre y lo que
dice la óptica.

## 6. Fichas y salida (core/output.c)

- `stacks/AAAAMMDD-HHMMSS-planeta/` con `card.json` (formato `planetographia-card`, versión 1), `stack.fits` y
  `thumb.png`. La fecha es el instante medio de los cuadros usados (de los tiempos del SER).
- **Noche**: la fecha de 12 h antes, así lo de la madrugada va con la tarde anterior.
- Las secuencias BMP y FITS se leen con la fila 0 arriba, como los videos (el núcleo de Photometria las da con la
  fila 0 abajo): así un apilado de BMP no sale dado vuelta respecto de AutoStakkert.
- FITS float de 32 bits con la fila 1 abajo (como DS9), `DATE-OBS`, `OBJECT`, `TELESCOP`, `INSTRUME`, `FILTER`,
  `NCOMBINE`, `PIXSCALE` y los parámetros en `HISTORY`. TIFF de 16 bits sin comprimir (escrito a mano: sin
  libtiff), escalado al máximo. PNG de 8 bits como se ve (gdk-pixbuf).

## 7. Hoja de ruta

- **0.1** — esta: lectores, reproductor, recorte, calidad, descartes, referencia, alineado global y por
  correlación de fase, apilado, escala, fichas, FITS/TIFF/PNG, línea de comandos, presentación e idiomas.
- **0.2** — puntos de alineado (grilla o automáticos por contraste, deformación interpolada) con su feedback;
  diámetro aparente de la efeméride; perfil del observador compartido (`core/profile`) para instrumentos y cámaras.
- **0.3** (adelantada al 3-dic-2026, con los Saturnos del usuario): wavelets con la pista del telescopio y del ruido,
  alinear R/G/B, balance de blancos, niveles, histograma, giro y espejos. También la grilla visual de color, la
  dispersión atmosférica y los promedios por equipo. Falta: Richardson-Lucy con la PSF de la difracción.
- **Antes**, lo que era la 0.3: wavelets à trous (B3-spline, 6 capas, ganancia y ruido por capa) con vista previa, Richardson-Lucy;
  color: alinear R, G y B (dispersión atmosférica) automático o con la grilla de miniaturas, balance de blancos,
  saturación, LRGB; rotación, espejo, brillo, contraste, gamma, niveles e histograma con curva; presets por equipo.
- **Ideas del 3-dic-2026**: puntaje de estabilidad de la toma (salto de la imagen en ″, calidad en el tiempo,
  tramos malos que se descartan de una vez); deconvolución con la PSF de difracción más seeing residual, limitada
  al corte y con los mismos controles.
- **0.4** — `ffmpeg` externo para videos comprimidos (celular al ocular); lotes; derotación de Júpiter; drizzle.

El seeing con videos de estrella y el star test van en **Telescopium** (app aparte, que reutiliza el lector de
SER y AVI de `core/video.c`).

## 8. Comparación con AutoStakkert y RegiStax

El usuario va a pasar videos propios (refractor 80 mm f/15 + SV205) con sus apilados de AutoStakkert y sus
finales de RegiStax, con los parámetros. Se comparan con números (nitidez del limbo, espectro de potencia,
varianza del laplaciano) y en un parpadeo lado a lado. La 0.1 no tiene puntos de alineado ni wavelets: la
comparación justa es contra el apilado de AutoStakkert con un solo punto de alineado. Resultados en el §5.
