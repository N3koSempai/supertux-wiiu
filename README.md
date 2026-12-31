# SuperTux for Wii U

[SuperTux](https://github.com/SuperTux/supertux) running on Wii U as a native homebrew application, with selectable GPU upscaling.

- **Engine:** SuperTux 2 (C++17), based on [supertux-remastered](https://github.com/peter5235252/supertux-remastered) at commit `f2f6989`.
- **Rendering:** SDL3 `SDL_gpu` on GX2, using [wiiu-sdl3-gx2](https://github.com/N3koSempai/wiiu-sdl3-gx2).
- **Upscaling:** bilinear, Snapdragon GSR 1 and FSR 1.0, from [wiiu-upscalers](https://github.com/N3koSempai/wiiu-upscalers).
- **Audio:** OpenAL Soft on the SDL3 backend.
- **Packaging:** a single self-contained `.wuhb` for Aroma.

## Upscalers

The level is rendered at a reduced resolution and upscaled to 1080p. HUD and menus are drawn at native resolution.

| Mode | Input → output | FPS | Frame time | Upscaler GPU cost* |
|---|---|---|---|---|
| Native (no upscaler) | 1920x1080 | 50 | 20.0 ms | – |
| Bilinear | 1280x720 → 1920x1080 | 59 | 18.3 ms | 1.11 ms |
| Snapdragon GSR 1, Quality 1.5x | 1280x720 → 1920x1080 | 57 | 17.7 ms | 6.93 ms |
| Snapdragon GSR 1, Balanced 1.7x | 1129x635 → 1920x1080 | 56 | 17.8 ms | – |
| FSR 1.0, Quality 1.5x | 1280x720 → 1920x1080 | 35 | 28.3 ms | 17.23 ms |

FPS and frame time are medians from the in-game timing log during level gameplay on a Wii U with 1080p TV output, VSync on (60 FPS cap), loading intervals excluded.

\* Isolated GPU pass cost at 720p → 1080p, as measured in [wiiu-upscalers](https://github.com/N3koSempai/wiiu-upscalers).

Presets: Ultra Quality 1.3x, Quality 1.5x, Balanced 1.7x, Performance 2x. The selection is saved between runs, and an on-screen label shows input and output resolution, upscaler and preset.

## Wii U work

- Precompiled GX2 shaders (`.gsh`) built from the engine's SPIR-V.
- Big-endian support for audio samples and file reading.
- Two vertex buffers alternate between frames, which avoids a full buffer copy per frame. Native 1080p went from 28 to 50 FPS.
- Sprite frames are loaded with the level, and music is decoded in smaller chunks, to reduce stutter.
- On-screen FPS counter and a frame timing log at `sd:/supertux_perf.txt`.

## Building (Linux)

Requirements:

- [devkitPro](https://devkitpro.org) with devkitPPC, wut and the portlibs (PhysFS, FreeType, HarfBuzz, FriBidi, libpng, Ogg, Vorbis, zlib, curl, GLM).
- `spirv-cross` and `pkg-config`.
- A checkout of [wiiu-sdl3-gx2](https://github.com/N3koSempai/wiiu-sdl3-gx2), prepared with:

  ```bash
  tools/fetch-externals.sh
  tools/build-sdl.sh
  tools/build-portlib.sh
  tools/build-cafeglsl-wiiu.sh
  ```

Then:

```bash
git clone https://github.com/N3koSempai/supertux-wiiu.git
cd supertux-wiiu
git submodule update --init external/sexp-cpp external/tinygettext external/simplesquirrel

# libraries that devkitPro does not ship, next to the repository
mkdir -p ../deps/src
git clone --depth 1 -b release-3.2.4 https://github.com/libsdl-org/SDL_image ../deps/src/SDL_image
git clone --depth 1 -b release-3.2.2 https://github.com/libsdl-org/SDL_ttf ../deps/src/SDL_ttf
git clone --depth 1 -b 11.2.0 https://github.com/fmtlib/fmt ../deps/src/fmt
git clone --depth 1 -b 1.24.3 https://github.com/kcat/openal-soft ../deps/src/openal-soft

export WIIU_SDL3_DIR=/path/to/wiiu-sdl3-gx2
./wiiu/build_deps.sh
./wiiu/build.sh
```

## Installing

Copy `wiiu/dist/supertux.wuhb` to `sd:/wiiu/apps/` and start it from the Aroma menu.

## Controls (GamePad)

| Input | Action |
|---|---|
| Left stick / D-pad | Move |
| B | Jump, select in menus |
| Y | Action |
| A | Back in menus |
| L / R | Peek left / right |
| − | Use stored item |
| + | Pause |
| R3 (hold) + R | Next upscaler |
| R3 (hold) + L | Next preset |

## Credits and license

SuperTux is developed by the [SuperTux Team](https://github.com/SuperTux/supertux); see [ATTRIBUTION.md](ATTRIBUTION.md). The fork this port starts from is by [peter5235252](https://github.com/peter5235252/supertux-remastered); its README is kept in [README.upstream.md](README.upstream.md).

- Code: [GPL-3.0](LICENSE.txt) or later, including the Wii U changes.
- Game data: CC BY-SA.
- Upscaler code: [wiiu-upscalers](https://github.com/N3koSempai/wiiu-upscalers) by n3kosempai, Apache 2.0 ([NOTICE](wiiu/upscale/licenses/wiiu-upscalers-NOTICE.txt)). FSR 1.0 (MIT) and Snapdragon GSR 1 (BSD-3-Clause) keep their [own licenses](wiiu/upscale/licenses).

Unofficial homebrew, for testing only.
