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
imagen final, solo el fondo conectado con el borde de la imagen) y quemado. Por capa: rojo si se realza una capa
más allá del corte o con más de 1,8 veces lo que la difracción atenuó; amarillo desde 1,3 veces.

Calibración con dos Saturnos del usuario (80 mm f/15, SV205; 314 de 1256 y 710 de 2840 cuadros): la sugerencia
deja la capa 3 como el final de RegiStax; la capa 2 queda más baja. El apilado de AutoStakkert ya viene con más
detalle en las capas 1 y 2 que el nuestro (posiblemente su salida «sharpened»; a confirmar).

## 6. Fichas y salida (core/output.c)

- `stacks/AAAAMMDD-HHMMSS-planeta/` con `card.json` (formato `planetographia-card`, versión 1), `stack.fits` y
  `thumb.png`. La fecha es el instante medio de los cuadros usados (de los tiempos del SER).
- **Noche**: la fecha de 12 h antes, así lo de la madrugada va con la tarde anterior.
- FITS float de 32 bits con la fila 1 abajo (como DS9), `DATE-OBS`, `OBJECT`, `TELESCOP`, `INSTRUME`, `FILTER`,
  `NCOMBINE`, `PIXSCALE` y los parámetros en `HISTORY`. TIFF de 16 bits sin comprimir (escrito a mano: sin
  libtiff), escalado al máximo. PNG de 8 bits como se ve (gdk-pixbuf).

## 7. Hoja de ruta

- **0.1** — esta: lectores, reproductor, recorte, calidad, descartes, referencia, alineado global y por
  correlación de fase, apilado, escala, fichas, FITS/TIFF/PNG, línea de comandos, presentación e idiomas.
- **0.2** — puntos de alineado (grilla o automáticos por contraste, deformación interpolada) con su feedback;
  diámetro aparente de la efeméride; perfil del observador compartido (`core/profile`) para instrumentos y cámaras.
- **0.3** (adelantada al 3-dic-2026, con los Saturnos del usuario): wavelets con la pista del telescopio y del ruido,
  alinear R/G/B, balance de blancos, niveles, histograma, giro y espejos. Falta: Richardson-Lucy con la PSF de la
  difracción, la grilla de miniaturas de color y presets.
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
comparación justa es contra el apilado de AutoStakkert con un solo punto de alineado.
