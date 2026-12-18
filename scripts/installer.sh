#!/usr/bin/env bash
# Build the edition requested on the command line after make PLATFORM=windows.
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
mkdir -p release
flags=()
case ${1:-gestures} in
    keys) build=build/windows-keys; flags+=(-DRACER_KEYS) ;;
    gestures) build=build/windows ;;
    *) echo "Usage: $0 [keys|gestures]" >&2; exit 1 ;;
esac
test -s "$build/Xe-dua-Thong-thai.exe"
if [[ $build == build/windows-keys ]]; then
    test ! -e "$build/assets/models"
else
    test -s "$build/assets/models/pose_estimation_mediapipe_2023mar.onnx"
    test -s "$build/assets/models/person_detection_mediapipe_2023mar.onnx"
fi

# Remove only the files shipped with this edition, leaving exports intact.
{
  echo '!macro RemoveAssets'
  (
    cd "$build"
    for kind in f d; do
      while IFS= read -r path; do
        [[ $path =~ ^[a-zA-Z0-9./_-]+$ ]] || exit 1
        if [[ $kind == f ]]; then op=Delete; else op=RMDir; fi
        printf '  %s "$INSTDIR\\%s"\n' "$op" "${path//\//\\}"
      done < <(find assets -type "$kind" | sort -r)
    done
  )
  echo '!macroend'
  cat scripts/installer.nsi
} | LC_ALL=C.UTF-8 makensis -INPUTCHARSET UTF8 -V3 "${flags[@]}" -
