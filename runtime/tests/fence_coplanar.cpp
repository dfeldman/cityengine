// fence_coplanar: faces of one tree bed with its fence, and of every fence part, that lie in (nearly) one plane and overlap: where depth cannot tell them apart. c++ -std=c++20 -O2 -Ibase -Igeo tests/fence_coplanar.cpp
#include <cstdio>
#include <map>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
using namespace geo; using V = std::array<double, 3>;
struct Tri { V p[3], n; int from; };
static V sub(V a, V b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; } static double dot(V a, V b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; } static V cross(V a, V b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
static void add(std::vector<Tri>& T, const fine::Mark& m, int from, bool near) { const auto b = fine::build(m.kind, near); const double c = std::cos(m.yaw), s = std::sin(m.yaw); const auto at = [&](const float* q) { return V{(c * q[0] + s * q[2]) * m.wide + m.x, q[1] * m.tall + m.y, (-s * q[0] + c * q[2]) * m.wide + m.z}; };
  for (size_t i = 0; i + 2 < b.i.size(); i += 3) { Tri t; for (int j = 0; j < 3; j++) t.p[j] = at(&b.v[b.i[i + j]].p[0]); t.n = cross(sub(t.p[1], t.p[0]), sub(t.p[2], t.p[0])); const double l = std::sqrt(dot(t.n, t.n)); if (l < 1e-9) continue; for (double& q : t.n) q /= l; t.from = from; T.push_back(t); } }
static double shared(const Tri& a, const Tri& b) {   // m2 the two have in common, seen along a's normal
  V u = sub(a.p[1], a.p[0]); const double l = std::sqrt(dot(u, u)); for (double& q : u) q /= l; const V w = cross(a.n, u); std::vector<std::array<double, 2>> P; for (auto& q : b.p) P.push_back({dot(sub(q, a.p[0]), u), dot(sub(q, a.p[0]), w)}); std::array<double, 2> A[3]; for (int j = 0; j < 3; j++) A[j] = {dot(sub(a.p[j], a.p[0]), u), dot(sub(a.p[j], a.p[0]), w)};
  for (int e = 0; e < 3 && !P.empty(); e++) { const auto q = A[e], r = A[(e + 1) % 3]; const auto in = [&](const std::array<double, 2>& x) { return (r[0] - q[0]) * (x[1] - q[1]) - (r[1] - q[1]) * (x[0] - q[0]); }; std::vector<std::array<double, 2>> O; for (size_t i = 0; i < P.size(); i++) { const auto &c = P[i], &d = P[(i + 1) % P.size()]; const double x = in(c), y = in(d); if (x >= 0) O.push_back(c); if ((x >= 0) != (y >= 0)) { const double t = x / (x - y); O.push_back({c[0] + (d[0] - c[0]) * t, c[1] + (d[1] - c[1]) * t}); } } P = O; }
  double s = 0; for (size_t i = 0; i < P.size(); i++) { const auto &c = P[i], &d = P[(i + 1) % P.size()]; s += c[0] * d[1] - c[1] * d[0]; } return std::fabs(s) / 2; }
static void list(const char* name, const std::vector<Tri>& T, const char* const* names) {
  std::map<std::string, std::array<double, 4>> R; for (size_t i = 0; i < T.size(); i++) for (size_t j = i + 1; j < T.size(); j++) { const Tri &a = T[i], &b = T[j]; if (a.from == b.from && a.from == 0) continue; const double k = dot(a.n, b.n); if (std::fabs(k) < .9995) continue; double g = 0; for (auto& q : b.p) g = std::max(g, std::fabs(dot(sub(q, a.p[0]), a.n))); if (g > .005) continue; const double s = shared(a, b); if (s < 2e-6) continue;
    auto& r = R[std::string(names[a.from]) + " / " + names[b.from] + (k < 0 ? "  back to back" : "")]; const int o = g < .0005 ? 0 : 2; r[o]++; r[o + 1] += s * 1e4; }
  std::printf("%s: %zu triangles%s\n", name, T.size(), R.empty() ? ", none" : ""); for (auto& [k, r] : R) std::printf("   %-34s same plane %3.0f pairs %7.2f cm2   within 5 mm %3.0f pairs %7.2f cm2\n", k.c_str(), r[0], r[1], r[2], r[3]); }
int main() {
  static const char* N[] = {"bed", "fence", "fence side 2", "fence side 3", "fence side 4"};
  for (int paris = 0; paris < 2; paris++) for (int k : {(int)fine::TREE_PIT, (int)fine::BED_STEEL, (int)fine::BED_SETTS, (int)fine::BED_BRICK}) for (int near = 1; near >= 0; near--) {
    std::vector<fine::Mark> ms; for (int i = 0; i < 400 && ms.size() < 2; i++) { ms.assign(1, fine::Mark{}); ms[0].kind = k; ms[0].x = i * 131.; fence::beds(paris, ms); } if (ms.size() < 2) continue;
    std::vector<Tri> T; for (size_t i = 0; i < ms.size(); i++) { ms[i].x -= std::round(ms[0].x / 131.) * 131. * (i > 0); add(T, i ? ms[i] : fine::Mark{k}, (int)std::min<size_t>(i, 4), near); } std::printf("%s ", paris ? "Paris" : "SF"); list((std::string(fine::nameOf(k)) + (near ? " near" : " far")).c_str(), T, N); }
  static const char* P[] = {"-", "part"}; for (int p = 0; p < fine::WORKS - fine::FENCE; p++) for (int near = 1; near >= 0; near--) { std::vector<Tri> T; add(T, fine::Mark{fine::FENCE + p}, 1, near); list((std::string(fine::nameOf(fine::FENCE + p)) + (near ? " near" : " far")).c_str(), T, P); }
}
