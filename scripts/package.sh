#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
mkdir -p release
files=(STEM-Racer-Windows-x64.zip STEM-Racer-Linux-x64.tar.gz STEM-Racer-Source.zip)
if [[ ${1:-} == --installer ]]; then
    bash scripts/installer.sh
    files+=(setup.exe)
fi
out=$(mktemp -d)
win="STEM-Racer-Windows-x64"
linux="STEM-Racer-Linux-x64"
for name in "$win" "$linux"; do
    mkdir -p "$out/$name"
    cp -R assets HUONG-DAN.txt "$out/$name/"
done
cp build/windows/{STEM-Racer.exe,SDL3.dll} "$out/$win/"
cp build/portable/{STEM-Racer,libSDL3.so.0} "$out/$linux/"
chmod -R u+rwX,go+rX "$out"
chmod 755 "$out/$linux/STEM-Racer"
(cd "$out" && zip -q -r "$win.zip" "$win" && tar -czf "$linux.tar.gz" "$linux")
zip -q -r "$out/STEM-Racer-Source.zip" assets vendor scripts src docs Makefile HUONG-DAN.txt README.md .gitignore
mv "$out/"{*.zip,*.tar.gz} "$root/release/"
(cd release && sha256sum "${files[@]}" > SHA256SUMS.txt)
echo "Package staging directory: $out"
