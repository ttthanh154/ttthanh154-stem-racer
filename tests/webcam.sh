#!/usr/bin/env bash
# Offline Linux test. SDL's device access is mocked, color conversion is real.
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -f "$build/webcam-test"; rmdir "$build"' EXIT
wrap=()
for fn in GetTicksNS GetCameras GetCameraName GetCameraSupportedFormats OpenCamera \
          GetCameraPermissionState CloseCamera AcquireCameraFrame ReleaseCameraFrame; do
    wrap+=("-Wl,--wrap=SDL_$fn")
done
"${CXX:-g++}" -std=c++20 -Wall -Wextra -Isrc -Ivendor -Ivendor/SDL3/include \
    tests/webcam.cpp src/webcam.cpp "${wrap[@]}" vendor/SDL3/linux/libSDL3.so.0 \
    -Wl,-rpath,"$PWD/vendor/SDL3/linux" -o "$build/webcam-test"
SDL_CAMERA_DRIVER=dummy "$build/webcam-test"
