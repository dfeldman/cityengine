// beach_life_test — the beach's poses and furniture (geo/beach_life.hpp) without the game: do hands and feet get where they belong, does anybody jump, and (with a file name) what does it look like.
//   cd port && clang++ -std=c++17 -O2 -w -Igeo -I<stb> tests/beach_life_test.cpp -lz -o build/beach_life_test && build/beach_life_test [out.jpg]      (PEOPLE=another folder of people)
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "beach_life.hpp"
#include "cast_view.hpp"
using namespace geo::cast; namespace bl = geo::beachlife;
static void prop(View& v, const geo::MeshBuilder& m, double x, double y, float turnBy) {
  const float c = std::cos(turnBy), s = std::sin(turnBy); for (size_t t = 0; t + 2 < m.indices.size(); t += 3) { float q[3][3]; const uint32_t* i = &m.indices[t]; for (int k = 0; k < 3; k++) { const double* p = &m.positions[i[k] * 3]; v.to(x + p[0] * c + p[2] * s, y + p[1], -p[0] * s + p[2] * c, q[k][0], q[k][1], q[k][2]); }
    const float d = (q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[1][1] - q[0][1]) * (q[2][0] - q[0][0]); if (std::fabs(d) < 1e-6f) continue; const double* n = &m.normals[i[0] * 3]; const float li = .62f + .38f * (float)std::max(0., n[1]); const double* col = &m.colors[i[0] * 4];
    for (int Y = std::max(0, (int)std::min({q[0][1], q[1][1], q[2][1]})); Y <= std::min(v.H - 1, (int)std::max({q[0][1], q[1][1], q[2][1]}) + 1); Y++) for (int X = std::max(0, (int)std::min({q[0][0], q[1][0], q[2][0]})); X <= std::min(v.W - 1, (int)std::max({q[0][0], q[1][0], q[2][0]}) + 1); X++) { const float a = ((X - q[0][0]) * (q[2][1] - q[0][1]) - (Y - q[0][1]) * (q[2][0] - q[0][0])) / d, b = ((q[1][0] - q[0][0]) * (Y - q[0][1]) - (q[1][1] - q[0][1]) * (X - q[0][0])) / d; if (a < 0 || b < 0 || a + b > 1) continue; const float z = q[0][2] + (q[1][2] - q[0][2]) * a + (q[2][2] - q[0][2]) * b; float& Z = v.z[(size_t)Y * v.W + X]; if (z >= Z) continue; Z = z; for (int e = 0; e < 3; e++) v.px[((size_t)Y * v.W + X) * 3 + e] = (uint8_t)(255 * std::min(1., col[e] * li)); } }
}
int main(int argc, char** argv) {
  const std::string A = std::getenv("PEOPLE") ? std::getenv("PEOPLE") : "assets/people"; std::ifstream in(A + "/cast.bin", std::ios::binary); std::stringstream ss; ss << in.rdbuf(); Cast C; if (!C.load(ss.str())) { std::printf("FAIL %s\n", C.error.c_str()); return 1; } for (auto& P : C.people) for (auto& m : P.lod) fingers(P, m);
  int fails = 0; auto ok = [&](bool b, const std::string& w) { if (!b) { fails++; std::printf("FAIL %s\n", w.c_str()); } }; const int n = (int)C.people.size() - C.town; ok(n >= 8, "the beach's own people"); if (n < 1) return 1;
  for (int k = 0; k < C.town; k++) ok(!C.people[(size_t)k].is('B'), "somebody of the beach in town"); for (int k = C.town; k < C.town + n; k++) { const Person& P = C.people[(size_t)k]; ok(P.is('B') && P.age >= .55f && P.height > 1.5f, P.name + ": not plainly grown up"); }
  static const char* N[9] = {"on the back", "on the front", "sitting", "knees up", "chair", "lounger", "standing", "walking", "ball"};
  for (int what = bl::CHAIR; what <= bl::BALL; what++) { double miss = 0, jump = 0; std::string mn; for (int k = C.town; k < C.town + n; k++) { const Person& P = C.people[(size_t)k]; bl::Actor a; a.what = what; a.id = (uint32_t)k * 7919u; a.set = 5; a.at = k % 3; a.n = 3; a.clip = k; a.h.assign(17, 0.f); Placed was; double wx = 0, wz = 0; for (int f = 0; f < 600; f++) { const auto o = bl::pose(C, P, a, 40 + f / 30.); if (o.f.miss > miss) miss = o.f.miss, mn = P.name; if (f && what != bl::WALK) for (int b = 0; b < BONES; b++) jump = std::max(jump, (double)len(o.f.j.p[(size_t)b] - was.p[(size_t)b])); if (f && what == bl::WALK) jump = std::max(jump, std::hypot(o.x - wx, o.z - wz)); was = o.f.j; wx = o.x; wz = o.z; } }
    std::printf("%-12s falls short by %.1f mm (%s), fastest %.1f cm a frame at 30 fps\n", N[what], miss * 1000, mn.c_str(), jump * 100); ok(miss < .03, std::string(N[what]) + ": out of reach"); ok(jump < .16, std::string(N[what]) + ": jumps"); }
  { long tris = 0; for (int i = 0; i < bl::NPROPS; i++) { const auto m = bl::propMesh(i); tris += (long)m.indices.size() / 3; for (double p : m.positions) ok(std::isfinite(p) && std::fabs(p) < 3, "a prop's corner"); } std::printf("%d kinds of things, %ld triangles\n", (int)bl::NPROPS, tris); }
  if (argc > 1) { View v(1500, 1000, A); v.scale = 150; v.cy = .6; v.pitch = .12f; int k = 0; auto put = [&](int what, double x, double y, float tb) { bl::Actor a; a.what = what; a.set = 3 + k; a.id = 77u * (uint32_t)++k; a.at = k; a.n = 3; a.clip = k; a.h.assign(17, 0.f); const int i = bl::personFor(C, a); const Person& P = C.people[(size_t)i]; const auto o = bl::pose(C, P, a, 41.3 + k * .4); std::vector<float> fm(48); fingerMatrices(P, o.f.p, o.f.j, o.f.curl, fm.data()); v.body(P, o.f.p, o.f.j, x, y, 0, tb, 1, 1, bl::beachDress(P, a.id), 0, &fm); };
    for (int i = 0; i < 5; i++) { const float t = i < 3 ? 1.35f : .5f; prop(v, bl::propMesh(bl::LOWCHAIR + i % 4), -4 + i * 1.5, 1.9, t); put(bl::CHAIR, -4 + i * 1.5, 1.9, t); } prop(v, bl::propMesh(bl::UMBRELLA), 3.6, 1.6, .4f); prop(v, bl::propMesh(bl::UMBRELLA + 5), 3.6, -.9, .4f);
    for (int i = 0; i < 3; i++) { const float t = i ? 1.4f : .7f; prop(v, bl::propMesh(bl::LOUNGE + i % 2), -3.6 + i * 2.3, .5, t); put(bl::LOUNGER, -3.6 + i * 2.3, .5, t); } for (int i = 0; i < 5; i++) put(bl::BALL, -4.4 + i * .95, -1.5, i & 1 ? 1.2f : .3f); put(bl::WALK, .6, -1.5, 1.4f); put(bl::STAND, 1.4, -1.5, .2f); put(bl::WALK, 2.2, -1.5, .3f);
    const int P2[8] = {bl::COOLER, bl::COOLER + 1, bl::BAG, bl::BAG + 1, bl::BALLP, bl::SANDCASTLE, bl::FLIPS, bl::BUCKET}; for (int i = 0; i < 8; i++) prop(v, bl::propMesh(P2[i]), -4.2 + i * 1.0, -2.45, .6f); v.save(argv[1]); }
  std::printf("%d of the beach, %d fails\n", n, fails); return fails ? 1 : 0;
}
