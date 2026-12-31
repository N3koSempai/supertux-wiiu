// Wii U: upscalers for the world layer (the HUD and menus stay at native resolution).
#pragma once

#include <SDL3/SDL.h>
#include <string>

namespace wiiu_upscale {

enum Mode { NATIVE, BILINEAR, GSR1, FSR1, MODE_COUNT };

/** Ask for the next upscaler / preset; takes effect at the next latch(). */
void next_mode();
void next_preset();

/** Once per frame, before anything is drawn. */
void latch();

bool active(); // not native
void input_size(Uint32 out_w, Uint32 out_h, Uint32& in_w, Uint32& in_h);
std::string label();

/** Upscale the finished world (@a scene) into @a target. */
void run(SDL_GPUDevice* device, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* scene,
         Uint32 in_w, Uint32 in_h, SDL_GPUTexture* target, Uint32 out_w, Uint32 out_h,
         SDL_GPUTextureFormat target_format);

} // namespace wiiu_upscale
