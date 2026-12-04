#!/usr/bin/env python3
"""Traducciones de los textos propios de Planetographia (los que vienen de Photometria y Selenographia
salen de sus .po con msgmerge --compendium).

    tools/po_new.py LANG > compendio.po      (LANG: en, fr, pt)

y después:  msgmerge --compendium=compendio.po po/LANG.po po/planetographia.pot -o po/LANG.po
"""
import sys

T = [
    ("planetographia: sin memoria\n", "planetographia: out of memory\n", "planetographia : mémoire insuffisante\n", "planetographia: sem memória\n"),
    ("Júpiter", "Jupiter", "Jupiter", "Júpiter"),
    ("Saturno", "Saturn", "Saturne", "Saturno"),
    ("Marte", "Mars", "Mars", "Marte"),
    ("Venus", "Venus", "Vénus", "Vênus"),
    ("Mercurio", "Mercury", "Mercure", "Mercúrio"),
    ("Urano", "Uranus", "Uranus", "Urano"),
    ("Neptuno", "Neptune", "Neptune", "Netuno"),
    ("Luna", "Moon", "Lune", "Lua"),
    ("Sol", "Sun", "Soleil", "Sol"),
    ("Otro", "Other", "Autre", "Outro"),
    ("ficha ilegible: %s", "unreadable card: %s", "fiche illisible : %s", "ficha ilegível: %s"),
    ("no se pudo crear la carpeta %s", "could not create the folder %s", "impossible de créer le dossier %s", "não foi possível criar a pasta %s"),
    ("no se pudo crear %s", "could not create %s", "impossible de créer %s", "não foi possível criar %s"),
    ("laplaciano", "Laplacian", "laplacien", "laplaciano"),
    ("gradiente", "gradient", "gradient", "gradiente"),
    ("Brenner", "Brenner", "Brenner", "Brenner"),
    ("centroide", "centroid", "centroïde", "centroide"),
    ("centroide + correlación de fase", "centroid + phase correlation", "centroïde + corrélation de phase", "centroide + correlação de fase"),
    ("el mejor cuadro", "the best frame", "la meilleure image", "o melhor quadro"),
    ("promedio de los mejores", "mean of the best", "moyenne des meilleures", "média dos melhores"),
    ("un cuadro elegido", "a chosen frame", "une image choisie", "um quadro escolhido"),
    ("Midiendo la calidad", "Measuring the quality", "Mesure de la qualité", "Medindo a qualidade"),
    ("cancelado", "cancelled", "annulé", "cancelado"),
    ("no hay cuadros elegidos para apilar", "no frames chosen to stack", "aucune image choisie à empiler", "não há quadros escolhidos para empilhar"),
    ("Alineando y apilando", "Aligning and stacking", "Alignement et empilement", "Alinhando e empilhando"),
    ("no es un SER (falta «LUCAM-RECORDER»)", "not a SER file (no “LUCAM-RECORDER”)", "ce n’est pas un SER (« LUCAM-RECORDER » absent)", "não é um SER (falta «LUCAM-RECORDER»)"),
    ("cabecera del SER inservible", "unusable SER header", "en-tête SER inutilisable", "cabeçalho do SER inutilizável"),
    ("el SER no tiene cuadros", "the SER has no frames", "le SER ne contient aucune image", "o SER não tem quadros"),
    ("no se pudo leer el cuadro", "could not read the frame", "impossible de lire l’image", "não foi possível ler o quadro"),
    ("el AVI está comprimido: se leen solo AVI sin comprimir (para los comprimidos hace falta ffmpeg)",
     "the AVI is compressed: only uncompressed AVI is read (compressed ones need ffmpeg)",
     "l’AVI est compressé : seuls les AVI non compressés sont lus (les compressés demandent ffmpeg)",
     "o AVI está comprimido: só se leem AVI sem compressão (os comprimidos precisam do ffmpeg)"),
    ("AVI no soportado (se leen 8 bits gris, 16 bits gris y 24 o 32 bits color sin comprimir)",
     "unsupported AVI (8-bit grey, 16-bit grey and uncompressed 24- or 32-bit colour are read)",
     "AVI non pris en charge (sont lus : gris 8 bits, gris 16 bits et couleur 24 ou 32 bits non compressés)",
     "AVI não suportado (lêem-se cinza de 8 bits, cinza de 16 bits e cor de 24 ou 32 bits sem compressão)"),
    ("no se encontraron cuadros en el AVI", "no frames found in the AVI", "aucune image trouvée dans l’AVI", "não foram encontrados quadros no AVI"),
    ("%s tiene otro tamaño que la primera imagen", "%s is not the same size as the first image", "%s n’a pas la même taille que la première image", "%s tem outro tamanho que a primeira imagem"),
    ("secuencia", "sequence", "séquence", "sequência"),
    ("%s %d×%d %s %d bits, %d cuadros", "%s %d×%d %s %d-bit, %d frames", "%s %d×%d %s %d bits, %d images", "%s %d×%d %s %d bits, %d quadros"),
    ("cuadro fuera del video", "frame outside the video", "image hors de la vidéo", "quadro fora do vídeo"),
    ("ene", "Jan", "janv.", "jan"), ("feb", "Feb", "févr.", "fev"), ("mar", "Mar", "mars", "mar"), ("abr", "Apr", "avr.", "abr"),
    ("may", "May", "mai", "mai"), ("jun", "Jun", "juin", "jun"), ("jul", "Jul", "juil.", "jul"), ("ago", "Aug", "août", "ago"),
    ("sep", "Sep", "sept.", "set"), ("oct", "Oct", "oct.", "out"), ("nov", "Nov", "nov.", "nov"), ("dic", "Dec", "déc.", "dez"),
    ("sin fecha", "no date", "sans date", "sem data"),
    ("Los parámetros de la calidad cambiaron: hay que volver a medir (A).",
     "The quality settings changed: measure again (A).",
     "Les réglages de la qualité ont changé : il faut mesurer à nouveau (A).",
     "Os parâmetros da qualidade mudaram: é preciso medir de novo (A)."),
    ("\n%.1f cuadros/s, %.1f s", "\n%.1f frames/s, %.1f s", "\n%.1f images/s, %.1f s", "\n%.1f quadros/s, %.1f s"),
    ("\ninicio %s UTC", "\nstart %s UTC", "\ndébut %s UTC", "\ninício %s UTC"),
    ("<i>Sin video. Abrir con Ctrl+O.</i>", "<i>No video. Open one with Ctrl+O.</i>", "<i>Pas de vidéo. Ouvrir avec Ctrl+O.</i>", "<i>Sem vídeo. Abrir com Ctrl+O.</i>"),
    ("Medidos %d cuadros con ventana de %d px.\nSin planeta: %d · en el borde: %d · descartados a mano: %d",
     "Measured %d frames with a %d px window.\nNo planet: %d · at the edge: %d · rejected by hand: %d",
     "%d images mesurées avec une fenêtre de %d px.\nSans planète : %d · au bord : %d · écartées à la main : %d",
     "Medidos %d quadros com janela de %d px.\nSem planeta: %d · na borda: %d · descartados à mão: %d"),
    ("Sin medir todavía (A).", "Not measured yet (A).", "Pas encore mesuré (A).", "Ainda sem medir (A)."),
    ("Entran %d cuadros (calidad ≥ %.2f).", "%d frames go in (quality ≥ %.2f).", "%d images retenues (qualité ≥ %.2f).", "Entram %d quadros (qualidade ≥ %.2f)."),
    ("\nReferencia: el cuadro %d.", "\nReference: frame %d.", "\nRéférence : l’image %d.", "\nReferência: o quadro %d."),
    ("\nAlineado: pico/lóbulo medio %.0f (más de 8 es firme); %d dudosos.",
     "\nAlignment: mean peak/sidelobe %.0f (above 8 is firm); %d doubtful.",
     "\nAlignement : pic/lobe moyen %.0f (au-dessus de 8, fiable) ; %d douteuses.",
     "\nAlinhamento: pico/lóbulo médio %.0f (acima de 8 é firme); %d duvidosos."),
    ("Teórica: %.3f″/px (focal efectiva %.0f mm)", "Theoretical: %.3f″/px (effective focal length %.0f mm)",
     "Théorique : %.3f″/px (focale effective %.0f mm)", "Teórica: %.3f″/px (focal efetiva %.0f mm)"),
    ("\nMuestreo: %.1f px por segundo de arco", "\nSampling: %.1f px per arcsecond", "\nÉchantillonnage : %.1f px par seconde d’arc",
     "\nAmostragem: %.1f px por segundo de arco"),
    ("descartado", "rejected", "écartée", "descartado"),
    ("sin planeta", "no planet", "sans planète", "sem planeta"),
    ("en el borde", "at the edge", "au bord", "na borda"),
    ("Cuadro %d: %s", "Frame %d: %s", "Image %d : %s", "Quadro %d: %s"),
    ("Cuadro %d · %s UTC", "Frame %d · %s UTC", "Image %d · %s UTC", "Quadro %d · %s UTC"),
    ("Cuadro %d", "Frame %d", "Image %d", "Quadro %d"),
    (" · sin planeta", " · no planet", " · sans planète", " · sem planeta"),
    (" · calidad %.3f · centro (%.1f, %.1f) · diámetro %.0f px", " · quality %.3f · centre (%.1f, %.1f) · diameter %.0f px",
     " · qualité %.3f · centre (%.1f, %.1f) · diamètre %.0f px", " · qualidade %.3f · centro (%.1f, %.1f) · diâmetro %.0f px"),
    (" · entra", " · goes in", " · retenue", " · entra"),
    (" · toca el borde", " · touches the edge", " · touche le bord", " · toca a borda"),
    (" · descartado a mano", " · rejected by hand", " · écartée à la main", " · descartado à mão"),
    (" · alineado %+.2f %+.2f px", " · aligned %+.2f %+.2f px", " · alignée %+.2f %+.2f px", " · alinhado %+.2f %+.2f px"),
    (" · referencia", " · reference", " · référence", " · referência"),
    ("Todavía no hay resultado: medir la calidad (A) y apilar (Intro), o abrir una ficha.",
     "No result yet: measure the quality (A) and stack (Enter), or open a card.",
     "Pas encore de résultat : mesurer la qualité (A) et empiler (Entrée), ou ouvrir une fiche.",
     "Ainda não há resultado: medir a qualidade (A) e empilhar (Enter), ou abrir uma ficha."),
    ("Abrir un video SER o AVI, o una secuencia de imágenes (Ctrl+O).", "Open a SER or AVI video, or a sequence of images (Ctrl+O).",
     "Ouvrir une vidéo SER ou AVI, ou une séquence d’images (Ctrl+O).", "Abrir um vídeo SER ou AVI, ou uma sequência de imagens (Ctrl+O)."),
    ("DESCARTADO", "REJECTED", "ÉCARTÉE", "DESCARTADO"),
    ("REFERENCIA", "REFERENCE", "RÉFÉRENCE", "REFERÊNCIA"),
    ("cuadro %d de %d", "frame %d of %d", "image %d sur %d", "quadro %d de %d"),
    ("resultado: %d de %d cuadros", "result: %d of %d frames", "résultat : %d images sur %d", "resultado: %d de %d quadros"),
    ("Medir la calidad (A) para ver el gráfico.", "Measure the quality (A) to see the graph.", "Mesurer la qualité (A) pour voir le graphique.",
     "Medir a qualidade (A) para ver o gráfico."),
    ("px", "px", "px", "px"),
    ("entran %d", "%d go in", "%d retenues", "entram %d"),
    ("Ficha guardada: <b>%s</b>\n%d de %d cuadros, %d×%d px%s", "Saved card: <b>%s</b>\n%d of %d frames, %d×%d px%s",
     "Fiche enregistrée : <b>%s</b>\n%d images sur %d, %d×%d px%s", "Ficha salva: <b>%s</b>\n%d de %d quadros, %d×%d px%s"),
    ("El resultado todavía no está guardado como ficha (F).", "The result is not saved as a card yet (F).",
     "Le résultat n’est pas encore enregistré comme fiche (F).", "O resultado ainda não está salvo como ficha (F)."),
    ("No se pudo abrir %s:\n%s", "Could not open %s:\n%s", "Impossible d’ouvrir %s :\n%s", "Não foi possível abrir %s:\n%s"),
    ("%s: %s. Medir la calidad con A.", "%s: %s. Measure the quality with A.", "%s : %s. Mesurer la qualité avec A.", "%s: %s. Medir a qualidade com A."),
    ("Abrir un video o una secuencia", "Open a video or a sequence", "Ouvrir une vidéo ou une séquence", "Abrir um vídeo ou uma sequência"),
    ("Videos y secuencias (SER, AVI, BMP, PNG, TIFF, FITS, lista .txt)", "Videos and sequences (SER, AVI, BMP, PNG, TIFF, FITS, .txt list)",
     "Vidéos et séquences (SER, AVI, BMP, PNG, TIFF, FITS, liste .txt)", "Vídeos e sequências (SER, AVI, BMP, PNG, TIFF, FITS, lista .txt)"),
    ("Una imagen de una secuencia numerada (jup_0001.bmp…) abre toda la secuencia.",
     "One image of a numbered sequence (jup_0001.bmp…) opens the whole sequence.",
     "Une image d’une séquence numérotée (jup_0001.bmp…) ouvre toute la séquence.",
     "Uma imagem de uma sequência numerada (jup_0001.bmp…) abre toda a sequência."),
    ("Medición: %s", "Measurement: %s", "Mesure : %s", "Medição: %s"),
    ("Calidad medida en %d cuadros; el mejor es el %d. Intro apila.", "Quality measured in %d frames; the best is frame %d. Enter stacks.",
     "Qualité mesurée sur %d images ; la meilleure est la %d. Entrée empile.", "Qualidade medida em %d quadros; o melhor é o %d. Enter empilha."),
    ("Apilado: %s", "Stacking: %s", "Empilement : %s", "Empilhamento: %s"),
    ("Apilados %d cuadros en %.1f s. F guarda la ficha; Archivo → Exportar guarda FITS, TIFF o PNG.",
     "Stacked %d frames in %.1f s. F saves the card; File → Export saves FITS, TIFF or PNG.",
     "%d images empilées en %.1f s. F enregistre la fiche ; Fichier → Exporter enregistre en FITS, TIFF ou PNG.",
     "Empilhados %d quadros em %.1f s. F salva a ficha; Arquivo → Exportar salva FITS, TIFF ou PNG."),
    ("Cuadro %d descartado.", "Frame %d rejected.", "Image %d écartée.", "Quadro %d descartado."),
    ("Cuadro %d recuperado.", "Frame %d restored.", "Image %d récupérée.", "Quadro %d recuperado."),
    ("Sin cuadro de referencia elegido: se usa %s.", "No reference frame chosen: using %s.", "Pas d’image de référence choisie : on utilise %s.",
     "Sem quadro de referência escolhido: usa-se %s."),
    ("El cuadro %d es la referencia del alineado.", "Frame %d is the alignment reference.", "L’image %d est la référence de l’alignement.",
     "O quadro %d é a referência do alinhamento."),
    ("Primero hace falta un resultado.", "A result is needed first.", "Il faut d’abord un résultat.", "Primeiro é preciso um resultado."),
    ("No se encontró el disco del planeta.", "The planet's disc was not found.", "Le disque de la planète n’a pas été trouvé.", "O disco do planeta não foi encontrado."),
    ("Disco: %.1f × %.1f px (eje mayor a %.0f°)", "Disc: %.1f × %.1f px (major axis at %.0f°)", "Disque : %.1f × %.1f px (grand axe à %.0f°)",
     "Disco: %.1f × %.1f px (eixo maior a %.0f°)"),
    ("\nEscala medida: %.4f″/px\nFocal efectiva %.0f mm (barlow real ×%.2f)", "\nMeasured scale: %.4f″/px\nEffective focal length %.0f mm (actual Barlow ×%.2f)",
     "\nÉchelle mesurée : %.4f″/px\nFocale effective %.0f mm (Barlow réelle ×%.2f)", "\nEscala medida: %.4f″/px\nFocal efetiva %.0f mm (barlow real ×%.2f)"),
    ("\nPara la escala, poner el diámetro ecuatorial aparente del planeta.", "\nFor the scale, enter the planet's apparent equatorial diameter.",
     "\nPour l’échelle, saisir le diamètre équatorial apparent de la planète.", "\nPara a escala, informar o diâmetro equatorial aparente do planeta."),
    ("(sin instrumento)", "(no instrument)", "(sans instrument)", "(sem instrumento)"),
    ("(sin etiquetas)", "(no tags)", "(sans étiquettes)", "(sem etiquetas)"),
    ("%.5s UT", "%.5s UT", "%.5s TU", "%.5s TU"),
    ("<b>%s</b> · %s\n%s\n<small>%d de %d cuadros%s%s</small>", "<b>%s</b> · %s\n%s\n<small>%d of %d frames%s%s</small>",
     "<b>%s</b> · %s\n%s\n<small>%d images sur %d%s%s</small>", "<b>%s</b> · %s\n%s\n<small>%d de %d quadros%s%s</small>"),
    ("<b>Noche del %d %s %d</b>", "<b>Night of %d %s %d</b>", "<b>Nuit du %d %s %d</b>", "<b>Noite de %d %s %d</b>"),
    ("<b>Sin fecha</b>", "<b>No date</b>", "<b>Sans date</b>", "<b>Sem data</b>"),
    ("Ficha %s: %s", "Card %s: %s", "Fiche %s : %s", "Ficha %s: %s"),
    ("Ficha %s: %s, %s.", "Card %s: %s, %s.", "Fiche %s : %s, %s.", "Ficha %s: %s, %s."),
    ("No hay resultado para guardar.", "There is no result to save.", "Aucun résultat à enregistrer.", "Não há resultado para salvar."),
    ("Ficha %s actualizada.", "Card %s updated.", "Fiche %s mise à jour.", "Ficha %s atualizada."),
    ("Guardada la ficha %s.", "Saved card %s.", "Fiche %s enregistrée.", "Ficha %s salva."),
    ("No hay una ficha abierta.", "No card is open.", "Aucune fiche ouverte.", "Não há uma ficha aberta."),
    ("¿Borrar la ficha %s y su apilado?\n(El video original no se toca.)", "Delete card %s and its stack?\n(The original video is not touched.)",
     "Supprimer la fiche %s et son empilement ?\n(La vidéo originale n’est pas touchée.)", "Apagar a ficha %s e seu empilhamento?\n(O vídeo original não é tocado.)"),
    ("No hay resultado para exportar.", "There is no result to export.", "Aucun résultat à exporter.", "Não há resultado para exportar."),
    ("Exportar el resultado", "Export the result", "Exporter le résultat", "Exportar o resultado"),
    ("La extensión elige el formato: .tif (16 bits), .fits (32 bits flotante) o .png (8 bits, como se ve).",
     "The extension picks the format: .tif (16-bit), .fits (32-bit float) or .png (8-bit, as shown).",
     "L’extension choisit le format : .tif (16 bits), .fits (32 bits flottant) ou .png (8 bits, tel qu’affiché).",
     "A extensão escolhe o formato: .tif (16 bits), .fits (32 bits flutuante) ou .png (8 bits, como se vê)."),
    ("Exportado %s.", "Exported %s.", "%s exporté.", "Exportado %s."),
    ("_Procesar", "_Process", "_Traiter", "_Processar"),
    ("_Ficha", "_Card", "_Fiche", "_Ficha"),
    ("P_referencias", "P_references", "P_références", "P_referências"),
    ("_Abrir video…", "_Open video…", "_Ouvrir une vidéo…", "_Abrir vídeo…"),
    ("Video SER o AVI, o una secuencia de imágenes (Ctrl+O)", "SER or AVI video, or a sequence of images (Ctrl+O)",
     "Vidéo SER ou AVI, ou séquence d’images (Ctrl+O)", "Vídeo SER ou AVI, ou uma sequência de imagens (Ctrl+O)"),
    ("_Exportar el resultado…", "_Export the result…", "_Exporter le résultat…", "_Exportar o resultado…"),
    ("TIFF de 16 bits, FITS o PNG (Ctrl+E)", "16-bit TIFF, FITS or PNG (Ctrl+E)", "TIFF 16 bits, FITS ou PNG (Ctrl+E)", "TIFF de 16 bits, FITS ou PNG (Ctrl+E)"),
    ("_Medir la calidad", "_Measure the quality", "_Mesurer la qualité", "_Medir a qualidade"),
    ("Nitidez de todos los cuadros (A)", "Sharpness of every frame (A)", "Netteté de toutes les images (A)", "Nitidez de todos os quadros (A)"),
    ("A_pilar", "_Stack", "_Empiler", "_Empilhar"),
    ("Alinear y apilar los cuadros elegidos (Intro)", "Align and stack the chosen frames (Enter)", "Aligner et empiler les images retenues (Entrée)",
     "Alinhar e empilhar os quadros escolhidos (Enter)"),
    ("_Descartar el cuadro", "_Reject the frame", "É_carter l’image", "_Descartar o quadro"),
    ("Descartar o recuperar el cuadro actual (X)", "Reject or restore the current frame (X)", "Écarter ou récupérer l’image actuelle (X)",
     "Descartar ou recuperar o quadro atual (X)"),
    ("Cuadro de _referencia", "_Reference frame", "Image de _référence", "Quadro de _referência"),
    ("Usar el cuadro actual como referencia del alineado (R)", "Use the current frame as the alignment reference (R)",
     "Utiliser l’image actuelle comme référence d’alignement (R)", "Usar o quadro atual como referência do alinhamento (R)"),
    ("_Guardar como ficha", "_Save as a card", "_Enregistrer comme fiche", "_Salvar como ficha"),
    ("Guardar el resultado con su ficha (F)", "Save the result with its card (F)", "Enregistrer le résultat avec sa fiche (F)",
     "Salvar o resultado com sua ficha (F)"),
    ("_Borrar la ficha…", "_Delete the card…", "_Supprimer la fiche…", "_Apagar a ficha…"),
    ("Observador, tema, idioma", "Observer, theme, language", "Observateur, thème, langue", "Observador, tema, idioma"),
    ("_Acerca de Sculptor Planetographia", "_About Sculptor Planetographia", "À _propos de Sculptor Planetographia", "_Sobre o Sculptor Planetographia"),
    ("_Video", "_Video", "_Vidéo", "_Vídeo"),
    ("El video, cuadro a cuadro (1)", "The video, frame by frame (1)", "La vidéo, image par image (1)", "O vídeo, quadro a quadro (1)"),
    ("_Resultado", "_Result", "_Résultat", "_Resultado"),
    ("El apilado o la ficha abierta (2)", "The stack or the open card (2)", "L’empilement ou la fiche ouverte (2)", "O empilhamento ou a ficha aberta (2)"),
    ("Video", "Video", "Vidéo", "Vídeo"),
    ("Mosaico:", "Mosaic:", "Mosaïque :", "Mosaico:"),
    ("Pasar a color (debayer bilineal)", "Convert to colour (bilinear debayer)", "Passer en couleur (débayérisation bilinéaire)",
     "Passar para cor (debayer bilinear)"),
    ("Desde el cuadro:", "From frame:", "De l’image :", "Do quadro:"),
    ("Hasta el cuadro:", "To frame:", "À l’image :", "Até o quadro:"),
    ("Color y rango", "Colour and range", "Couleur et plage", "Cor e intervalo"),
    ("<small>Algunas cámaras graban mal el mosaico: si los colores salen cambiados, probar otro. Un video en blanco y negro de una cámara color muestra una trama fina: elegir su mosaico.</small>",
     "<small>Some cameras record the wrong mosaic: if the colours come out swapped, try another one. A black-and-white video from a colour camera shows a fine pattern: choose its mosaic.</small>",
     "<small>Certaines caméras enregistrent une mauvaise mosaïque : si les couleurs sont inversées, en essayer une autre. Une vidéo en noir et blanc d’une caméra couleur montre une trame fine : choisir sa mosaïque.</small>",
     "<small>Algumas câmeras gravam o mosaico errado: se as cores saem trocadas, experimentar outro. Um vídeo em preto e branco de uma câmera colorida mostra uma trama fina: escolher seu mosaico.</small>"),
    ("Gamma:", "Gamma:", "Gamma :", "Gama:"),
    ("Estirar el brillo de cada cuadro", "Stretch the brightness of each frame", "Étirer la luminosité de chaque image", "Esticar o brilho de cada quadro"),
    ("Presentación", "Display", "Affichage", "Apresentação"),
    ("Calidad", "Quality", "Qualité", "Qualidade"),
    ("Ventana (px, 0 auto):", "Window (px, 0 auto):", "Fenêtre (px, 0 auto) :", "Janela (px, 0 auto):"),
    ("Seguir al planeta en cada cuadro", "Follow the planet in each frame", "Suivre la planète dans chaque image", "Seguir o planeta em cada quadro"),
    ("Umbral del disco (%):", "Disc threshold (%):", "Seuil du disque (%) :", "Limiar do disco (%):"),
    ("Nitidez por:", "Sharpness by:", "Netteté par :", "Nitidez por:"),
    ("Suavizado contra ruido (σ px):", "Noise smoothing (σ px):", "Lissage contre le bruit (σ px) :", "Suavização contra ruído (σ px):"),
    ("Recorte y medida", "Crop and measurement", "Recadrage et mesure", "Recorte e medida"),
    ("<small>La ventana es el recorte alrededor del planeta que se mide y se apila (automática: 1,6 veces el disco). Sin seguir al planeta queda fija: Mayús+clic en el video pone su centro. Con video ruidoso, subir el suavizado para que la nota no premie el ruido.</small>",
     "<small>The window is the crop around the planet that is measured and stacked (automatic: 1.6 times the disc). Without following the planet it stays fixed: Shift+click on the video sets its centre. With a noisy video, raise the smoothing so the score does not reward the noise.</small>",
     "<small>La fenêtre est le recadrage autour de la planète qui est mesuré et empilé (automatique : 1,6 fois le disque). Sans suivre la planète, elle reste fixe : Maj+clic sur la vidéo place son centre. Avec une vidéo bruitée, augmenter le lissage pour que la note ne récompense pas le bruit.</small>",
     "<small>A janela é o recorte em volta do planeta que se mede e se empilha (automática: 1,6 vezes o disco). Sem seguir o planeta fica fixa: Shift+clique no vídeo põe seu centro. Com vídeo ruidoso, aumentar a suavização para que a nota não premie o ruído.</small>"),
    ("El cuadro actual", "The current frame", "L’image actuelle", "O quadro atual"),
    ("Apilado", "Stacking", "Empilement", "Empilhamento"),
    ("Mejores (%):", "Best (%):", "Meilleures (%) :", "Melhores (%):"),
    ("Mejores (cuadros):", "Best (frames):", "Meilleures (images) :", "Melhores (quadros):"),
    ("Y con calidad ≥ (%):", "And quality ≥ (%):", "Et qualité ≥ (%) :", "E com qualidade ≥ (%):"),
    ("Pesar por calidad", "Weight by quality", "Pondérer par la qualité", "Ponderar pela qualidade"),
    ("Cuadros que entran", "Frames that go in", "Images retenues", "Quadros que entram"),
    ("+ correlación de fase", "+ phase correlation", "+ corrélation de phase", "+ correlação de fase"),
    ("Alineado:", "Alignment:", "Alignement :", "Alinhamento:"),
    ("promedio de mejores", "mean of the best", "moyenne des meilleures", "média dos melhores"),
    ("Referencia:", "Reference:", "Référence :", "Referência:"),
    ("Cuántos promediar:", "How many to average:", "Combien moyenner :", "Quantos promediar:"),
    ("Alineado", "Alignment", "Alignement", "Alinhamento"),
    ("<small>El centroide alinea el disco entero; la correlación de fase afina con el detalle (bandas, manchas) hasta una fracción de píxel. Un cuadro elegido con R pasa a ser la referencia. El gráfico de abajo, en «deriva», muestra cuánto se movió el planeta.</small>",
     "<small>The centroid aligns the whole disc; phase correlation refines it on the detail (belts, spots) to a fraction of a pixel. A frame chosen with R becomes the reference. The graph below, in “drift”, shows how much the planet moved.</small>",
     "<small>Le centroïde aligne le disque entier ; la corrélation de phase affine sur le détail (bandes, taches) jusqu’à une fraction de pixel. Une image choisie avec R devient la référence. Le graphique du bas, en « dérive », montre de combien la planète a bougé.</small>",
     "<small>O centroide alinha o disco inteiro; a correlação de fase refina com o detalhe (faixas, manchas) até uma fração de pixel. Um quadro escolhido com R passa a ser a referência. O gráfico de baixo, em «deriva», mostra quanto o planeta se moveu.</small>"),
    ("Escala", "Scale", "Échelle", "Escala"),
    ("Píxel de la cámara (µm):", "Camera pixel (µm):", "Pixel de la caméra (µm) :", "Pixel da câmera (µm):"),
    ("Focal del telescopio (mm):", "Telescope focal length (mm):", "Focale du télescope (mm) :", "Focal do telescópio (mm):"),
    ("Barlow (×):", "Barlow (×):", "Barlow (×) :", "Barlow (×):"),
    ("Equipo", "Equipment", "Équipement", "Equipamento"),
    ("Diámetro del planeta (″):", "Planet diameter (″):", "Diamètre de la planète (″) :", "Diâmetro do planeta (″):"),
    ("Medir el disco en el resultado", "Measure the disc in the result", "Mesurer le disque dans le résultat", "Medir o disco no resultado"),
    ("Escala medida", "Measured scale", "Échelle mesurée", "Escala medida"),
    ("<small>Con el diámetro ecuatorial aparente del planeta en la fecha (de una efeméride), el disco medido da la escala real, la focal efectiva y cuánto aumenta de verdad la barlow.</small>",
     "<small>With the planet's apparent equatorial diameter on the date (from an ephemeris), the measured disc gives the actual scale, the effective focal length and how much the Barlow really magnifies.</small>",
     "<small>Avec le diamètre équatorial apparent de la planète à la date (d’après une éphéméride), le disque mesuré donne l’échelle réelle, la focale effective et le grossissement réel de la Barlow.</small>",
     "<small>Com o diâmetro equatorial aparente do planeta na data (de uma efeméride), o disco medido dá a escala real, a focal efetiva e quanto a barlow aumenta de verdade.</small>"),
    ("Ficha", "Card", "Fiche", "Ficha"),
    ("Planeta:", "Planet:", "Planète :", "Planeta:"),
    ("Fecha (UTC):", "Date (UTC):", "Date (UTC) :", "Data (UTC):"),
    ("Instrumento:", "Instrument:", "Instrument :", "Instrumento:"),
    ("Cámara:", "Camera:", "Caméra :", "Câmera:"),
    ("Filtro:", "Filter:", "Filtre :", "Filtro:"),
    ("Etiquetas:", "Tags:", "Étiquettes :", "Etiquetas:"),
    ("Separadas por comas: GRS, tránsito de Ío, buen seeing…", "Comma-separated: GRS, Io transit, good seeing…",
     "Séparées par des virgules : GTR, transit d’Io, bon seeing…", "Separadas por vírgulas: GMV, trânsito de Io, bom seeing…"),
    ("Datos", "Details", "Données", "Dados"),
    ("Notas", "Notes", "Notes", "Notas"),
    ("Guardar la ficha (F)", "Save the card (F)", "Enregistrer la fiche (F)", "Salvar a ficha (F)"),
    ("Abrir", "Open", "Ouvrir", "Abrir"),
    ("Exportar", "Export", "Exporter", "Exportar"),
    ("Medir", "Measure", "Mesurer", "Medir"),
    ("Apilar", "Stack", "Empiler", "Empilhar"),
    ("Descartar", "Reject", "Écarter", "Descartar"),
    ("Referencia", "Reference", "Référence", "Referência"),
    ("Noche", "Night", "Nuit", "Noite"),
    ("Resultado", "Result", "Résultat", "Resultado"),
    ("Agrupar:", "Group:", "Grouper :", "Agrupar:"),
    ("por noche", "by night", "par nuit", "por noite"),
    ("por planeta", "by planet", "par planète", "por planeta"),
    ("por instrumento", "by instrument", "par instrument", "por instrumento"),
    ("por etiqueta", "by tag", "par étiquette", "por etiqueta"),
    ("Filtrar por planeta, instrumento, etiqueta o notas", "Filter by planet, instrument, tag or notes",
     "Filtrer par planète, instrument, étiquette ou notes", "Filtrar por planeta, instrumento, etiqueta ou notas"),
    ("Fichas", "Cards", "Fiches", "Fichas"),
    ("cuadro · calidad", "frame · quality", "image · qualité", "quadro · qualidade"),
    ("Cuadros", "Frames", "Images", "Quadros"),
    ("Reproducir o pausar (Espacio)", "Play or pause (Space)", "Lire ou mettre en pause (Espace)", "Reproduzir ou pausar (Espaço)"),
    ("calidad por cuadro", "quality per frame", "qualité par image", "qualidade por quadro"),
    ("calidad ordenada", "sorted quality", "qualité triée", "qualidade ordenada"),
    ("deriva del planeta", "planet drift", "dérive de la planète", "deriva do planeta"),
    ("Cancelar (Esc)", "Cancel (Esc)", "Annuler (Échap)", "Cancelar (Esc)"),
    ("Leyendo las preferencias…", "Reading the preferences…", "Lecture des préférences…", "Lendo as preferências…"),
    ("Armando la ventana…", "Building the window…", "Construction de la fenêtre…", "Montando a janela…"),
    ("Leyendo las fichas de los apilados…", "Reading the stack cards…", "Lecture des fiches des empilements…", "Lendo as fichas dos empilhamentos…"),
    ("Planetographia %s — F1 muestra las teclas", "Planetographia %s — F1 shows the keys", "Planetographia %s — F1 affiche les touches",
     "Planetographia %s — F1 mostra as teclas"),
    ("Uso:\n"
     "  planetographia [VIDEO]                 la ventana (y abre el video)\n"
     "  planetographia --info VIDEO            qué es el video\n"
     "  planetographia --stack VIDEO [opciones] apilar sin ventana\n"
     "  planetographia --cards                 lista de las fichas guardadas\n"
     "\nOpciones de --stack:\n"
     "  --keep P          quedarse con el P %% de los mejores cuadros (25)\n"
     "  --frames N        o con los N mejores\n"
     "  --roi N           lado de la ventana en px (automático)\n"
     "  --quality Q       laplace, gradient o brenner\n"
     "  --align A         centroid o phase (centroide + correlación de fase)\n"
     "  --ref R           best, mean (promedio de los 10 mejores) o el número de un cuadro\n"
     "  --cfa M           mosaico: mono, RGGB, GRBG, GBRG, BGGR\n"
     "  --no-weight       sin pesar por calidad\n"
     "  --first N, --last N   solo esos cuadros (en el orden del video)\n"
     "  -o ARCHIVO.fits   el apilado en FITS de 32 bits\n"
     "  --tiff ARCHIVO    TIFF de 16 bits\n"
     "  --png ARCHIVO     PNG de 8 bits\n"
     "  --card PLANETA    guardar también como ficha (Júpiter, Saturno, Marte…)\n"
     "  --tags \"a, b\"     etiquetas de la ficha\n"
     "  --data DIR        carpeta de las fichas\n",
     "Usage:\n"
     "  planetographia [VIDEO]                 the window (and opens the video)\n"
     "  planetographia --info VIDEO            what the video is\n"
     "  planetographia --stack VIDEO [options] stack without a window\n"
     "  planetographia --cards                 list of the saved cards\n"
     "\n--stack options:\n"
     "  --keep P          keep the best P %% of the frames (25)\n"
     "  --frames N        or the best N\n"
     "  --roi N           side of the window in px (automatic)\n"
     "  --quality Q       laplace, gradient or brenner\n"
     "  --align A         centroid or phase (centroid + phase correlation)\n"
     "  --ref R           best, mean (mean of the 10 best) or a frame number\n"
     "  --cfa M           mosaic: mono, RGGB, GRBG, GBRG, BGGR\n"
     "  --no-weight       do not weight by quality\n"
     "  --first N, --last N   only those frames (in video order)\n"
     "  -o FILE.fits      the stack as a 32-bit FITS\n"
     "  --tiff FILE       16-bit TIFF\n"
     "  --png FILE        8-bit PNG\n"
     "  --card PLANET     also save as a card (Júpiter, Saturno, Marte…)\n"
     "  --tags \"a, b\"     tags of the card\n"
     "  --data DIR        folder of the cards\n",
     "Usage :\n"
     "  planetographia [VIDÉO]                 la fenêtre (et ouvre la vidéo)\n"
     "  planetographia --info VIDÉO            ce qu’est la vidéo\n"
     "  planetographia --stack VIDÉO [options] empiler sans fenêtre\n"
     "  planetographia --cards                 liste des fiches enregistrées\n"
     "\nOptions de --stack :\n"
     "  --keep P          garder les P %% meilleures images (25)\n"
     "  --frames N        ou les N meilleures\n"
     "  --roi N           côté de la fenêtre en px (automatique)\n"
     "  --quality Q       laplace, gradient ou brenner\n"
     "  --align A         centroid ou phase (centroïde + corrélation de phase)\n"
     "  --ref R           best, mean (moyenne des 10 meilleures) ou le numéro d’une image\n"
     "  --cfa M           mosaïque : mono, RGGB, GRBG, GBRG, BGGR\n"
     "  --no-weight       sans pondérer par la qualité\n"
     "  --first N, --last N   seulement ces images (dans l’ordre de la vidéo)\n"
     "  -o FICHIER.fits   l’empilement en FITS 32 bits\n"
     "  --tiff FICHIER    TIFF 16 bits\n"
     "  --png FICHIER     PNG 8 bits\n"
     "  --card PLANÈTE    enregistrer aussi comme fiche (Júpiter, Saturno, Marte…)\n"
     "  --tags \"a, b\"     étiquettes de la fiche\n"
     "  --data DOSSIER    dossier des fiches\n",
     "Uso:\n"
     "  planetographia [VÍDEO]                 a janela (e abre o vídeo)\n"
     "  planetographia --info VÍDEO            o que é o vídeo\n"
     "  planetographia --stack VÍDEO [opções]  empilhar sem janela\n"
     "  planetographia --cards                 lista das fichas salvas\n"
     "\nOpções de --stack:\n"
     "  --keep P          ficar com os P %% melhores quadros (25)\n"
     "  --frames N        ou com os N melhores\n"
     "  --roi N           lado da janela em px (automático)\n"
     "  --quality Q       laplace, gradient ou brenner\n"
     "  --align A         centroid ou phase (centroide + correlação de fase)\n"
     "  --ref R           best, mean (média dos 10 melhores) ou o número de um quadro\n"
     "  --cfa M           mosaico: mono, RGGB, GRBG, GBRG, BGGR\n"
     "  --no-weight       sem ponderar pela qualidade\n"
     "  --first N, --last N   só esses quadros (na ordem do vídeo)\n"
     "  -o ARQUIVO.fits   o empilhamento em FITS de 32 bits\n"
     "  --tiff ARQUIVO    TIFF de 16 bits\n"
     "  --png ARQUIVO     PNG de 8 bits\n"
     "  --card PLANETA    salvar também como ficha (Júpiter, Saturno, Marte…)\n"
     "  --tags \"a, b\"     etiquetas da ficha\n"
     "  --data PASTA      pasta das fichas\n"),
    ("%.2f cuadros por segundo, %.1f s\n", "%.2f frames per second, %.1f s\n", "%.2f images par seconde, %.1f s\n", "%.2f quadros por segundo, %.1f s\n"),
    ("inicio: %s UTC\n", "start: %s UTC\n", "début : %s UTC\n", "início: %s UTC\n"),
    ("observador: %s\n", "observer: %s\n", "observateur : %s\n", "observador: %s\n"),
    ("cámara: %s\n", "camera: %s\n", "caméra : %s\n", "câmera: %s\n"),
    ("telescopio: %s\n", "telescope: %s\n", "télescope : %s\n", "telescópio: %s\n"),
    ("%d cuadros, %d sin planeta, %d en el borde; se apilan %d (ventana de %d px)\n",
     "%d frames, %d with no planet, %d at the edge; stacking %d (%d px window)\n",
     "%d images, %d sans planète, %d au bord ; %d empilées (fenêtre de %d px)\n",
     "%d quadros, %d sem planeta, %d na borda; empilham-se %d (janela de %d px)\n"),
    ("ficha %s\n", "card %s\n", "fiche %s\n", "ficha %s\n"),
    ("(sin -o, --tiff, --png ni --card: no se guardó nada)\n", "(no -o, --tiff, --png or --card: nothing was saved)\n",
     "(ni -o, ni --tiff, ni --png, ni --card : rien n’a été enregistré)\n", "(sem -o, --tiff, --png nem --card: nada foi salvo)\n"),
    ("Observador:", "Observer:", "Observateur :", "Observador:"),
    ("<small>Las fichas de los apilados están en\n%s/stacks\nEl idioma es el mismo para todas las apps de Sculptor Astro Soft.</small>",
     "<small>The stack cards are in\n%s/stacks\nThe language is the same for all the Sculptor Astro Soft apps.</small>",
     "<small>Les fiches des empilements sont dans\n%s/stacks\nLa langue est la même pour toutes les applications de Sculptor Astro Soft.</small>",
     "<small>As fichas dos empilhamentos estão em\n%s/stacks\nO idioma é o mesmo para todos os apps da Sculptor Astro Soft.</small>"),
    ("abrir un video (SER, AVI) o una secuencia de imágenes", "open a video (SER, AVI) or a sequence of images",
     "ouvrir une vidéo (SER, AVI) ou une séquence d’images", "abrir um vídeo (SER, AVI) ou uma sequência de imagens"),
    ("vista Video / Resultado", "Video / Result view", "vue Vidéo / Résultat", "vista Vídeo / Resultado"),
    ("Espacio", "Space", "Espace", "Espaço"),
    ("reproducir o pausar el video", "play or pause the video", "lire ou mettre en pause la vidéo", "reproduzir ou pausar o vídeo"),
    ("← / →", "← / →", "← / →", "← / →"),
    ("cuadro anterior / siguiente", "previous / next frame", "image précédente / suivante", "quadro anterior / seguinte"),
    ("RePág / AvPág", "PgUp / PgDn", "PgPréc / PgSuiv", "PgUp / PgDn"),
    ("50 cuadros atrás / adelante", "50 frames back / forward", "50 images en arrière / en avant", "50 quadros para trás / para frente"),
    ("Inicio / Fin", "Home / End", "Début / Fin", "Home / End"),
    ("primer / último cuadro", "first / last frame", "première / dernière image", "primeiro / último quadro"),
    ("ir al mejor cuadro", "go to the best frame", "aller à la meilleure image", "ir ao melhor quadro"),
    ("medir la calidad de todos los cuadros", "measure the quality of every frame", "mesurer la qualité de toutes les images",
     "medir a qualidade de todos os quadros"),
    ("descartar o recuperar el cuadro actual", "reject or restore the current frame", "écarter ou récupérer l’image actuelle",
     "descartar ou recuperar o quadro atual"),
    ("usar el cuadro actual como referencia", "use the current frame as the reference", "utiliser l’image actuelle comme référence",
     "usar o quadro atual como referência"),
    ("Intro", "Enter", "Entrée", "Enter"),
    ("apilar", "stack", "empiler", "empilhar"),
    ("gráfico: calidad, calidad ordenada, deriva", "graph: quality, sorted quality, drift", "graphique : qualité, qualité triée, dérive",
     "gráfico: qualidade, qualidade ordenada, deriva"),
    ("guardar el resultado como ficha", "save the result as a card", "enregistrer le résultat comme fiche", "salvar o resultado como ficha"),
    ("clic en el gráfico", "click on the graph", "clic sur le graphique", "clique no gráfico"),
    ("ir a ese cuadro", "go to that frame", "aller à cette image", "ir a esse quadro"),
    ("cancelar lo que se está calculando, o salir de la pantalla completa", "cancel the calculation, or leave full screen",
     "annuler le calcul en cours, ou quitter le plein écran", "cancelar o que está sendo calculado, ou sair da tela cheia"),
    ("Sculptor Planetographia %s\nPlanetary video stacking, wavelet sharpening and colour processing\n\n"
     "Apilado de videos planetarios: calidad de cada cuadro, descarte de los malos, alineado, apilado y fichas de los resultados.\n\n"
     "Sculptor Astro Soft · suite Sculptor Observatorium · software libre, GPL v3 o posterior.\nNúcleo FITS y FFT de Photometria.",
     "Sculptor Planetographia %s\nPlanetary video stacking, wavelet sharpening and colour processing\n\n"
     "Stacking of planetary videos: quality of each frame, rejection of the bad ones, alignment, stacking and cards for the results.\n\n"
     "Sculptor Astro Soft · Sculptor Observatorium suite · free software, GPL v3 or later.\nFITS and FFT core from Photometria.",
     "Sculptor Planetographia %s\nPlanetary video stacking, wavelet sharpening and colour processing\n\n"
     "Empilement de vidéos planétaires : qualité de chaque image, rejet des mauvaises, alignement, empilement et fiches des résultats.\n\n"
     "Sculptor Astro Soft · suite Sculptor Observatorium · logiciel libre, GPL v3 ou ultérieure.\nNoyau FITS et FFT de Photometria.",
     "Sculptor Planetographia %s\nPlanetary video stacking, wavelet sharpening and colour processing\n\n"
     "Empilhamento de vídeos planetários: qualidade de cada quadro, descarte dos ruins, alinhamento, empilhamento e fichas dos resultados.\n\n"
     "Sculptor Astro Soft · suíte Sculptor Observatorium · software livre, GPL v3 ou posterior.\nNúcleo FITS e FFT do Photometria."),
    ("no se pudo leer %s: %s", "could not read %s: %s", "impossible de lire %s : %s", "não foi possível ler %s: %s"),
    ("no se pudo guardar %s: %s", "could not save %s: %s", "impossible d’enregistrer %s : %s", "não foi possível salvar %s: %s"),
]

