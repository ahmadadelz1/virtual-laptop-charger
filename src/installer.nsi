Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!define APPNAME   "Virtual Laptop Charger"
!define APPEXE    "VirtualLaptopCharger.exe"
!define HELPER    "VirtualLaptopChargerHelper32.exe"
!define TASKNAME  "VirtualLaptopCharger"
!define COMPANY   "Dr Ahmad Adel"
!define VERSION   "6.4.0"
!define UNKEY     "Software\Microsoft\Windows\CurrentVersion\Uninstall\${TASKNAME}"
!define UNEXE     "Uninstall-VirtualLaptopCharger.exe"
Name "${APPNAME}"
OutFile "VirtualLaptopChargerSetup-v6.4.exe"
InstallDir "$PROGRAMFILES64\Virtual Laptop Charger"
InstallDirRegKey HKLM "Software\${TASKNAME}" "InstallDir"
RequestExecutionLevel admin
ShowInstDetails show
ShowUnInstDetails show
BrandingText "${APPNAME} ${VERSION} - ${COMPANY}"
!define MUI_ABORTWARNING
!define MUI_ICON "icon_on.ico"
!define MUI_UNICON "icon_on.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APPEXE}"
!define MUI_FINISHPAGE_RUN_TEXT "Start ${APPNAME} now"
!define MUI_FINISHPAGE_SHOWREADME "$INSTDIR\README.txt"
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Show the read-me"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

; stop both the current app and any older-named one, so no file is locked
!macro StopAll
  nsExec::ExecToLog 'schtasks /End /TN "VirtualLaptopCharger"'
  nsExec::ExecToLog 'schtasks /End /TN "FakeCharger"'
  nsExec::ExecToLog 'taskkill /IM "VirtualLaptopCharger.exe" /F'
  nsExec::ExecToLog 'taskkill /IM "VirtualLaptopChargerHelper32.exe" /F'
  nsExec::ExecToLog 'taskkill /IM "FakeCharger.exe" /F'
  nsExec::ExecToLog 'taskkill /IM "FakeChargerHelper32.exe" /F'
  Sleep 900
!macroend

; remove shortcuts/folders left by earlier names
!macro CleanOldShortcuts
  Delete "$DESKTOP\Fake Charger.lnk"
  Delete "$DESKTOP\Hi Scanner Fake Charger.lnk"
  Delete "$DESKTOP\Hi Fake Charger.lnk"
  Delete "$SMPROGRAMS\Fake Charger\Fake Charger.lnk"
  Delete "$SMPROGRAMS\Fake Charger\Uninstall.lnk"
  RMDir  "$SMPROGRAMS\Fake Charger"
  Delete "$SMPROGRAMS\Hi Scanner Fake Charger\Hi Scanner Fake Charger.lnk"
  Delete "$SMPROGRAMS\Hi Scanner Fake Charger\Uninstall.lnk"
  RMDir  "$SMPROGRAMS\Hi Scanner Fake Charger"
!macroend

; copy a file even if it is in use (rename-aside + reboot replace)
!macro PUTFILE FN
  ClearErrors
  SetOverwrite try
  File "stage\${FN}"
  ${If} ${Errors}
    DetailPrint "${FN} is in use - replacing it..."
    Delete /REBOOTOK "$INSTDIR\${FN}.old"
    ClearErrors
    Rename "$INSTDIR\${FN}" "$INSTDIR\${FN}.old"
    ${If} ${Errors}
      ClearErrors
      SetOverwrite on
      File "/oname=$INSTDIR\${FN}.new" "stage\${FN}"
      Rename /REBOOTOK "$INSTDIR\${FN}.new" "$INSTDIR\${FN}"
    ${Else}
      SetOverwrite on
      File "stage\${FN}"
      Delete /REBOOTOK "$INSTDIR\${FN}.old"
    ${EndIf}
  ${EndIf}
!macroend

