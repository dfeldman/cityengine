// hands_test.cpp: does every body of the cast show its hands? Per outfit and pose: the share of a hand's skin that its own sleeve leaves to be seen (from six sides; first person: from the rider's eye), and how thick the sleeve is at the wrist.
//   hands_test [CAST [BEFORE]] [strip=OUT.jpg who=3,20,… [tint=1]]      CAST: assets/people/cast.bin; BEFORE: the same cast before the mending, to compare with
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "cast_view.hpp"
#include "cast_riding.hpp"
#include "cloth_poses.hpp"
using namespace geo; using namespace geo::cast;
constexpr float LEAST = .45f, LEAST_FPV = .40f, WORSE = .10f;      // the least share of a hand that may show; how much less than before the mending is a loss
static Cast load(const std::string& f) { std::ifstream i(f, std::ios::binary); std::stringstream s; s << i.rdbuf(); Cast C; if (!C.load(s.str())) { printf("%s: %s\n", f.c_str(), C.error.c_str()); exit(1); } for (auto& P : C.people) for (auto& m : P.lod) fingers(P, m); return C; }
struct Shape { std::string name; Figure f; bool fpv = false; float eye[3] = {}; };
static std::vector<Shape> shapes(const Cast& C, const Person& P) {
  std::vector<Shape> o; for (const char* n : {"plaina", "briska", "standa"}) if (const int c = C.clip(n); c >= 0) { Shape s; s.name = n; s.f.p = C.stand(P, c, .3f); s.f.j = Cast::place(P, s.f.p); o.push_back(s); }
  if (canRide(P)) { Ride r; r.city = true; r.crank = 1.1f; Shape s; s.name = "cycle"; s.f = cycle(C, P, r, 77, 1); o.push_back(s); const Vec e = s.f.j.p[HEAD] + turn(s.f.p.q[HEAD], Vec{0, .10f, .09f}); Shape q; q.name = "fpv"; q.fpv = true; r.arms = true; q.f = cycle(C, longArms(P), r, 77, 1); q.eye[1] = e.y; q.eye[2] = e.z; o.push_back(q); }
  return o;
}
static int sideOf(int b) { return b == FOREARM_A || b == HAND_A || b == UPPERARM_A || (b >= BONES && b < BONES + 2) ? 1 : b == FOREARM_B || b == HAND_B || b == UPPERARM_B || b >= BONES + 2 ? 2 : 0; }
static bool handBone(int b) { return b == HAND_A || b == HAND_B || b >= BONES; }
static float handW(const Vertex& v) { const float w[3] = {v.w[0] / 255.f, v.w[1] / 255.f, std::max(0.f, 1 - (v.w[0] + v.w[1]) / 255.f)}; float s = 0; for (int k = 0; k < 3; k++) if (handBone(v.bone[k])) s += w[k]; return s; }
static std::vector<Vec> skin(const Person& P, const Shape& s, const Mesh& m) {
  std::vector<float> M(BONES * 12 + FINGER_BONES * 12); Cast::matrices(P, s.f.p, s.f.j, M.data()); if (s.fpv) stretchArms(P, s.f.j, M.data()); fingerMatrices(P, s.f.p, s.f.j, s.f.curl, &M[BONES * 12]); std::vector<Vec> o(m.v.size());
  for (size_t i = 0; i < o.size(); i++) { const Vertex& v = m.v[i]; const float w[3] = {v.w[0] / 255.f, v.w[1] / 255.f, std::max(0.f, 1 - (v.w[0] + v.w[1]) / 255.f)}; for (int k = 0; k < 3; k++) { const float* b = &M[v.bone[k] * 12]; o[i] = o[i] + Vec{b[0] * v.p[0] + b[1] * v.p[1] + b[2] * v.p[2] + b[3], b[4] * v.p[0] + b[5] * v.p[1] + b[6] * v.p[2] + b[7], b[8] * v.p[0] + b[9] * v.p[1] + b[10] * v.p[2] + b[11]} * w[k]; } } return o;
}
struct Pic { int W, H; std::vector<float> z; std::vector<int> t; Pic(int w, int h) : W(w), H(h), z((size_t)w * h, 1e9f), t((size_t)w * h, -1) {} };
template <class F> static void raster(Pic& p, const std::vector<Vec>& q, const Mesh& m, F take) {
  for (size_t t = 0; t < m.i.size() / 3; t++) if (take((int)t)) { const Vec &A = q[m.i[t * 3]], &B = q[m.i[t * 3 + 1]], &C = q[m.i[t * 3 + 2]]; if (A.z < .05f || B.z < .05f || C.z < .05f) continue; const float d = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x); if (std::fabs(d) < 1e-7f) continue;
    for (int y = std::max(0, (int)std::ceil(std::min({A.y, B.y, C.y}))); y <= std::min(p.H - 1, (int)std::max({A.y, B.y, C.y})); y++) for (int x = std::max(0, (int)std::ceil(std::min({A.x, B.x, C.x}))); x <= std::min(p.W - 1, (int)std::max({A.x, B.x, C.x})); x++) { const float u = ((x - A.x) * (C.y - A.y) - (y - A.y) * (C.x - A.x)) / d, v = ((B.x - A.x) * (y - A.y) - (B.y - A.y) * (x - A.x)) / d; if (u < 0 || v < 0 || u + v > 1) continue; const float z = A.z + (B.z - A.z) * u + (C.z - A.z) * v; const size_t k = (size_t)y * p.W + x; if (z < p.z[k]) p.z[k] = z, p.t[k] = (int)t; } }
}
static std::vector<Vec> eyed(const std::vector<Vec>& s, const float* e, int W, int H, float f) { const float a = .62f, c = std::cos(a), n = std::sin(a); std::vector<Vec> o(s.size()); for (size_t i = 0; i < s.size(); i++) { const float x = s[i].x - e[0], y = s[i].y - e[1], z = s[i].z - e[2], d = z * c - y * n, u = z * n + y * c; o[i] = {W * .5f + f * x / d, H * .5f - f * u / d, d}; } return o; }
static float share(const Person& P, const Shape& s, int lod, int side) {      // of one hand
  const Mesh& m = P.lod[lod]; const auto q = skin(P, s, m); const Vec c = s.f.j.p[side ? HAND_B : HAND_A]; int all = 0, seen = 0; auto arm = [&](int t) { return sideOf(m.v[m.i[t * 3]].bone[0]) == side + 1; }; auto hand = [&](int t) { const Vertex& v = m.v[m.i[t * 3]]; return v.mat == SKIN && arm(t) && handW(v) > .5f; };
  for (int y = 0; y < (s.fpv ? 1 : 6); y++) { std::vector<Vec> o; if (s.fpv) o = eyed(q, s.eye, 900, 700, 600); else { o.resize(q.size()); const float a = y * 1.0472f, cs = std::cos(a), sn = std::sin(a); for (size_t i = 0; i < q.size(); i++) { const Vec d = q[i] - c; o[i] = {90 + (d.x * cs - d.z * sn) * 400, 90 - d.y * 400, 5 + d.x * sn + d.z * cs}; } } const int W = s.fpv ? 900 : 180, H = s.fpv ? 700 : 180;
    Pic a(W, H), b(W, H); raster(a, o, m, hand); raster(b, o, m, arm); for (int t : a.t) all += t >= 0; for (int t : b.t) seen += t >= 0 && hand(t); }
  return all < 40 ? 0 : (float)seen / all;      // (no hand at all: nothing shows)
}
// how thick the sleeve's end is: the mean distance of its corners from the arm's line, within 5 cm of the wrist; and how far the cloth goes over the hand
static std::array<float, 2> cuff(const Person& P, int lod, int side) { const int h = side ? HAND_B : HAND_A; const Vec w = P.joint[h], d = norm(w - P.joint[h - 1]); double r = 0; int n = 0; float over = -9; for (auto& v : P.lod[lod].v) if (cloth(v) && sideOf(v.bone[0]) == side + 1) { const Vec q = Vec{v.p[0], v.p[1], v.p[2]} - w; const float a = dot(q, d); over = std::max(over, a); if (std::fabs(a) < .05f) r += len(q - d * a), n++; } return {n ? (float)(r / n) : 0, over}; }
int main(int c, char** v) {
  std::string a = "assets/people/cast.bin", b, strip; std::vector<int> who; int files = 0; for (int i = 1; i < c; i++) { const std::string s = v[i]; if (s.rfind("strip=", 0) == 0) strip = s.substr(6); else if (s.rfind("who=", 0) == 0) { std::stringstream l(s.substr(4)); std::string t; while (std::getline(l, t, ',')) who.push_back(atoi(t.c_str())); } else (files++ ? b : a) = s; }
  const Cast A = load(a); Cast B; if (!b.empty()) B = load(b); const bool two = !b.empty();
  if (!strip.empty()) { const int W = 330, H = 300, N = (int)who.size(); std::vector<uint8_t> px((size_t)(W * N) * H * (two ? 2 : 1) * 3, 205);
    for (int r = 0; r < (two ? 2 : 1); r++) for (int k = 0; k < N; k++) { const Person& P = (r ? A : two ? B : A).people[(size_t)who[(size_t)k]]; const auto S = shapes(A, P); const Shape& s = S.back(); const Mesh& m = P.lod[0]; const auto q = skin(P, s, m); const auto o = s.fpv ? eyed(q, s.eye, W, H, 260) : eyed(q, std::array<float, 3>{0, 1.7f, -.6f}.data(), W, H, 300); Pic p(W, H); raster(p, o, m, [&](int t) { return sideOf(m.v[m.i[t * 3]].bone[0]) != 0; });
      for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (const int t = p.t[(size_t)y * W + x]; t >= 0) { const Vertex& v0 = m.v[m.i[t * 3]]; const Vec n = norm(cross(q[m.i[t * 3 + 1]] - q[m.i[t * 3]], q[m.i[t * 3 + 2]] - q[m.i[t * 3]])); const float l = .45f + .55f * std::fabs(n.y * .8f + n.x * .4f - n.z * .4f); const float col[4][3] = {{235, 150, 100}, {250, 210, 170}, {150, 40, 130}, {60, 110, 170}}; const int g = v0.mat == SKIN ? (handW(v0) > .5f ? 0 : 1) : 2 + (v0.mat & 1); for (int e = 0; e < 3; e++) px[(((size_t)(r * H + y)) * W * N + k * W + x) * 3 + e] = (uint8_t)(col[g][e] * l); } }
    stbi_write_jpg(strip.c_str(), W * N, H * (two ? 2 : 1), 3, px.data(), 85); return 0; }
  int bad = 0, n = 0; std::map<std::string, std::array<double, 5>> sum; printf("who name | pose level: share before > now | cuff mm, cloth past the wrist mm (level 0, right) before > now\n");
  for (int k = 0; k < A.kids; k++) { const Person& P = A.people[(size_t)k]; const Person* Q = two ? &B.people[(size_t)k] : nullptr; std::string line; bool fail = false; for (auto& s : shapes(A, P)) for (int l = 0; l < 2; l++) { float x = 9, y = 9; for (int e = 0; e < 2; e++) { x = std::min(x, share(P, s, l, e)); if (Q) y = std::min(y, share(*Q, s, l, e)); } auto& q = sum[s.name + std::to_string(l)]; q[0] += x; q[1] += Q ? y : 0; q[2]++; const bool f = x < (s.fpv ? LEAST_FPV : LEAST) || (Q && x < y - WORSE); fail |= f; char t[80]; if (f || s.fpv) snprintf(t, 80, " %s%d %.2f>%.2f%s", s.name.c_str(), l, Q ? y : 0, x, f ? "!" : ""), line += t; }
    const auto u = cuff(P, 0, 1), w = Q ? cuff(*Q, 0, 1) : u; n++; bad += fail; printf("%2d %-24s%s |%s | %.0f,%.0f > %.0f,%.0f\n", k, P.name.c_str(), closeSleeves(P) && canRide(P) ? " *" : "", line.c_str(), w[0] * 1e3, w[1] * 1e3, u[0] * 1e3, u[1] * 1e3); }
  for (auto& q : sum) printf("%s mean %.2f > %.2f\n", q.first.c_str(), q.second[1] / q.second[2], q.second[0] / q.second[2]); printf("%d of %d people hide a hand\n", bad, n); return bad != 0; }