T += [
    ("apilado sin realce (D vuelve al realce)", "stack without enhancement (D goes back)", "empilement sans renforcement (D pour revenir)", "empilhamento sem realce (D volta ao realce)"),
    ("Primero hace falta un apilado.", "A stack is needed first.", "Il faut d’abord un empilement.", "Primeiro é preciso um empilhamento."),
    ("<b>Sugerencia</b> (H la aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n", "<b>Suggestion</b> (H applies it): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n",
     "<b>Suggestion</b> (H l’applique) : %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n", "<b>Sugestão</b> (H a aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n"),
    ("Señal/ruido por capa: %.0f · %.0f · %.0f · %.0f · %.0f · %.0f%s\n", "Signal/noise per layer: %.0f · %.0f · %.0f · %.0f · %.0f · %.0f%s\n",
     "Signal/bruit par couche : %.0f · %.0f · %.0f · %.0f · %.0f · %.0f%s\n", "Sinal/ruído por camada: %.0f · %.0f · %.0f · %.0f · %.0f · %.0f%s\n"),
    (" (estimado)", " (estimated)", " (estimé)", " (estimado)"),
    ("<small>La capa 1 es casi todo ruido: subirla da grano. Conviene apilar más cuadros, o quitar ruido en la capa 1 y realzar desde la 2.</small>\n",
     "<small>Layer 1 is almost all noise: raising it gives grain. Better stack more frames, or denoise layer 1 and sharpen from layer 2.</small>\n",
     "<small>La couche 1 n’est presque que du bruit : la monter donne du grain. Mieux vaut empiler plus d’images, ou débruiter la couche 1 et renforcer à partir de la 2.</small>\n",
     "<small>A camada 1 é quase só ruído: subi-la dá grão. Convém empilhar mais quadros, ou tirar ruído da camada 1 e realçar a partir da 2.</small>\n"),
    ("<small>Las capas 1 a 3 tienen el detalle fino (bandas, divisiones): ahí se realza. Las grandes (4 a 6) casi no se tocan: hacen halos y anillos alrededor del planeta.</small>\n",
     "<small>Layers 1 to 3 hold the fine detail (belts, divisions): that is where to sharpen. The large ones (4 to 6) are barely touched: they make halos and rings around the planet.</small>\n",
     "<small>Les couches 1 à 3 portent le détail fin (bandes, divisions) : c’est là qu’on renforce. Les grandes (4 à 6) se touchent à peine : elles font des halos et des anneaux autour de la planète.</small>\n",
     "<small>As camadas 1 a 3 têm o detalhe fino (faixas, divisões): é ali que se realça. As grandes (4 a 6) quase não se tocam: fazem halos e anéis em volta do planeta.</small>\n"),
    ("bien", "fine", "bien", "bem"),
    ("cuidado", "careful", "attention", "cuidado"),
    ("se está arruinando", "it is getting ruined", "elle est en train de s’abîmer", "está se estragando"),
    ("<span foreground='%s'>●</span> <b>%s</b>\ngrano %.2f %% · borde %+.0f %% · halo %.1f %% · quemado %.1f %%",
     "<span foreground='%s'>●</span> <b>%s</b>\ngrain %.2f %% · edge %+.0f %% · halo %.1f %% · burnt %.1f %%",
     "<span foreground='%s'>●</span> <b>%s</b>\ngrain %.2f %% · bord %+.0f %% · halo %.1f %% · brûlé %.1f %%",
     "<span foreground='%s'>●</span> <b>%s</b>\ngrão %.2f %% · borda %+.0f %% · halo %.1f %% · estourado %.1f %%"),
    ("\n<small>· El grano se nota: bajar las capas 1 y 2 o subir «quitar ruido».</small>", "\n<small>· The grain shows: lower layers 1 and 2 or raise “noise”.</small>",
     "\n<small>· Le grain se voit : baisser les couches 1 et 2 ou monter « bruit ».</small>", "\n<small>· O grão aparece: baixar as camadas 1 e 2 ou subir «ruído».</small>"),
    ("\n<small>· El borde del planeta queda más brillante que el interior: bajar las capas 3 y 4.</small>",
     "\n<small>· The planet's edge is brighter than its inside: lower layers 3 and 4.</small>",
     "\n<small>· Le bord de la planète est plus brillant que l’intérieur : baisser les couches 3 et 4.</small>",
     "\n<small>· A borda do planeta fica mais brilhante que o interior: baixar as camadas 3 e 4.</small>"),
    ("\n<small>· Hay un halo oscuro alrededor: bajar las capas grandes.</small>", "\n<small>· There is a dark halo around it: lower the large layers.</small>",
     "\n<small>· Il y a un halo sombre autour : baisser les grandes couches.</small>", "\n<small>· Há um halo escuro em volta: baixar as camadas grandes.</small>"),
    ("\n<small>· Parte del planeta queda quemada: subir el blanco en Ajustes.</small>", "\n<small>· Part of the planet is burnt out: raise the white in Adjust.</small>",
     "\n<small>· Une partie de la planète est brûlée : monter le blanc dans Réglages.</small>", "\n<small>· Parte do planeta fica estourada: subir o branco em Ajustes.</small>"),
    ("Wavelets sugeridas según el ruido del apilado. Mirar el resultado con D (antes y después).",
     "Wavelets suggested from the noise of the stack. Check the result with D (before and after).",
     "Ondelettes suggérées d’après le bruit de l’empilement. Vérifier le résultat avec D (avant et après).",
     "Wavelets sugeridas segundo o ruído do empilhamento. Conferir o resultado com D (antes e depois)."),
    ("R corrido %+.2f %+.2f px y B %+.2f %+.2f px respecto de G.", "R shifted %+.2f %+.2f px and B %+.2f %+.2f px from G.",
     "R décalé de %+.2f %+.2f px et B de %+.2f %+.2f px par rapport à G.", "R deslocado %+.2f %+.2f px e B %+.2f %+.2f px em relação a G."),
    ("La extensión elige el formato: .tif (16 bits) y .png (8 bits) guardan la imagen con el realce; .fits (32 bits flotante), el apilado.",
     "The extension picks the format: .tif (16-bit) and .png (8-bit) save the enhanced image; .fits (32-bit float), the stack.",
     "L’extension choisit le format : .tif (16 bits) et .png (8 bits) enregistrent l’image renforcée ; .fits (32 bits flottant), l’empilement.",
     "A extensão escolhe o formato: .tif (16 bits) e .png (8 bits) salvam a imagem com realce; .fits (32 bits flutuante), o empilhamento."),
    ("Wavelets", "Wavelets", "Ondelettes", "Wavelets"),
    ("<small>capa</small>", "<small>layer</small>", "<small>couche</small>", "<small>camada</small>"),
    ("<small>realce</small>", "<small>boost</small>", "<small>renfort</small>", "<small>realce</small>"),
    ("<small>ruido</small>", "<small>noise</small>", "<small>bruit</small>", "<small>ruído</small>"),
    ("Quitar ruido de la capa: umbral en desviaciones del ruido (0 nada, 1 suave, 2 fuerte)", "Denoise the layer: threshold in noise deviations (0 none, 1 mild, 2 strong)",
     "Débruiter la couche : seuil en écarts du bruit (0 rien, 1 doux, 2 fort)", "Tirar ruído da camada: limiar em desvios do ruído (0 nada, 1 suave, 2 forte)"),
    ("Capas (1 la más fina)", "Layers (1 the finest)", "Couches (1 la plus fine)", "Camadas (1 a mais fina)"),
    ("Realzar solo el brillo", "Sharpen brightness only", "Renforcer la luminosité seule", "Realçar só o brilho"),
    ("Las wavelets van sobre la luminancia: no levantan el ruido de color", "The wavelets work on luminance: they do not raise colour noise",
     "Les ondelettes agissent sur la luminance : elles ne font pas monter le bruit de couleur", "As wavelets atuam na luminância: não levantam o ruído de cor"),
    ("Sugerir (H)", "Suggest (H)", "Suggérer (H)", "Sugerir (H)"),
    ("En cero", "All zero", "À zéro", "Em zero"),
    ("Cómo viene", "How it looks", "Où on en est", "Como está"),
    ("Pista", "Hint", "Conseil", "Dica"),
    ("<small>Cada capa es el detalle de un tamaño: la 1 de un píxel, la 2 de dos, la 3 de cuatro… El realce multiplica ese detalle por 1 + el valor. Ir de a poco y comparar con D (antes y después). El punto de cada capa se pone amarillo o rojo cuando empieza a levantar grano o halos.</small>",
     "<small>Each layer is the detail of one size: layer 1 of one pixel, layer 2 of two, layer 3 of four… The boost multiplies that detail by 1 + the value. Go slowly and compare with D (before and after). The dot of each layer turns yellow or red when it starts raising grain or halos.</small>",
     "<small>Chaque couche est le détail d’une taille : la 1 d’un pixel, la 2 de deux, la 3 de quatre… Le renfort multiplie ce détail par 1 + la valeur. Aller doucement et comparer avec D (avant et après). Le point de chaque couche passe au jaune ou au rouge quand elle commence à faire monter le grain ou des halos.</small>",
     "<small>Cada camada é o detalhe de um tamanho: a 1 de um pixel, a 2 de dois, a 3 de quatro… O realce multiplica esse detalhe por 1 + o valor. Ir aos poucos e comparar com D (antes e depois). O ponto de cada camada fica amarelo ou vermelho quando começa a levantar grão ou halos.</small>"),
    ("Color", "Colour", "Couleur", "Cor"),
    ("R (x, y):", "R (x, y):", "R (x, y) :", "R (x, y):"),
    ("B (x, y):", "B (x, y):", "B (x, y) :", "B (x, y):"),
    ("Alinear R y B con G", "Align R and B with G", "Aligner R et B sur G", "Alinhar R e B com G"),
    ("Corrimiento de los canales (px)", "Channel shift (px)", "Décalage des canaux (px)", "Deslocamento dos canais (px)"),
    ("<small>La atmósfera separa los colores: cerca del horizonte el planeta tiene un borde azul de un lado y rojo del otro. Alinear los canales lo corrige, a fracciones de píxel.</small>",
     "<small>The atmosphere splits the colours: near the horizon the planet has a blue edge on one side and a red one on the other. Aligning the channels corrects it, to fractions of a pixel.</small>",
     "<small>L’atmosphère sépare les couleurs : près de l’horizon la planète a un bord bleu d’un côté et rouge de l’autre. Aligner les canaux le corrige, à une fraction de pixel près.</small>",
     "<small>A atmosfera separa as cores: perto do horizonte o planeta tem uma borda azul de um lado e vermelha do outro. Alinhar os canais corrige isso, a frações de pixel.</small>"),
    ("Rojo (×):", "Red (×):", "Rouge (×) :", "Vermelho (×):"),
    ("Verde (×):", "Green (×):", "Vert (×) :", "Verde (×):"),
    ("Azul (×):", "Blue (×):", "Bleu (×) :", "Azul (×):"),
    ("Saturación (×):", "Saturation (×):", "Saturation (×) :", "Saturação (×):"),
    ("Planeta neutro", "Neutral planet", "Planète neutre", "Planeta neutro"),
    ("Ganancias para que el planeta salga gris en promedio", "Gains that make the planet grey on average", "Gains pour que la planète soit grise en moyenne",
     "Ganhos para que o planeta saia cinza em média"),
    ("Como la cámara", "As the camera", "Comme la caméra", "Como a câmera"),
    ("Balance de blancos", "White balance", "Balance des blancs", "Balanço de branco"),
    ("Ajustes", "Adjust", "Réglages", "Ajustes"),
    ("Histograma", "Histogram", "Histogramme", "Histograma"),
    ("Negro (%):", "Black (%):", "Noir (%) :", "Preto (%):"),
    ("Blanco (%):", "White (%):", "Blanc (%) :", "Branco (%):"),
    ("Brillo (%):", "Brightness (%):", "Luminosité (%) :", "Brilho (%):"),
    ("Contraste (×):", "Contrast (×):", "Contraste (×) :", "Contraste (×):"),
    ("Automático (L)", "Automatic (L)", "Automatique (L)", "Automático (L)"),
    ("Sin ajustes", "No adjustments", "Sans réglages", "Sem ajustes"),
    ("Niveles", "Levels", "Niveaux", "Níveis"),
    ("Girar (°):", "Rotate (°):", "Tourner (°) :", "Girar (°):"),
    ("Espejo ↔", "Mirror ↔", "Miroir ↔", "Espelho ↔"),
    ("Espejo ↕", "Mirror ↕", "Miroir ↕", "Espelho ↕"),
    ("Orientación", "Orientation", "Orientation", "Orientação"),
    ("<small>Los niveles se aplican después de las wavelets: el negro y el blanco son porcentajes del apilado normalizado (lo más brillante = 100). Las marcas naranjas del histograma los muestran.</small>",
     "<small>Levels are applied after the wavelets: black and white are percentages of the normalised stack (the brightest = 100). The orange marks on the histogram show them.</small>",
     "<small>Les niveaux s’appliquent après les ondelettes : le noir et le blanc sont des pourcentages de l’empilement normalisé (le plus brillant = 100). Les repères orange de l’histogramme les montrent.</small>",
     "<small>Os níveis se aplicam depois das wavelets: o preto e o branco são porcentagens do empilhamento normalizado (o mais brilhante = 100). As marcas laranja do histograma os mostram.</small>"),
    ("planetographia: receta con algo que no se entiende: %s\n", "planetographia: recipe with something not understood: %s\n",
     "planetographia : recette avec quelque chose d’incompréhensible : %s\n", "planetographia: receita com algo que não se entende: %s\n"),
    ("Wavelets — brillo del planeta %.3f%s\n", "Wavelets — planet brightness %.3f%s\n", "Ondelettes — luminosité de la planète %.3f%s\n", "Wavelets — brilho do planeta %.3f%s\n"),
    (" (ruido estimado, sin medio apilado)", " (estimated noise, no half stack)", " (bruit estimé, sans demi-empilement)", " (ruído estimado, sem meio empilhamento)"),
    ("capa  detalle    ruido    S/R   sugerida  quitar ruido   actual  grano\n", "layer  detail     noise    S/N   suggested  denoise       now     grain\n",
     "couche détail     bruit    S/B   suggérée   débruitage    actuelle grain\n", "camada detalhe   ruído    S/R   sugerida   tirar ruído   atual   grão\n"),
    ("grano total %.2f %% · quemado %.2f %% · halo %.1f %% · borde %+.1f %% · %s\n", "total grain %.2f %% · burnt %.2f %% · halo %.1f %% · edge %+.1f %% · %s\n",
     "grain total %.2f %% · brûlé %.2f %% · halo %.1f %% · bord %+.1f %% · %s\n", "grão total %.2f %% · estourado %.2f %% · halo %.1f %% · borda %+.1f %% · %s\n"),
    ("receta: %s\n", "recipe: %s\n", "recette : %s\n", "receita: %s\n"),
    ("(sin --png ni --tiff: no se guardó nada)\n", "(no --png or --tiff: nothing was saved)\n", "(ni --png ni --tiff : rien n’a été enregistré)\n",
     "(sem --png nem --tiff: nada foi salvo)\n"),
    ("aplicar las wavelets sugeridas", "apply the suggested wavelets", "appliquer les ondelettes suggérées", "aplicar as wavelets sugeridas"),
    ("el resultado antes y después del realce", "the result before and after enhancement", "le résultat avant et après le renforcement",
     "o resultado antes e depois do realce"),
    ("niveles automáticos", "automatic levels", "niveaux automatiques", "níveis automáticos"),
    ("\nRealce (con --stack, o con --enhance APILADO.fits|.tif):\n"
     "  --recipe \"wl=3,1.8,0.6,0.3,0,0;gamma=0.8\"   la receta (ver docs/DISENO.md)\n"
     "  --auto-rgb        alinear R y B contra G\n"
     "  --auto-wb         balance de blancos sobre el planeta\n"
     "  --auto-levels     negro en el fondo, blanco en el planeta\n"
     "  --auto-wavelets   las wavelets que sugiere la pista (medidas con el ruido del apilado)\n"
     "  --hint            mostrar la pista de las wavelets y cómo queda la receta\n"
     "  --noise ARCHIVO   con --stack, guardar el ruido (medio apilado); con --enhance, leerlo\n"
     "  --auto            alinear R y B, wavelets sugeridas y niveles\n"
     "  --aperture MM, --focal MM, --pixel UM   el telescopio (si no, el de Preferencias)\n"
     "  Con receta, --png y --tiff guardan la imagen final; -o sigue guardando el apilado.\n",
     "\nEnhancement (with --stack, or with --enhance STACK.fits|.tif):\n"
     "  --recipe \"wl=3,1.8,0.6,0.3,0,0;gamma=0.8\"   the recipe (see docs/DISENO.md)\n"
     "  --auto-rgb        align R and B to G\n"
     "  --auto-wb         white balance on the planet\n"
     "  --auto-levels     black on the sky, white on the planet\n"
     "  --auto-wavelets   the wavelets the hint suggests (measured with the stack's noise)\n"
     "  --hint            show the wavelet hint and how the recipe looks\n"
     "  --noise FILE      with --stack, save the noise (half stack); with --enhance, read it\n"
     "  --auto            align R and B, suggested wavelets and levels\n"
     "  --aperture MM, --focal MM, --pixel UM   the telescope (otherwise the one in Preferences)\n"
     "  With a recipe, --png and --tiff save the final image; -o still saves the stack.\n",
     "\nRenforcement (avec --stack, ou avec --enhance EMPILEMENT.fits|.tif) :\n"
     "  --recipe \"wl=3,1.8,0.6,0.3,0,0;gamma=0.8\"   la recette (voir docs/DISENO.md)\n"
     "  --auto-rgb        aligner R et B sur G\n"
     "  --auto-wb         balance des blancs sur la planète\n"
     "  --auto-levels     noir sur le fond, blanc sur la planète\n"
     "  --auto-wavelets   les ondelettes suggérées (mesurées avec le bruit de l’empilement)\n"
     "  --hint            afficher le conseil des ondelettes et l’état de la recette\n"
     "  --noise FICHIER   avec --stack, enregistrer le bruit (demi-empilement) ; avec --enhance, le lire\n"
     "  --auto            aligner R et B, ondelettes suggérées et niveaux\n"
     "  --aperture MM, --focal MM, --pixel UM   le télescope (sinon celui des Préférences)\n"
     "  Avec une recette, --png et --tiff enregistrent l’image finale ; -o enregistre toujours l’empilement.\n",
     "\nRealce (com --stack, ou com --enhance EMPILHAMENTO.fits|.tif):\n"
     "  --recipe \"wl=3,1.8,0.6,0.3,0,0;gamma=0.8\"   a receita (ver docs/DISENO.md)\n"
     "  --auto-rgb        alinhar R e B com G\n"
     "  --auto-wb         balanço de branco sobre o planeta\n"
     "  --auto-levels     preto no fundo, branco no planeta\n"
     "  --auto-wavelets   as wavelets que a dica sugere (medidas com o ruído do empilhamento)\n"
     "  --hint            mostrar a dica das wavelets e como está a receita\n"
     "  --noise ARQUIVO   com --stack, salvar o ruído (meio empilhamento); com --enhance, lê-lo\n"
     "  --auto            alinhar R e B, wavelets sugeridas e níveis\n"
     "  --aperture MM, --focal MM, --pixel UM   o telescópio (senão o das Preferências)\n"
     "  Com receita, --png e --tiff salvam a imagem final; -o continua salvando o empilhamento.\n"),
]

