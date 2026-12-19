; Run scripts/installer.sh from the checkout to include the removal manifest.
Target amd64-unicode
ManifestSupportedOS all
RequestExecutionLevel user
SetCompressor /SOLID lzma
SetCompressorDictSize 16
SetDatablockOptimize on
CRCCheck on
!ifdef RACER_KEYS
!searchparse /file "src/identity.h" '#define KEYBOARD_TITLE "' GAME_TITLE '"'
!define BUILD "build/windows-keys"
!define SETUP "setup-ban-phim.exe"
!define DIR "$LOCALAPPDATA\Programs\PY Talents\STEM Racer"
!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\PYTalents.STEMRacer"
!define INTRO "Dùng bàn phím để chọn làn. Bạn không cần camera."
!define PLAY "Dùng A, W, D hoặc các phím mũi tên trái, lên, phải để chọn làn."
!else
!searchparse /file "src/identity.h" '#define GESTURE_TITLE "' GAME_TITLE '"'
!define BUILD "build/windows"
!define SETUP "setup-cu-chi.exe"
!define DIR "$LOCALAPPDATA\Programs\PY Talents\STEM Racer Motion"
!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\PYTalents.STEMRacer.Motion"
!define INTRO "Bản cử chỉ cần camera để nhận diện hai tay."
!define PLAY "Chọn Chơi ngay để thử camera. Giữ từng động tác trong 0,5 giây đến khi có dấu tích rồi hạ cả hai tay."
!endif
!searchparse /file "src/identity.h" '#define GAME_VERSION "' VERSION '"'
Name "${GAME_TITLE}"
BrandingText "PY Talents"
OutFile "release/${SETUP}"

!include "MUI2.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!include "FileFunc.nsh"
!define START_DIR "$SMPROGRAMS\PY Talents"
!ifdef RACER_KEYS
; Only the keyboard edition upgrades the old single-edition Windows app.
!define OLD_TITLE "Giải đố “Trí lực”"
!define OLD_DIR "$LOCALAPPDATA\Programs\PY Talents\${OLD_TITLE}"
!define OLD_EXE "Giai-do-Tri-luc.exe"
Var previousInstall
Var legacyVersion
!else
!define VC_URL "https://aka.ms/vs/17/release/vc_redist.x64.exe"
Var missingCRT
!endif
InstallDir "${DIR}"

VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1066 "ProductName" "${GAME_TITLE}"
VIAddVersionKey /LANG=1066 "CompanyName" "PY Talents"
VIAddVersionKey /LANG=1066 "FileDescription" "Cài đặt ${GAME_TITLE}"
VIAddVersionKey /LANG=1066 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=1066 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1066 "LegalCopyright" "Xem các giấy phép trong assets\licenses"

!define MUI_ICON "scripts/kart.ico"
!define MUI_UNICON "scripts/kart.ico"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Cài đặt ${GAME_TITLE}"
!define MUI_WELCOMEPAGE_TEXT "${INTRO}$\r$\n$\r$\nTrò chơi chạy ngoại tuyến và chỉ cài cho tài khoản Windows hiện tại.$\r$\n$\r$\nThư mục cài đặt$\r$\n$INSTDIR$\r$\n$\r$\nHãy đóng trò chơi trước khi cập nhật. Bộ câu hỏi đã lưu sẽ được giữ nguyên."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Đã cài đặt ${GAME_TITLE}"
!define MUI_FINISHPAGE_TEXT_LARGE
!define MUI_FINISHPAGE_TEXT "Bạn có thể mở ${GAME_TITLE} từ menu Start.$\r$\n$\r$\n${PLAY}"
!define MUI_FINISHPAGE_RUN "$INSTDIR\Xe-dua-Thong-thai.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Chơi ngay"
!ifndef RACER_KEYS
!define MUI_FINISHPAGE_LINK "Tải Visual C++ x64 từ Microsoft"
!define MUI_FINISHPAGE_LINK_LOCATION "${VC_URL}"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW FinishPage
!endif
!insertmacro MUI_PAGE_FINISH
!define MUI_UNCONFIRMPAGE_TEXT_TOP "Gỡ ${GAME_TITLE} khỏi tài khoản này? Bộ câu hỏi và thiết lập riêng sẽ được giữ lại."
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "Vietnamese"

!ifndef RACER_KEYS
Function FinishPage
  ${If} $missingCRT == 1
    ${NSD_Uncheck} $mui.FinishPage.Run
    ShowWindow $mui.FinishPage.Run ${SW_HIDE}
    ${NSD_SetText} $mui.FinishPage.Text "Máy thiếu thư viện Microsoft Visual C++ x64.$\r$\n$\r$\nHãy tải và cài vc_redist.x64.exe từ liên kết bên dưới rồi mở ${GAME_TITLE} từ menu Start."
  ${Else}
    ShowWindow $mui.FinishPage.Link ${SW_HIDE}
  ${EndIf}
FunctionEnd

!macro CheckCRT dll
  IfFileExists "$SYSDIR\${dll}" +3
  IfFileExists "$INSTDIR\${dll}" +2
  StrCpy $missingCRT 1
!macroend

!endif
Function .onInit
  ${IfNot} ${RunningX64}
  ${OrIfNot} ${AtLeastWin10}
    MessageBox MB_OK|MB_ICONSTOP "Cần Windows 10 hoặc mới hơn, phiên bản 64 bit." /SD IDOK
    SetErrorLevel 2
    Abort
  ${EndIf}
  SetShellVarContext current
  SetRegView 64
  StrCpy $INSTDIR "${DIR}"
