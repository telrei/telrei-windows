Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!define APP "Telrei"
!define VER "1.0.3"
!define PUB "Telrei Technologies LLC"
!define UNKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Telrei"
Name "${APP}"
OutFile "Telrei-Setup-${VER}.exe"
InstallDir "$PROGRAMFILES64\Telrei"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
BrandingText "${PUB}"
VIProductVersion "${VER}.0"
VIAddVersionKey "ProductName" "${APP}"
VIAddVersionKey "CompanyName" "${PUB}"
VIAddVersionKey "FileDescription" "${APP} Setup"
VIAddVersionKey "FileVersion" "${VER}"
VIAddVersionKey "ProductVersion" "${VER}"
VIAddVersionKey "LegalCopyright" "Copyright (c) 2026 ${PUB}. Based on MicroSIP, GPL v2."
!define MUI_ICON "telrei.ico"
!define MUI_UNICON "telrei.ico"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Welcome to Telrei"
!define MUI_WELCOMEPAGE_TEXT "This will install the Telrei phone app on this computer.$\r$\n$\r$\nHave your extension, password and domain ready. Your administrator can give them to you.$\r$\n$\r$\nClick Install to continue."
!define MUI_FINISHPAGE_RUN "$INSTDIR\Telrei.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Open Telrei now"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Telrei needs 64 bit Windows 10 or Windows 11." /SD IDOK
    Abort
  ${EndIf}
  SetRegView 64
FunctionEnd

!macro CloseTelrei
  nsExec::Exec '"$SYSDIR\taskkill.exe" /IM Telrei.exe'
  Pop $0
  Sleep 1500
  nsExec::Exec '"$SYSDIR\taskkill.exe" /F /IM Telrei.exe'
  Pop $0
  Sleep 500
!macroend

Section "Telrei" SecMain
  SectionIn RO
  SetShellVarContext all
  !insertmacro CloseTelrei
  SetOutPath "$INSTDIR"
  File "files\Telrei.exe"
  File "files\ringtone.wav"
  File "files\ringing.wav"
  File "files\ringing2.wav"
  File "files\hangup.wav"
  File "files\msgin.wav"
  File "files\msgout.wav"
  File "files\License.txt"
  File "files\About-Telrei.txt"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  ; tells the app it is an installed copy, so settings go to the user's own profile
  WriteRegStr HKLM "Software\Telrei" "" "$INSTDIR"
  CreateShortCut "$SMPROGRAMS\Telrei.lnk" "$INSTDIR\Telrei.exe"
  CreateShortCut "$DESKTOP\Telrei.lnk" "$INSTDIR\Telrei.exe"
  WriteRegStr HKLM "${UNKEY}" "DisplayName" "Telrei"
  WriteRegStr HKLM "${UNKEY}" "DisplayVersion" "${VER}"
  WriteRegStr HKLM "${UNKEY}" "Publisher" "${PUB}"
  WriteRegStr HKLM "${UNKEY}" "DisplayIcon" "$INSTDIR\Telrei.exe"
  WriteRegStr HKLM "${UNKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNKEY}" "URLInfoAbout" "https://telrei.com"
  WriteRegStr HKLM "${UNKEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKLM "${UNKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNKEY}" "NoRepair" 1
  WriteRegDWORD HKLM "${UNKEY}" "EstimatedSize" 10200
SectionEnd

Function un.onInit
  SetRegView 64
FunctionEnd

Section "Uninstall"
  SetShellVarContext all
  !insertmacro CloseTelrei
  Delete "$INSTDIR\Telrei.exe"
  Delete "$INSTDIR\ringtone.wav"
  Delete "$INSTDIR\ringing.wav"
  Delete "$INSTDIR\ringing2.wav"
  Delete "$INSTDIR\hangup.wav"
  Delete "$INSTDIR\msgin.wav"
  Delete "$INSTDIR\msgout.wav"
  Delete "$INSTDIR\License.txt"
  Delete "$INSTDIR\About-Telrei.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\Telrei.lnk"
  Delete "$DESKTOP\Telrei.lnk"
  DeleteRegKey HKLM "Software\Telrei"
  DeleteRegKey HKLM "${UNKEY}"
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "Telrei"
  ; the user's own settings in their profile are left in place on purpose
SectionEnd