T += [
    ("Abertura del telescopio (mm):", "Telescope aperture (mm):", "Ouverture du télescope (mm) :", "Abertura do telescópio (mm):"),
    ("<b>Telescopio</b>: el detalle más fino posible mide %.1f px (%.2f″). ", "<b>Telescope</b>: the finest possible detail is %.1f px (%.2f″). ",
     "<b>Télescope</b> : le détail le plus fin possible mesure %.1f px (%.2f″). ", "<b>Telescópio</b>: o detalhe mais fino possível mede %.1f px (%.2f″). "),
    ("La capa 1 está más allá: es solo ruido, no se realza (se le quita ruido). ", "Layer 1 lies beyond it: it is only noise, it is not boosted (it is denoised). ",
     "La couche 1 est au-delà : ce n’est que du bruit, on ne la renforce pas (on la débruite). ", "A camada 1 está além: é só ruído, não se realça (tira-se o ruído). "),
    ("Las capas 1 a %d están más allá: son solo ruido, no se realzan. ", "Layers 1 to %d lie beyond it: they are only noise, they are not boosted. ",
     "Les couches 1 à %d sont au-delà : ce n’est que du bruit, on ne les renforce pas. ", "As camadas 1 a %d estão além: são só ruído, não se realçam. "),
    ("Muestreo %.1f veces el necesario: la capa 2 es el borde de lo real.\n", "Sampling %.1f times what is needed: layer 2 is the edge of what is real.\n",
     "Échantillonnage %.1f fois le nécessaire : la couche 2 est la limite du réel.\n", "Amostragem %.1f vezes a necessária: a camada 2 é a borda do real.\n"),
    ("Lo que la difracción atenuó, por capa: %.1f · %.1f · %.1f · %.1f · %.1f\n", "What diffraction attenuated, per layer: %.1f · %.1f · %.1f · %.1f · %.1f\n",
     "Ce que la diffraction a atténué, par couche : %.1f · %.1f · %.1f · %.1f · %.1f\n", "O que a difração atenuou, por camada: %.1f · %.1f · %.1f · %.1f · %.1f\n"),
    ("\n<small>· La capa %d está más allá de lo que resuelve el telescopio: realzarla inventa detalle que no existe.</small>",
     "\n<small>· Layer %d lies beyond what the telescope resolves: boosting it invents detail that does not exist.</small>",
     "\n<small>· La couche %d est au-delà de ce que résout le télescope : la renforcer invente un détail qui n’existe pas.</small>",
     "\n<small>· A camada %d está além do que o telescópio resolve: realçá-la inventa detalhe que não existe.</small>"),
    ("\n<small>· La capa %d tiene más realce que lo que la difracción atenuó: aparecen anillos junto a los bordes.</small>",
     "\n<small>· Layer %d is boosted more than diffraction attenuated it: rings appear next to the edges.</small>",
     "\n<small>· La couche %d est plus renforcée que ce que la diffraction a atténué : des anneaux apparaissent près des bords.</small>",
     "\n<small>· A camada %d tem mais realce do que a difração atenuou: aparecem anéis junto às bordas.</small>"),
    ("Telescopio: detalle más fino posible %.1f px (%.2f″); muestreo %.1f veces el de Nyquist\n",
     "Telescope: finest possible detail %.1f px (%.2f″); sampling %.1f times Nyquist\n",
     "Télescope : détail le plus fin possible %.1f px (%.2f″) ; échantillonnage %.1f fois celui de Nyquist\n",
     "Telescópio: detalhe mais fino possível %.1f px (%.2f″); amostragem %.1f vezes a de Nyquist\n"),
]

