// app/sound.cpp — see sound.hpp. WebAudio's envelopes (sfx.ts note) mixed by hand into sokol_audio's stream.
#if defined(ENGINE_NULL) || (defined(__linux__) && !defined(__EMSCRIPTEN__))   // (the Linux build has no window, and so no sound)
#define SOKOL_DUMMY_BACKEND
#endif
#if !defined(__APPLE__) || defined(ENGINE_NULL)
#define SOKOL_AUDIO_IMPL   // (Apple: platform_apple.mm)
#endif
#include "sokol_audio.h"
#include "sound.hpp"
#include "app.hpp"
#include "settings.hpp"
#include "../src/platform.hpp"
#include <cmath>
#include <mutex>
#include <vector>
namespace app::sound {
namespace {
enum Wave { TRIANGLE, SINE, SAW };
struct Note { double f, at, len, gain; Wave w; double to; double t = 0, phase = 0; };
constexpr double LEAD = 0.02, ATTACK = 0.01, FLOOR = 0.0001; constexpr int RATE = 44100;
std::mutex mu; std::vector<Note> notes; long cues = 0; float peak = 0; bool open_ = false, failed = false;
/** the next `n` samples of everything that sounds */
void mix(float* out, int n, double rate) {
  std::lock_guard<std::mutex> g(mu); std::fill(out, out + n, 0.f); const double dt = 1 / rate;
  for (Note& v : notes) for (int i = 0; i < n; i++, v.t += dt) {
    const double t = v.t - v.at; if (t < 0) continue; if (t > v.len) break;
    const double f = v.to > 0 ? v.f * std::pow(v.to / v.f, t / v.len) : v.f, gain = t < ATTACK ? v.gain * t / ATTACK : v.gain * std::pow(FLOOR / v.gain, (t - ATTACK) / (v.len - ATTACK));
    v.phase += f * dt; v.phase -= std::floor(v.phase); const double p = v.phase, s = v.w == SINE ? std::sin(p * 6.283185307179586) : v.w == SAW ? 2 * p - 1 : p < 0.25 ? 4 * p : p < 0.75 ? 2 - 4 * p : 4 * p - 4; out[i] += (float)(s * gain);
  }
  for (int i = 0; i < n; i++) { peak = std::max(peak, std::fabs(out[i])); out[i] = std::min(1.f, std::max(-1.f, out[i])); }
  notes.erase(std::remove_if(notes.begin(), notes.end(), [](const Note& v) { return v.t > v.at + v.len; }), notes.end());
}
void stream(float* b, int frames, int channels) { static std::vector<float> mono; if (channels == 1) return mix(b, frames, saudio_sample_rate()); mono.resize((size_t)frames); mix(mono.data(), frames, saudio_sample_rate()); for (int i = 0; i < frames; i++) for (int c = 0; c < channels; c++) b[i * channels + c] = mono[(size_t)i]; }
bool on() { return settings::get("sound", 1.0) > 0; }
void ready() {   // a window only; the first cue opens the device (the browser: at the start, so that its first click may wake it)
  if (open_ || failed || args().mode != WINDOW) return; saudio_desc d{}; d.sample_rate = RATE; d.num_channels = 1; d.stream_cb = stream; saudio_setup(&d); open_ = saudio_isvalid(); failed = !open_; if (open_) platformAudioMix();
}
void cue(std::initializer_list<Note> v) {
  cues++; if (!on()) return; ready(); { std::lock_guard<std::mutex> g(mu); if (notes.size() < 64) for (Note n : v) { n.at += LEAD; notes.push_back(n); } }
  if (!open_) { std::vector<float> b(512); for (int i = 0; i < 2 * RATE / 512; i++) mix(b.data(), 512, RATE); }   // no device (a test): played into nothing, so its level can be asked
}
}
void chime(int stars) { static const double F[] = {523.25, 659.25, 783.99, 1046.5}; const int n = std::max(1, std::min(4, stars - 1)); for (int i = 0; i < n; i++) cue({{F[i], i * 0.11, 0.6, 0.12, TRIANGLE, 0}}); }
void pickup() { cue({{587.33, 0, 0.18, 0.1, TRIANGLE, 0}, {880, 0.08, 0.3, 0.1, TRIANGLE, 0}}); }
void bump() { cue({{150, 0, 0.22, 0.25, SINE, 55}}); }
void spoiled() { cue({{392, 0, 0.5, 0.1, SAW, 196}}); }
void levelUp() { static const double F[] = {523.25, 659.25, 783.99, 1046.5, 783.99, 1046.5}; for (int i = 0; i < 6; i++) cue({{F[i], i * 0.09 + (i > 3 ? 0.08 : 0), i == 5 ? 0.7 : 0.25, 0.11, TRIANGLE, 0}}); }
void step(double seq) {
#ifdef __EMSCRIPTEN__
  if (on()) ready();
#endif
  static double last = -1; if (last >= 0 && seq > last) bump(); last = seq;
}
long played() { return cues; } float level() { std::lock_guard<std::mutex> g(mu); return peak; }
}  // namespace app::sound
