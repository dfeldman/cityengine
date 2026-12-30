// players_test — geo/sim/players.hpp against runtime/golden/out/players.json (golden/players.ts)
#include <cstdio>
#include <fstream>
#include <sstream>
#include "json.hpp"
#include "sim/players.hpp"
using namespace geo;
int main() {
  std::ifstream f("runtime/golden/out/players.json"); if (!f) { std::printf("FAIL no golden\n"); return 1; } std::stringstream ss; ss << f.rdbuf(); const Json G = Json::parse(ss.str());
  std::vector<PackedCourt> courts; for (const Json& c : G["courts"].a) { PackedCourt p; p.sport = c["sport"].s; p.x = c["x"].n; p.z = c["z"].n; p.heading = c["heading"].n; p.len = c["len"].n; p.wid = c["wid"].n; p.half = c["half"].b; courts.push_back(p); }
  sim::players::CourtPlayers cp; long checks = 0, bad = 0; double worst = 0; size_t row = 0;
  auto near = [&](double a, double b, const char* w) { checks++; const double e = std::fabs(a - b); worst = std::max(worst, e); if (!(e < 1e-9) && ++bad <= 12) std::printf("  FAIL %s row %zu: %.12g want %.12g\n", w, row, a, b); };
  for (int k = 0; k < 90 * 30; k++) {
    const auto ws = cp.update(k % 200 == 199 ? 0.21 : 1.0 / 30, {0, 0}, courts); if (k % 30) continue;
    const Json& R = G["rows"].a[row]; const auto& W = R["w"].a; const auto& B = R["b"].a; near((double)ws.size() * 6, (double)W.size(), "players"); near((double)cp.balls.size() * 7, (double)B.size(), "balls"); if (bad) break;
    for (size_t i = 0; i < ws.size(); i++) { const double v[6] = {(double)ws[i]->id, ws[i]->at.x, ws[i]->at.z, ws[i]->heading, ws[i]->speed, ws[i]->phase}; for (int j = 0; j < 6; j++) near(v[j], W[i * 6 + j].n, "walker"); }
    for (size_t i = 0; i < cp.balls.size(); i++) { const auto& b = cp.balls[i]; const double v[7] = {b.x, b.z, b.y, b.d, b.colour[0], b.colour[1], b.colour[2]}; for (int j = 0; j < 7; j++) near(v[j], B[i * 7 + j].n, "ball"); }
    if (k == 0) for (size_t i = 0; i < ws.size(); i++) { const auto& L = R["looks"].a[i].a; near(ws[i]->height, L[0].n, "height"); const std::string* s[4] = {&ws[i]->look.skin, &ws[i]->look.hair, &ws[i]->look.top, &ws[i]->look.bottom}; for (int j = 0; j < 4; j++) { checks++; if (*s[j] != L[j + 1].s && ++bad <= 12) std::printf("  FAIL look %s want %s\n", s[j]->c_str(), L[j + 1].s.c_str()); } }
    row++; if (bad > 12) break;
  }
  std::printf("players: %ld checks, %ld failed, worst %.2g\n", checks, bad, worst); return bad ? 1 : 0;
}
