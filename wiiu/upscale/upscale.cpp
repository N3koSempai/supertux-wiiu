// Wii U: bilinear, Snapdragon GSR 1 and FSR 1.0 for the world layer.
#include "upscale.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "util/log.hpp"
#include "video/gpu/gpu_pipeline.hpp"
#include "video/gpu/gpu_shader.hpp"

extern "C" void wiiu_fsr1_constants(uint32_t easu[16], uint32_t rcas[4], float, float, float, float);

namespace wiiu_upscale {
namespace {

const char* const SETTINGS = "/vol/external01/wiiu/save/supertux/upscaler.txt";
const char* const MODE_NAMES[] = { "Native", "Bilinear", "Snapdragon GSR 1", "FSR 1.0" };
const char* const PRESET_NAMES[] = { "Ultra Quality 1.3x", "Quality 1.5x", "Balanced 1.7x", "Performance 2x" };
const float PRESET_SCALES[] = { 1.3f, 1.5f, 1.7f, 2.0f };
constexpr int PRESET_COUNT = 4;
constexpr SDL_GPUTextureFormat RGBA16F = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;

int s_mode = NATIVE;
int s_preset = 1; // 1280x720 at 1080p
int s_next_mode = NATIVE;
int s_next_preset = 1;
bool s_loaded = false;
Uint32 s_in_w = 0, s_in_h = 0, s_out_w = 0, s_out_h = 0;

// GPU objects
SDL_GPUDevice* s_device = nullptr;
SDL_GPUTextureFormat s_format = SDL_GPU_TEXTUREFORMAT_INVALID;
SDL_GPUSampler* s_linear = nullptr;
SDL_GPUGraphicsPipeline *s_present, *s_gsr1, *s_easu, *s_rcas;
SDL_GPUTexture* s_easu_target;
Uint32 s_built_out_w = 0, s_built_out_h = 0;

void load_settings()
{
  s_loaded = true;
  if (std::FILE* file = std::fopen(SETTINGS, "r"))
  {
    int mode = 0, preset = 0;
    if (std::fscanf(file, "%d %d", &mode, &preset) == 2 && mode >= 0 && mode < MODE_COUNT &&
        preset >= 0 && preset < PRESET_COUNT)
    {
      s_mode = s_next_mode = mode;
      s_preset = s_next_preset = preset;
    }
    std::fclose(file);
  }
}

void save_settings()
{
  if (std::FILE* file = std::fopen(SETTINGS, "w"))
  {
    std::fprintf(file, "%d %d\n", s_next_mode, s_next_preset);
    std::fclose(file);
  }
}

SDL_GPUGraphicsPipeline* pipeline(const char* name, Uint32 samplers, Uint32 uniforms,
                                  SDL_GPUTextureFormat format)
{
  const std::string base = std::string("shader/wiiu_") + name;
  GPUShader vertex(s_device, base + ".vert", SDL_GPU_SHADERSTAGE_VERTEX, 0, 0);
  GPUShader fragment(s_device, base + ".frag", SDL_GPU_SHADERSTAGE_FRAGMENT, samplers, uniforms);

  SDL_GPUColorTargetDescription target{};
  target.format = format;

  SDL_GPUGraphicsPipelineCreateInfo info{};
  info.vertex_shader = vertex.get();
  info.fragment_shader = fragment.get();
  info.vertex_input_state = GPUPipeline::empty_vertex_input_state();
  info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
  info.target_info.color_target_descriptions = &target;
  info.target_info.num_color_targets = 1;

  SDL_GPUGraphicsPipeline* result = SDL_CreateGPUGraphicsPipeline(s_device, &info);
  if (!result)
    throw std::runtime_error(std::string("upscaler pipeline ") + name + ": " + SDL_GetError());
  return result;
}

SDL_GPUTexture* texture(Uint32 w, Uint32 h, SDL_GPUTextureFormat format)
{
  SDL_GPUTextureCreateInfo info{};
  info.type = SDL_GPU_TEXTURETYPE_2D;
  info.format = format;
  info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
  info.width = w;
  info.height = h;
  info.layer_count_or_depth = 1;
  info.num_levels = 1;
  SDL_GPUTexture* result = SDL_CreateGPUTexture(s_device, &info);
  if (!result)
    throw std::runtime_error(std::string("upscaler texture: ") + SDL_GetError());
  return result;
}

void release(SDL_GPUTexture*& t)
{
  if (t)
    SDL_ReleaseGPUTexture(s_device, t);
  t = nullptr;
}

/** Create what the current mode needs, and only that: memory is tight. */
void prepare()
{
  if (!s_linear)
  {
    SDL_GPUSamplerCreateInfo info{};
    info.min_filter = info.mag_filter = SDL_GPU_FILTER_LINEAR;
    info.address_mode_u = info.address_mode_v = info.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    s_linear = SDL_CreateGPUSampler(s_device, &info);
  }
  if (!s_present)
    s_present = pipeline("present", 1, 1, s_format);
  if (s_mode == GSR1 && !s_gsr1)
    s_gsr1 = pipeline("sgsr1", 1, 1, s_format);
  if (s_mode == FSR1 && !s_easu)
  {
    s_easu = pipeline("easu", 1, 1, RGBA16F);
    s_rcas = pipeline("rcas", 1, 1, s_format);
  }
  if (s_built_out_w != s_out_w || s_built_out_h != s_out_h)
    release(s_easu_target);
  if (s_mode == FSR1 && !s_easu_target)
    s_easu_target = texture(s_out_w, s_out_h, RGBA16F);
  s_built_out_w = s_out_w;
  s_built_out_h = s_out_h;
}

void fullscreen(SDL_GPUCommandBuffer* cmd, SDL_GPUGraphicsPipeline* p, SDL_GPUTexture* target,
                SDL_GPUTexture* const* sources, Uint32 count, const void* uniforms, Uint32 size)
{
  SDL_GPUColorTargetInfo info{};
  info.texture = target;
  info.load_op = SDL_GPU_LOADOP_DONT_CARE;
  info.store_op = SDL_GPU_STOREOP_STORE;
  SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &info, 1, nullptr);
  if (!pass)
    return;
  SDL_BindGPUGraphicsPipeline(pass, p);
  SDL_GPUTextureSamplerBinding bindings[1];
  for (Uint32 i = 0; i < count; i++)
    bindings[i] = { sources[i], s_linear };
  SDL_BindGPUFragmentSamplers(pass, 0, bindings, count);
  SDL_PushGPUFragmentUniformData(cmd, 0, uniforms, size);
  SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
  SDL_EndGPURenderPass(pass);
}

void present(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* source, SDL_GPUTexture* target)
{
  const float u[4] = { static_cast<float>(s_out_w), static_cast<float>(s_out_h), 0.0f, 0.0f };
  fullscreen(cmd, s_present, target, &source, 1, u, sizeof(u));
}

} // namespace

