; Run scripts/installer.sh from the checkout to include the removal manifest.
Target amd64-unicode
ManifestSupportedOS all
RequestExecutionLevel user
SetCompressor /SOLID lzma
SetCompressorDictSize 16
SetDatablockOptimize on
CRCCheck on
Name "STEM Racer"
BrandingText "PY Talents"
OutFile "release/setup.exe"

!include "MUI2.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!include "FileFunc.nsh"
!define DIR "$LOCALAPPDATA\Programs\PY Talents\STEM Racer"
!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\PYTalents.STEMRacer"
!define VERSION "1.2.0"
InstallDir "${DIR}"

VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1066 "ProductName" "STEM Racer"
VIAddVersionKey /LANG=1066 "CompanyName" "PY Talents"
VIAddVersionKey /LANG=1066 "FileDescription" "Cài đặt STEM Racer"
VIAddVersionKey /LANG=1066 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=1066 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1066 "LegalCopyright" "Xem các giấy phép trong assets\licenses"

!define MUI_ICON "scripts/kart.ico"
!define MUI_UNICON "scripts/kart.ico"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Cài đặt STEM Racer"
!define MUI_WELCOMEPAGE_TEXT "Trò chơi đua xe trí tuệ của PY Talents.$\r$\n$\r$\nTrò chơi chạy ngoại tuyến và chỉ cài cho tài khoản Windows hiện tại.$\r$\n$\r$\nThư mục cài đặt$\r$\n$INSTDIR$\r$\n$\r$\nHãy đóng STEM Racer trước khi cài bản mới. Bộ câu hỏi đã lưu sẽ được giữ nguyên."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Đã cài đặt STEM Racer"
!define MUI_FINISHPAGE_TEXT "Bạn có thể mở STEM Racer từ menu Start.$\r$\n$\r$\nDùng các phím A, W, D hoặc ba phím mũi tên trái, lên, phải để chọn làn."
!define MUI_FINISHPAGE_RUN "$INSTDIR\STEM-Racer.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Chơi ngay"
!insertmacro MUI_PAGE_FINISH
!define MUI_UNCONFIRMPAGE_TEXT_TOP "Gỡ STEM Racer khỏi tài khoản này? Bộ câu hỏi và thiết lập riêng sẽ được giữ lại."
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "Vietnamese"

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
FunctionEnd

Section "STEM Racer"
  SetOutPath "$INSTDIR"
  SetOverwrite on
  File "build/windows/STEM-Racer.exe"
  File "build/windows/SDL3.dll"
  File "HUONG-DAN.txt"
  SetOutPath "$INSTDIR\assets"
  File /r "assets/*"
  SetOutPath "$INSTDIR"
  ClearErrors
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\STEM Racer.lnk" "$INSTDIR\STEM-Racer.exe" "" "$INSTDIR\STEM-Racer.exe" 0
  WriteRegStr HKCU "${ARP}" "DisplayName" "STEM Racer"
  WriteRegStr HKCU "${ARP}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${ARP}" "DisplayIcon" "$INSTDIR\STEM-Racer.exe,0"
  WriteRegStr HKCU "${ARP}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${ARP}" "Publisher" "PY Talents"
  WriteRegStr HKCU "${ARP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${ARP}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKCU "${ARP}" "NoModify" 1
  WriteRegDWORD HKCU "${ARP}" "NoRepair" 1
  IfErrors 0 +2
    Abort "Không thể đăng ký STEM Racer cho tài khoản này."
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKCU "${ARP}" "EstimatedSize" $0
SectionEnd

Function un.onInit
  SetShellVarContext current
  SetRegView 64
  ${If} $INSTDIR != "${DIR}"
    Abort "Hãy gỡ STEM Racer qua mục Ứng dụng trong Cài đặt Windows."
  ${EndIf}
FunctionEnd

Section "Uninstall"
  ClearErrors
  Delete "$INSTDIR\STEM-Racer.exe"
  IfErrors 0 +2
    Abort "Hãy đóng STEM Racer trước khi gỡ cài đặt."
  Delete "$SMPROGRAMS\STEM Racer.lnk"
  Delete "$INSTDIR\HUONG-DAN.txt"
  Delete "$INSTDIR\SDL3.dll"
  !insertmacro RemoveAssets
  Delete "$INSTDIR\Uninstall.exe"
  DeleteRegKey HKCU "${ARP}"
  RMDir "$INSTDIR"
  RMDir "$LOCALAPPDATA\Programs\PY Talents"
SectionEnd
