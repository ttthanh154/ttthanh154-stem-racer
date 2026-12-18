#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
mkdir -p release
files=(Xe-dua-Thong-thai-Windows-x64.zip Xe-dua-Thong-thai-Linux-x64.tar.gz Xe-dua-Thong-thai-Source.zip)
if [[ ${1:-} == --installer ]]; then
    bash scripts/installer.sh
    files+=(setup.exe)
fi
out=$(mktemp -d)
win="Xe-dua-Thong-thai-Windows-x64"
linux="Xe-dua-Thong-thai-Linux-x64"
for name in "$win" "$linux"; do
    mkdir -p "$out/$name"
    cp -R assets HUONG-DAN.txt "$out/$name/"
done
cp build/windows/{Xe-dua-Thong-thai.exe,SDL3.dll} "$out/$win/"
cp build/portable/{Xe-dua-Thong-thai,libSDL3.so.0} "$out/$linux/"
chmod -R u+rwX,go+rX "$out"
chmod 755 "$out/$linux/Xe-dua-Thong-thai"
(cd "$out" && zip -q -r "$win.zip" "$win" && tar -czf "$linux.tar.gz" "$linux")
zip -q -r "$out/Xe-dua-Thong-thai-Source.zip" assets vendor scripts src docs Makefile HUONG-DAN.txt README.md .gitignore
mv "$out/"{*.zip,*.tar.gz} "$root/release/"
(cd release && sha256sum "${files[@]}" > SHA256SUMS.txt)
echo "Package staging directory: $out"
