// tests/sound_mix_test.cpp — the mixer and the bank alone (SOUND.md): a made-up tone in every group, sides, distance, the turning down under speech, places, loops that go, cost.
//   on builder: g++ -std=c++20 -O2 -Iengine/third_party/stb tests/sound_mix_test.cpp -lz -o /tmp/smt && /tmp/smt build/live/sound/bank
#include "../engine/app/sound_bank.hpp"
#undef STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
#undef L
#undef C
#undef R
#include <chrono>
#include <ctime>
using namespace snd; static int bad = 0;
#define OK(c, ...) do { const bool ok_ = (c); std::printf("%s ", ok_ ? "ok " : "BAD"); std::printf(__VA_ARGS__); std::puts(""); bad += !ok_; } while (0)
struct Lv { float l = 0, r = 0, pk = 0; };
static Lv run(Mixer& m, double s, bool keep = true) { Lv v; std::vector<float> b(1024); double l = 0, r = 0; const int n = (int)(s * RATE / 512); for (int i = 0; i < n; i++) { m.feed(); if (keep) for (Slot& x : m.s) x.wanted = m.clock.load(); m.render(b.data(), 512); m.finish(b.data(), 512); for (int k = 0; k < 512; k++) { l += b[2 * k] * b[2 * k]; r += b[2 * k + 1] * b[2 * k + 1]; v.pk = std::max({v.pk, std::fabs(b[2 * k]), std::fabs(b[2 * k + 1])}); } } v.l = (float)std::sqrt(l / n / 512); v.r = (float)std::sqrt(r / n / 512); return v; }
static int playing(const Mixer& m) { int n = 0; for (auto& x : m.s) n += x.st == Slot::PLAY; return n; }
int main(int argc, char** argv) {
  auto load = [&](const char* n) { std::string e, f = std::string(argc > 1 ? argv[1] : ".") + "/" + n + ".bank"; auto s = std::make_shared<std::string>(); std::ifstream in(f, std::ios::binary); std::stringstream q; q << in.rdbuf(); *s = q.str(); auto b = Bank::open(s, e); OK(!!b, "bank %s %s %zu clips", n, e.c_str(), b ? b->rows.size() : 0); return b; };
  auto T = load("test"); if (!T) return 1; int seconds = 0;
  for (const char* n : {"shared", "paris", "sf"}) if (auto b = load(n)) for (const Row& r : b->rows) { int e = 0; const Clip c = b->clip(r); stb_vorbis* v = stb_vorbis_open_memory(c.data, c.len, &e, nullptr); const float s = v ? stb_vorbis_stream_length_in_seconds(v) : 0; if (std::fabs(s - r.sec) > 0.05) OK(false, "%s: %.2f s, the index says %.2f", r.id.c_str(), s, r.sec); seconds += (int)s; if (v) stb_vorbis_close(v); }
  std::printf("    %d s in the banks\n", seconds);
  auto play = [&](Mixer& m, const std::string& name, int take, float g = 1, float pan = 0) { const Row& r = T->rows[(size_t)T->takes[name][(size_t)take]]; const int i = m.place(r.group); if (i >= 0) m.ask(i, T->clip(r), r.group, r.loop(), 0.05f, g, pan, 1, 1, 0, 0); return i; };
  for (int g = BIKE; g < GROUPS; g++) { Mixer m; const std::string n = std::string("tone.") + groupName(g); play(m, n, 0); run(m, 0.3); const Lv a = run(m, 1); m.group[g] = 0; run(m, 1.5); const Lv b = run(m, 0.5); m.group[g] = 1; m.master = 0; const Lv c = run(m, 0.5); OK(a.l > 0.05 && b.l < 1e-3 && c.pk == 0, "%s sounds %.3f, its switch off %.5f, all off %.5f", n.c_str(), a.l, b.l, c.pk); }
  { Mixer m; play(m, "tone.street", 0, 1, 1); const Lv v = run(m, 1); OK(v.r > 20 * v.l, "right: %.4f %.4f", v.l, v.r); }
  { const Heard e = heard(10, 0, 0, 0, 1, 4), w = heard(-10, 0, 0, 0, 1, 4), f = heard(80, 0, 0, 0, 1, 4), n = heard(40, 0, 0, 0, 1, 4); OK(e.pan > 0.7 && w.pan < -0.7, "riding north, the east is on the right: %.2f %.2f", e.pan, w.pan); OK(std::fabs(n.gain / f.gain - 2) < 0.01 && f.dull < n.dull, "twice as far: half as loud, duller"); }
  { Mixer m; play(m, "tone.music", 0); play(m, "tone.street", 0, 0.5f); run(m, 1.5); const float a = run(m, 1).l; for (auto& x : m.s) x.gain = x.group == VOICES ? 0.f : (float)x.gain; const int i = play(m, "tone.voices", 0, 0); (void)i; run(m, 1); const float b = run(m, 1).l; OK(b < 0.55f * a, "music and street go down while somebody speaks: %.3f to %.3f", a, b); run(m, 9); const float c = run(m, 1).l; OK(c > 0.95f * a, "and come back: %.3f", c); }
  { Mixer m; const int a = play(m, "tone.music", 0); run(m, 1); const int b = play(m, "tone.music", 1); m.s[a].fade = 4; m.s[a].stop = true; run(m, 2); const int both = playing(m); run(m, 4); OK(a != b && a >= SLOTS && both == 2 && playing(m) == 1, "one song melts into the next"); OK(T->rows[(size_t)T->takes["tone.music"][0]].area == "park" && T->rows[(size_t)T->takes["tone.voices"][1]].lang == "fr" && T->rows[(size_t)T->takes["tone.voices"][1]].text == "un son", "area, language and text come through"); }
  { Mixer m; int n = 0; while (play(m, "tone.street", 0, 0.05f) >= 0) n++; int v = 0; while (play(m, "tone.voices", 0, 0.05f) >= 0) v++; OK(n == SLOTS - VOICE_SLOTS && v == VOICE_SLOTS, "places: %d for all, %d kept for speech", n, v); run(m, 0.5); run(m, 1.3, false); run(m, 0.1); int left = 0; for (auto& x : m.s) left += x.st == Slot::PLAY && x.group == STREET; OK(left == 0, "loops nobody asks for any more are gone"); }
  { Mixer m; for (int i = 0; i < SLOTS; i++) play(m, i < SLOTS - VOICE_SLOTS ? "tone.street" : "tone.voices", 0, 1); const Lv v = run(m, 2); OK(v.pk <= CEILING + 1e-4, "24 at full: never over %.2f (%.3f), empty rings %d", CEILING, v.pk, (int)m.starved); }
  { auto S = load("shared"); Mixer m; std::vector<std::string> n; for (auto& t : S->takes) if (S->rows[(size_t)t.second[0]].loop()) n.push_back(t.first); for (int i = 0; i < 21; i++) { const Row& r = S->rows[(size_t)S->takes[n[(size_t)i % n.size()]][0]]; const int at = m.place(STREET); m.ask(at, S->clip(r), STREET, true, 0.1f, 0.2f, 0.3f, 0.5f, 1.05f, 0.3, 0); }
    std::vector<float> b(1024); double fe = 0, mi = 0; auto now = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }; const int N = 20 * RATE / 512; for (int i = 0; i < N; i++) { const double a = now(); if (i % 8 == 0) m.feed(); const double c = now(); for (Slot& x : m.s) x.wanted = m.clock.load(); m.render(b.data(), 512); m.finish(b.data(), 512); fe += c - a; mi += now() - c; } OK((fe + mi) / 20 < 0.05, "21 loops at once: unpacking %.2f %%, mixing %.2f %% of one core; empty %d", fe * 5, mi * 5, (int)m.starved); }
  std::printf("%s\n", bad ? "BAD" : "ALL OK"); return bad;
}
