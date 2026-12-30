// skinned_glb_test — geo/skinned_glb.hpp on the real animals: bone data finite, rest size sane, feet near the ground, the walk moves the legs and loops
#include <cstdio>
#include <fstream>
#include <sstream>
#include "skinned_glb.hpp"
#include "zoo_species.hpp"
int main() {
  int checks = 0, bad = 0; auto ok = [&](bool b, const std::string& w) { checks++; if (!b) { bad++; std::printf("  FAIL %s\n", w.c_str()); } };
  for (const auto& sp : geo::zoo::species()) {
    std::ifstream f("public/models/" + sp.file, std::ios::binary); std::stringstream ss; ss << f.rdbuf(); const auto g = geo::SkinnedGlb::load(ss.str(), {"idle", "browse", "walk"}, 30); const size_t n = g.positions.size() / 3; bool fin = true; for (float v : g.bones) fin = fin && std::isfinite(v); ok(fin, sp.name + " finite"); ok(g.clips.size() == (sp.name == "flamingo" ? 2u : 3u), sp.name + " clips");
    double lo[3] = {1e9, 1e9, 1e9}, hi[3] = {-1e9, -1e9, -1e9}, o[3]; for (size_t v = 0; v < n; v++) { g.skin(v, 0, o); for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], o[k]); hi[k] = std::max(hi[k], o[k]); } } const double H = (hi[1] - lo[1]) * sp.size; ok(H > 0.15 && H < 6.5, sp.name + " height"); ok(std::fabs(lo[1]) * sp.size < 0.12 * H, sp.name + " feet");
    double move = 0, loop = 0, stepMax = 0; const auto& c = g.clips.back(); double a[3], b[3], e[3]; for (size_t v = 0; v < n; v += 7) { g.skin(v, c.at, o); g.skin(v, c.at + c.frames / 2, a); g.skin(v, c.at + c.frames - 1, b); g.skin(v, c.at + 1, e); auto d = [](const double* p, const double* q) { return std::sqrt((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2])); }; move = std::max(move, d(o, a)); loop = std::max(loop, d(o, b)); stepMax = std::max(stepMax, d(o, e)); }
    ok(move * sp.size > 0.01, sp.name + " moves"); ok(loop < move + 1e-6 || loop < stepMax * 4, sp.name + " loops"); std::printf("  %-9s %dx%d rows  %.2f x %.2f x %.2f m  lowest %.3f  clip moves %.2f loops %.3f step %.3f\n", sp.name.c_str(), g.nJoints * 3, g.nFrames, (hi[0] - lo[0]) * sp.size, H, (hi[2] - lo[2]) * sp.size, lo[1] * sp.size, move * sp.size, loop * sp.size, stepMax * sp.size);
  }
  std::printf("skinned_glb: %d checks, %d failed\n", checks, bad); return bad ? 1 : 0;
}