T += [
    ("<b>Tu promedio</b> con este equipo (%d fichas, U lo aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n",
     "<b>Your average</b> with this equipment (%d cards, U applies it): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n",
     "<b>Ta moyenne</b> avec cet équipement (%d fiches, U l’applique) : %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n",
     "<b>Sua média</b> com este equipamento (%d fichas, U a aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n"),
    ("R y B están alineados con G.", "R and B are aligned with G.", "R et B sont alignés sur G.", "R e B estão alinhados com G."),
    ("R y B separados %.2f px = %.2f″, hacia %.0f°.\n", "R and B %.2f px apart = %.2f″, towards %.0f°.\n",
     "R et B séparés de %.2f px = %.2f″, vers %.0f°.\n", "R e B separados %.2f px = %.2f″, rumo a %.0f°.\n"),
    ("Esa dispersión corresponde a un planeta a ~%.0f° de altura (1013 hPa, 15 °C).", "That dispersion matches a planet at ~%.0f° altitude (1013 hPa, 15 °C).",
     "Cette dispersion correspond à une planète à ~%.0f° de hauteur (1013 hPa, 15 °C).", "Essa dispersão corresponde a um planeta a ~%.0f° de altura (1013 hPa, 15 °C)."),
    ("\nA %.0f° se esperan %.2f″ (%.1f px): medido %+.0f %%.", "\nAt %.0f° one expects %.2f″ (%.1f px): measured %+.0f %%.",
     "\nÀ %.0f° on attend %.2f″ (%.1f px) : mesuré %+.0f %%.", "\nA %.0f° esperam-se %.2f″ (%.1f px): medido %+.0f %%."),
    ("Todavía no hay fichas con realce de este equipo.", "There are no enhanced cards for this equipment yet.",
     "Pas encore de fiches renforcées pour cet équipement.", "Ainda não há fichas com realce deste equipamento."),
    ("Tu promedio con %s (%d fichas): wavelets, color y gamma.", "Your average with %s (%d cards): wavelets, colour and gamma.",
     "Ta moyenne avec %s (%d fiches) : ondelettes, couleur et gamma.", "Sua média com %s (%d fichas): wavelets, cor e gama."),
    ("Verde", "Green", "Vert", "Verde"), ("Amarillo", "Yellow", "Jaune", "Amarelo"), ("Cian", "Cyan", "Cyan", "Ciano"),
    ("Actual", "Current", "Actuel", "Atual"), ("Rojo", "Red", "Rouge", "Vermelho"), ("Original", "Original", "Original", "Original"),
    ("Azul", "Blue", "Bleu", "Azul"), ("Magenta", "Magenta", "Magenta", "Magenta"),
    ("Hace falta un resultado en color.", "A colour result is needed.", "Il faut un résultat en couleur.", "É preciso um resultado em cor."),
    ("Ajuste de color", "Colour adjustment", "Réglage des couleurs", "Ajuste de cor"),
    ("Ritmo de cambio (%):", "Rate of change (%):", "Pas de changement (%) :", "Ritmo de mudança (%):"),
    ("<small>Clic en la variante que se vea\nmás natural: pasa a ser la\nactual y se arman las\nvariantes de nuevo. Bajar el\nritmo para afinar.</small>",
     "<small>Click the variant that looks\nmost natural: it becomes the\ncurrent one and the variants\nare rebuilt. Lower the rate\nto fine-tune.</small>",
     "<small>Cliquer sur la variante la\nplus naturelle : elle devient\nl’actuelle et les variantes\nsont refaites. Baisser le pas\npour affiner.</small>",
     "<small>Clique na variante que pareça\nmais natural: ela passa a ser\na atual e as variantes são\nrefeitas. Baixar o ritmo\npara afinar.</small>"),
    ("Mi promedio (U)", "My average (U)", "Ma moyenne (U)", "Minha média (U)"),
    ("El promedio de las recetas que guardaste con esta cámara y este telescopio", "The average of the recipes you saved with this camera and telescope",
     "La moyenne des recettes que tu as enregistrées avec cette caméra et ce télescope", "A média das receitas que você salvou com esta câmera e este telescópio"),
    ("Altura del planeta (°, 0 no sé):", "Planet altitude (°, 0 unknown):", "Hauteur de la planète (°, 0 inconnue) :", "Altura do planeta (°, 0 não sei):"),
    ("Ajuste visual de color… (C)", "Visual colour adjustment… (C)", "Réglage visuel des couleurs… (C)", "Ajuste visual de cor… (C)"),
    ("Variantes de color lado a lado: elegir la más natural", "Colour variants side by side: pick the most natural",
     "Variantes de couleur côte à côte : choisir la plus naturelle", "Variantes de cor lado a lado: escolher a mais natural"),
    ("tu promedio de recetas con este equipo", "your average recipe with this equipment", "ta recette moyenne avec cet équipement", "sua receita média com este equipamento"),
    ("ajuste de color visual (variantes lado a lado)", "visual colour adjustment (variants side by side)", "réglage visuel des couleurs (variantes côte à côte)",
     "ajuste visual de cor (variantes lado a lado)"),
]

