Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!define APPNAME   "Virtual Laptop Charger"
!define APPEXE    "FakeCharger.exe"
!define TASKNAME  "FakeCharger"
!define COMPANY   "Dr Ahmad Adel"
!define VERSION   "6.3.0"
!define UNKEY     "Software\Microsoft\Windows\CurrentVersion\Uninstall\${TASKNAME}"
Name "${APPNAME}"
OutFile "VirtualLaptopChargerSetup-v6.3.exe"
InstallDir "C:\Program Files\3dscanner"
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

!macro StopApp
  nsExec::ExecToLog 'schtasks /End /TN "${TASKNAME}"'
  nsExec::ExecToLog 'taskkill /IM "${APPEXE}" /F'
  nsExec::ExecToLog 'taskkill /IM "FakeChargerHelper32.exe" /F'
  Sleep 800
!macroend

; remove shortcuts/folders left by earlier names so the rename leaves nothing stale
!macro CleanOldNames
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
  !insertmacro StopApp
  !insertmacro CleanOldNames
  SetOutPath "$INSTDIR"
  !insertmacro PUTFILE "${APPEXE}"
  !insertmacro PUTFILE "FakeChargerHook64.dll"
  !insertmacro PUTFILE "FakeChargerHook32.dll"
  !insertmacro PUTFILE "FakeChargerHelper32.exe"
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
  CreateShortCut "$SMPROGRAMS\${APPNAME}\Uninstall.lnk" "$INSTDIR\Uninstall-FakeCharger.exe"
  WriteRegStr HKLM "Software\${TASKNAME}" "InstallDir" "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall-FakeCharger.exe"
  WriteRegStr   HKLM "${UNKEY}" "DisplayName"     "${APPNAME}"
  WriteRegStr   HKLM "${UNKEY}" "DisplayVersion"  "${VERSION}"
  WriteRegStr   HKLM "${UNKEY}" "Publisher"       "${COMPANY}"
  WriteRegStr   HKLM "${UNKEY}" "DisplayIcon"     "$INSTDIR\${APPEXE}"
  WriteRegStr   HKLM "${UNKEY}" "UninstallString" "$INSTDIR\Uninstall-FakeCharger.exe"
  WriteRegStr   HKLM "${UNKEY}" "InstallLocation" "$INSTDIR"
  WriteRegDWORD HKLM "${UNKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNKEY}" "NoRepair" 1
  IfRebootFlag 0 +2
    MessageBox MB_OK|MB_ICONINFORMATION "Installed. One file was in use; restart the laptop when convenient to finish the update."
SectionEnd

Section "Uninstall"
  nsExec::ExecToLog 'schtasks /End /TN "${TASKNAME}"'
  nsExec::ExecToLog 'schtasks /Delete /TN "${TASKNAME}" /F'
  nsExec::ExecToLog 'taskkill /IM "${APPEXE}" /F'
  nsExec::ExecToLog 'taskkill /IM "FakeChargerHelper32.exe" /F'
  Sleep 500
  Delete "$DESKTOP\${APPNAME}.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Uninstall.lnk"
  RMDir  "$SMPROGRAMS\${APPNAME}"
  !insertmacro CleanOldNames
  Delete /REBOOTOK "$INSTDIR\${APPEXE}"
  Delete /REBOOTOK "$INSTDIR\FakeChargerHook64.dll"
  Delete /REBOOTOK "$INSTDIR\FakeChargerHook32.dll"
  Delete /REBOOTOK "$INSTDIR\FakeChargerHelper32.exe"
  Delete /REBOOTOK "$INSTDIR\PowerCheck.exe"
  Delete /REBOOTOK "$INSTDIR\FakeChargerHook64.dll.old"
  Delete /REBOOTOK "$INSTDIR\FakeChargerHook32.dll.old"
  Delete "$INSTDIR\README.txt"
  Delete "$INSTDIR\CHANGELOG.txt"
  Delete "$INSTDIR\FakeCharger.ini"
  Delete "$INSTDIR\Uninstall-FakeCharger.exe"
  DeleteRegKey HKLM "${UNKEY}"
  DeleteRegKey HKLM "Software\${TASKNAME}"
  IfRebootFlag 0 +2
    MessageBox MB_OK|MB_ICONINFORMATION "Uninstalled. An app still had one file open; restart to remove the last file."
SectionEnd
