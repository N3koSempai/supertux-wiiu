#!/usr/bin/env bash
# Builds the Wii U .gsh shaders from the prebuilt SPIR-V in data/shader.
# WIIU_SDL3_DIR: checkout of wiiu-sdl3-gx2 with CafeGLSL already built.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LIB="${WIIU_SDL3_DIR:-$HOME/Documentos/Proyecto_WIIU}"
OUT="${1:?output directory}"
BIN="$ROOT/data/shader"
export GLSLCOMPILER="${GLSLCOMPILER:-$LIB/workspace/cafeglsl-wiiu/repo/build-host/cafecompiler/glslcompiler}"
mkdir -p "$OUT"

"$LIB/tools/wiiu-shaderc" -q -vs "$BIN/gpu_textured.vert.spv" -fs "$BIN/gpu_textured.frag.spv" -o "$OUT/gpu_textured.gsh"
"$LIB/tools/wiiu-shaderc" -q -vs "$BIN/gpu_fullscreen.vert.spv" -fs "$BIN/gpu_fsr_rcas.frag.spv" -o "$OUT/gpu_fsr_rcas.gsh"
cp "$OUT/gpu_fsr_rcas.gsh" "$OUT/gpu_fullscreen.gsh" # the fullscreen vertex shader

# FSR's EASU needs textureGather, which the Latte compiler does not support. The pipeline is still
# created at startup, so give it a stand-in; FSR itself is turned off in the game on the Wii U.
cp "$OUT/gpu_fsr_rcas.gsh" "$OUT/gpu_fsr_easu.gsh"

# Upscalers (wiiu/upscale): one .gsh per pass, both stages inside
UP="$ROOT/wiiu/upscale/shaders"
up() { "$LIB/tools/wiiu-shaderc" -q -vs "$1" -fs "$2" -o "$OUT/wiiu_$3.gsh"; }
for n in present sgsr1 easu rcas; do up "$UP/full.vert" "$UP/$n.frag" "$n"; done
