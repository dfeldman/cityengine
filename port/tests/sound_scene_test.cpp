// tests/sound_scene_test.cpp — geo/sound_scene.hpp with made-up rides: zones, gaps, wheels. Built as sound_mix_test.cpp; argument: any, run where tune/sound/zones.conf is.
#include "../geo/sound_scene.hpp"
#include <cstdio>
#include <fstream>
using namespace snd; static int bad = 0;
#define OK(c, ...) do { const bool ok_ = (c); std::printf("%s ", ok_ ? "ok " : "BAD"); std::printf(__VA_ARGS__); std::puts(""); bad += !ok_; } while (0)
int main() {
  std::ifstream f("tune/sound/zones.conf"); std::stringstream q; q << f.rdbuf(); Scene s; s.conf(q.str()); OK(s.zones.size() == 11 && s.spots.size() > 10 && !s.complaints, "zones %zu, spots %zu, lines not understood %d", s.zones.size(), s.spots.size(), s.complaints);
  Places park; Ring r; r.kind = A_PARK; r.p = {500, -200, 900, -200, 900, 200, 500, 200}; r.x0 = 500; r.x1 = 900; r.z0 = -200; r.z1 = 200; park.rings.push_back(r); World w; w.city = "paris"; w.places = {&park}; w.surface = "asphalt"; w.speed = 7; w.working = true; std::vector<Want> out; std::map<std::string, int> n, m; std::map<std::string, double> last, gap; std::string z0; int turns = 0; size_t most = 0;
  for (int i = 0; i < 5 * 1800; i++) { w.t = i * .2; w.x = std::fabs(std::fmod(w.t * 7, 2000) - 1000); s.look(w, out); if (s.zone != z0) turns++, z0 = s.zone; most = std::max(most, out.size()); for (auto& o : out) { n[o.clip]++; if (!o.loop) { if (last.count(o.clip)) { double& g = gap[o.clip]; const double d = w.t - last[o.clip]; g = g == 0 ? d : std::min(g, d); } last[o.clip] = w.t; } } }
  OK(n["birds"] > 100 && n["blackbird"] > 3 && n["bed.far"] > 100, "half an hour in and out of a park: birds %d, blackbird %d", n["birds"], n["blackbird"]); OK(gap["blackbird"] > 8, "a blackbird leaves %.0f s at least", gap["blackbird"]); OK(turns < 40 && turns > 8, "the zone turned %d times", turns); OK(most < 14, "at most %zu wants at once", most);
  w.coasting = true; w.working = false; int clicks = 0; for (int i = 0; i < 50; i++) { w.t += .2; s.look(w, out); for (auto& o : out) clicks += o.clip == "click"; } OK(clicks > 200 && clicks <= 245, "at most 24 a second, coasting 10 s at 25 km/h: %d clicks", clicks);
  w.speed = 0; w.coasting = false; s.look(w, out); int b = 0; for (auto& o : out) b += o.group == G_BIKE; OK(b == 0, "standing still the bike is silent"); std::printf("%s\n", bad ? "BAD" : "ALL OK"); return bad;
}