T += [
    ('Uso:\n  planetographia [VIDEO]                 la ventana (y abre el video)\n  planetographia --info VIDEO            qué es el video\n  planetographia --stack VIDEO [opciones] apilar sin ventana\n  planetographia --cards                 lista de las fichas guardadas\n\nOpciones de --stack:\n  --keep P          quedarse con el P %% de los mejores cuadros (25)\n  --frames N        o con los N mejores\n  --roi N           lado de la ventana en px (automático)\n  --quality Q       laplace, gradient o brenner\n  --align A         centroid o phase (centroide + correlación de fase)\n  --ref R           best, mean (promedio de los 10 mejores) o el número de un cuadro\n  --cfa M           mosaico: mono, RGGB, GRBG, GBRG, BGGR\n  --no-weight       sin pesar por calidad\n  --interp I        corrimiento subpíxel: lanczos (por omisión) o bilinear\n  --drizzle F       drizzle: el apilado sale F veces más grande (1.5, 2, 3)\n  --drop D          lado de la gota del drizzle, en píxeles del cuadro (0.7)\n  --resample F      ampliar el apilado F veces con Lanczos-3 (también con --enhance)\n  --first N, --last N   solo esos cuadros (en el orden del video)\n  -o ARCHIVO.fits   el apilado en FITS de 32 bits\n  --tiff ARCHIVO    TIFF de 16 bits\n  --png ARCHIVO     PNG de 8 bits\n  --card PLANETA    guardar también como ficha (Júpiter, Saturno, Marte…)\n  --tags "a, b"     etiquetas de la ficha\n  --data DIR        carpeta de las fichas\n',
     'Usage:\n  planetographia [VIDEO]                 the window (and opens the video)\n  planetographia --info VIDEO            what the video is\n  planetographia --stack VIDEO [options] stack without a window\n  planetographia --cards                 list of the saved cards\n\n--stack options:\n  --keep P          keep the best P %% of the frames (25)\n  --frames N        or the best N\n  --roi N           side of the window in px (automatic)\n  --quality Q       laplace, gradient or brenner\n  --align A         centroid or phase (centroid + phase correlation)\n  --ref R           best, mean (mean of the 10 best) or a frame number\n  --cfa M           mosaic: mono, RGGB, GRBG, GBRG, BGGR\n  --no-weight       do not weight by quality\n  --interp I        sub-pixel shift: lanczos (default) or bilinear\n  --drizzle F       drizzle: the stack comes out F times larger (1.5, 2, 3)\n  --drop D          drizzle drop size, in frame pixels (0.7)\n  --resample F      enlarge the stack F times with Lanczos-3 (also with --enhance)\n  --first N, --last N   only those frames (in video order)\n  -o FILE.fits      the stack as a 32-bit FITS\n  --tiff FILE       16-bit TIFF\n  --png FILE        8-bit PNG\n  --card PLANET     also save as a card (Júpiter, Saturno, Marte…)\n  --tags "a, b"     tags of the card\n  --data DIR        folder of the cards\n',
     'Usage :\n  planetographia [VIDÉO]                 la fenêtre (et ouvre la vidéo)\n  planetographia --info VIDÉO            ce qu’est la vidéo\n  planetographia --stack VIDÉO [options] empiler sans fenêtre\n  planetographia --cards                 liste des fiches enregistrées\n\nOptions de --stack :\n  --keep P          garder les P %% meilleures images (25)\n  --frames N        ou les N meilleures\n  --roi N           côté de la fenêtre en px (automatique)\n  --quality Q       laplace, gradient ou brenner\n  --align A         centroid ou phase (centroïde + corrélation de phase)\n  --ref R           best, mean (moyenne des 10 meilleures) ou le numéro d’une image\n  --cfa M           mosaïque : mono, RGGB, GRBG, GBRG, BGGR\n  --no-weight       sans pondérer par la qualité\n  --interp I        décalage sous-pixel : lanczos (par défaut) ou bilinear\n  --drizzle F       drizzle : l’empilement sort F fois plus grand (1.5, 2, 3)\n  --drop D          côté de la goutte du drizzle, en pixels de l’image (0.7)\n  --resample F      agrandir l’empilement F fois avec Lanczos-3 (aussi avec --enhance)\n  --first N, --last N   seulement ces images (dans l’ordre de la vidéo)\n  -o FICHIER.fits   l’empilement en FITS 32 bits\n  --tiff FICHIER    TIFF 16 bits\n  --png FICHIER     PNG 8 bits\n  --card PLANÈTE    enregistrer aussi comme fiche (Júpiter, Saturno, Marte…)\n  --tags "a, b"     étiquettes de la fiche\n  --data DOSSIER    dossier des fiches\n',
     'Uso:\n  planetographia [VÍDEO]                 a janela (e abre o vídeo)\n  planetographia --info VÍDEO            o que é o vídeo\n  planetographia --stack VÍDEO [opções]  empilhar sem janela\n  planetographia --cards                 lista das fichas salvas\n\nOpções de --stack:\n  --keep P          ficar com os P %% melhores quadros (25)\n  --frames N        ou com os N melhores\n  --roi N           lado da janela em px (automático)\n  --quality Q       laplace, gradient ou brenner\n  --align A         centroid ou phase (centroide + correlação de fase)\n  --ref R           best, mean (média dos 10 melhores) ou o número de um quadro\n  --cfa M           mosaico: mono, RGGB, GRBG, GBRG, BGGR\n  --no-weight       sem ponderar pela qualidade\n  --interp I        deslocamento subpixel: lanczos (padrão) ou bilinear\n  --drizzle F       drizzle: o empilhamento sai F vezes maior (1.5, 2, 3)\n  --drop D          lado da gota do drizzle, em pixels do quadro (0.7)\n  --resample F      ampliar o empilhamento F vezes com Lanczos-3 (também com --enhance)\n  --first N, --last N   só esses quadros (na ordem do vídeo)\n  -o ARQUIVO.fits   o empilhamento em FITS de 32 bits\n  --tiff ARQUIVO    TIFF de 16 bits\n  --png ARQUIVO     PNG de 8 bits\n  --card PLANETA    salvar também como ficha (Júpiter, Saturno, Marte…)\n  --tags "a, b"     etiquetas da ficha\n  --data PASTA      pasta das fichas\n'),
    ('\nRealce (con --stack, o con --enhance APILADO.fits|.tif):\n  --recipe "wl=3,1.8,0.6,0.3,0,0;gamma=0.8"   la receta (ver docs/DISENO.md)\n  --auto-rgb        alinear R y B contra G\n  --auto-wb         balance de blancos sobre el planeta\n  --auto-levels     negro en el fondo, blanco en el planeta\n  --auto-wavelets   las wavelets que sugiere la pista (medidas con el ruido del apilado)\n  --bold            la pista «al límite» (como un final afilado a mano), no la prudente\n  --hint            mostrar la pista de las wavelets y cómo queda la receta\n  --noise ARCHIVO   con --stack, guardar el ruido (medio apilado); con --enhance, leerlo\n  --auto            alinear R y B, wavelets sugeridas y niveles\n  --aperture MM, --focal MM, --pixel UM   el telescopio (si no, el de Preferencias)\n  Con receta, --png y --tiff guardan la imagen final; -o sigue guardando el apilado.\n',
     '\nEnhancement (with --stack, or with --enhance STACK.fits|.tif):\n  --recipe "wl=3,1.8,0.6,0.3,0,0;gamma=0.8"   the recipe (see docs/DISENO.md)\n  --auto-rgb        align R and B to G\n  --auto-wb         white balance on the planet\n  --auto-levels     black on the sky, white on the planet\n  --auto-wavelets   the wavelets the hint suggests (measured with the stack\'s noise)\n  --bold            the “to the limit” hint (like a final sharpened by hand), not the cautious one\n  --hint            show the wavelet hint and how the recipe looks\n  --noise FILE      with --stack, save the noise (half stack); with --enhance, read it\n  --auto            align R and B, suggested wavelets and levels\n  --aperture MM, --focal MM, --pixel UM   the telescope (otherwise the one in Preferences)\n  With a recipe, --png and --tiff save the final image; -o still saves the stack.\n',
     '\nRenforcement (avec --stack, ou avec --enhance EMPILEMENT.fits|.tif) :\n  --recipe "wl=3,1.8,0.6,0.3,0,0;gamma=0.8"   la recette (voir docs/DISENO.md)\n  --auto-rgb        aligner R et B sur G\n  --auto-wb         balance des blancs sur la planète\n  --auto-levels     noir sur le fond, blanc sur la planète\n  --auto-wavelets   les ondelettes suggérées (mesurées avec le bruit de l’empilement)\n  --bold            le conseil « à la limite » (comme un final renforcé à la main), pas le prudent\n  --hint            afficher le conseil des ondelettes et l’état de la recette\n  --noise FICHIER   avec --stack, enregistrer le bruit (demi-empilement) ; avec --enhance, le lire\n  --auto            aligner R et B, ondelettes suggérées et niveaux\n  --aperture MM, --focal MM, --pixel UM   le télescope (sinon celui des Préférences)\n  Avec une recette, --png et --tiff enregistrent l’image finale ; -o enregistre toujours l’empilement.\n',
     '\nRealce (com --stack, ou com --enhance EMPILHAMENTO.fits|.tif):\n  --recipe "wl=3,1.8,0.6,0.3,0,0;gamma=0.8"   a receita (ver docs/DISENO.md)\n  --auto-rgb        alinhar R e B com G\n  --auto-wb         balanço de branco sobre o planeta\n  --auto-levels     preto no fundo, branco no planeta\n  --auto-wavelets   as wavelets que a dica sugere (medidas com o ruído do empilhamento)\n  --bold            a dica «no limite» (como um final afiado à mão), não a prudente\n  --hint            mostrar a dica das wavelets e como está a receita\n  --noise ARQUIVO   com --stack, salvar o ruído (meio empilhamento); com --enhance, lê-lo\n  --auto            alinhar R e B, wavelets sugeridas e níveis\n  --aperture MM, --focal MM, --pixel UM   o telescópio (senão o das Preferências)\n  Com receita, --png e --tiff salvam a imagem final; -o continua salvando o empilhamento.\n'),
    ('La capa 1 cae casi toda más allá: al límite se realza solo con quitar ruido fuerte (lo poco que queda dentro es lo más atenuado). ',
     'Layer 1 falls almost entirely beyond: to the limit it is boosted only with strong noise removal (the little left inside is the most attenuated). ',
     'La couche 1 tombe presque entièrement au-delà : à la limite elle n’est renforcée qu’avec un fort débruitage (le peu qui reste en deçà est le plus atténué). ',
     'A camada 1 cai quase toda além: no limite ela é realçada só com remoção forte de ruído (o pouco que fica dentro é o mais atenuado). '),
    ('<b>Sugerencia al límite</b> (H la aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n',
     '<b>To-the-limit suggestion</b> (H applies it): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n',
     '<b>Suggestion à la limite</b> (H l’applique) : %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n',
     '<b>Sugestão no limite</b> (H a aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f\n'),
    ('Lima',
     'Lime',
     'Citron vert',
     'Lima'),
    ('Naranja',
     'Orange',
     'Orange',
     'Laranja'),
    ('<small>La actual va al centro; alrededor,\ncada variante corrida hacia su\ncolor. Clic en la más natural:\npasa al centro. Bajar el ritmo\npara afinar.</small>',
     '<small>The current one is in the centre;\naround it, each variant shifted\ntowards its colour. Click the most\nnatural: it moves to the centre.\nLower the rate to fine-tune.</small>',
     '<small>L’actuelle est au centre ; autour,\nchaque variante décalée vers sa\ncouleur. Cliquer la plus naturelle :\nelle passe au centre. Baisser le\npas pour affiner.</small>',
     '<small>A atual fica no centro; em volta,\ncada variante deslocada para sua\ncor. Clique na mais natural: ela\nvai para o centro. Baixe o ritmo\npara afinar.</small>'),
    ('Volver al original',
     'Back to the original',
     'Revenir à l’original',
     'Voltar ao original'),
    ('Lanczos-3',
     'Lanczos-3',
     'Lanczos-3',
     'Lanczos-3'),
    ('bilineal',
     'bilinear',
     'bilinéaire',
     'bilinear'),
    ('Corrimiento:',
     'Shift:',
     'Décalage :',
     'Deslocamento:'),
    ('Cómo se corre cada cuadro una fracción de píxel. Lanczos-3 conserva el detalle fino; el bilineal lo suaviza un poco',
     'How each frame is shifted by a fraction of a pixel. Lanczos-3 keeps fine detail; bilinear softens it a little',
     'Comment chaque image est décalée d’une fraction de pixel. Lanczos-3 garde le détail fin ; le bilinéaire l’adoucit un peu',
     'Como cada quadro é deslocado uma fração de pixel. Lanczos-3 conserva o detalhe fino; o bilinear o suaviza um pouco'),
    ('no',
     'no',
     'non',
     'não'),
    ('Drizzle:',
     'Drizzle:',
     'Drizzle :',
     'Drizzle:'),
    ('Sirve cuando el píxel es grande para el telescopio (submuestreado). Con f/15 y píxeles chicos no agrega detalle: solo agranda y suma ruido',
     'Useful when the pixel is large for the telescope (undersampled). With f/15 and small pixels it adds no detail: it only enlarges and adds noise',
     'Utile quand le pixel est grand pour le télescope (sous-échantillonné). À f/15 avec de petits pixels il n’ajoute pas de détail : il agrandit et ajoute du bruit',
     'Serve quando o pixel é grande para o telescópio (subamostrado). Com f/15 e pixels pequenos não acrescenta detalhe: só amplia e soma ruído'),
    ('Ampliar (Lanczos):',
     'Enlarge (Lanczos):',
     'Agrandir (Lanczos) :',
     'Ampliar (Lanczos):'),
    ('Agranda el apilado antes del realce: no agrega detalle, pero las wavelets trabajan en pasos más finos y se ve más grande',
     'Enlarges the stack before enhancement: it adds no detail, but the wavelets work in finer steps and it looks bigger',
     'Agrandit l’empilement avant le renforcement : pas de détail en plus, mais les ondelettes travaillent par pas plus fins et l’image paraît plus grande',
     'Amplia o empilhamento antes do realce: não acrescenta detalhe, mas as wavelets trabalham em passos mais finos e a imagem fica maior'),
    ('diádico',
     'dyadic',
     'dyadique',
     'diádico'),
    ('lineal',
     'linear',
     'linéaire',
     'linear'),
    ('Esquema:',
     'Scheme:',
     'Schéma :',
     'Esquema:'),
    ('Diádico: capas de 1, 2, 4, 8, 16 y 32 px, cada una el doble de la anterior. Lineal: capas de σ = primera, primera + paso…, todas en el detalle fino, como el esquema lineal de RegiStax',
     'Dyadic: layers of 1, 2, 4, 8, 16 and 32 px, each twice the previous one. Linear: layers of σ = first, first + step…, all in the fine detail, like RegiStax’s linear scheme',
     'Dyadique : couches de 1, 2, 4, 8, 16 et 32 px, chacune le double de la précédente. Linéaire : couches de σ = première, première + pas…, toutes dans le détail fin, comme le schéma linéaire de RegiStax',
     'Diádico: camadas de 1, 2, 4, 8, 16 e 32 px, cada uma o dobro da anterior. Linear: camadas de σ = primeira, primeira + passo…, todas no detalhe fino, como o esquema linear do RegiStax'),
    ('Primera capa (σ, px):',
     'First layer (σ, px):',
     'Première couche (σ, px) :',
     'Primeira camada (σ, px):'),
    ('Paso (px):',
     'Step (px):',
     'Pas (px) :',
     'Passo (px):'),
    ('σ de la capa 1 en px (RegiStax: «initial layer»)',
     'σ of layer 1 in px (RegiStax: “initial layer”)',
     'σ de la couche 1 en px (RegiStax : « initial layer »)',
     'σ da camada 1 em px (RegiStax: «initial layer»)'),
    ('Cuánto crece σ de una capa a la siguiente (RegiStax: «step increment»)',
     'How much σ grows from one layer to the next (RegiStax: “step increment”)',
     'De combien σ augmente d’une couche à la suivante (RegiStax : « step increment »)',
     'Quanto σ cresce de uma camada para a seguinte (RegiStax: «step increment»)'),
    ('Pista:',
     'Hint:',
     'Conseil :',
     'Dica:'),
    ('prudente',
     'cautious',
     'prudent',
     'prudente'),
    ('al límite',
     'to the limit',
     'à la limite',
     'no limite'),
    ('Prudente: sin grano visible. Al límite: como un final afilado a mano hasta antes de ver artefactos (algo de grano, controles en amarillo)',
     'Cautious: no visible grain. To the limit: like a final sharpened by hand until just before artefacts show (some grain, checks in yellow)',
     'Prudent : sans grain visible. À la limite : comme un final renforcé à la main jusqu’avant les artefacts (un peu de grain, contrôles en jaune)',
     'Prudente: sem grão visível. No limite: como um final afiado à mão até antes de ver artefatos (algum grão, controles em amarelo)'),
]

