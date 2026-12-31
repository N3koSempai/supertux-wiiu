// Wii U: where each frame's time goes, written to the SD card.
#pragma once

#include <SDL3/SDL.h>
#include <atomic>
#include <cstdio>
#include <string>

namespace wiiu_perf {

/** Times in ms, except the counters at the end. */
enum Slot {
  LOGIC, DRAW, VSYNC, SUBMIT, GPU_WAIT, UPLOAD_WAIT, READBACK, AUDIO, SWITCH,
  IMAGES, PARSING, SOUNDS,
  RENDER, PASSCPU, UPLOAD,
  STEPS, DRAW_CALLS, PASSES, VERTEX_KB, SLOT_COUNT
};
constexpr const char* NAMES[SLOT_COUNT] = {
  "logic", "draw", "vsync", "submit", "gpuwait", "uploadwait", "readback", "audio", "switch",
  "images", "parsing", "sounds", "render", "passcpu", "upload", "steps", "drawcalls", "passes", "vertexkb"
};

/** In thousandths, so that other threads can add to them. */
inline std::atomic<Uint32> slots[SLOT_COUNT];

inline void add(Slot slot, double value) { slots[slot] += static_cast<Uint32>(value * 1000.0); }
inline void add_ns(Slot slot, Uint64 ns) { slots[slot] += static_cast<Uint32>(ns / 1000); }

struct Timer
{
  const Slot slot;
  const Uint64 start = SDL_GetTicksNS();
  ~Timer() { add_ns(slot, SDL_GetTicksNS() - start); }
};

/** Lines waiting to be written to the card. */
inline std::string pending;
inline SDL_Mutex* pending_mutex = SDL_CreateMutex();

inline void note(const std::string& line)
{
  SDL_LockMutex(pending_mutex);
  if (pending.size() < 64 * 1024)
    pending += line + "\n";
  SDL_UnlockMutex(pending_mutex);
}

/** Notes what took more than 10 ms. */
struct Slow
{
  const char* kind;
  const std::string name;
  const Uint64 start = SDL_GetTicksNS();
  ~Slow()
  {
    const Uint64 now = SDL_GetTicksNS();
    if (now - start < 10000000ull)
      return;
    char head[64];
    std::snprintf(head, sizeof(head), "%s t=%.1f ms=%.0f ", kind,
                  static_cast<double>(now) / 1e9, static_cast<double>(now - start) / 1e6);
    note(head + name);
  }
};

/** The card is slow: it is written from another thread, not the game's. */
inline int write_lines(void* data)
{
  std::string* text = static_cast<std::string*>(data);
  const Uint64 start = SDL_GetTicksNS();
  if (std::FILE* file = std::fopen("/vol/external01/supertux_perf.txt", "a"))
  {
    std::fputs(text->c_str(), file);
    std::fclose(file);
  }
  delete text;
  char line[48];
  std::snprintf(line, sizeof(line), "SDWRITE ms=%.0f", static_cast<double>(SDL_GetTicksNS() - start) / 1e6);
  note(line);
  return 0;
}

/** Call after each frame drawn. An average every 3 s, and every frame over 50 ms. */
inline void frame(const std::string& mode)
{
  static Uint64 last = SDL_GetTicksNS(), window = last, written = last;
  static double sum[SLOT_COUNT] = {}, total = 0.0, worst = 0.0;
  static int frames = 0, slow_lines = 0;

  const Uint64 now = SDL_GetTicksNS();
  const double ms = static_cast<double>(now - last) / 1e6;
  last = now;

  double value[SLOT_COUNT];
  for (int i = 0; i < SLOT_COUNT; i++)
  {
    value[i] = static_cast<double>(slots[i].exchange(0)) / 1000.0;
    sum[i] += value[i];
  }
  total += ms;
  worst = ms > worst ? ms : worst;
  frames++;

  auto describe = [](const double* v, double scale) {
    std::string text;
    char item[48];
    for (int i = 0; i < SLOT_COUNT; i++)
    {
      std::snprintf(item, sizeof(item), " %s=%.1f", NAMES[i], v[i] * scale);
      text += item;
    }
    return text;
  };
  char head[96];
  if (ms > 50.0 && slow_lines < 300)
  {
    slow_lines++;
    std::snprintf(head, sizeof(head), "SLOW t=%.1f frame=%.0f |", static_cast<double>(now) / 1e9, ms);
    note(head + describe(value, 1.0));
  }
  if (now - window >= 3000000000ull)
  {
    std::snprintf(head, sizeof(head), "AVG t=%.0f fps=%.1f frame=%.1f worst=%.0f |",
                  static_cast<double>(now) / 1e9, frames * 1000.0 / total, total / frames, worst);
    note(head + describe(sum, 1.0 / frames) + " | " + mode);
    for (double& s : sum)
      s = 0.0;
    total = worst = 0.0;
    frames = 0;
    window = now;
  }
  if (now - written >= 6000000000ull)
  {
    std::string* text = new std::string();
    SDL_LockMutex(pending_mutex);
    text->swap(pending);
    SDL_UnlockMutex(pending_mutex);
    SDL_Thread* writer = text->empty() ? nullptr : SDL_CreateThread(write_lines, "perf log", text);
    if (writer)
      SDL_DetachThread(writer);
    else
      delete text;
    written = now;
  }
}

} // namespace wiiu_perf
