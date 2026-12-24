#pragma once
// app/sound_mix.hpp — PORT-ONLY (SOUND.md): the mixer. Pure: no device, no game; tests/sound_mix_test.cpp runs it alone.
// Three hands, one owner at a time for every slot (its `st`), so nobody waits for anybody:
//   the game     FREE -> ASKED (a clip, where, how loud) and keeps telling the slot's numbers (relaxed atomics)
//   the feeder   ASKED -> PLAY (opens the clip, first half second unpacked), keeps the ring ahead, ENDED -> FREE (closes it)
//   the mixer    PLAY -> ENDED. It never unpacks, asks for memory or waits: an empty ring is silence with a soft edge.
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>
namespace snd {
enum Group { CUES = 0, BIKE, STREET, NATURE, MUSIC, VOICES, GROUPS };
inline const char* groupName(int g) { static const char* n[] = {"cues", "bike", "street", "nature", "music", "voices"}; return g >= 0 && g < GROUPS ? n[g] : "?"; }
constexpr int RATE = 44100, SLOTS = 24, STREAMS = 2, ALL = SLOTS + STREAMS;   // STREAMS: music, stereo, two for the slow change from one to the other
constexpr int VOICE_SLOTS = 3;     // of the 24, kept for speech
constexpr int RING = 1 << 15;      // frames unpacked ahead: 0.74 s at 44100
constexpr int EAR = 64;            // frames of history for the far ear
constexpr float EAR_S = 0.0006f;   // s the sound comes later to the far ear, at most
constexpr float KEEP_S = 0.5f;     // s without a fresh "still wanted": a loop goes
constexpr float DUCK_MUSIC = 0.35f, DUCK_STREET = 0.5f, UNDER_MUSIC = 0.75f, DUCK_DOWN = 0.25f, DUCK_UP = 1.2f;   // while somebody speaks; the street under music; s down, s up
constexpr float CEILING = 0.89f;   // nothing louder than -1 dB leaves

/** a clip as the bank has it; the bytes stay where the bank keeps them */
struct Clip { const unsigned char* data = nullptr; int len = 0; std::shared_ptr<const std::string> hold; bool loop = false; int from = 0, to = 0; };

struct Slot {
  enum { FREE, ASKED, PLAY, ENDED };
  std::atomic<int> st{FREE};
  // the game's, set while FREE
  Clip clip; int group = STREET; bool loop = false; float fadeIn = 0.02f; int tag = 0; double offset = 0;
  // the game's, at any time
  std::atomic<float> gain{0}, pan{0}, dull{1}, pitch{1}, fade{0.6f}; std::atomic<uint64_t> wanted{0}; std::atomic<bool> stop{false};
  // the feeder's
  stb_vorbis* v = nullptr; int ch = 1, rate = RATE, frames = 0; std::vector<float> ring; std::atomic<uint64_t> wrote{0}, read{0}; std::atomic<bool> last{false};
  // the mixer's
  double at = 0; float env = 0, gL = 0, gR = 0, lpL = 0, lpR = 0, dullNow = 1; float ear[EAR] = {}; uint32_t earAt = 0; float dL = 0, dR = 0; bool fresh = true;
};

class Mixer {
 public:
  Slot s[ALL]; std::atomic<uint64_t> clock{0}; std::atomic<float> master{1}, group[GROUPS]; std::atomic<int> starved{0}, busyMost{0}; std::atomic<float> peak{0};
  Mixer() { for (auto& g : group) g = 1; for (Slot& x : s) x.ring.assign((size_t)RING * 2, 0.f); }
  ~Mixer() { for (Slot& x : s) if (x.v) stb_vorbis_close(x.v); }