T += [
    ('\nRealce (con --stack, o con --enhance APILADO.fits|.tif):\n  --recipe "wl=3,1.8,0.6,0.3,0,0;gamma=0.8"   la receta (ver docs/DISENO.md)\n  --auto-rgb        alinear R y B contra G\n  --auto-wb         balance de blancos sobre el planeta\n  --auto-levels     negro en el fondo, blanco en el planeta\n  --auto-wavelets   las wavelets que sugiere la pista (medidas con el ruido del apilado)\n  --bold            la pista «al límite» (como un final afilado a mano), no la prudente\n  --hint            mostrar la pista de las wavelets y cómo queda la receta\n  --noise ARCHIVO   con --stack, guardar el ruido (medio apilado); con --enhance, leerlo\n  --auto            alinear R y B, wavelets sugeridas y niveles\n  --planet P        con --enhance, el planeta: fija el brillo de --auto-levels (Saturno 68 %%)\n  --bright P        lo más brillante del planeta en P %% del blanco (por planeta; 80)\n  --aperture MM, --focal MM, --pixel UM   el telescopio (si no, el de Preferencias)\n  Con receta, --png y --tiff guardan la imagen final; -o sigue guardando el apilado.\n',
     '\nEnhancement (with --stack, or with --enhance STACK.fits|.tif):\n  --recipe "wl=3,1.8,0.6,0.3,0,0;gamma=0.8"   the recipe (see docs/DISENO.md)\n  --auto-rgb        align R and B to G\n  --auto-wb         white balance on the planet\n  --auto-levels     black on the sky, white on the planet\n  --auto-wavelets   the wavelets the hint suggests (measured with the stack\'s noise)\n  --bold            the “to the limit” hint (like a final sharpened by hand), not the cautious one\n  --hint            show the wavelet hint and how the recipe looks\n  --noise FILE      with --stack, save the noise (half stack); with --enhance, read it\n  --auto            align R and B, suggested wavelets and levels\n  --planet P        with --enhance, the planet: sets the brightness of --auto-levels (Saturn 68 %%)\n  --bright P        the brightest part of the planet at P %% of white (per planet; 80)\n  --aperture MM, --focal MM, --pixel UM   the telescope (otherwise the one in Preferences)\n  With a recipe, --png and --tiff save the final image; -o still saves the stack.\n',
     '\nRenforcement (avec --stack, ou avec --enhance EMPILEMENT.fits|.tif) :\n  --recipe "wl=3,1.8,0.6,0.3,0,0;gamma=0.8"   la recette (voir docs/DISENO.md)\n  --auto-rgb        aligner R et B sur G\n  --auto-wb         balance des blancs sur la planète\n  --auto-levels     noir sur le fond, blanc sur la planète\n  --auto-wavelets   les ondelettes suggérées (mesurées avec le bruit de l’empilement)\n  --bold            le conseil « à la limite » (comme un final renforcé à la main), pas le prudent\n  --hint            afficher le conseil des ondelettes et l’état de la recette\n  --noise FICHIER   avec --stack, enregistrer le bruit (demi-empilement) ; avec --enhance, le lire\n  --auto            aligner R et B, ondelettes suggérées et niveaux\n  --planet P        avec --enhance, la planète : fixe la luminosité de --auto-levels (Saturne 68 %%)\n  --bright P        le plus brillant de la planète à P %% du blanc (selon la planète ; 80)\n  --aperture MM, --focal MM, --pixel UM   le télescope (sinon celui des Préférences)\n  Avec une recette, --png et --tiff enregistrent l’image finale ; -o enregistre toujours l’empilement.\n',
     '\nRealce (com --stack, ou com --enhance EMPILHAMENTO.fits|.tif):\n  --recipe "wl=3,1.8,0.6,0.3,0,0;gamma=0.8"   a receita (ver docs/DISENO.md)\n  --auto-rgb        alinhar R e B com G\n  --auto-wb         balanço de branco sobre o planeta\n  --auto-levels     preto no fundo, branco no planeta\n  --auto-wavelets   as wavelets que a dica sugere (medidas com o ruído do empilhamento)\n  --bold            a dica «no limite» (como um final afiado à mão), não a prudente\n  --hint            mostrar a dica das wavelets e como está a receita\n  --noise ARQUIVO   com --stack, salvar o ruído (meio empilhamento); com --enhance, lê-lo\n  --auto            alinhar R e B, wavelets sugeridas e níveis\n  --planet P        com --enhance, o planeta: fixa o brilho de --auto-levels (Saturno 68 %%)\n  --bright P        o mais brilhante do planeta em P %% do branco (por planeta; 80)\n  --aperture MM, --focal MM, --pixel UM   o telescópio (senão o das Preferências)\n  Com receita, --png e --tiff salvam a imagem final; -o continua salvando o empilhamento.\n'),
    ('Planeta hasta (%):',
     'Planet up to (%):',
     'Planète jusqu’à (%) :',
     'Planeta até (%):'),
    ('Para «Automático»: hasta dónde llega lo más brillante del planeta (lineal). Cambia con el planeta de la ficha: Saturno 68 %, Júpiter 72 %, Venus 95 %',
     'For “Automatic”: how far the brightest part of the planet goes (linear). Changes with the card’s planet: Saturn 68 %, Jupiter 72 %, Venus 95 %',
     'Pour « Automatique » : jusqu’où va le plus brillant de la planète (linéaire). Change avec la planète de la fiche : Saturne 68 %, Jupiter 72 %, Vénus 95 %',
     'Para «Automático»: até onde vai o mais brilhante do planeta (linear). Muda com o planeta da ficha: Saturno 68 %, Júpiter 72 %, Vênus 95 %'),
]

