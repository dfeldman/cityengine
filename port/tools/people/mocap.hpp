// mocap.hpp: motion capture (BVH, 100STYLE) -> one seamless loop on one of our skeletons. Mirrored in x: the capture is right-handed, we are left-handed; both face +z.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
namespace mocap {
struct M3 { float m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}; }; using P3 = std::array<float, 3>;
inline M3 mul(const M3& a, const M3& b) { M3 o; for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) o.m[r * 3 + c] = a.m[r * 3] * b.m[c] + a.m[r * 3 + 1] * b.m[3 + c] + a.m[r * 3 + 2] * b.m[6 + c]; return o; }
inline P3 mulv(const M3& a, const P3& v) { return {a.m[0] * v[0] + a.m[1] * v[1] + a.m[2] * v[2], a.m[3] * v[0] + a.m[4] * v[1] + a.m[5] * v[2], a.m[6] * v[0] + a.m[7] * v[1] + a.m[8] * v[2]}; }
inline P3 norm(P3 v) { float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) + 1e-12f; return {v[0] / l, v[1] / l, v[2] / l}; }
inline P3 crs(const P3& a, const P3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline M3 axis(int k, float a) { M3 o; float c = std::cos(a), s = std::sin(a); int i = (k + 1) % 3, j = (k + 2) % 3; o.m[i * 3 + i] = c; o.m[i * 3 + j] = -s; o.m[j * 3 + i] = s; o.m[j * 3 + j] = c; return o; }
inline M3 arc(P3 a, P3 b) { a = norm(a); b = norm(b); P3 v = crs(a, b); float c = a[0] * b[0] + a[1] * b[1] + a[2] * b[2], k = 1 / (1 + c + 1e-6f); return {{v[0] * v[0] * k + c, v[0] * v[1] * k - v[2], v[0] * v[2] * k + v[1], v[1] * v[0] * k + v[2], v[1] * v[1] * k + c, v[1] * v[2] * k - v[0], v[2] * v[0] * k - v[1], v[2] * v[1] * k + v[0], v[2] * v[2] * k + c}}; }
inline M3 tidy(M3 a) { P3 x = norm({a.m[0], a.m[3], a.m[6]}), y = {a.m[1], a.m[4], a.m[7]}; P3 z = norm(crs(x, y)); y = crs(z, x); return {{x[0], y[0], z[0], x[1], y[1], z[1], x[2], y[2], z[2]}}; }
struct Pose { P3 root; std::vector<M3> r; std::vector<P3> p; };
struct Bvh {
  std::vector<std::string> name; std::vector<int> parent; std::vector<P3> off; std::vector<std::vector<std::string>> chan; std::vector<float> data; int width = 0, frames = 0; float dt = 1 / 60.f; std::map<std::string, int> id;
  bool load(const std::string& path) { std::ifstream f(path); if (!f) return false; std::string w; std::vector<int> st; int cur = -1; bool end = false;
    while (f >> w) { if (w == "ROOT" || w == "JOINT") { std::string n; f >> n; name.push_back(n); parent.push_back(cur); off.push_back({}); chan.push_back({}); cur = (int)name.size() - 1; id[n] = cur; } else if (w == "End") { end = true; f >> w; } else if (w == "OFFSET") { P3 o; f >> o[0] >> o[1] >> o[2]; if (!end) off[cur] = {-o[0] * .01f, o[1] * .01f, o[2] * .01f}; } else if (w == "CHANNELS") { int n; f >> n; for (int k = 0; k < n; k++) { f >> w; chan[cur].push_back(w); } width += n; } else if (w == "}") { if (end) end = false; else cur = parent[cur]; } else if (w == "MOTION") break; }
    f >> w >> frames >> w >> w >> dt; data.resize((size_t)frames * width); for (auto& x : data) f >> x; return true; }
  Pose at(int f) const { const float* d = &data[(size_t)std::max(0, std::min(frames - 1, f)) * width]; Pose o; size_t n = name.size(); o.r.resize(n); o.p.resize(n); for (size_t j = 0; j < n; j++) { M3 r; P3 t = off[j]; for (auto& c : chan[j]) { float v = *d++; int k = c[0] - 'X'; if (c[1] == 'p') t[k] = v * .01f * (k ? 1 : -1); else r = mul(r, axis(k, v * .01745329f * (k ? -1 : 1))); } if (parent[j] < 0) { o.r[j] = r; o.p[j] = o.root = t; } else { o.r[j] = mul(o.r[parent[j]], r); P3 q = mulv(o.r[parent[j]], t); for (int e = 0; e < 3; e++) o.p[j][e] = o.p[parent[j]][e] + q[e]; } } return o; }
};
struct Loop { std::vector<Pose> f; float secs = 1, speed = 0, leg = .87f; };
// the stretch (between from and to) that comes back to itself best, straightened to walk along +z and stay in place
inline Loop loop(const Bvh& b, int from, int to, int pmin, int pmax, int FR, bool walk, float vmin = .35f, float vmax = 9) {
  to = std::min(to, b.frames - 1); std::vector<Pose> all(to + 1); for (int f = std::max(0, from - pmax); f <= to; f++) all[f] = b.at(f); size_t n = b.name.size(); float best = 1e9; int A = from, P = pmin;
  for (int a = from; a + pmax < to; a += 3) for (int p = pmin; p <= pmax; p += walk ? 1 : 6) { const Pose &x = all[a], &y = all[a + p], &x1 = all[a + 4], &y1 = all[std::min(to, a + p + 4)]; float way = std::hypot(y.root[0] - x.root[0], y.root[2] - x.root[2]); if (walk && (way / (p * b.dt) < vmin || way / (p * b.dt) > vmax)) continue; float c = 0; for (size_t j = 0; j < n; j++) for (int e = 0; e < 3; e++) { float d = (y.p[j][e] - y.root[e] * (e != 1)) - (x.p[j][e] - x.root[e] * (e != 1)), g = (y1.p[j][e] - y1.root[e] * (e != 1)) - (x1.p[j][e] - x1.root[e] * (e != 1)); c += d * d + g * g; }
      if (walk) { const Pose& m = all[a + p / 2]; float dx = (y.root[0] - x.root[0]) / way, dz = (y.root[2] - x.root[2]) / way; float bend = (m.root[0] - x.root[0]) * dz - (m.root[2] - x.root[2]) * dx; c += bend * bend * 8; } else c += way * way * 4; if (c < best) best = c, A = a, P = p; }
  Loop o; o.secs = P * b.dt; const Pose &x = all[A], &y = all[A + P]; float dx = y.root[0] - x.root[0], dz = y.root[2] - x.root[2], way = std::hypot(dx, dz), head; o.speed = way / o.secs; if (walk) head = std::atan2(dx, dz); else { float sx = 0, sz = 0; for (int f = A; f < A + P; f += 8) sx += all[f].r[0].m[2], sz += all[f].r[0].m[8]; head = std::atan2(sx, sz); } M3 turn = axis(1, -head); o.leg = std::fabs(b.off[b.id.at("LeftKnee")][1]) + std::fabs(b.off[b.id.at("LeftAnkle")][1]);
  auto flat = [&](float t) { int f = (int)std::floor(t); float u = t - f; Pose a = all[std::max(0, f)], c = all[std::min(to, f + 1)]; for (size_t j = 0; j < n; j++) for (int e = 0; e < 9; e++) a.r[j].m[e] += (c.r[j].m[e] - a.r[j].m[e]) * u; float s = (t - A) / P; for (int e = 0; e < 3; e++) a.root[e] += (c.root[e] - a.root[e]) * u; a.root[0] -= x.root[0] + dx * s; a.root[2] -= x.root[2] + dz * s; return a; };
  float mx = 0, mz = 0; for (int k = 0; k < FR; k++) { float t = A + (float)P * k / FR, s = (float)k / FR; Pose q = flat(t), r = flat(t - P); float w = std::max(0.f, (s - .7f) / .3f); w = w * w * (3 - 2 * w); for (size_t j = 0; j < n; j++) { for (int e = 0; e < 9; e++) q.r[j].m[e] += (r.r[j].m[e] - q.r[j].m[e]) * w; q.r[j] = mul(turn, tidy(q.r[j])); } for (int e = 0; e < 3; e++) q.root[e] += (r.root[e] - q.root[e]) * w; q.root = mulv(turn, q.root); mx += q.root[0] / FR; mz += q.root[2] / FR; o.f.push_back(q); }
  for (auto& q : o.f) q.root[0] -= mx, q.root[2] -= mz; printf("loop at %d, %.2f s, %.2f m/s, seam %.3f\n", A, o.secs, o.speed, std::sqrt(best / n)); return o;
}
// joints: our skeleton at rest. Writes 12 floats a bone a frame (rows), returns the walking pace
template <class J> float wear(const Loop& L, const Bvh& b, const J& rest, const int* parent, int N, float chin, std::vector<float>& out) {
  static const char* FROM[21] = {"Hips", "Chest", "Chest4", "Neck", "Head", "LeftCollar", "LeftShoulder", "LeftElbow", "LeftWrist", "RightCollar", "RightShoulder", "RightElbow", "RightWrist", "LeftHip", "LeftKnee", "LeftAnkle", "LeftToe", "RightHip", "RightKnee", "RightAnkle", "RightToe"}; static const char* TIP[21] = {0, 0, 0, 0, 0, "LeftShoulder", "LeftElbow", "LeftWrist", 0, "RightShoulder", "RightElbow", "RightWrist", 0, "LeftKnee", "LeftAnkle", "LeftToe", 0, "RightKnee", "RightAnkle", "RightToe", 0};
  std::vector<P3> r(N); for (int k = 0; k < N; k++) r[k] = {(float)rest[k][0], (float)rest[k][1], (float)rest[k][2]}; std::vector<M3> fit(N); for (int k = 0; k < N; k++) { if (TIP[k]) { P3 d = {r[k + 1][0] - r[k][0], r[k + 1][1] - r[k][1], r[k + 1][2] - r[k][2]}; fit[k] = arc(d, b.off[b.id.at(TIP[k])]); } else if (k > 4) fit[k] = fit[k - 1]; }
  float leg = std::hypot(r[14][1] - r[13][1], r[14][0] - r[13][0]) + std::hypot(r[15][1] - r[14][1], r[15][0] - r[14][0]), sc = leg / L.leg, low = 1e9; size_t at = out.size(); std::vector<P3> hips;
  for (auto& f : L.f) { std::vector<M3> R(N); std::vector<P3> p(N); for (int k = 0; k < N; k++) { R[k] = mul(f.r[b.id.at(FROM[k])], fit[k]); if (k == 1) R[k] = mul(f.r[b.id.at("Chest2")], fit[k]); if (k == 4) R[k] = mul(R[k], axis(0, -chin)); if (parent[k] < 0) { p[k] = {f.root[0] * sc, f.root[1] * sc, f.root[2] * sc}; } else { int q = parent[k]; P3 d = mulv(R[q], {r[k][0] - r[q][0], r[k][1] - r[q][1], r[k][2] - r[q][2]}); for (int e = 0; e < 3; e++) p[k][e] = p[q][e] + d[e]; } }
    for (int k : {15, 16, 19, 20}) { P3 s = mulv(R[k], {0, -r[k][1], k == 15 || k == 19 ? -.05f : .06f}); low = std::min(low, p[k][1] + s[1]); }
    for (int k = 0; k < N; k++) { P3 t = mulv(R[k], r[k]); for (int e = 0; e < 3; e++) { for (int c = 0; c < 3; c++) out.push_back(R[k].m[e * 3 + c]); out.push_back(p[k][e] - t[e]); } } }
  for (size_t k = at + 7; k < out.size(); k += 12) out[k] -= low; return L.speed * sc;
}
}  // namespace mocap