  /** the game: a free place for this group, or -1. Music has its own two; speech has three of the 24 that nobody else gets */
  int place(int grp) const {
    const int a = grp == MUSIC ? SLOTS : grp == VOICES ? 0 : VOICE_SLOTS, b = grp == MUSIC ? ALL : grp == VOICES ? VOICE_SLOTS : SLOTS;
    for (int i = a; i < b; i++) if (s[i].st.load(std::memory_order_acquire) == Slot::FREE) return i; return -1;
  }
  void ask(int i, const Clip& c, int grp, bool loop, float fadeIn, float gain, float pan, float dull, float pitch, double offset, int tag) {
    Slot& x = s[i]; x.clip = c; x.group = grp; x.loop = loop; x.fadeIn = std::max(0.003f, fadeIn); x.offset = offset; x.tag = tag; x.gain = gain; x.pan = pan; x.dull = dull; x.pitch = pitch; x.fade = 0.6f; x.stop = false; x.wanted = clock.load(); x.st.store(Slot::ASKED, std::memory_order_release);
  }
  /** the feeder: every 100 ms or so (a thread of its own; the tests call it by hand) */
  void feed() {
    for (Slot& x : s) {
      int st = x.st.load(std::memory_order_acquire);
      if (st == Slot::ASKED) {
        int err = 0; x.v = x.clip.data ? stb_vorbis_open_memory(x.clip.data, x.clip.len, &err, nullptr) : nullptr; if (!x.v) { x.st.store(Slot::ENDED, std::memory_order_release); continue; }
        const stb_vorbis_info in = stb_vorbis_get_info(x.v); x.ch = std::min(2, in.channels); x.rate = (int)in.sample_rate; x.frames = (int)stb_vorbis_stream_length_in_samples(x.v);
        if (x.offset > 0 && x.offset < 1) stb_vorbis_seek(x.v, (unsigned)(x.offset * x.frames));
        x.wrote = 0; x.read = 0; x.last = false; x.at = 0; x.env = 0; x.gL = x.gR = x.lpL = x.lpR = 0; x.dullNow = x.dull; std::memset(x.ear, 0, sizeof x.ear); x.earAt = 0; x.fresh = true; fill(x, RING / 2); x.st.store(Slot::PLAY, std::memory_order_release);
      } else if (st == Slot::PLAY) fill(x, RING - 8);
      else if (st == Slot::ENDED) { if (x.v) stb_vorbis_close(x.v); x.v = nullptr; x.clip = Clip(); x.st.store(Slot::FREE, std::memory_order_release); }
    }
  }
  /** the device's thread: the next n frames, left right left right */
  void render(float* out, int n) {
    std::fill(out, out + 2 * n, 0.f); bool speaks = false, sings = false; int busy = 0;
    for (const Slot& x : s) if (x.st.load(std::memory_order_acquire) == Slot::PLAY) { busy++; if (x.group == VOICES && !x.stop) speaks = true; if (x.group == MUSIC && !x.stop && group[MUSIC] > 0) sings = true; }
    if (busy > busyMost) busyMost = busy; if (group[VOICES] <= 0) speaks = false;
    const float dt = (float)n / RATE; auto go = [dt](float& v, float to) { v += (to - v) * std::min(1.f, dt / (to < v ? DUCK_DOWN : DUCK_UP)); }; go(duckM, speaks ? DUCK_MUSIC : 1); go(duckS, speaks ? DUCK_STREET : sings ? UNDER_MUSIC : 1);
    for (int g = 0; g < GROUPS; g++) { const float w = group[g] * (g == MUSIC ? duckM : g == STREET || g == NATURE || g == BIKE ? duckS : 1); gNow[g] += (w - gNow[g]) * std::min(1.f, dt / 0.15f); if (first) gNow[g] = w; } first = false;
    const uint64_t now = clock.load();
    for (Slot& x : s) if (x.st.load(std::memory_order_acquire) == Slot::PLAY) one(x, out, n, now);
    clock.store(now + n);
  }
  /** the end of the chain, after the cues are in: master, a limiter that turns down at once and comes back slowly */
  void finish(float* out, int n) {
    const float m = master; float top = 0;
    for (int i = 0; i < n; i++) {
      float l = out[2 * i] * m, r = out[2 * i + 1] * m; const float a = std::max(std::fabs(l), std::fabs(r)), want = a > CEILING ? CEILING / a : 1; lim = want < lim ? want : lim + (want - lim) * 0.00006f;
      l *= lim; r *= lim; top = std::max(top, std::max(std::fabs(l), std::fabs(r))); out[2 * i] = l; out[2 * i + 1] = r;
    }
    if (top > peak) peak = top;
  }
 private:
  float duckM = 1, duckS = 1, gNow[GROUPS] = {}, lim = 1; bool first = true;
  static void fill(Slot& x, int upTo) {
    if (x.last) return; const uint64_t r = x.read.load(std::memory_order_acquire); uint64_t w = x.wrote.load(std::memory_order_relaxed); int dry = 0;
    while ((int)(w - r) < upTo - 4096 && dry < 3) {
      const int at = (int)(w & (RING - 1)), room = std::min({4096, RING - at, upTo - (int)(w - r)}); int got;
      if (x.ch == 2) got = stb_vorbis_get_samples_float_interleaved(x.v, 2, &x.ring[(size_t)at * 2], room * 2); else { float* p = &x.ring[(size_t)at]; got = stb_vorbis_get_samples_float(x.v, 1, &p, room); }
      if (got <= 0) { if (!x.loop) { x.last = true; break; } stb_vorbis_seek_start(x.v); dry++; continue; } dry = 0; w += (uint64_t)got; x.wrote.store(w, std::memory_order_release);
    }
  }
  void one(Slot& x, float* out, int n, uint64_t now) {
    const uint64_t w = x.wrote.load(std::memory_order_acquire); const bool last = x.last; const uint64_t r0 = x.read.load(std::memory_order_relaxed);
    const uint64_t since = x.wanted.load(std::memory_order_relaxed); const bool going = x.stop || (x.loop && now > since + (uint64_t)(KEEP_S * RATE));
    const float g = x.gain * gNow[x.group], pan = std::clamp((float)x.pan, -1.f, 1.f), th = (pan + 1) * 0.78539816f; const bool st = x.ch == 2; float tL = g * (st ? 1 : std::cos(th)), tR = g * (st ? 1 : std::sin(th)); const float dl = pan > 0 ? pan * EAR_S * RATE : 0, dr = pan < 0 ? -pan * EAR_S * RATE : 0;
    if (x.fresh) { x.gL = tL; x.gR = tR; x.dL = dl; x.dR = dr; x.fresh = false; }
    const float k = 1.f / (float)n, sL = (tL - x.gL) * k, sR = (tR - x.gR) * k, sdl = (dl - x.dL) * k, sdr = (dr - x.dR) * k, up = 1.f / (x.fadeIn * RATE), down = 1.f / (std::max(0.02f, (float)x.fade) * RATE);
    const double step = (double)std::clamp((float)x.pitch, 0.25f, 4.f) * x.rate / RATE; const float du = std::clamp((float)x.dull, 0.02f, 1.f), dk = (du - x.dullNow) * k; double at = x.at; uint64_t rd = r0; bool ended = false;
    for (int i = 0; i < n; i++) {
      const int64_t have = (int64_t)(w - rd); const bool dry = have < 2; if (dry && last) { ended = true; break; }
      if (going || (dry && !last)) { x.env -= down; if (x.env <= 0) { x.env = 0; if (going) { ended = true; break; } } } else if (x.env < 1) x.env = std::min(1.f, x.env + up);
      x.gL += sL; x.gR += sR; x.dL += sdl; x.dR += sdr; x.dullNow += dk; if (dry) { starved.fetch_add(1, std::memory_order_relaxed); continue; }
      const size_t a = (size_t)(rd & (RING - 1)), b = (size_t)((rd + 1) & (RING - 1)); const float f = (float)at, e = x.env; float l, r;
      if (st) { l = x.ring[a * 2] + (x.ring[b * 2] - x.ring[a * 2]) * f; r = x.ring[a * 2 + 1] + (x.ring[b * 2 + 1] - x.ring[a * 2 + 1]) * f; if (x.dullNow < 0.999f) { x.lpL += (l - x.lpL) * x.dullNow; x.lpR += (r - x.lpR) * x.dullNow; l = x.lpL; r = x.lpR; } }
      else {
        float m = x.ring[a] + (x.ring[b] - x.ring[a]) * f; x.lpL += (m - x.lpL) * x.dullNow; m = x.dullNow < 0.999f ? x.lpL : m; x.ear[x.earAt & (EAR - 1)] = m;
        auto ear = [&](float d) { const int q = (int)d; const float u = d - (float)q; const float p0 = x.ear[(x.earAt - (uint32_t)q) & (EAR - 1)], p1 = x.ear[(x.earAt - (uint32_t)q - 1) & (EAR - 1)]; return p0 + (p1 - p0) * u; }; l = ear(x.dL); r = ear(x.dR); x.earAt++;
      }
      out[2 * i] += l * x.gL * e; out[2 * i + 1] += r * x.gR * e; at += step; const int adv = (int)at; at -= adv; rd += (uint64_t)std::min<int64_t>(adv, have - 1);
    }
    x.at = at; x.read.store(rd, std::memory_order_release); if (ended) x.st.store(Slot::ENDED, std::memory_order_release);
  }
};
/** what a place does to a sound: how loud, which side, how dull. (dx, dz): to it from the ears, (fx, fz): the way they look, on the map (x east, z north) */
struct Heard { float gain = 0, pan = 0, dull = 1; };
inline Heard heard(double dx, double dy, double dz, double fx, double fz, double near, double airM = 90) {
  const double d = std::sqrt(dx * dx + dy * dy + dz * dz), flat = std::hypot(dx, dz), f = std::hypot(fx, fz); Heard h; h.gain = (float)(near / std::max(near, d));   // -6 dB for twice as far
  if (flat > 1e-3 && f > 1e-6) { const double side = (dx * fz - dz * fx) / (flat * f); h.pan = (float)(side * 0.85 * std::min(1.0, flat / std::max(1.0, near * 0.5))); const double ahead = (dx * fx + dz * fz) / (flat * f); h.dull = ahead < 0 ? (float)(1 + 0.35 * ahead * std::min(1.0, flat / near)) : 1.f; }
  h.dull = (float)std::clamp(h.dull * std::exp(-std::max(0.0, d - near) / airM), 0.04, 1.0); return h;
}
}  // namespace snd