T += [
    ('\nRango dinámico útil: %.1f bits (un cuadro solo, %.1f).',
     '\nUseful dynamic range: %.1f bits (a single frame, %.1f).',
     '\nPlage dynamique utile : %.1f bits (une image seule, %.1f).',
     '\nFaixa dinâmica útil: %.1f bits (um quadro só, %.1f).'),
    ('rango dinámico útil: %.1f bits (un cuadro solo, %.1f): guardar en FITS o TIFF de 16 bits para no perderlo\n',
     'useful dynamic range: %.1f bits (a single frame, %.1f): save as FITS or 16-bit TIFF so as not to lose it\n',
     'plage dynamique utile : %.1f bits (une image seule, %.1f) : enregistrer en FITS ou TIFF 16 bits pour ne pas la perdre\n',
     'faixa dinâmica útil: %.1f bits (um quadro só, %.1f): salvar em FITS ou TIFF de 16 bits para não perdê-la\n'),
    ('Radio (px):',
     'Radius (px):',
     'Rayon (px) :',
     'Raio (px):'),
    ('Cantidad:',
     'Amount:',
     'Quantité :',
     'Quantidade:'),
    ('Umbral (%):',
     'Threshold (%):',
     'Seuil (%) :',
     'Limiar (%):'),
    ('Máscara de desenfoque, como «Enfocar» de GIMP, después de las wavelets. 0 nada; 0,5 suave; 1 fuerte. El umbral deja quieto el ruido',
     'Unsharp mask, like GIMP’s “Sharpen”, after the wavelets. 0 nothing; 0.5 gentle; 1 strong. The threshold leaves the noise alone',
     'Masque flou, comme « Netteté » de GIMP, après les ondelettes. 0 rien ; 0,5 doux ; 1 fort. Le seuil laisse le bruit tranquille',
     'Máscara de nitidez, como «Nitidez» do GIMP, depois das wavelets. 0 nada; 0,5 suave; 1 forte. O limiar deixa o ruído quieto'),
    ('Enfocar al final',
     'Final sharpening',
     'Netteté finale',
     'Nitidez final'),
]