!ifdef RACER_KEYS
  ; Only migrate the known installation of this exact product and version.
  ; An upgrade from the original STEM release may already use the stable path.
  ReadRegStr $0 HKCU "${ARP}" "InstallLocation"
  ReadRegStr $1 HKCU "${ARP}" "DisplayVersion"
  ReadRegStr $2 HKCU "${ARP}" "DisplayIcon"
  ${If} $0 == "${DIR}"
  ${AndIf} $2 == "$0\Xe-dua-Thong-thai.exe,0"
    StrCpy $legacyVersion "$1"
  ${EndIf}
  ${If} $0 == "${OLD_DIR}"
  ${OrIf} $0 == "${DIR}"
    ${If} $1 == "1.4.0"
    ${AndIf} $2 == "$0\${OLD_EXE},0"
      StrCpy $previousInstall "$0"
    ${EndIf}
  ${EndIf}
!endif
FunctionEnd

Section "${GAME_TITLE}"
  SetOutPath "$INSTDIR"
  SetOverwrite on
  File "${BUILD}/Xe-dua-Thong-thai.exe"
  File "${BUILD}/SDL3.dll"
!ifndef RACER_KEYS
  File "${BUILD}/onnxruntime.dll"
  StrCpy $missingCRT 0
  !insertmacro CheckCRT MSVCP140.dll
  !insertmacro CheckCRT MSVCP140_1.dll
  !insertmacro CheckCRT VCRUNTIME140.dll
  !insertmacro CheckCRT VCRUNTIME140_1.dll
  ${If} $missingCRT == 1
    DetailPrint "Cần cài Microsoft Visual C++ x64 từ ${VC_URL}"
  ${EndIf}
!endif
  File "HUONG-DAN.txt"
  SetOutPath "$INSTDIR\assets"
  File /r "${BUILD}/assets/*"
  SetOutPath "$INSTDIR"
  ClearErrors
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateDirectory "${START_DIR}"
  CreateShortcut "${START_DIR}\${GAME_TITLE}.lnk" "$INSTDIR\Xe-dua-Thong-thai.exe" "" "$INSTDIR\Xe-dua-Thong-thai.exe" 0
  WriteRegStr HKCU "${ARP}" "DisplayName" "${GAME_TITLE}"
  WriteRegStr HKCU "${ARP}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${ARP}" "DisplayIcon" "$INSTDIR\Xe-dua-Thong-thai.exe,0"
  WriteRegStr HKCU "${ARP}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${ARP}" "Publisher" "PY Talents"
  WriteRegStr HKCU "${ARP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${ARP}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKCU "${ARP}" "NoModify" 1
  WriteRegDWORD HKCU "${ARP}" "NoRepair" 1
  IfErrors 0 +2
    Abort "Không thể đăng ký ${GAME_TITLE} cho tài khoản này."
!ifdef RACER_KEYS
  ; Remove only the old generic link and files from the known 1.5.0 build.
  ${If} $legacyVersion == "1.4.1"
  ${OrIf} $legacyVersion == "1.5.0"
    Delete "${START_DIR}\Xe đua “Thông thái”.lnk"
  ${EndIf}
  ${If} $legacyVersion == "1.5.0"
    Delete "$INSTDIR\onnxruntime.dll"
    Delete "$INSTDIR\assets\models\person_detection_mediapipe_2023mar.onnx"
    Delete "$INSTDIR\assets\models\pose_estimation_mediapipe_2023mar.onnx"
    RMDir "$INSTDIR\assets\models"
  ${EndIf}
  ; Create the new shortcut before retiring the old root-level shortcut.
  ${If} $previousInstall != ""
    Delete "$SMPROGRAMS\${OLD_TITLE}.lnk"
    Delete "$previousInstall\${OLD_EXE}"
    ${If} $previousInstall == "${OLD_DIR}"
      ; Remove only shipped files. Teacher exports in the old folder survive.
      StrCpy $INSTDIR "$previousInstall"
      Delete "$INSTDIR\HUONG-DAN.txt"
      Delete "$INSTDIR\SDL3.dll"
      !insertmacro RemoveAssets
      Delete "$INSTDIR\Uninstall.exe"
      RMDir "$INSTDIR"
      StrCpy $INSTDIR "${DIR}"
    ${EndIf}
  ${EndIf}
  ${If} ${FileExists} "$INSTDIR\STEM-Racer.exe"
    Delete "$SMPROGRAMS\STEM Racer.lnk"
    Delete "$INSTDIR\STEM-Racer.exe"
  ${EndIf}
!endif
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKCU "${ARP}" "EstimatedSize" $0
SectionEnd

Function un.onInit
  SetShellVarContext current
  SetRegView 64
  ${If} $INSTDIR != "${DIR}"
    Abort "Hãy gỡ ${GAME_TITLE} qua mục Ứng dụng trong Cài đặt Windows."
  ${EndIf}
FunctionEnd

Section "Uninstall"
  ClearErrors
  Delete "$INSTDIR\Xe-dua-Thong-thai.exe"
  IfErrors 0 +2
    Abort "Hãy đóng ${GAME_TITLE} trước khi gỡ cài đặt."
  Delete "${START_DIR}\${GAME_TITLE}.lnk"
  RMDir "${START_DIR}"
  Delete "$INSTDIR\HUONG-DAN.txt"
  Delete "$INSTDIR\SDL3.dll"
!ifndef RACER_KEYS
  Delete "$INSTDIR\onnxruntime.dll"
!endif
  !insertmacro RemoveAssets
  Delete "$INSTDIR\Uninstall.exe"
  DeleteRegKey HKCU "${ARP}"
  RMDir "$INSTDIR"
  RMDir "$LOCALAPPDATA\Programs\PY Talents"
SectionEnd
