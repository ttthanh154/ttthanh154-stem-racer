#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
mkdir -p release
files=(Giai-do-Tri-luc-Windows-x64.zip Giai-do-Tri-luc-Linux-x64.tar.gz Giai-do-Tri-luc-Source.zip)
if [[ ${1:-} == --installer ]]; then
    bash scripts/installer.sh
    files+=(setup.exe)
fi
out=$(mktemp -d)
win="Giai-do-Tri-luc-Windows-x64"
linux="Giai-do-Tri-luc-Linux-x64"
for name in "$win" "$linux"; do
    mkdir -p "$out/$name"
    cp -R assets HUONG-DAN.txt "$out/$name/"
done
cp build/windows/{Giai-do-Tri-luc.exe,SDL3.dll} "$out/$win/"
cp build/portable/{Giai-do-Tri-luc,libSDL3.so.0} "$out/$linux/"
chmod -R u+rwX,go+rX "$out"
chmod 755 "$out/$linux/Giai-do-Tri-luc"
(cd "$out" && zip -q -r "$win.zip" "$win" && tar -czf "$linux.tar.gz" "$linux")
zip -q -r "$out/Giai-do-Tri-luc-Source.zip" assets vendor scripts src docs Makefile HUONG-DAN.txt README.md .gitignore
mv "$out/"{*.zip,*.tar.gz} "$root/release/"
(cd release && sha256sum "${files[@]}" > SHA256SUMS.txt)
echo "Package staging directory: $out"