Section "Install"
  ; where an older (FakeCharger-named) build was installed, e.g. C:\Program Files\3dscanner
  ReadRegStr $R0 HKLM "Software\FakeCharger" "InstallDir"

  !insertmacro StopAll
  !insertmacro CleanOldShortcuts

  ; migrate saved settings (theme, language, position) out of the old folder
  CreateDirectory "$INSTDIR"
  ${If} $R0 != ""
  ${AndIf} $R0 != $INSTDIR
  ${AndIf} ${FileExists} "$R0\FakeCharger.ini"
  ${AndIfNot} ${FileExists} "$INSTDIR\VirtualLaptopCharger.ini"
    CopyFiles /SILENT "$R0\FakeCharger.ini" "$INSTDIR"
    Rename "$INSTDIR\FakeCharger.ini" "$INSTDIR\VirtualLaptopCharger.ini"
  ${EndIf}

  SetOutPath "$INSTDIR"
  !insertmacro PUTFILE "${APPEXE}"
  !insertmacro PUTFILE "VirtualLaptopChargerHook64.dll"
  !insertmacro PUTFILE "VirtualLaptopChargerHook32.dll"
  !insertmacro PUTFILE "${HELPER}"
  !insertmacro PUTFILE "PowerCheck.exe"
  SetOverwrite on
  File "stage\README.txt"
  File "stage\CHANGELOG.txt"

  DetailPrint "Creating logon task so it starts with Windows..."
  nsExec::ExecToLog 'schtasks /Create /TN "${TASKNAME}" /TR "\"$INSTDIR\${APPEXE}\" /tray" /SC ONLOGON /RL HIGHEST /F'
  Pop $0

  CreateShortCut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\${APPEXE}" "" "$INSTDIR\${APPEXE}" 0
  CreateDirectory "$SMPROGRAMS\${APPNAME}"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk" "$INSTDIR\${APPEXE}" "" "$INSTDIR\${APPEXE}" 0
  CreateShortCut "$SMPROGRAMS\${APPNAME}\Uninstall.lnk" "$INSTDIR\${UNEXE}"

  WriteRegStr HKLM "Software\${TASKNAME}" "InstallDir" "$INSTDIR"
  WriteUninstaller "$INSTDIR\${UNEXE}"
  WriteRegStr   HKLM "${UNKEY}" "DisplayName"     "${APPNAME}"
  WriteRegStr   HKLM "${UNKEY}" "DisplayVersion"  "${VERSION}"
  WriteRegStr   HKLM "${UNKEY}" "Publisher"       "${COMPANY}"
  WriteRegStr   HKLM "${UNKEY}" "DisplayIcon"     "$INSTDIR\${APPEXE}"
  WriteRegStr   HKLM "${UNKEY}" "UninstallString" "$INSTDIR\${UNEXE}"
  WriteRegStr   HKLM "${UNKEY}" "InstallLocation" "$INSTDIR"
  WriteRegDWORD HKLM "${UNKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNKEY}" "NoRepair" 1

  ; ---- clean up the previous (FakeCharger-named) install, if it was elsewhere ----
  ${If} $R0 != ""
    ${AndIf} $R0 != $INSTDIR
      nsExec::ExecToLog 'schtasks /Delete /TN "FakeCharger" /F'
      DeleteRegKey HKLM "Software\FakeCharger"
      DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FakeCharger"
      ; our own files only - the scanner's files are never named like these
      Delete /REBOOTOK "$R0\FakeCharger.exe"
      Delete /REBOOTOK "$R0\FakeChargerHook64.dll"
      Delete /REBOOTOK "$R0\FakeChargerHook32.dll"
      Delete /REBOOTOK "$R0\FakeChargerHelper32.exe"
      Delete /REBOOTOK "$R0\FakeChargerHook64.dll.old"
      Delete /REBOOTOK "$R0\FakeChargerHook32.dll.old"
      Delete "$R0\PowerCheck.exe"
      Delete "$R0\FakeCharger.ini"
      Delete "$R0\Uninstall-FakeCharger.exe"
      Delete "$R0\README.txt"
      Delete "$R0\CHANGELOG.txt"
      ; remove the old folder only if it is now empty (never the scanner's own folder)
      RMDir "$R0"
  ${EndIf}

  IfRebootFlag 0 +2
    MessageBox MB_OK|MB_ICONINFORMATION "Installed. One file was in use; restart the laptop when convenient to finish the update."
SectionEnd

Section "Uninstall"
  nsExec::ExecToLog 'schtasks /End /TN "${TASKNAME}"'
  nsExec::ExecToLog 'schtasks /Delete /TN "${TASKNAME}" /F'
  nsExec::ExecToLog 'taskkill /IM "${APPEXE}" /F'
  nsExec::ExecToLog 'taskkill /IM "${HELPER}" /F'
  ; older-named remnants, just in case
  nsExec::ExecToLog 'schtasks /Delete /TN "FakeCharger" /F'
  Sleep 600
  Delete "$DESKTOP\${APPNAME}.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Uninstall.lnk"
  RMDir  "$SMPROGRAMS\${APPNAME}"
  !insertmacro CleanOldShortcuts
  Delete /REBOOTOK "$INSTDIR\${APPEXE}"
  Delete /REBOOTOK "$INSTDIR\VirtualLaptopChargerHook64.dll"
  Delete /REBOOTOK "$INSTDIR\VirtualLaptopChargerHook32.dll"
  Delete /REBOOTOK "$INSTDIR\${HELPER}"
  Delete /REBOOTOK "$INSTDIR\PowerCheck.exe"
  Delete /REBOOTOK "$INSTDIR\VirtualLaptopChargerHook64.dll.old"
  Delete /REBOOTOK "$INSTDIR\VirtualLaptopChargerHook32.dll.old"
  Delete "$INSTDIR\README.txt"
  Delete "$INSTDIR\CHANGELOG.txt"
  ; saved settings
  Delete "$INSTDIR\VirtualLaptopCharger.ini"
  Delete "$INSTDIR\${UNEXE}"
  RMDir  "$INSTDIR"
  DeleteRegKey HKLM "${UNKEY}"
  DeleteRegKey HKLM "Software\${TASKNAME}"
  IfRebootFlag 0 +2
    MessageBox MB_OK|MB_ICONINFORMATION "Uninstalled. An app still had one file open; restart to remove the last file."
SectionEnd
