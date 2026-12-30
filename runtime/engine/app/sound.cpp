// app/sound.cpp — see sound.hpp, SOUND.md. The cues (WebAudio's envelopes, sfx.ts note) and the street (geo/sound_scene.hpp through sound_mix.hpp) into sokol_audio's stream.
// GP_SOUND=1: the street on whatever the settings say; GP_SOUND=off: as the switch "All sound" off. GP_SOUNDREC=file.wav: no device, what would be heard goes into the file in the ride's own time, and into file.wav.txt what began when.
#if defined(ENGINE_NULL) || (defined(__linux__) && !defined(__EMSCRIPTEN__))   // (the Linux build has no window, and so no sound)
#define SOKOL_DUMMY_BACKEND
#endif
#if !defined(__APPLE__) || defined(ENGINE_NULL)
#define SOKOL_AUDIO_IMPL   // (Apple: platform_apple.mm)
#endif
#include "sokol_audio.h"
#include "sound.hpp"
#include "sound_bank.hpp"
#include "../../geo/sound_scene.hpp"
#include "../../godot/src/ride_port.h"
#include "app.hpp"
#include "settings.hpp"
#include "../src/platform.hpp"
#include <cmath>
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <vector>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
/** may the page make sound yet? A browser wants a click or a key first: on this page, or on the splash (splash.js leaves "tapped"). Any trouble: no, and the game rides on without sound */
EM_JS(int, sound_touched, (void), {
  try {
    if (!Module.soundTouch) {
      const t = Module.soundTouch = { on: sessionStorage.getItem("tapped") === "1" };
      for (const e of ["pointerdown", "touchend", "keydown"]) addEventListener(e, () => { t.on = true; }, { capture: true, passive: true });
    }
    return Module.soundTouch.on ? 1 : 0;
  } catch (e) { return 0; }
});
EM_JS(void, sound_unhook, (void), { if (Module._saudio_node) Module._saudio_node.onaudioprocess = null; });   // (a call already on its way finds no mixer)
#endif
namespace app::sound {
namespace {
enum Wave { TRIANGLE, SINE, SAW };
struct Note { double f = 0, at = 0, len = 0, gain = 0; Wave w = SINE; double to = 0, t = 0, phase = 0; };
constexpr double LEAD = 0.02, ATTACK = 0.01, FLOOR = 0.0001; constexpr int RATE = snd::RATE, BLOCK = 512;
struct NoteSlot { std::atomic<bool> on{false}; Note n; }; NoteSlot notes[64];   // the game fills one that is off, the mixer turns it off again: nobody waits
long cues = 0; bool open_ = false, failed = false; std::unique_ptr<snd::Mixer> mx;   // made when the first sound is wanted
snd::Mixer& mixer() { if (!mx) mx.reset(new snd::Mixer()); return *mx; }
std::atomic<double> mixS{0}, feedS{0}, playedS{0}; double clockS() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
/** the next `n` samples of everything that sounds, left and right */
void mix(float* out, int n, double rate) {
  const double t0 = clockS(); mx->render(out, n); const double dt = 1 / rate; const float cg = mx->group[snd::CUES];
  for (NoteSlot& q : notes) { if (!q.on.load(std::memory_order_acquire)) continue; Note& v = q.n; for (int i = 0; i < n; i++, v.t += dt) {
    const double t = v.t - v.at; if (t < 0) continue; if (t > v.len) break;
    const double f = v.to > 0 ? v.f * std::pow(v.to / v.f, t / v.len) : v.f, gain = t < ATTACK ? v.gain * t / ATTACK : v.gain * std::pow(FLOOR / v.gain, (t - ATTACK) / (v.len - ATTACK));
    v.phase += f * dt; v.phase -= std::floor(v.phase); const double p = v.phase, s = v.w == SINE ? std::sin(p * 6.283185307179586) : v.w == SAW ? 2 * p - 1 : p < 0.25 ? 4 * p : p < 0.75 ? 2 - 4 * p : 4 * p - 4; out[2 * i] += (float)(s * gain) * cg; out[2 * i + 1] += (float)(s * gain) * cg;
  } if (v.t > v.at + v.len) q.on.store(false, std::memory_order_release); }
  mx->finish(out, n); mixS = mixS + (clockS() - t0); playedS = playedS + n * dt;
}
void stream(float* b, int frames, int channels) {
  if (!mx) { std::fill(b, b + frames * channels, 0.f); return; }
#ifdef __EMSCRIPTEN__
  if (channels == 2) { for (int at = 0; at < frames; at += BLOCK) mix(b + 2 * at, std::min(BLOCK, frames - at), saudio_sample_rate()); return; }
#endif
  static float two[BLOCK * 2]; if (channels == 2) return mix(b, frames, saudio_sample_rate());
  for (int at = 0; at < frames;) { const int n = std::min(BLOCK, frames - at); mix(two, n, saudio_sample_rate()); for (int i = 0; i < n; i++) for (int c = 0; c < channels; c++) b[(at + i) * channels + c] = channels == 1 ? (two[2 * i] + two[2 * i + 1]) * .5f : c < 2 ? two[2 * i + c] : 0; at += n; }
}
/** the switches. sound.all is over everything: off, and no device is open, no bank read, nothing mixed */
const char* recTo() { static const char* f = std::getenv("GP_SOUNDREC"); return f && *f ? f : nullptr; }
bool all() { static const char* e = std::getenv("GP_SOUND"); return !(e && *e == 'o') && settings::get("sound.all", 1.0) > 0; }
bool on() { return all() && settings::get("sound", 1.0) > 0; }
double street() { static const char* e = std::getenv("GP_SOUND"); return !all() ? 0 : e && *e ? std::atof(e) : settings::get("sound.street", 0.0); }
void ready() {   // a window only; the first sound opens the device
#ifdef __EMSCRIPTEN__
  if (!open_ && !recTo() && !sound_touched()) return;
#endif
  mixer(); if (open_ || failed || recTo() || args().mode != WINDOW) return; saudio_desc d{};
#ifdef __EMSCRIPTEN__
  d.buffer_frames = 4096;   // the page's own thread mixes, between two pictures: enough for a slow one
#endif
  d.sample_rate = RATE; d.num_channels = 2; d.stream_cb = stream; saudio_setup(&d); open_ = saudio_isvalid(); failed = !open_; if (open_) platformAudioMix();
}
void cue(std::initializer_list<Note> v) {
  cues++; if (!on()) return; ready(); for (Note n : v) for (NoteSlot& q : notes) if (!q.on.load(std::memory_order_acquire)) { n.at += LEAD; q.n = n; q.on.store(true, std::memory_order_release); break; }
  if (!open_ && !recTo()) { std::vector<float> b(BLOCK * 2); for (int i = 0; i < 2 * RATE / BLOCK; i++) mix(b.data(), BLOCK, RATE); }   // no device (a test): played into nothing, so its level can be asked
}
// ---- the street (geo/sound_scene.hpp says what, this plays it) ----
struct Live { snd::Want w; int slot = -1, tag = 0; float side = 0; uint64_t seen = 0; const snd::Row* r = nullptr; };
struct Street {
  snd::Scene scene; snd::World w; std::vector<snd::Want> want, later; std::vector<Live> live; std::vector<std::shared_ptr<snd::Bank>> banks; std::map<std::string, int> lastTake; std::thread feeder, loader; std::atomic<bool> run{false}, loaded{false}; bool asked = false;
  double t = 0, next = 0, gameS = 0, gameMost = 0; long frames = 0; int tags = 0; uint64_t round = 0; std::FILE *wav = nullptr, *log = nullptr; double recS = 0, owed = 0; uint32_t seed = 5; std::map<std::string, long> count;
};
Street* st = nullptr;
std::pair<snd::Bank*, const std::vector<int>*> clipOf(const std::string& n) { for (auto i = st->banks.rbegin(); i != st->banks.rend(); ++i) if (auto k = (*i)->takes.find(n); k != (*i)->takes.end()) return {i->get(), &k->second}; return {nullptr, nullptr}; }
void load_(std::string city) {   // (its own thread: the browser fetches here, and only now)
  std::string e; for (const std::string& n : {std::string("shared"), city}) { auto b = snd::Bank::read(n, e); if (b) st->banks.push_back(b); else std::fprintf(stderr, "SOUND %s\n", e.c_str()); }
  std::string conf; if (!geo::datafs::read("runtime/tune/sound/zones.conf", conf) || conf.empty()) { conf.clear(); for (auto& b : st->banks) conf += b->conf; }
  st->scene.conf(conf); st->scene.has = [](const std::string& n) { return clipOf(n).first != nullptr; }; st->loaded = true;
}
void load(std::string city) { try { load_(city); } catch (const std::exception& x) { std::fprintf(stderr, "SOUND %s\n", x.what()); st->banks.clear(); st->loaded = true; } }   // (no sound, but a ride)
void place(Live& l, bool first) {
  snd::Slot& s = mx->s[l.slot]; const snd::Want& w = l.w; float g = w.level * l.r->gain, pan = l.side, dull = 1; if (w.placed) { const snd::Heard h = snd::heard(w.x - st->w.x, w.y - st->w.y - 1.6, w.z - st->w.z, std::sin(st->w.heading), std::cos(st->w.heading), l.r->near); g *= h.gain; pan = h.pan; dull = h.dull; }
  const float p = w.pitch * (l.side > 0 ? 1.013f : l.side < 0 ? .988f : 1); if (first) { mx->ask(l.slot, clipOf(w.clip).first->clip(*l.r), w.group, w.loop, w.fadeIn, g, pan, dull, p, w.loop ? ((st->seed = st->seed * 1664525u + 1013904223u) >> 8) / 16777216.0 * .9 : 0, l.tag); s.fade = w.fadeOut; }
  else { s.gain = g; s.pan = pan; s.dull = dull; s.pitch = p; s.fade = w.fadeOut; s.wanted = mx->clock.load(); }
}
void begin(const snd::Want& w, float side) {
  auto [b, t] = clipOf(w.clip); if (!b) return; const int slot = mx->place(w.group); if (slot < 0) return; int& last = st->lastTake[w.clip];
  int k = (int)(((st->seed = st->seed * 1664525u + 1013904223u) >> 8) % t->size()); if (k == last - 1 && t->size() > 1) k = (k + 1) % (int)t->size(); last = k + 1;
  Live l; l.w = w; l.slot = slot; l.tag = ++st->tags; l.side = side; l.seen = st->round; l.r = &b->rows[(size_t)(*t)[(size_t)k]]; place(l, true); st->live.push_back(l); st->count[w.clip]++;
  if (st->log) { const snd::Slot& s = mx->s[slot]; std::fprintf(st->log, "%.1f %s %s pan=%.2f gain=%.3f zone=%s\n", st->recS, l.r->id.c_str(), snd::groupName(w.group), (float)s.pan, (float)s.gain, st->scene.zone.c_str()); }
}
void record(double dt) {
  std::vector<float> b(BLOCK * 2); std::vector<int16_t> o(BLOCK * 2); st->owed += std::min(dt, .5) * RATE;
  while (st->owed >= BLOCK) { st->owed -= BLOCK; mx->feed(); mix(b.data(), BLOCK, RATE); for (size_t i = 0; i < o.size(); i++) o[i] = (int16_t)std::lround(b[i] * 32767); std::fwrite(o.data(), 4, BLOCK, st->wav); st->recS += (double)BLOCK / RATE; }
}
void wavHead(uint32_t bytes) { std::fseek(st->wav, 0, SEEK_SET); auto u = [](uint32_t v, int n) { std::fwrite(&v, 1, (size_t)n, st->wav); }; std::fwrite("RIFF", 1, 4, st->wav); u(bytes + 36, 4); std::fwrite("WAVEfmt ", 1, 8, st->wav); u(16, 4); u(1, 2); u(2, 2); u(RATE, 4); u(RATE * 4, 4); u(4, 2); u(16, 2); std::fwrite("data", 1, 4, st->wav); u(bytes, 4); }
/** everything goes: the device is given back, the banks and the unpackers are dropped */
void shut() {
#ifdef __EMSCRIPTEN__
  sound_unhook(); if (st && st->asked && !st->loaded) { if (open_) { saudio_shutdown(); open_ = false; } return; }   // (banks still coming: the page must not wait for them; step() asks again)
#endif
  if (st) { st->run = false; if (st->feeder.joinable()) st->feeder.join(); if (st->loader.joinable()) st->loader.join(); if (st->wav) { wavHead((uint32_t)(st->recS * RATE) * 4); std::fclose(st->wav); std::fclose(st->log); } }
  if (open_) { saudio_shutdown(); open_ = false; } if (st) { delete st; st = nullptr; } mx.reset(); for (NoteSlot& q : notes) q.on = false; failed = false;
}
/** the street alone goes, the cues stay */
void hush() { if (!st || !mx) return; for (Live& l : st->live) if (mx->s[l.slot].tag == l.tag) mx->s[l.slot].stop = true; st->live.clear(); st->later.clear(); }
void streetStep(godot::RidePort* r, double dt) {
  const double level = street(); if (level <= 0) { hush(); return; } const double t0 = clockS(); ready(); if (!open_ && !recTo()) return;
  if (!st) st = new Street(); Street& s = *st;
  if (!s.asked) { s.asked = true; const std::string c = r->sound_city(); if (recTo()) { s.wav = std::fopen(recTo(), "wb+"); s.log = std::fopen((std::string(recTo()) + ".txt").c_str(), "w"); if (!s.wav || !s.log) { std::fprintf(stderr, "SOUND cannot write %s\n", recTo()); std::exit(1); } wavHead(0); load(c); } else s.loader = std::thread(load, c); }
  if (!s.loaded) return; const double t1 = clockS(); if (!recTo() && !s.run) { s.run = true; s.feeder = std::thread([] { while (st->run) { const double a = clockS(); mx->feed(); feedS = feedS + (clockS() - a); std::this_thread::sleep_for(std::chrono::milliseconds(10)); } }); }
  const float bike = (float)settings::get("sound.bike", 1.0), nature = (float)settings::get("sound.nature", 1.0); mx->group[snd::BIKE] = (float)level * bike; mx->group[snd::STREET] = (float)level; mx->group[snd::NATURE] = (float)level * nature; mx->group[snd::MUSIC] = (float)settings::get("sound.music", 0.0); mx->group[snd::VOICES] = (float)settings::get("sound.voices", 0.0);
  const bool go = r->sound_world(s.w, false); s.t = s.w.t;   // (false: paused, nothing is wanted)
  if (!go) hush(); else {
    if (s.t < s.next - 5) s.next = s.t;
    if (s.t >= s.next) {
      s.next = s.t + .2; s.round++; r->sound_world(s.w, true); s.scene.look(s.w, s.want);
      if (s.log && s.round % 25 == 1) { auto n = [&](const std::vector<snd::Mover>& v) { double d = 999; for (auto& m : v) d = std::min(d, std::hypot(m.x - s.w.x, m.z - s.w.z)); return d; }; std::fprintf(s.log, "%.1f # at=%.0f,%.0f looks=%.2f busker=%.0f train=%.0f cars=%zu\n", s.recS, s.w.x, s.w.z, s.w.heading, n(s.w.busks), n(s.w.trains), s.w.cars.size()); }
      for (const snd::Want& w : s.want) { if (!w.loop) { s.later.push_back(w); s.later.back().delay += (float)s.t; continue; } bool found = false; for (Live& l : s.live) if (l.w.key == w.key && l.w.loop && l.w.clip == w.clip) { l.w = w; l.seen = s.round; found = true; } if (!found) { if (w.wide) { begin(w, -.75f); begin(w, .75f); } else begin(w, 0); } }
    }
    for (size_t i = 0; i < s.later.size();) if (s.later[i].delay <= s.t) { const snd::Want w = s.later[i]; s.later.erase(s.later.begin() + (long)i); begin(w, 0); } else i++;
    for (size_t i = 0; i < s.live.size();) { Live& l = s.live[i]; snd::Slot& q = mx->s[l.slot]; const int state = q.st; if (q.tag != l.tag || state == snd::Slot::FREE || state == snd::Slot::ENDED) { s.live.erase(s.live.begin() + (long)i); continue; } if (l.w.loop && l.seen != s.round) { q.fade = l.w.fadeOut; q.stop = true; s.live.erase(s.live.begin() + (long)i); continue; } l.w.x += l.w.vx * dt; l.w.z += l.w.vz * dt; place(l, false); i++; }
  }
  (void)t0; const double ms = clockS() - t1; s.gameS += ms; s.gameMost = std::max(s.gameMost, ms); s.frames++; if (s.wav) record(dt);
}
}
void chime(int stars) { static const double F[] = {523.25, 659.25, 783.99, 1046.5}; const int n = std::max(1, std::min(4, stars - 1)); for (int i = 0; i < n; i++) cue({{F[i], i * 0.11, 0.6, 0.12, TRIANGLE, 0}}); }
void pickup() { cue({{587.33, 0, 0.18, 0.1, TRIANGLE, 0}, {880, 0.08, 0.3, 0.1, TRIANGLE, 0}}); }
void bump() { cue({{150, 0, 0.22, 0.25, SINE, 55}}); }
void spoiled() { cue({{392, 0, 0.5, 0.1, SAW, 196}}); }
void levelUp() { static const double F[] = {523.25, 659.25, 783.99, 1046.5, 783.99, 1046.5}; for (int i = 0; i < 6; i++) cue({{F[i], i * 0.09 + (i > 3 ? 0.08 : 0), i == 5 ? 0.7 : 0.25, 0.11, TRIANGLE, 0}}); }
void step(godot::RidePort* r, double dt) {
  static double last = -1; const double seq = r->hud().bumpSeq; if (!all()) { if (mx || open_ || st) shut(); last = seq; return; }
#ifdef __EMSCRIPTEN__
  if (on()) ready();
#endif
  if (last >= 0 && seq > last) bump(); last = seq; streetStep(r, dt);
}
long played() { return cues; } float level() { return mx ? (float)mx->peak : 0; }
std::string report() {
  char b[400]; const double p = std::max(1e-9, (double)playedS); std::snprintf(b, sizeof b, "RIDE-STREETSOUND open=%d all=%d street=%.2f mixed_s=%.1f mix_pct=%.2f feed_s=%.2f frame_ms=%.3f most_ms=%.2f places_most=%d empty=%d zone=%s", open_, all(), street(), (double)playedS, 100 * mixS / p, (double)feedS, st && st->frames ? 1000 * st->gameS / st->frames : 0.0, st ? 1000 * st->gameMost : 0.0, mx ? (int)mx->busyMost : 0, mx ? (int)mx->starved : 0, st ? st->scene.zone.c_str() : "-");
  std::string o = b; if (st) for (auto& c : st->count) o += " " + c.first + ":" + std::to_string(c.second); if (st) shut(); return o;
}
}  // namespace app::sound
#undef STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
