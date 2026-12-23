// people-bake.cpp: the people of the new renderer -> port/assets/people/cast.bin (bodies in their clothes, joints, dyes, motion) and p<layer>_c.jpg / _a.jpg (copied).
//   cd port && clang++ -std=c++20 -O2 -ffp-contract=off -Igeo -Itools/people -Iengine/third_party/meshoptimizer/src tools/people/people-bake.cpp engine/third_party/meshoptimizer/src/*.cpp -lz -o build/people-bake && build/people-bake
// Bodies: build/people-dress (dress-bake.cpp, run it first; it refuses anyone undressed; who is left out there never gets here). Motion: 100STYLE (CC BY 4.0) from research/teststreet/source/100style, and
// the Universal Animation Library (CC0) in our avatar kit. Motion is stored once, on one reference skeleton; geo/cast.hpp puts it on everybody.
#include "avatarkit/mhbody.hpp"
#include "avatarkit/crowd_baked.hpp"
#include "mocap.hpp"
#include <cstdint>
#include <filesystem>
#include <zlib.h>
#include "meshoptimizer.h"
namespace ak = geo::avatarkit; using geo::Json; using mocap::M3; using mocap::P3;
static const std::string SRC = getenv("PEOPLE_SRC") ? getenv("PEOPLE_SRC") : "/Users/dfeldman/cityengine/research/teststreet/", DRESS = "build/people-dress/", OUT = "assets/people/";
struct Who { const char* name; double male, age, afr, asi, muscle, weight, height; const char *skin, *hair, *hairCol, *brow, *eyes; std::vector<std::array<const char*, 2>> wear; std::vector<const char*> style; };
static const std::vector<Who> ALL = {
#include "dressed.inc"
}; static std::vector<Who> CAST;
// C everyday, F formal, D a dress or skirt, S fit to run in
static std::string tagsOf(const Who& w) { std::string t, all = w.name; for (auto& c : w.wear) all += std::string(" ") + c[0]; for (auto* c : w.style) all += std::string(" ") + c; auto has = [&](std::initializer_list<const char*> l) { for (auto* q : l) if (all.find(q) != std::string::npos) return true; return false; }; if (has({"business", "elegant", "suit_2", "breasted", "blazer", "suit_tie"})) t += 'F'; if (has({"dress", "skirt", "short_skirt"})) t += 'D'; if (w.age < .6 && has({"sneakers", "running", "tennis"}) && t.empty()) t += 'S'; if (t.empty() || t == "S") t += 'C'; return t; }
constexpr int NB = 21; constexpr int FAR_TRIS = 1300; constexpr float JOG = 3.2f;      // m/s: the pace the kit's jog is made for
struct Clip { std::string name; int kind = 0, frames = 0; float secs = 1, stride = 0; std::vector<std::array<float, 4>> q; std::vector<P3> root; std::vector<uint8_t> foot; };   // kind 0 walk, 1 stand, 2 talk, 3 run, 4 sit; stride: metres a loop on the reference body
static P3 REF[NB]; static float legRef = 1;
static std::array<float, 4> quat(const M3& a) {
  const float* m = a.m; float t = m[0] + m[4] + m[8]; std::array<float, 4> q;
  if (t > 0) { float s = std::sqrt(t + 1) * 2; q = {(m[7] - m[5]) / s, (m[2] - m[6]) / s, (m[3] - m[1]) / s, s / 4}; }
  else if (m[0] > m[4] && m[0] > m[8]) { float s = std::sqrt(1 + m[0] - m[4] - m[8]) * 2; q = {s / 4, (m[1] + m[3]) / s, (m[2] + m[6]) / s, (m[7] - m[5]) / s}; }
  else if (m[4] > m[8]) { float s = std::sqrt(1 + m[4] - m[0] - m[8]) * 2; q = {(m[1] + m[3]) / s, s / 4, (m[5] + m[7]) / s, (m[2] - m[6]) / s}; }
  else { float s = std::sqrt(1 + m[8] - m[0] - m[4]) * 2; q = {(m[2] + m[6]) / s, (m[5] + m[7]) / s, s / 4, (m[3] - m[1]) / s}; }
  return q;
}
static float leg(const P3* r) { return std::hypot(r[14][1] - r[13][1], r[14][0] - r[13][0]) + std::hypot(r[15][1] - r[14][1], r[15][0] - r[14][0]); }
// heels, balls and toes of the reference body through a clip: which foot carries, and how low the lowest point comes
static void feet(Clip& c, const std::vector<std::vector<M3>>& R) {
  const int F = c.frames; std::vector<std::array<float, 2>> z(F), y(F); float low = 9; std::vector<float> lows; std::vector<std::array<P3, 4>> pt(F);
  for (int f = 0; f < F; f++) { P3 p[NB]; for (int k = 0; k < NB; k++) { int q = ak::PARENT[k]; if (q < 0) { p[k] = c.root[f]; continue; } P3 d = mocap::mulv(R[f][q], {REF[k][0] - REF[q][0], REF[k][1] - REF[q][1], REF[k][2] - REF[q][2]}); for (int e = 0; e < 3; e++) p[k][e] = p[q][e] + d[e]; }
    for (int s = 0; s < 2; s++) { int a = 15 + 4 * s; P3 h = mocap::mulv(R[f][a], {0, -REF[a][1], -.05f}), t = mocap::mulv(R[f][a + 1], {0, -REF[a + 1][1], .02f}); for (int e = 0; e < 3; e++) pt[f][s * 2][e] = p[a][e] + h[e], pt[f][s * 2 + 1][e] = p[a + 1][e] + t[e]; lows.push_back(std::min(pt[f][s * 2][1], pt[f][s * 2 + 1][1])); } }
  std::sort(lows.begin(), lows.end()); low = lows[c.kind == 3 ? 0 : lows.size() / 8];      // (one deep frame is not the ground)
  for (auto& r : c.root) r[1] -= low; c.foot.assign(F * 2, 0); const float dt = c.secs / F, v = c.stride / c.secs;
  if (c.kind == 3 && c.stride == 0) { std::vector<float> s; for (int f = 0; f < F; f++) for (int k = 0; k < 4; k++) if (pt[f][k][1] - low < .02f) s.push_back((pt[(f + F - 1) % F][k][2] - pt[(f + 1) % F][k][2]) / (2 * dt)); std::sort(s.begin(), s.end()); c.stride = s.empty() ? 2 : s[s.size() / 2] * c.secs; }
  double slip = 0; int n = 0; for (int f = 0; f < F; f++) for (int s = 0; s < 2; s++) for (int k = 0; k < 2; k++) { const P3 &a = pt[(f + F - 1) % F][s * 2 + k], &b = pt[(f + 1) % F][s * 2 + k]; float vz = (b[2] - a[2]) / (2 * dt) + v, vx = (b[0] - a[0]) / (2 * dt), sp = std::hypot(vx, vz); bool on = c.kind == 1 || c.kind == 2 || c.kind == 4 || (pt[f][s * 2 + k][1] - low < .045f && sp < .5f); if (on) { c.foot[f * 2 + s] |= 1 << k; slip += sp * dt; n++; } }
  printf("  %-14s %3d frames %.2f s, %.2f m a loop, %.2f m/s, down %.0f%%, moves %.3f m/s while down\n", c.name.c_str(), F, c.secs, c.stride, c.stride / c.secs, 100. * n / (F * 4), n ? slip / n / dt : 0);
}
static std::vector<M3> onRef(const mocap::Pose& f, const mocap::Bvh& b, const std::vector<M3>& fit, float chin) {
  static const char* FROM[NB] = {"Hips", "Chest", "Chest4", "Neck", "Head", "LeftCollar", "LeftShoulder", "LeftElbow", "LeftWrist", "RightCollar", "RightShoulder", "RightElbow", "RightWrist", "LeftHip", "LeftKnee", "LeftAnkle", "LeftToe", "RightHip", "RightKnee", "RightAnkle", "RightToe"};
  std::vector<M3> R(NB); for (int k = 0; k < NB; k++) R[k] = mocap::mul(f.r[b.id.at(k == 1 ? "Chest2" : FROM[k])], fit[k]); R[4] = mocap::mul(R[4], mocap::axis(0, -chin)); return R;
}
// the best stretches of a take that come back to themselves: straight, at an even pace, apart from each other
struct Ask { const char *take, *name; int a, b, p0, p1, kind, count, frames; float v0, v1, chin; };
static std::vector<Clip> cut(const Ask& q) {
  static std::map<std::string, mocap::Bvh> have; mocap::Bvh& b = have[q.take]; if (!b.frames && !b.load(SRC + "source/100style/" + q.take + ".bvh")) { printf("no %s\n", q.take); exit(1); }
  static const char* TIP[NB] = {0, 0, 0, 0, 0, "LeftShoulder", "LeftElbow", "LeftWrist", 0, "RightShoulder", "RightElbow", "RightWrist", 0, "LeftKnee", "LeftAnkle", "LeftToe", 0, "RightKnee", "RightAnkle", "RightToe", 0};
  std::vector<M3> fit(NB); for (int k = 0; k < NB; k++) { if (TIP[k]) { P3 d = {REF[k + 1][0] - REF[k][0], REF[k + 1][1] - REF[k][1], REF[k + 1][2] - REF[k][2]}; fit[k] = mocap::arc(d, b.off[b.id.at(TIP[k])]); } else if (k > 4) fit[k] = fit[k - 1]; }
  const float sc = legRef / (std::fabs(b.off[b.id.at("LeftKnee")][1]) + std::fabs(b.off[b.id.at("LeftAnkle")][1])); const bool walk = q.kind == 0; const int to = std::min(q.b, b.frames - 1), pre = q.p1; const size_t n = b.name.size(); std::vector<mocap::Pose> all(to + 1); for (int f = std::max(0, q.a - pre); f <= to; f++) all[f] = b.at(f);
  struct Hit { float c; int a, p; }; std::vector<Hit> hits;
  for (int a = std::max(q.a, pre); a + q.p1 < to - 6; a += 3) { Hit best{1e9f, a, 0}; for (int p = q.p0; p <= q.p1; p += walk ? 1 : 4) { const auto &x = all[a], &y = all[a + p], &x1 = all[a + 5], &y1 = all[a + p + 5]; const float way = std::hypot(y.root[0] - x.root[0], y.root[2] - x.root[2]), v = way / (p * b.dt); if (walk && (v < q.v0 || v > q.v1)) continue;
      float c = 0; for (size_t j = 0; j < n; j++) for (int e = 0; e < 3; e++) { float d = (y.p[j][e] - y.root[e] * (e != 1)) - (x.p[j][e] - x.root[e] * (e != 1)), g = (y1.p[j][e] - y1.root[e] * (e != 1)) - (x1.p[j][e] - x1.root[e] * (e != 1)); c += d * d + g * g; }
      if (walk) { const float dx = (y.root[0] - x.root[0]) / way, dz = (y.root[2] - x.root[2]) / way; for (int k = 1; k < 4; k++) { const auto& m = all[a + p * k / 4]; const float bend = (m.root[0] - x.root[0]) * dz - (m.root[2] - x.root[2]) * dx, along = (m.root[0] - x.root[0]) * dx + (m.root[2] - x.root[2]) * dz - way * k / 4; c += bend * bend * 8 + along * along * 12; } } else c += way * way * 4; if (c < best.c) best = {c, a, p}; }
    if (best.p) hits.push_back(best); }
  std::sort(hits.begin(), hits.end(), [](auto& x, auto& y) { return x.c < y.c; }); std::vector<Hit> pick; for (auto& h : hits) { bool ok = true; for (auto& o : pick) ok = ok && std::abs(o.a - h.a) > h.p * .8f; if (ok) pick.push_back(h); if ((int)pick.size() >= q.count) break; }
  std::vector<Clip> out; for (auto& h : pick) {
    Clip c; c.name = q.name + std::string(1, (char)('a' + out.size())); c.kind = q.kind; c.frames = q.frames; const int A = h.a, P = h.p, F = q.frames; c.secs = P * b.dt; const auto &x = all[A], &y = all[A + P]; const float dx = y.root[0] - x.root[0], dz = y.root[2] - x.root[2]; float head; if (walk) head = std::atan2(dx, dz), c.stride = std::hypot(dx, dz) * sc; else { float sx = 0, sz = 0; for (int f = A; f < A + P; f += 8) sx += all[f].r[0].m[2], sz += all[f].r[0].m[8]; head = std::atan2(sx, sz); } const M3 turn = mocap::axis(1, -head);
    auto flat = [&](float t) { int f = (int)std::floor(t); float u = t - f; auto s0 = all[std::max(0, f)]; const auto& s1 = all[std::min(to, f + 1)]; for (size_t j = 0; j < n; j++) for (int e = 0; e < 9; e++) s0.r[j].m[e] += (s1.r[j].m[e] - s0.r[j].m[e]) * u; float s = (t - A) / P; for (int e = 0; e < 3; e++) s0.root[e] += (s1.root[e] - s0.root[e]) * u; s0.root[0] -= x.root[0] + dx * s; s0.root[2] -= x.root[2] + dz * s; return s0; };
    std::vector<std::vector<M3>> R; float mx = 0, mz = 0; for (int k = 0; k < F; k++) { float t = A + (float)P * k / F, s = (float)k / F, w = std::max(0.f, (s - .75f) / .25f); auto u = flat(t); const auto r = flat(t - P); w = w * w * (3 - 2 * w); for (size_t j = 0; j < n; j++) { for (int e = 0; e < 9; e++) u.r[j].m[e] += (r.r[j].m[e] - u.r[j].m[e]) * w; u.r[j] = mocap::mul(turn, mocap::tidy(u.r[j])); } for (int e = 0; e < 3; e++) u.root[e] += (r.root[e] - u.root[e]) * w; u.root = mocap::mulv(turn, u.root); for (int e = 0; e < 3; e++) u.root[e] *= sc; mx += u.root[0] / F; mz += u.root[2] / F; R.push_back(onRef(u, b, fit, q.chin)); c.root.push_back(u.root); }
    for (auto& r : c.root) r[0] -= mx, r[2] -= mz;
    if (walk) {   // every walk starts as the left heel comes down: then two of them can be mixed
      auto ahead = [&](int f, int s) { P3 a = mocap::mulv(R[f][13 + s], {0, REF[14][1] - REF[13][1], 0}), d = mocap::mulv(R[f][14 + s], {0, REF[15][1] - REF[14][1], 0}); return a[2] + d[2]; }; int at = 0; for (int f = 0; f < F / 2; f++) if (ahead(f, 0) - ahead(f, 4) > ahead(at, 0) - ahead(at, 4)) at = f; std::rotate(R.begin(), R.begin() + at, R.end()); std::rotate(c.root.begin(), c.root.begin() + at, c.root.end()); }
    feet(c, R); for (auto& r : R) for (auto& m : r) c.q.push_back(quat(m)); out.push_back(std::move(c)); }
  return out;
}
static Clip kit(ak::AvatarRig& av, const char* clip, const char* name, int kind, int frames) {
  struct { float loop; std::vector<float> data; } b; const ak::Clip* cl = ak::loadClips().find(clip); b.loop = cl->frames / (float)ak::loadClips().fps; b.data.resize((size_t)frames * 22 * 16); av.animator.useClips(&ak::loadClips()); av.animator.play(clip); for (int i = 0; i < 40; i++) av.update(1. / 60); for (int f = 0; f < frames; f++) { if (f) av.update(b.loop / frames); av.boneMatrices(b.data.data() + (size_t)f * 22 * 16); } Clip c; c.name = name; c.kind = kind; c.frames = frames; c.secs = (float)b.loop; std::vector<std::vector<M3>> R;
  for (int f = 0; f < frames; f++) { std::vector<M3> r(NB); for (int j = 0; j < NB; j++) { const float* M = &b.data[(size_t)(f * 22 + j) * 16]; for (int a = 0; a < 3; a++) for (int e = 0; e < 3; e++) r[j].m[a * 3 + e] = M[e * 4 + a]; if (!j) { P3 p = mocap::mulv(r[0], REF[0]); c.root.push_back({p[0] + M[12], p[1] + M[13], p[2] + M[14]}); } r[j] = mocap::tidy(r[j]); } R.push_back(r); }
  if (kind == 4) { for (auto& r : c.root) r[1] = 0; } if (kind == 3) c.stride = JOG * c.secs; feet(c, R); if (kind == 4) for (auto& r : c.root) r[1] = 0; for (auto& r : R) for (auto& m : r) c.q.push_back(quat(m)); return c;
}
static std::vector<uint8_t> file; template <class T> static void put(const T& v) { file.insert(file.end(), (const uint8_t*)&v, (const uint8_t*)&v + sizeof(T)); }
template <class T> static void plane(const std::vector<T>& v) { std::vector<T> d(v.size()); T was = 0; for (size_t i = 0; i < v.size(); i++) d[i] = (T)(v[i] - was), was = v[i]; for (size_t b = 0; b < sizeof(T); b++) for (auto& x : d) file.push_back((uint8_t)(x >> (8 * b))); }      // steps from one to the next, low bytes then high bytes: packs smaller
// the far body, out of the middle one (the one people.bin has loses whole coats and trousers)
template <class V> static void thinner(const std::vector<V>& v, const std::vector<uint32_t>& ix, std::vector<V>& ov, std::vector<uint32_t>& oi) {
  std::vector<uint32_t> to(ix.size()); float err = 0; std::vector<float> n; for (auto& x : v) for (int e = 0; e < 3; e++) n.push_back(e < 2 ? x.a[e] - 2 * std::floor(x.a[e] / 2) + 3.f * x.c[0] : x.n[1] / 127.f); const float wt[3] = {.6f, .6f, .02f}; std::vector<uint32_t> weld(v.size()); std::map<std::array<float, 3>, uint32_t> at; for (size_t i = 0; i < v.size(); i++) weld[i] = at.emplace(std::array<float, 3>{v[i].p[0], v[i].p[1], v[i].p[2]}, (uint32_t)i).first->second; (void)weld;
  size_t k = meshopt_simplifyWithAttributes(to.data(), ix.data(), ix.size(), v[0].p, v.size(), sizeof(V), n.data(), 12, wt, 3, nullptr, FAR_TRIS * 3, 1.f, meshopt_SimplifyPermissive, &err); to.resize(k);
  std::vector<int> nu(v.size(), -1); ov.clear(); oi.clear(); for (auto i : to) { if (nu[i] < 0) nu[i] = (int)ov.size(), ov.push_back(v[i]); oi.push_back((uint32_t)nu[i]); } printf("  far body: %zu triangles, %zu corners, off by %.3f\n", k / 3, ov.size(), err);
}
int main() { if (getenv("PEOPLE_MH")) ak::assetRootRef() = getenv("PEOPLE_MH"), ak::mhBaseRef() = ak::assetRootRef() + "mhbase.json";
  { std::vector<int> gone; if (FILE* f = fopen((DRESS + "gone.txt").c_str(), "r")) { int i; while (fscanf(f, "%d", &i) == 1) gone.push_back(i); fclose(f); } for (size_t i = 0; i < ALL.size(); i++) if (std::find(gone.begin(), gone.end(), (int)i) == gone.end()) CAST.push_back(ALL[i]); }
  std::vector<uint8_t> raw; { FILE* f = fopen((DRESS + "people.bin").c_str(), "rb"); uint32_t z[2]; if (!f || fread(z, 4, 2, f) != 2) return 1; std::vector<uint8_t> in(z[1]); fread(in.data(), 1, z[1], f); fclose(f); raw.resize(z[0]); uLongf n = z[0]; if (uncompress(raw.data(), &n, in.data(), z[1]) != Z_OK) return 1; }
  const uint8_t* at = raw.data(); auto get = [&](void* d, size_t n) { memcpy(d, at, n); at += n; }; uint32_t h[5]; get(h, 20); at += 4 * h[1]; if (h[0] != CAST.size() || h[3] != NB) { printf("the cast has changed: %u people\n", h[0]); return 1; }
  std::vector<std::unique_ptr<ak::AvatarRig>> rigs; std::vector<std::array<P3, NB>> joints;
  for (auto& w : CAST) { Json in = Json::object(), m = Json::object(); m.set("Gender", w.male); m.set("Age", w.age); m.set("African", w.afr); m.set("Asian", w.asi); m.set("Caucasian", std::max(0., 1 - w.afr - w.asi)); m.set("Muscle", w.muscle); m.set("Weight", w.weight); m.set("Height", w.height); m.set("BodyProportions", .6); in.set("macros", m); auto g = ak::buildAvatarGeometry(ak::normalizeSpec(&in), ak::Quality::Low); std::array<P3, NB> j; for (int k = 0; k < NB; k++) for (int e = 0; e < 3; e++) j[k][e] = (float)g.rig.joints[k][e]; joints.push_back(j); if (rigs.empty()) rigs.push_back(std::make_unique<ak::AvatarRig>(g.rig)); }
  for (int k = 0; k < NB; k++) REF[k] = joints[0][k]; legRef = leg(REF);
  std::vector<Clip> clips; for (const Ask& q : {Ask{"Neutral_FW", "plain", 327, 7445, 140, 176, 0, 5, 96, .84f, 1.3f, .30f}, {"Neutral_FW", "slow", 327, 7445, 140, 190, 0, 2, 96, .6f, .76f, .30f}, {"HandsInPockets_FW", "pockets", 421, 6936, 140, 172, 0, 4, 96, .8f, 1.3f, .30f}, {"Rushed_FW", "brisk", 343, 3265, 100, 150, 0, 2, 96, 1.2f, 1.6f, .30f}, {"Rushed_FW", "rushed", 343, 3265, 84, 140, 0, 3, 96, 1.6f, 2.2f, .30f}, {"Old_FW", "old", 327, 15000, 130, 260, 0, 2, 96, .16f, .9f, .22f}, {"Neutral_ID", "stand", 655, 1555, 260, 420, 1, 3, 96, 0, 9, .08f}}) for (auto& c : cut(q)) clips.push_back(std::move(c));
  clips.push_back(kit(*rigs[0], "Idle_Loop", "wait", 1, 48)); clips.push_back(kit(*rigs[0], "Idle_Talking_Loop", "talk", 2, 64)); clips.push_back(kit(*rigs[0], "Jog_Fwd_Loop", "jog", 3, 32)); clips.push_back(kit(*rigs[0], "Sitting_Idle_Loop", "sit", 4, 32)); clips.push_back(kit(*rigs[0], "Sitting_Talking_Loop", "sittalk", 4, 64));
  put(0x54534143u); put((uint32_t)CAST.size()); put((uint32_t)h[4]); put((uint32_t)clips.size()); for (auto& j : REF) put(j);
  for (auto& c : clips) { char nm[16] = {}; strncpy(nm, c.name.c_str(), 15); file.insert(file.end(), nm, nm + 16); put(c.kind); put(c.frames); put(c.secs); put(c.stride); std::vector<int16_t> q; for (int k = 0; k < NB; k++) for (int e = 0; e < 4; e++) for (int f = 0; f < c.frames; f++) { float s = 1; for (int g = 1; g <= f; g++) { auto &a = c.q[(g - 1) * NB + k], &b = c.q[g * NB + k]; if (a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3] < 0) s = -s; } q.push_back((int16_t)std::lround(c.q[f * NB + k][e] * s * 32767)); } plane(q); for (auto& r : c.root) put(r); file.insert(file.end(), c.foot.begin(), c.foot.end()); }
  size_t was = file.size(); printf("motion: %zu clips, %.2f MB raw\n", clips.size(), was / 1e6);
  for (uint32_t p = 0; p < h[0]; p++) { const Who& w = CAST[p]; float fa[7], slots[20]; get(fa, 28); get(slots, 80); if (std::fabs(fa[0] - 0) < .5f) return 1; char nm[32] = {}, tg[8] = {}; strncpy(nm, w.name, 31); strncpy(tg, tagsOf(w).c_str(), 7); file.insert(file.end(), nm, nm + 32); file.insert(file.end(), tg, tg + 8); put(fa[0]); put((float)w.male); put((float)w.age); put((float)w.afr); { int v = (int)strtol(w.hairCol + 1, nullptr, 16); for (int e = 0; e < 3; e++) put((v >> (16 - 8 * e) & 255) / 255.f); } for (float x : slots) put(x); for (auto& j : joints[p]) put(j);
    struct Vtx { float p[3], a[2]; int8_t n[4]; uint8_t mat[4], c[4]; }; std::vector<Vtx> mv; std::vector<uint32_t> mi;
    for (int l = 0; l < 3; l++) { uint32_t q[2]; get(q, 8); std::vector<Vtx> v(q[0]); std::vector<uint32_t> ix(q[1]); get(v.data(), q[0] * sizeof(Vtx)); get(ix.data(), 4 * q[1]); if (l == 1) mv = v, mi = ix; if (l == 2) thinner(mv, mi, v, ix), q[0] = v.size(), q[1] = ix.size(); float lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9}; for (auto& x : v) for (int e = 0; e < 3; e++) lo[e] = std::min(lo[e], x.p[e]), hi[e] = std::max(hi[e], x.p[e]);
      if (!l && std::fabs(hi[1] - fa[0]) > .25f) printf("  %s: %.2f m of body, %.2f m of mesh\n", w.name, fa[0], hi[1]);
      put(q[0]); put(q[1]); for (int e = 0; e < 3; e++) put(lo[e]); for (int e = 0; e < 3; e++) put(hi[e]); for (int e = 0; e < 3; e++) { std::vector<uint16_t> o; for (auto& x : v) o.push_back((uint16_t)std::lround((x.p[e] - lo[e]) / (hi[e] - lo[e]) * 65535)); plane(o); }
      std::vector<uint8_t> z; for (int e = 0; e < 2; e++) { std::vector<uint16_t> o; for (auto& x : v) o.push_back((uint16_t)std::lround(std::min(1.f, x.a[e] - 2 * std::floor(x.a[e] / 2)) * 65535)); plane(o); } for (auto& x : v) z.push_back((uint8_t)((int)(x.a[0] / 2) | (int)(x.a[1] / 2) << 4)); plane(z);
      for (int e = 0; e < 3; e++) { z.clear(); for (auto& x : v) z.push_back((uint8_t)(x.n[e] + 128)); plane(z); } for (int e = 0; e < 4; e++) { z.clear(); for (auto& x : v) z.push_back(x.mat[e]); plane(z); } for (int e = 0; e < 4; e++) { z.clear(); for (auto& x : v) z.push_back(x.c[e]); plane(z); } std::vector<uint16_t> o; for (auto i : ix) o.push_back((uint16_t)i); plane(o); }
    at += (size_t)h[1] * h[2] * h[3] * 48; }
  std::filesystem::create_directories(OUT); uLongf zn = compressBound(file.size()); std::vector<uint8_t> z(zn); compress2(z.data(), &zn, file.data(), file.size(), 9); FILE* o = fopen((OUT + "cast.bin").c_str(), "wb"); uint32_t head[2] = {(uint32_t)file.size(), (uint32_t)zn}; fwrite(head, 4, 2, o); fwrite(z.data(), 1, zn, o); fclose(o);
  double jpg = 0; for (int l = 0; l < 300; l++) for (const char* s : {"_c.jpg", "_a.jpg"}) std::filesystem::remove(OUT + "p" + std::to_string(l) + s); for (uint32_t l = 0; l < h[4]; l++) for (const char* s : {"_c.jpg", "_a.jpg"}) { std::string n = "p" + std::to_string(l) + s; if (!std::filesystem::exists(DRESS + n)) continue; std::filesystem::copy_file(DRESS + n, OUT + n, std::filesystem::copy_options::overwrite_existing); jpg += std::filesystem::file_size(OUT + n); }
  printf("cast.bin %.1f MB (%.1f raw), %u layers %.1f MB\n", zn / 1e6, file.size() / 1e6, h[4], jpg / 1e6);
}
