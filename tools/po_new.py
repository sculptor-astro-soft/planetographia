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
