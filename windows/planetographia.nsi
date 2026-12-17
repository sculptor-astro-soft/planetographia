; windows/planetographia.nsi — instalador de Planetographia para Windows 7 en adelante (NSIS 3, Unicode).
; © 2026 Santiago Roland, Sculptor Astro Soft. GNU General Public License, versión 3 o posterior.
;
; No se llama a mano: lo arma windows/instalador.sh a partir del zip portable de observatorium/windows/make-app.sh.
;   makensis -DSRC=<carpeta del zip> -DVERSION=0.1-dev -DVERNUM=0.1.0.0 -DOUT=<instalador.exe> windows/planetographia.nsi
;
; Lo que hace, con la regla de las apps en Linux:
;   - instala en «Program Files\Sculptor Observatorium\Planetographia» y pone el acceso en la carpeta
;     «Sculptor Observatorium» del menú Inicio (y, si se deja marcado, en el escritorio);
;   - aparece en «Agregar o quitar programas»; el desinstalador borra el programa y después PREGUNTA si borra
;     también los archivos del usuario (%LOCALAPPDATA%\planetographia: fichas, apilados, preferencias); por
;     omisión, no. Nunca toca %LOCALAPPDATA%\sculptor-astro-soft (el idioma, compartido por toda la suite).
;   - Instalar encima de una versión anterior la reemplaza sin dejar archivos viejos y conserva los del usuario.

Unicode true
SetCompressor /SOLID lzma
RequestExecutionLevel admin

!ifndef SRC
  !error "Falta -DSRC=<carpeta del zip portable>"
!endif
!ifndef VERSION
  !define VERSION "0.1-dev"
!endif
!ifndef VERNUM
  !define VERNUM "0.1.0.0"
!endif
!ifndef OUT
  !define OUT "planetographia-windows-instalador.exe"
!endif

!define APP      "planetographia"
!define NAME     "Planetographia"
!define SUITE    "Sculptor Observatorium"
!define PUBLISHER "Sculptor Astro Soft"
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP}"

!include "MUI2.nsh"
!include "WinVer.nsh"
!include "FileFunc.nsh"

Name "${NAME}"
Caption "${NAME} ${VERSION}"
OutFile "${OUT}"
InstallDir "$PROGRAMFILES\${SUITE}\${NAME}"
InstallDirRegKey HKLM "${UNINSTKEY}" "InstallLocation"
BrandingText "${PUBLISHER}"

VIProductVersion "${VERNUM}"
VIAddVersionKey /LANG=0 "ProductName" "${NAME}"
VIAddVersionKey /LANG=0 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=0 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=0 "CompanyName" "${PUBLISHER}"
VIAddVersionKey /LANG=0 "FileDescription" "${NAME} ${VERSION}"
VIAddVersionKey /LANG=0 "LegalCopyright" "© 2026 Santiago Roland, ${PUBLISHER}. GPL v3"

!define MUI_ICON   "..\art\icon\planetographia.ico"
!define MUI_UNICON "..\art\icon\planetographia.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\bin\${APP}.exe"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

; El primero es el que se usa si Windows está en un idioma que no es ninguno de estos.
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "Portuguese"

LangString SecApp     ${LANG_ENGLISH} "${NAME}"
LangString SecApp     ${LANG_SPANISH} "${NAME}"
LangString SecApp     ${LANG_FRENCH}  "${NAME}"
LangString SecApp     ${LANG_PORTUGUESE} "${NAME}"
LangString SecDesk    ${LANG_ENGLISH} "Desktop shortcut"
LangString SecDesk    ${LANG_SPANISH} "Acceso en el escritorio"
LangString SecDesk    ${LANG_FRENCH}  "Raccourci sur le bureau"
LangString SecDesk    ${LANG_PORTUGUESE} "Atalho na área de trabalho"
LangString DescApp    ${LANG_ENGLISH} "The program, its translations and the shortcut in the Start menu (${SUITE} folder)."
LangString DescApp    ${LANG_SPANISH} "El programa, sus traducciones y el acceso en el menú Inicio (carpeta ${SUITE})."
LangString DescApp    ${LANG_FRENCH}  "Le programme, ses traductions et le raccourci dans le menu Démarrer (dossier ${SUITE})."
LangString DescApp    ${LANG_PORTUGUESE} "O programa, as traduções e o atalho no menu Iniciar (pasta ${SUITE})."
LangString DescDesk   ${LANG_ENGLISH} "A shortcut to ${NAME} on the desktop."
LangString DescDesk   ${LANG_SPANISH} "Un acceso a ${NAME} en el escritorio."
LangString DescDesk   ${LANG_FRENCH}  "Un raccourci vers ${NAME} sur le bureau."
LangString DescDesk   ${LANG_PORTUGUESE} "Um atalho para ${NAME} na área de trabalho."
LangString NeedWin7   ${LANG_ENGLISH} "${NAME} needs Windows 7 or later."
LangString NeedWin7   ${LANG_SPANISH} "${NAME} necesita Windows 7 o posterior."
LangString NeedWin7   ${LANG_FRENCH}  "${NAME} nécessite Windows 7 ou une version ultérieure."
LangString NeedWin7   ${LANG_PORTUGUESE} "O ${NAME} precisa do Windows 7 ou posterior."
LangString AskData    ${LANG_ENGLISH} "Also delete your ${NAME} files (cards, stacks and preferences)?$\r$\n$\r$\n$LOCALAPPDATA\${APP}$\r$\n$\r$\nIf you answer No, they are kept and a new installation will find them."
LangString AskData    ${LANG_SPANISH} "¿Borrar también tus archivos de ${NAME} (fichas, apilados y preferencias)?$\r$\n$\r$\n$LOCALAPPDATA\${APP}$\r$\n$\r$\nSi respondés que no, se conservan y una instalación nueva los encuentra."
LangString AskData    ${LANG_FRENCH}  "Supprimer aussi vos fichiers de ${NAME} (fiches, empilements et préférences) ?$\r$\n$\r$\n$LOCALAPPDATA\${APP}$\r$\n$\r$\nSi vous répondez Non, ils sont conservés et une nouvelle installation les retrouvera."
LangString AskData    ${LANG_PORTUGUESE} "Apagar também os seus ficheiros do ${NAME} (fichas, empilhamentos e preferências)?$\r$\n$\r$\n$LOCALAPPDATA\${APP}$\r$\n$\r$\nSe responder Não, são conservados e uma nova instalação vai encontrá-los."

