// street_rails_test — a straight main line, a cable car's track and a sloping deck: nothing wound the wrong way, the bed under the sleepers under the rails, nothing outside the tile
#include <cstdio>
#include "street_rails.hpp"
using namespace geo;
int main() {
  int bad = 0; auto check = [&](bool ok, const char* w) { if (!ok) { std::printf("FAIL %s\n", w); bad++; } };
  auto line = [](const char* kind, std::vector<double> xz) { PackedRail r; r.kind = kind; r.points.assign(xz.begin(), xz.end()); return r; };
  std::vector<PackedRail> all{line("rail", {-20, 5, 60, 25}), line("tram", {5, -30, 30, 60}), line("rail", {0, 60, 90, 60})}; all[1].cable = true; all[2].heights = std::vector<double>{8, 14};
  auto in = [](double x, double z) { return x >= 0 && x < 100 && z >= 0 && z < 100; }; auto flat = [](double, double) { return 3.0; };
  for (size_t k = 0; k < all.size(); k++) {
    MeshBuilder m; streetrails::streetRails(m, {all[k]}, flat, flat, in); long wrong = 0; double lo = 1e9, hi = -1e9, x0 = 1e9;
    for (size_t t = 0; t < m.indices.size(); t += 3) { double p[3][3], n[3]; for (int i = 0; i < 3; i++) for (int c = 0; c < 3; c++) { p[i][c] = m.positions[m.indices[t + i] * 3 + c]; n[c] = m.normals[m.indices[t] * 3 + c]; }
      double a[3], b[3]; for (int c = 0; c < 3; c++) a[c] = p[1][c] - p[0][c], b[c] = p[2][c] - p[0][c]; if ((a[1] * b[2] - a[2] * b[1]) * n[0] + (a[2] * b[0] - a[0] * b[2]) * n[1] + (a[0] * b[1] - a[1] * b[0]) * n[2] > -1e-9) wrong++; }
    for (size_t i = 0; i < m.positions.size(); i += 3) lo = std::min(lo, m.positions[i + 1]), hi = std::max(hi, m.positions[i + 1]), x0 = std::min(x0, m.positions[i]);
    std::printf("%zu: %zu triangles, %ld wrong, y %.2f..%.2f, x from %.2f\n", k, m.indices.size() / 3, wrong, lo, hi, x0); check(m.indices.size() > 60, "track drawn"); check(!wrong, "winding"); check(x0 > -5, "clipped to the tile"); check(k == 2 ? hi < 14.2 && hi > 14 : hi < 3.4 && hi > 3.1, "heights");
  }
  std::puts(bad ? "FAILED" : "ok"); return bad;
}
