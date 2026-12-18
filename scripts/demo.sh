#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
frames=$(mktemp -d)
mkdir -p release
out=release/Xe-dua-Thong-thai-demo.mp4
if [[ ${1:-} == --menu ]]; then
    export STEM_MENU_ONLY=1
    out=release/Xe-dua-Thong-thai-Menu.mp4
elif [[ ${1:-} == --highlights ]]; then
    export STEM_HIGHLIGHTS=1
    out=release/Xe-dua-Thong-thai-1.4.mp4
fi
echo "Frames: $frames"
STEM_MOVIE=1 STEM_TEST_GPU=1 SDL_VIDEO_DRIVER=offscreen ./build/portable/Xe-dua-Thong-thai --self-test "$frames"
ffmpeg -nostdin -y -framerate 60 -start_number 10000 -i "$frames/%05d.bmp" \
  -f f32le -ar 32000 -ac 2 -i "$frames/demo.f32" -c:v libx264 -preset fast \
  -pix_fmt yuv420p -threads 4 -crf 17 -c:a aac -ar 48000 -b:a 160k \
  -movflags +faststart -shortest "$out"