void next_mode()
{
  s_next_mode = (s_next_mode + 1) % MODE_COUNT;
  save_settings();
}

void next_preset()
{
  s_next_preset = (s_next_preset + 1) % PRESET_COUNT;
  save_settings();
}

void latch()
{
  if (!s_loaded)
    load_settings();
  if (s_mode != s_next_mode || s_preset != s_next_preset)
  {
    s_mode = s_next_mode;
    s_preset = s_next_preset;
  }
}

bool active() { return s_mode != NATIVE; }

void input_size(Uint32 out_w, Uint32 out_h, Uint32& in_w, Uint32& in_h)
{
  const float scale = active() ? PRESET_SCALES[s_preset] : 1.0f;
  in_w = std::max(1u, static_cast<Uint32>(std::lround(static_cast<float>(out_w) / scale)));
  in_h = std::max(1u, static_cast<Uint32>(std::lround(static_cast<float>(out_h) / scale)));
  s_in_w = in_w;
  s_in_h = in_h;
  s_out_w = out_w;
  s_out_h = out_h;
}

std::string label()
{
  char text[128];
  const bool on = active();
  std::snprintf(text, sizeof(text), "%ux%u -> %ux%u | %s%s%s",
                static_cast<unsigned>(on ? s_in_w : s_out_w), static_cast<unsigned>(on ? s_in_h : s_out_h),
                static_cast<unsigned>(s_out_w), static_cast<unsigned>(s_out_h),
                MODE_NAMES[s_mode], on ? " | " : "", on ? PRESET_NAMES[s_preset] : "");
  return text;
}

void run(SDL_GPUDevice* device, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* scene,
         Uint32 in_w, Uint32 in_h, SDL_GPUTexture* target, Uint32 out_w, Uint32 out_h,
         SDL_GPUTextureFormat target_format)
{
  s_device = device;
  s_format = target_format;
  s_in_w = in_w;
  s_in_h = in_h;
  s_out_w = out_w;
  s_out_h = out_h;

  try
  {
    prepare();
  }
  catch (const std::exception& err)
  {
    // Show the world anyway, and go back to native from the next frame on
    log_warning << err.what() << std::endl;
    s_next_mode = NATIVE;
    SDL_GPUBlitInfo blit{};
    blit.source.texture = scene;
    blit.source.w = in_w;
    blit.source.h = in_h;
    blit.destination.texture = target;
    blit.destination.w = out_w;
    blit.destination.h = out_h;
    blit.filter = SDL_GPU_FILTER_LINEAR;
    SDL_BlitGPUTexture(cmd, &blit);
    return;
  }

  switch (s_mode)
  {
    case GSR1:
    {
      const float u[8] = { 1.0f / in_w, 1.0f / in_h, static_cast<float>(in_w), static_cast<float>(in_h),
                           static_cast<float>(out_w), static_cast<float>(out_h), 0.0f, 0.0f };
      fullscreen(cmd, s_gsr1, target, &scene, 1, u, sizeof(u));
      break;
    }
    case FSR1:
    {
      uint32_t easu[16], rcas[4];
      wiiu_fsr1_constants(easu, rcas, static_cast<float>(in_w), static_cast<float>(in_h),
                          static_cast<float>(out_w), static_cast<float>(out_h));
      fullscreen(cmd, s_easu, s_easu_target, &scene, 1, easu, sizeof(easu));
      fullscreen(cmd, s_rcas, target, &s_easu_target, 1, rcas, sizeof(rcas));
      break;
    }
    default:
      present(cmd, scene, target);
      break;
  }
}

} // namespace wiiu_upscale
