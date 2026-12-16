Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!define APPNAME   "Virtual Laptop Charger"
!define APPEXE    "VirtualLaptopCharger.exe"
!define HELPER    "VirtualLaptopChargerHelper32.exe"
!define TASKNAME  "VirtualLaptopCharger"
!define COMPANY   "Dr Ahmad Adel"
!define VERSION   "6.6.0"
!define UNKEY     "Software\Microsoft\Windows\CurrentVersion\Uninstall\${TASKNAME}"
!define UNEXE     "Uninstall-VirtualLaptopCharger.exe"
Name "${APPNAME}"
OutFile "VirtualLaptopChargerSetup-v6.6.exe"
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
!define MUI_FINISHPAGE_RUN_TEXT "$(RUN_TEXT)"
!define MUI_FINISHPAGE_SHOWREADME "$INSTDIR\README.txt"
!define MUI_FINISHPAGE_SHOWREADME_TEXT "$(README_TEXT)"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

; languages (English first = fallback). NSIS auto-selects by the Windows UI language.
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Arabic"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "Portuguese"
!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "Turkish"
!insertmacro MUI_LANGUAGE "SimpChinese"
!insertmacro MUI_LANGUAGE "Japanese"
!insertmacro MUI_LANGUAGE "Hindi"
!insertmacro MUI_LANGUAGE "Italian"
!insertmacro MUI_LANGUAGE "Indonesian"
!insertmacro MUI_LANGUAGE "Korean"

; --- custom strings, translated per language ---
LangString RUN_TEXT      ${LANG_ENGLISH}    "Start Virtual Laptop Charger now"
LangString RUN_TEXT      ${LANG_ARABIC}     "ابدأ تشغيل Virtual Laptop Charger الآن"
LangString RUN_TEXT      ${LANG_SPANISH}    "Iniciar Virtual Laptop Charger ahora"
LangString RUN_TEXT      ${LANG_FRENCH}     "Démarrer Virtual Laptop Charger maintenant"
LangString RUN_TEXT      ${LANG_GERMAN}     "Virtual Laptop Charger jetzt starten"
LangString RUN_TEXT      ${LANG_PORTUGUESE} "Iniciar o Virtual Laptop Charger agora"
LangString RUN_TEXT      ${LANG_RUSSIAN}    "Запустить Virtual Laptop Charger сейчас"
LangString RUN_TEXT      ${LANG_TURKISH}    "Virtual Laptop Charger'ı şimdi başlat"
LangString RUN_TEXT      ${LANG_SIMPCHINESE} "立即启动 Virtual Laptop Charger"
LangString RUN_TEXT      ${LANG_JAPANESE}   "Virtual Laptop Charger を今すぐ起動"
LangString RUN_TEXT      ${LANG_HINDI}      "Virtual Laptop Charger अभी शुरू करें"
LangString RUN_TEXT      ${LANG_ITALIAN}    "Avvia Virtual Laptop Charger ora"
LangString RUN_TEXT      ${LANG_INDONESIAN} "Jalankan Virtual Laptop Charger sekarang"
LangString RUN_TEXT      ${LANG_KOREAN}     "지금 Virtual Laptop Charger 시작"

LangString README_TEXT   ${LANG_ENGLISH}    "Show the read-me"
LangString README_TEXT   ${LANG_ARABIC}     "اعرض ملف اقرأني"
LangString README_TEXT   ${LANG_SPANISH}    "Mostrar el léame"
LangString README_TEXT   ${LANG_FRENCH}     "Afficher le fichier Lisez-moi"
LangString README_TEXT   ${LANG_GERMAN}     "Liesmich anzeigen"
LangString README_TEXT   ${LANG_PORTUGUESE} "Mostrar o leia-me"
LangString README_TEXT   ${LANG_RUSSIAN}    "Показать файл «Прочти меня»"
LangString README_TEXT   ${LANG_TURKISH}    "Beni oku dosyasını göster"
LangString README_TEXT   ${LANG_SIMPCHINESE} "显示自述文件"
LangString README_TEXT   ${LANG_JAPANESE}   "お読みくださいを表示"
LangString README_TEXT   ${LANG_HINDI}      "रीड-मी दिखाएँ"
LangString README_TEXT   ${LANG_ITALIAN}    "Mostra il leggimi"
LangString README_TEXT   ${LANG_INDONESIAN} "Tampilkan berkas baca-saya"
LangString README_TEXT   ${LANG_KOREAN}     "추가 정보 보기"

