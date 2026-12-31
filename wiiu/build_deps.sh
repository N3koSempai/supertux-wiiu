#!/usr/bin/env bash
# Cross-builds the libraries devkitPro does not ship, into ../../deps/prefix.
# Sources are expected in ../../deps/src (git clones of the release tags):
#   SDL_image release-3.2.4, SDL_ttf release-3.2.2, fmt 11.2.0, openal-soft 1.24.3
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
DEPS="${DEPS_DIR:-$HERE/../../deps}"
LIB="${WIIU_SDL3_DIR:-$HOME/Documentos/Proyecto_WIIU}"
SDL="$LIB/workspace/portlib/stage/opt/devkitpro/portlibs/wiiu"
PREFIX="$DEPS/prefix"

build() {
  local name="$1"; shift
  "$LIB/tools/wiiu-cmake.sh" -S "$DEPS/src/$name" -B "$DEPS/build/$name" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" -DCMAKE_PREFIX_PATH="$PREFIX;$SDL" -DSDL3_DIR="$SDL/lib/cmake/SDL3" \
    -DBUILD_SHARED_LIBS=OFF -DCMAKE_PROJECT_INCLUDE="$HERE/no_pic.cmake" "$@"
  "$LIB/tools/wiiu-cmake.sh" --build "$DEPS/build/$name" -j"$(nproc)"
  cmake --install "$DEPS/build/$name"
}

# OpenAL Soft: an .rpx cannot hold thread-local variables, so they become plain globals (the game uses no per-thread context)
git -C "$DEPS/src/openal-soft" apply "$HERE/openal-soft-wiiu.patch" 2>/dev/null || git -C "$DEPS/src/openal-soft" apply --reverse --check "$HERE/openal-soft-wiiu.patch"
build fmt -DFMT_TEST=OFF -DFMT_DOC=OFF
build SDL_image -DSDLIMAGE_VENDORED=OFF -DSDLIMAGE_SAMPLES=OFF -DSDLIMAGE_TESTS=OFF -DSDLIMAGE_DEPS_SHARED=OFF \
  -DSDLIMAGE_AVIF=OFF -DSDLIMAGE_JXL=OFF -DSDLIMAGE_TIF=OFF -DSDLIMAGE_WEBP=OFF
build SDL_ttf -DSDLTTF_VENDORED=OFF -DSDLTTF_SAMPLES=OFF -DSDLTTF_PLUTOSVG=OFF
build openal-soft -DLIBTYPE=STATIC -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_BACKEND_SDL3=ON \
  -DALSOFT_REQUIRE_SDL3=ON -DALSOFT_EMBED_HRTF_DATA=OFF \
  -DCMAKE_CXX_FLAGS="-mcpu=750 -meabi -mhard-float -ffunction-sections -fdata-sections -DESPRESSO -D__WIIU__ -D__WUT__ -Dthread_local="