T += [
    ('<b>Sugerencia al límite</b> (H la aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f, y enfocar al final 1,5 px × 1,2\n',
     '<b>To-the-limit suggestion</b> (H applies it): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f, and final sharpening 1.5 px × 1.2\n',
     '<b>Suggestion à la limite</b> (H l’applique) : %.1f · %.1f · %.1f · %.1f · %.1f · %.1f, et netteté finale 1,5 px × 1,2\n',
     '<b>Sugestão no limite</b> (H a aplica): %.1f · %.1f · %.1f · %.1f · %.1f · %.1f, e nitidez final 1,5 px × 1,2\n'),
]

T += [
    ('Uso:\n  planetographia [VIDEO]                 la ventana (y abre el video)\n  planetographia --info VIDEO            qué es el video\n  planetographia --stack VIDEO [opciones] apilar sin ventana\n  planetographia --cards                 lista de las fichas guardadas\n\nOpciones de --stack:\n  --keep P          quedarse con el P %% de los mejores cuadros (25)\n  --frames N        o con los N mejores\n  --roi N           lado de la ventana en px (automático)\n  --quality Q       laplace, gradient o brenner\n  --align A         centroid o phase (centroide + correlación de fase)\n  --ref R           best, mean (promedio de los 10 mejores) o el número de un cuadro\n  --cfa M           mosaico: mono, RGGB, GRBG, GBRG, BGGR\n  --no-weight       sin pesar por calidad\n  --interp I        corrimiento subpíxel: lanczos (por omisión) o bilinear\n  --drizzle F       drizzle: el apilado sale F veces más grande (1.5, 2, 3)\n  --drop D          lado de la gota del drizzle, en píxeles del cuadro (0.7)\n  --target T        parámetros de fábrica del objetivo: Sol y Luna van en superficie (Júpiter, Sol…)\n  --surface         modo superficie: puntos de alineado, cada zona con sus mejores cuadros\n  --ap N            lado de cada punto de alineado en px (200; implica --surface)\n  --min-bright F    superficie: zonas más oscuras que F × la mediana no tienen detalle (0.5)\n  --mono            apilar solo el brillo (un plano)\n  --resample F      ampliar el apilado F veces con Lanczos-3 (también con --enhance)\n  --first N, --last N   solo esos cuadros (en el orden del video)\n  -o ARCHIVO.fits   el apilado en FITS de 32 bits\n  --tiff ARCHIVO    TIFF de 16 bits\n  --png ARCHIVO     PNG de 8 bits\n  --card PLANETA    guardar también como ficha (Júpiter, Saturno, Marte…)\n  --tags "a, b"     etiquetas de la ficha\n  --data DIR        carpeta de las fichas\n',
     'Usage:\n  planetographia [VIDEO]                 the window (and opens the video)\n  planetographia --info VIDEO            what the video is\n  planetographia --stack VIDEO [options] stack without a window\n  planetographia --cards                 list of the saved cards\n\n--stack options:\n  --keep P          keep the best P %% of the frames (25)\n  --frames N        or the best N\n  --roi N           side of the window in px (automatic)\n  --quality Q       laplace, gradient or brenner\n  --align A         centroid or phase (centroid + phase correlation)\n  --ref R           best, mean (mean of the 10 best) or a frame number\n  --cfa M           mosaic: mono, RGGB, GRBG, GBRG, BGGR\n  --no-weight       do not weight by quality\n  --interp I        sub-pixel shift: lanczos (default) or bilinear\n  --drizzle F       drizzle: the stack comes out F times larger (1.5, 2, 3)\n  --drop D          drizzle drop size, in frame pixels (0.7)\n  --target T        factory parameters for the target: Sun and Moon go in surface mode (Júpiter, Sol…)\n  --surface         surface mode: alignment points, each area with its best frames\n  --ap N            side of each alignment point in px (200; implies --surface)\n  --min-bright F    surface: areas darker than F × the median have no detail (0.5)\n  --mono            stack only the brightness (one plane)\n  --resample F      enlarge the stack F times with Lanczos-3 (also with --enhance)\n  --first N, --last N   only those frames (in video order)\n  -o FILE.fits      the stack as a 32-bit FITS\n  --tiff FILE       16-bit TIFF\n  --png FILE        8-bit PNG\n  --card PLANET     also save as a card (Júpiter, Saturno, Marte…)\n  --tags "a, b"     tags of the card\n  --data DIR        folder of the cards\n',
     'Usage :\n  planetographia [VIDÉO]                 la fenêtre (et ouvre la vidéo)\n  planetographia --info VIDÉO            ce qu’est la vidéo\n  planetographia --stack VIDÉO [options] empiler sans fenêtre\n  planetographia --cards                 liste des fiches enregistrées\n\nOptions de --stack :\n  --keep P          garder les P %% meilleures images (25)\n  --frames N        ou les N meilleures\n  --roi N           côté de la fenêtre en px (automatique)\n  --quality Q       laplace, gradient ou brenner\n  --align A         centroid ou phase (centroïde + corrélation de phase)\n  --ref R           best, mean (moyenne des 10 meilleures) ou le numéro d’une image\n  --cfa M           mosaïque : mono, RGGB, GRBG, GBRG, BGGR\n  --no-weight       sans pondérer par la qualité\n  --interp I        décalage sous-pixel : lanczos (par défaut) ou bilinear\n  --drizzle F       drizzle : l’empilement sort F fois plus grand (1.5, 2, 3)\n  --drop D          côté de la goutte du drizzle, en pixels de l’image (0.7)\n  --target T        paramètres d’usine de l’objet : Soleil et Lune en mode surface (Júpiter, Sol…)\n  --surface         mode surface : points d’alignement, chaque zone avec ses meilleures images\n  --ap N            côté de chaque point d’alignement en px (200 ; implique --surface)\n  --min-bright F    surface : les zones plus sombres que F × la médiane n’ont pas de détail (0.5)\n  --mono            n’empiler que la luminosité (un plan)\n  --resample F      agrandir l’empilement F fois avec Lanczos-3 (aussi avec --enhance)\n  --first N, --last N   seulement ces images (dans l’ordre de la vidéo)\n  -o FICHIER.fits   l’empilement en FITS 32 bits\n  --tiff FICHIER    TIFF 16 bits\n  --png FICHIER     PNG 8 bits\n  --card PLANÈTE    enregistrer aussi comme fiche (Júpiter, Saturno, Marte…)\n  --tags "a, b"     étiquettes de la fiche\n  --data DOSSIER    dossier des fiches\n',
     'Uso:\n  planetographia [VÍDEO]                 a janela (e abre o vídeo)\n  planetographia --info VÍDEO            o que é o vídeo\n  planetographia --stack VÍDEO [opções]  empilhar sem janela\n  planetographia --cards                 lista das fichas salvas\n\nOpções de --stack:\n  --keep P          ficar com os P %% melhores quadros (25)\n  --frames N        ou com os N melhores\n  --roi N           lado da janela em px (automático)\n  --quality Q       laplace, gradient ou brenner\n  --align A         centroid ou phase (centroide + correlação de fase)\n  --ref R           best, mean (média dos 10 melhores) ou o número de um quadro\n  --cfa M           mosaico: mono, RGGB, GRBG, GBRG, BGGR\n  --no-weight       sem ponderar pela qualidade\n  --interp I        deslocamento subpixel: lanczos (padrão) ou bilinear\n  --drizzle F       drizzle: o empilhamento sai F vezes maior (1.5, 2, 3)\n  --drop D          lado da gota do drizzle, em pixels do quadro (0.7)\n  --target T        parâmetros de fábrica do alvo: Sol e Lua vão em superfície (Júpiter, Sol…)\n  --surface         modo superfície: pontos de alinhamento, cada zona com seus melhores quadros\n  --ap N            lado de cada ponto de alinhamento em px (200; implica --surface)\n  --min-bright F    superfície: zonas mais escuras que F × a mediana não têm detalhe (0.5)\n  --mono            empilhar só o brilho (um plano)\n  --resample F      ampliar o empilhamento F vezes com Lanczos-3 (também com --enhance)\n  --first N, --last N   só esses quadros (na ordem do vídeo)\n  -o ARQUIVO.fits   o empilhamento em FITS de 32 bits\n  --tiff ARQUIVO    TIFF de 16 bits\n  --png ARQUIVO     PNG de 8 bits\n  --card PLANETA    salvar também como ficha (Júpiter, Saturno, Marte…)\n  --tags "a, b"     etiquetas da ficha\n  --data PASTA      pasta das fichas\n'),
    ('Midiendo los cuadros…',
     'Measuring the frames…',
     'Mesure des images…',
     'Medindo os quadros…'),
    ('no hay cuadros para apilar',
     'there are no frames to stack',
     'il n’y a pas d’images à empiler',
     'não há quadros para empilhar'),
    ('Armando la referencia…',
     'Building the reference…',
     'Construction de la référence…',
     'Montando a referência…'),
    ('Alineando por puntos y apilando…',
     'Aligning by points and stacking…',
     'Alignement par points et empilement…',
     'Alinhando por pontos e empilhando…'),
    ('Objetivo: %s, %s.',
     'Target: %s, %s.',
     'Objet : %s, %s.',
     'Alvo: %s, %s.'),
    ('superficie con puntos de alineado',
     'surface with alignment points',
     'surface avec points d’alignement',
     'superfície com pontos de alinhamento'),
    ('disco',
     'disc',
     'disque',
     'disco'),
    ('En %d de %d cuadros no hay un disco entero: si el objeto llena el cuadro (Sol, Luna), elegir el modo superficie en Calidad.',
     'In %d of %d frames there is no whole disc: if the object fills the frame (Sun, Moon), choose surface mode in Quality.',
     'Dans %d images sur %d il n’y a pas de disque entier : si l’objet remplit l’image (Soleil, Lune), choisir le mode surface dans Qualité.',
     'Em %d de %d quadros não há um disco inteiro: se o objeto preenche o quadro (Sol, Lua), escolher o modo superfície em Qualidade.'),
    ('Objetivo:',
     'Target:',
     'Objet :',
     'Alvo:'),
    ('Cada objetivo recuerda los últimos parámetros con que se apiló. Sol y Luna empiezan en superficie, con puntos de alineado',
     'Each target remembers the last parameters it was stacked with. Sun and Moon start in surface mode, with alignment points',
     'Chaque objet retient les derniers paramètres d’empilement. Soleil et Lune commencent en mode surface, avec des points d’alignement',
     'Cada alvo lembra os últimos parâmetros com que foi empilhado. Sol e Lua começam em superfície, com pontos de alinhamento'),
    ('disco (planeta)',
     'disc (planet)',
     'disque (planète)',
     'disco (planeta)'),
    ('superficie (puntos)',
     'surface (points)',
     'surface (points)',
     'superfície (pontos)'),
    ('Modo:',
     'Mode:',
     'Mode :',
     'Modo:'),
    ('Disco: se centra el planeta y se alinea entero. Superficie: el objeto llena el cuadro (Sol, Luna); cada zona se alinea por su cuenta con puntos de alineado y se queda con sus mejores cuadros, como AutoStakkert',
     'Disc: the planet is centred and aligned as a whole. Surface: the object fills the frame (Sun, Moon); each area is aligned on its own with alignment points and keeps its best frames, like AutoStakkert',
     'Disque : la planète est centrée et alignée en entier. Surface : l’objet remplit l’image (Soleil, Lune) ; chaque zone s’aligne seule avec des points d’alignement et garde ses meilleures images, comme AutoStakkert',
     'Disco: o planeta é centrado e alinhado inteiro. Superfície: o objeto preenche o quadro (Sol, Lua); cada zona se alinha sozinha com pontos de alinhamento e fica com seus melhores quadros, como o AutoStakkert'),
    ('Punto de alineado (px):',
     'Alignment point (px):',
     'Point d’alignement (px) :',
     'Ponto de alinhamento (px):'),
    ('Solo el brillo (un plano)',
     'Brightness only (one plane)',
     'Luminosité seule (un plan)',
     'Só o brilho (um plano)'),
    ('Apilar solo la luminancia: el Sol en continuo o en luz blanca, la Luna. Gasta un tercio de memoria',
     'Stack only the luminance: the Sun in continuum or white light, the Moon. Uses a third of the memory',
     'N’empiler que la luminance : le Soleil en continuum ou lumière blanche, la Lune. Utilise un tiers de la mémoire',
     'Empilhar só a luminância: o Sol em contínuo ou luz branca, a Lua. Gasta um terço da memória'),
    ('Objetivo',
     'Target',
     'Objet',
     'Alvo'),
    ('%d cuadros, %d vacíos; superficie: %d celdas de %d px (%d sin detalle), cada una con el mejor %.0f %%\n',
     '%d frames, %d empty; surface: %d cells of %d px (%d without detail), each with the best %.0f %%\n',
     '%d images, %d vides ; surface : %d cellules de %d px (%d sans détail), chacune avec les meilleures %.0f %%\n',
     '%d quadros, %d vazios; superfície: %d células de %d px (%d sem detalhe), cada uma com os melhores %.0f %%\n'),
]


def esc(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'


def main():
    k = {'en': 1, 'fr': 2, 'pt': 3}[sys.argv[1]]
    out = ['msgid ""', 'msgstr ""', '"Content-Type: text/plain; charset=UTF-8\\n"', '']
    seen = set()
    for t in T:
        if t[0] in seen:
            continue
        seen.add(t[0])
        flag = '#, c-format\n' if '%' in t[0] else ''
        out.append(f'{flag}msgid {esc(t[0])}\nmsgstr {esc(t[k])}\n')
    sys.stdout.write('\n'.join(out))


if __name__ == '__main__':
    main()