LangString INST_REBOOT   ${LANG_ENGLISH}    "Installed. One file was in use; restart when convenient to finish."
LangString INST_REBOOT   ${LANG_ARABIC}     "تم التثبيت. كان أحد الملفات قيد الاستخدام؛ أعد التشغيل لاحقًا لإكمال العملية."
LangString INST_REBOOT   ${LANG_SPANISH}    "Instalado. Un archivo estaba en uso; reinicia cuando puedas para terminar."
LangString INST_REBOOT   ${LANG_FRENCH}     "Installé. Un fichier était en cours d'utilisation ; redémarrez pour terminer."
LangString INST_REBOOT   ${LANG_GERMAN}     "Installiert. Eine Datei war in Benutzung; starten Sie später neu, um abzuschließen."
LangString INST_REBOOT   ${LANG_PORTUGUESE} "Instalado. Um arquivo estava em uso; reinicie quando puder para concluir."
LangString INST_REBOOT   ${LANG_RUSSIAN}    "Установлено. Один файл был занят; перезагрузите позже для завершения."
LangString INST_REBOOT   ${LANG_TURKISH}    "Kuruldu. Bir dosya kullanımdaydı; tamamlamak için uygun olduğunda yeniden başlatın."
LangString INST_REBOOT   ${LANG_SIMPCHINESE} "已安装。有一个文件正在使用中；方便时请重启以完成。"
LangString INST_REBOOT   ${LANG_JAPANESE}   "インストールしました。使用中のファイルがありました。完了するには後で再起動してください。"
LangString INST_REBOOT   ${LANG_HINDI}      "इंस्टॉल हो गया। एक फ़ाइल उपयोग में थी; पूरा करने के लिए सुविधानुसार पुनः आरंभ करें।"
LangString INST_REBOOT   ${LANG_ITALIAN}    "Installato. Un file era in uso; riavvia quando puoi per completare."
LangString INST_REBOOT   ${LANG_INDONESIAN} "Terpasang. Satu berkas sedang digunakan; mulai ulang nanti untuk menyelesaikan."
LangString INST_REBOOT   ${LANG_KOREAN}     "설치됨. 사용 중인 파일이 있었습니다. 완료하려면 편할 때 다시 시작하세요."

LangString UNINST_REBOOT ${LANG_ENGLISH}    "Uninstalled. A file was in use; restart to remove the last file."
LangString UNINST_REBOOT ${LANG_ARABIC}     "تمت إزالة التثبيت. كان أحد الملفات قيد الاستخدام؛ أعد التشغيل لإزالة آخر ملف."
LangString UNINST_REBOOT ${LANG_SPANISH}    "Desinstalado. Un archivo estaba en uso; reinicia para quitar el último archivo."
LangString UNINST_REBOOT ${LANG_FRENCH}     "Désinstallé. Un fichier était en cours d'utilisation ; redémarrez pour supprimer le dernier fichier."
LangString UNINST_REBOOT ${LANG_GERMAN}     "Deinstalliert. Eine Datei war in Benutzung; starten Sie neu, um die letzte Datei zu entfernen."
LangString UNINST_REBOOT ${LANG_PORTUGUESE} "Desinstalado. Um arquivo estava em uso; reinicie para remover o último arquivo."
LangString UNINST_REBOOT ${LANG_RUSSIAN}    "Удалено. Один файл был занят; перезагрузите, чтобы удалить последний файл."
LangString UNINST_REBOOT ${LANG_TURKISH}    "Kaldırıldı. Bir dosya kullanımdaydı; son dosyayı kaldırmak için yeniden başlatın."
LangString UNINST_REBOOT ${LANG_SIMPCHINESE} "已卸载。有一个文件正在使用中；请重启以删除最后一个文件。"
LangString UNINST_REBOOT ${LANG_JAPANESE}   "アンインストールしました。使用中のファイルがありました。最後のファイルを削除するには再起動してください。"
LangString UNINST_REBOOT ${LANG_HINDI}      "अनइंस्टॉल हो गया। एक फ़ाइल उपयोग में थी; अंतिम फ़ाइल हटाने के लिए पुनः आरंभ करें।"
LangString UNINST_REBOOT ${LANG_ITALIAN}    "Disinstallato. Un file era in uso; riavvia per rimuovere l'ultimo file."
LangString UNINST_REBOOT ${LANG_INDONESIAN} "Dihapus. Satu berkas sedang digunakan; mulai ulang untuk menghapus berkas terakhir."
LangString UNINST_REBOOT ${LANG_KOREAN}     "제거됨. 사용 중인 파일이 있었습니다. 마지막 파일을 삭제하려면 다시 시작하세요."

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
  WriteRegStr HKLM "Software\${TASKNAME}" "Lang" "$LANGUAGE"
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

  ; silent (/S) install = a background auto-update: relaunch the app to the tray
  ${If} ${Silent}
    Exec '"$INSTDIR\${APPEXE}" /tray'
  ${EndIf}

  IfRebootFlag 0 +2
    MessageBox MB_OK|MB_ICONINFORMATION "$(INST_REBOOT)"
SectionEnd

; make the uninstaller use the language chosen at install time
Function un.onInit
  ReadRegStr $0 HKLM "Software\${TASKNAME}" "Lang"
  ${If} $0 != ""
    StrCpy $LANGUAGE $0
  ${EndIf}
FunctionEnd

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
    MessageBox MB_OK|MB_ICONINFORMATION "$(UNINST_REBOOT)"
SectionEnd
