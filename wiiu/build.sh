#!/usr/bin/env bash
# Builds SuperTux for the Wii U. Run wiiu/build_deps.sh once before.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$HERE/.."
DEPS="${DEPS_DIR:-$HERE/../../deps}"
LIB="${WIIU_SDL3_DIR:-$HOME/Documentos/Proyecto_WIIU}"
SDL="$LIB/workspace/portlib/stage/opt/devkitpro/portlibs/wiiu"
PORTS="${DEVKITPRO:-$HOME/devkitpro}/portlibs"
BUILD="$HERE/build"

# devkitPro's .pc files point to /opt/devkitpro, wherever it is installed: use corrected copies
rm -rf "$DEPS/pc"; mkdir -p "$DEPS/pc"
for pc in "$PORTS"/ppc/lib/pkgconfig/*.pc "$PORTS"/wiiu/lib/pkgconfig/*.pc; do
  sed "s#/opt/devkitpro#$(dirname "$PORTS")#g" "$pc" > "$DEPS/pc/$(basename "$pc")"
done
export PKG_CONFIG_LIBDIR="$DEPS/pc:$DEPS/prefix/lib/pkgconfig"

# Everything the game reads goes inside the .wuhb
rm -rf "$BUILD/content" "$BUILD/supertux2.wuhb"
mkdir -p "$BUILD/content" "$HERE/dist"
cp -a "$ROOT"/data/. "$BUILD/content/"
"$HERE/build_shaders.sh" "$BUILD/content/shader"

"$LIB/tools/wiiu-cmake.sh" -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$DEPS/prefix;$SDL;$PORTS/wiiu;$PORTS/ppc" \
  -DCMAKE_FIND_ROOT_PATH="$DEPS/prefix;$SDL;$PORTS/wiiu;$PORTS/ppc" \
  -DSDL3_DIR="$SDL/lib/cmake/SDL3" \
  -DENABLE_NETWORKING=OFF -DENABLE_DISCORD=OFF -DSUPERTUX_PCH=OFF -DSUPERTUX_LTO=OFF -DBUILD_TESTING=OFF -DCMAKE_PROJECT_INCLUDE="$HERE/no_pic.cmake" \
  -DPKG_CONFIG_USE_CMAKE_PREFIX_PATH=OFF -DPKG_CONFIG_EXECUTABLE="$(command -v pkg-config)" -DSQ_DISABLE_INSTALLER=ON -DSSQ_BUILD_INSTALL=OFF
"$LIB/tools/wiiu-cmake.sh" --build "$BUILD" -j"$(nproc)" "$@"
cp "$BUILD/supertux2.wuhb" "$HERE/dist/supertux.wuhb"
echo "OK: $HERE/dist/supertux.wuhb"
