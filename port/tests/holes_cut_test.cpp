// The holes in the ground (geo/surfaces/holes.hpp, hole_cut.hpp) on a made-up sheet: nothing left inside a ring, nothing lost outside it, a
// wall under every metre of the rim, a floor as large as the hole; and nobody at the rim's height is let down to the floor.
#include <cstdio>
#include "mesh_builder.hpp"
#include "surfaces/hole_cut.hpp"
using namespace geo;

static int bad = 0;
static void expect(bool ok, const char* what) { if (!ok) { bad++; std::printf("FAIL %s\n", what); } }
static double areaOf(const MeshBuilder& m) {
  double a = 0; const auto P = [&](size_t i) { return holecut::P2d{m.positions[m.indices[i] * 3], m.positions[m.indices[i] * 3 + 2]}; };
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) a += std::fabs(holecut::cross(P(i), P(i + 1), P(i + 2))) / 2;
  return a;
}
static double ground(double x, double z) { return 3 + .1 * x - .05 * z; }

static void hole(const char* name, std::vector<float> ring) {
  std::printf("%s\n", name);
  surfaces::Surface s; s.x = 1000; s.z = -2000; s.a = -5; s.rings = {ring}; surfaces::Holes H; H.add(s);
  const auto cuts = holecut::cutsIn(H, 900, -2100, 1100, -1900); expect(cuts.size() == 1, "one hole found"); if (cuts.empty()) return;
  double open = 0; const auto& R = cuts[0].ring; for (size_t i = 0, j = R.size() - 1; i < R.size(); j = i++) open += (R[j][0] - 1000) * (R[i][1] + 2000) - (R[i][0] - 1000) * (R[j][1] + 2000);
  open /= 2; expect(cuts[0].pieces.size() == R.size() - 2, "the ring falls into triangles");
  MeshBuilder m; const int N = 14; const double G = 5.3;
  for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) { const double x = 1000 + (i - N / 2.) * G, z = -2000 + (j - N / 2.) * G; m.positions.insert(m.positions.end(), {x, ground(x - 1000, z + 2000), z}); m.normals.insert(m.normals.end(), {0, 1, 0}); m.uvs.insert(m.uvs.end(), {x, z}); m.colors.insert(m.colors.end(), {1, 1, 1, 0}); }
  for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { const uint32_t a = j * (N + 1) + i, c = a + N + 1; m.indices.insert(m.indices.end(), {a, a + 1, c, a + 1, c + 1, c}); }
  const double before = areaOf(m); std::vector<holecut::Rim> rims; holecut::mesh(m, cuts, &rims);
  expect(std::fabs(before - areaOf(m) - open) < 1e-3, "exactly the hole's area is gone");
  bool in = false, off = false; for (size_t i = 0; i + 2 < m.indices.size(); i += 3) { double x = 0, z = 0, y; for (int k = 0; k < 3; k++) { x += m.positions[m.indices[i + k] * 3] / 3; z += m.positions[m.indices[i + k] * 3 + 2] / 3; } in |= H.at(x, z, y) != nullptr; }
  for (size_t i = 0; i < m.positions.size(); i += 3) off |= std::fabs(m.positions[i + 1] - ground(m.positions[i] - 1000, m.positions[i + 2] + 2000)) > 1e-6 || std::fabs(m.uvs[i / 3 * 2] - m.positions[i]) > 1e-6;
  expect(!in, "no triangle inside the ring"); expect(!off, "new corners lie on the ground, their texture place too");
  double gap = 0, length = 0, got = 0; for (const auto& e : rims) got += std::hypot(e.b[0] - e.a[0], e.b[2] - e.a[2]);
  for (size_t i = 0, j = R.size() - 1; i < R.size(); j = i++) {
    const double L = std::hypot(R[i][0] - R[j][0], R[i][1] - R[j][1]); length += L;
    for (double t = .01; t < L; t += .1) { const double x = R[j][0] + (R[i][0] - R[j][0]) * t / L, z = R[j][1] + (R[i][1] - R[j][1]) * t / L; double d = 1e9;
      for (const auto& e : rims) d = std::min(d, std::sqrt(surfaces::Surface::toLine(x, z, e.a[0], e.a[2], e.b[0], e.b[2]).first)); gap = std::max(gap, d); }
  }
  expect(gap < 1e-3 && std::fabs(got - length) < .01, "a wall stands under the whole rim, once");
  MeshBuilder w, f; holecut::walls(w, rims, {1, 1, 1}, 0);
  for (int q = 0; q < 2; q++) holecut::floors(f, cuts, q ? 1001 : 900, -2100, q ? 1100 : 1001, -1900, {1, 1, 1}, 0);
  expect(std::fabs(areaOf(f) - open) < 1e-3, "two tiles lay the whole floor"); expect(w.indices.size() == rims.size() * 6, "every wall is drawn");
  double y; bool falls = false, stays = true; for (double x = 980; x < 1020; x += .5) for (double z = -2020; z < -1980; z += .5) { const double g = ground(x - 1000, z + 2000); falls |= H.ground(x, z, g - .6, g) != g; if (H.at(x, z, y)) stays &= H.ground(x, z, -4.5, g) == y; }
  expect(!falls, "nobody at the rim's height falls in"); expect(stays, "who is down there stands on the floor");
}

int main() {
  hole("square", {-7, -7, 7, -7, 7, 7, -7, 7});
  hole("turned, clockwise", {-8, 0, 0, 9, 8, 0, 0, -9});
  hole("L", {-10, -10, 10, -10, 10, 0, 0, 0, 0, 10, -10, 10});
  hole("star", {0, 12, -3, 3, -12, 0, -3, -3, 0, -12, 3, -3, 12, 0, 3, 3});
  std::printf(bad ? "holes: %d failed\n" : "holes: ok\n", bad);
  return bad != 0;
}
