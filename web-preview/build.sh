#!/bin/sh
set -e
: "${FM1_WASI_SDK:?set FM1_WASI_SDK to the extracted wasi-sdk dir}"
CC="$FM1_WASI_SDK/bin/clang"
cd "$(dirname "$0")/.."
"$CC" --sysroot="$FM1_WASI_SDK/share/wasi-sysroot" \
    -std=c11 -O2 -fwrapv -fno-fast-math -ffp-contract=off -DFM1_HOST_TEST -DVOYAGE_HIRES \
    -mexec-model=reactor \
    -Wl,--strip-all -Wl,--export-memory -Wl,-z,stack-size=131072 \
    -Wl,--initial-memory=4194304 -Wl,--max-memory=33554432 \
    -I src/voyage -I src/voyage/fm1 \
    -o web-preview/voyage.wasm \
    web-preview/sim_host.c \
    src/voyage/voyage.c \
    src/voyage/fm1/panel_bind.c \
    src/voyage/fm1/screen_bind.c \
    src/voyage/fm1/audio_bind.c
echo "built web-preview/voyage.wasm"
