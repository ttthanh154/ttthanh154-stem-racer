#!/usr/bin/env bash
# Build both editions for windows and portable before running this script.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
mkdir -p release
out=$(mktemp -d)
files=()
for edition in keys gestures; do
    if [[ $edition == keys ]]; then
        suffix=-keys
        label=Ban-phim
        setup=setup-ban-phim.exe
    else
        suffix=
        label=Cu-chi
        setup=setup-cu-chi.exe
    fi
    win="Xe-dua-Thong-thai-$label-Windows-x64"
    linux="Xe-dua-Thong-thai-$label-Linux-x64"
    for name in "$win" "$linux"; do
        mkdir -p "$out/$name"
        cp HUONG-DAN.txt "$out/$name/"
    done
    cp -R "build/windows$suffix"/{assets,Xe-dua-Thong-thai.exe,SDL3.dll} "$out/$win/"
    cp -R "build/portable$suffix"/{assets,Xe-dua-Thong-thai,libSDL3.so.0} "$out/$linux/"
    if [[ $edition == gestures ]]; then
        cp build/windows/onnxruntime.dll "$out/$win/"
        cp build/portable/libonnxruntime.so "$out/$linux/"
    else
        test ! -e "$out/$win/assets/models"
        test ! -e "$out/$linux/assets/models"
    fi
    chmod -R u+rwX,go+rX "$out/$win" "$out/$linux"
    chmod 755 "$out/$linux/Xe-dua-Thong-thai"
    (cd "$out" && zip -q -r "$win.zip" "$win" && tar -czf "$linux.tar.gz" "$linux")
    files+=("$win.zip" "$linux.tar.gz")
    if [[ ${1:-} == --installer ]]; then
        bash scripts/installer.sh "$edition"
        files+=("$setup")
    fi
done
zip -q -r "$out/Xe-dua-Thong-thai-Source.zip" assets vendor scripts src tests docs Makefile HUONG-DAN.txt README.md .gitignore
files+=(Xe-dua-Thong-thai-Source.zip)
mv "$out/"{*.zip,*.tar.gz} "$root/release/"
(cd release && sha256sum "${files[@]}" > SHA256SUMS.txt)
echo "Package staging directory: $out"