Function .onInit
  ${IfNot} ${AtLeastWin7}
    MessageBox MB_OK|MB_ICONSTOP "$(NeedWin7)" /SD IDOK
    Abort
  ${EndIf}
FunctionEnd

Section "$(SecApp)" SEC_APP
  SectionIn RO
  ; una versión anterior: fuera sus archivos (no los del usuario, que están en %LOCALAPPDATA%)
  RMDir /r "$INSTDIR\bin"
  RMDir /r "$INSTDIR\lib"
  RMDir /r "$INSTDIR\etc"
  RMDir /r "$INSTDIR\share"
  SetOutPath "$INSTDIR"
  File /r "${SRC}\*.*"

  SetShellVarContext all
  CreateDirectory "$SMPROGRAMS\${SUITE}"
  CreateShortcut "$SMPROGRAMS\${SUITE}\${NAME}.lnk" "$INSTDIR\bin\${APP}.exe" "" "$INSTDIR\bin\${APP}.exe" 0

  WriteUninstaller "$INSTDIR\uninstall.exe"
  WriteRegStr   HKLM "${UNINSTKEY}" "DisplayName"     "Sculptor ${NAME}"
  WriteRegStr   HKLM "${UNINSTKEY}" "DisplayVersion"  "${VERSION}"
  WriteRegStr   HKLM "${UNINSTKEY}" "Publisher"       "${PUBLISHER}"
  WriteRegStr   HKLM "${UNINSTKEY}" "URLInfoAbout"    "https://sculptor-astro.net/escritorio/planetographia.html"
  WriteRegStr   HKLM "${UNINSTKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr   HKLM "${UNINSTKEY}" "DisplayIcon"     "$INSTDIR\bin\${APP}.exe"
  WriteRegStr   HKLM "${UNINSTKEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr   HKLM "${UNINSTKEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKLM "${UNINSTKEY}" "EstimatedSize" $0
SectionEnd

Section "$(SecDesk)" SEC_DESK
  SetShellVarContext all
  CreateShortcut "$DESKTOP\${NAME}.lnk" "$INSTDIR\bin\${APP}.exe" "" "$INSTDIR\bin\${APP}.exe" 0
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_APP}  "$(DescApp)"
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_DESK} "$(DescDesk)"
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
  SetShellVarContext all
  Delete "$DESKTOP\${NAME}.lnk"
  Delete "$SMPROGRAMS\${SUITE}\${NAME}.lnk"
  RMDir  "$SMPROGRAMS\${SUITE}"              ; solo si ya no queda ninguna app de la suite
  RMDir /r "$INSTDIR"
  RMDir  "$PROGRAMFILES\${SUITE}"            ; ídem
  DeleteRegKey HKLM "${UNINSTKEY}"

  ; Los archivos del usuario: se pregunta (por omisión, no; sin preguntas, /S, se conservan).
  ; Lo compartido por la suite (%LOCALAPPDATA%\sculptor-astro-soft) no se toca nunca.
  SetShellVarContext current
  IfFileExists "$LOCALAPPDATA\${APP}\*.*" 0 done
    MessageBox MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION "$(AskData)" /SD IDNO IDNO done
    RMDir /r "$LOCALAPPDATA\${APP}"
  done:
SectionEnd
