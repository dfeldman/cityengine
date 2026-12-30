#pragma once
#include <cstdlib>
// cast.hpp — the people of the new renderer: who they are, their bodies in clothes, and how a body stands and walks. No drawing here: godot/src/cast_port.cpp draws, sim/strollers.hpp decides what they do.
// The file is runtime/assets/people/cast.bin (tools/people/people-bake.cpp). Motion is stored once, on one reference skeleton, and put on each body by its own joints; two walks can be mixed
// because every walk starts as the left heel comes down. Frame: x to the body's right (our left-handed frame), y up, z ahead; metres.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <zlib.h>
#include "tune.hpp"
namespace geo::cast {
constexpr int BONES = 21, LODS = 3;
enum Bone { HIPS, SPINE, CHEST, NECK, HEAD, SHOULDER_A, UPPERARM_A, FOREARM_A, HAND_A, SHOULDER_B, UPPERARM_B, FOREARM_B, HAND_B, THIGH_A, SHIN_A, FOOT_A, TOES_A, THIGH_B, SHIN_B, FOOT_B, TOES_B };
constexpr int PARENT[BONES] = {-1, 0, 1, 2, 3, 2, 5, 6, 7, 2, 9, 10, 11, 0, 13, 14, 15, 0, 17, 18, 19};
enum Kind { WALK, STAND, TALK, RUN, SIT };
enum Part { SKIN = 29, CLOTH = 30, HAIR = 31, EYE = 32, DYE_A = 33 };   // a vertex's kind of surface, as the bake writes it; DYE_A + k: the k-th garment
constexpr int SLOTS = 5; enum Wear { W_NONE, W_COAT, W_SHIRT, W_DRESS, W_SUIT, W_DENIM, W_SKIRT, W_SHOES, W_HAT }; struct Slot { float c[3], type; };      // a garment: its own colour and what it is

struct Vec { float x = 0, y = 0, z = 0; };
inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec operator*(Vec a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec cross(Vec a, Vec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(Vec a) { return std::sqrt(dot(a, a)); }
inline Vec norm(Vec a) { return a * (1 / (len(a) + 1e-9f)); }
struct Q { float x = 0, y = 0, z = 0, w = 1; };
inline Q operator*(Q a, Q b) { return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z}; }
inline Vec turn(Q q, Vec v) { Vec u{q.x, q.y, q.z}, t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
inline Q norm(Q q) { float k = 1 / std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w + 1e-12f); return {q.x * k, q.y * k, q.z * k, q.w * k}; }
inline Q mix(Q a, Q b, float u) { if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0) b = {-b.x, -b.y, -b.z, -b.w}; return norm(Q{a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u, a.z + (b.z - a.z) * u, a.w + (b.w - a.w) * u}); }
inline Q arc(Vec a, Vec b) { a = norm(a); b = norm(b); Vec c = cross(a, b); float d = dot(a, b); if (d < -.9999f) return {1, 0, 0, 0}; return norm(Q{c.x, c.y, c.z, 1 + d}); }
inline Q axis(Vec a, float r) { float s = std::sin(r / 2); return {a.x * s, a.y * s, a.z * s, std::cos(r / 2)}; }
inline Q yawQ(float r) { return {0, std::sin(r / 2), 0, std::cos(r / 2)}; }      // about y: +z turns towards +x, as a heading does
inline float smooth(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3 - 2 * x); }

struct Clip { std::string name; int kind = 0, frames = 0; float secs = 1, stride = 0; std::vector<Q> q; std::vector<Vec> root; std::vector<uint8_t> foot; };   // stride: metres a loop on the reference body; foot: per frame A, B: 1 heel down, 2 ball down
struct Vertex { float p[3], uv[2]; int8_t n[3]; uint8_t zones, mat, bone[3], layer, ao, w[2]; };   // zones: how oily (low four bits) and how flushed the skin is there
struct Mesh { std::vector<Vertex> v; std::vector<uint32_t> i; };
struct Person {
  std::string name, tags; float height = 1.7f, male = 0, age = .5f, african = 0, hair[3] = {}; Slot wear[SLOTS] = {}; std::array<Vec, BONES> joint; Mesh lod[LODS];
  float scale = 1, sole = 0; std::array<Q, BONES> fit; float hole[2] = {-1, -1}; std::vector<float> low;      // against the reference body: leg length; how far under the ankle's rest the shoe goes; per clip: what lifts its feet onto the ground
  bool is(char c) const { return tags.find(c) != std::string::npos; }
};
// outfits that stay torn whatever we did (bakery/workshop/clothes-mending/clothes.md): nobody wears them, on foot, on a bike, on a seat or in a shop window. They stay in the file. The owner's choice, 30 December 2026
inline bool retired(const Person& P) { static const char* TORN[] = {"outwear-_look-3", "brown_outwear", "sweatshirt_and_jacket_", "black_business_suit_se", "black_simple_outfit", "irregular midi skirt", "khaki_woven_symmetrica", "distressed denim suit"}; for (const char* n : TORN) if (P.name.rfind(n, 0) == 0) return true; return false; }
// …and who does not walk (GP_CAST_ONLY=20,3,6: for a picture, only these people walk)
inline bool leftOut(const Person& P, int k) { static const std::string only = [] { const char* e = std::getenv("GP_CAST_ONLY"); return e ? "," + std::string(e) + "," : std::string(); }(); return only.empty() ? retired(P) : only.find("," + std::to_string(k) + ",") == std::string::npos; }
}  // namespace geo::cast
#include "cast_children.hpp"
#include "cast_runner.hpp"
namespace geo::cast {
struct Pose { std::array<Q, BONES> q; Vec root; };
struct Placed { std::array<Vec, BONES> p; };      // where the joints are

struct Cast {
  std::vector<Person> people; int town = 0, kids = 0, sport = 0; std::vector<Clip> clips; std::array<Vec, BONES> ref; int layers = 0; std::string error;
  int clip(const std::string& n) const { for (size_t i = 0; i < clips.size(); i++) if (clips[i].name == n) return (int)i; return -1; }

  bool load(const std::string& bytes) {
    if (bytes.size() < 8) { error = "no cast.bin"; return false; } uint32_t z[2]; std::memcpy(z, bytes.data(), 8); if (z[0] > (1u << 28) || bytes.size() < 8 + (size_t)z[1]) { error = "a damaged cast.bin"; return false; }
    std::vector<uint8_t> raw(z[0]); uLongf n = z[0]; if (uncompress(raw.data(), &n, (const Bytef*)bytes.data() + 8, z[1]) != Z_OK || n != z[0]) { error = "a damaged cast.bin"; return false; }
    const uint8_t *at = raw.data(), *end = at + raw.size(); bool bad = false; auto get = [&](void* d, size_t k) { if ((size_t)(end - at) < k) { bad = true; std::memset(d, 0, k); return; } std::memcpy(d, at, k); at += k; };
    auto u32 = [&] { uint32_t v; get(&v, 4); return v; }; auto f32 = [&] { float v; get(&v, 4); return v; }; auto text = [&](size_t k) { std::string s(k, 0); get(s.data(), k); return s.substr(0, s.find('\0')); };
    auto plane16 = [&](size_t k) { std::vector<uint8_t> b(k * 2); get(b.data(), k * 2); std::vector<uint16_t> o(k); uint16_t w = 0; for (size_t i = 0; i < k; i++) o[i] = w = (uint16_t)(w + (b[i] | b[k + i] << 8)); return o; }; auto plane8 = [&](size_t k) { std::vector<uint8_t> o(k); get(o.data(), k); uint8_t w = 0; for (auto& x : o) x = w = (uint8_t)(w + x); return o; };
    if (u32() != 0x54534143u) { error = "not a cast.bin"; return false; } const uint32_t np = u32(); layers = (int)u32(); const uint32_t nc = u32(); if (np > 256 || nc > 256) { error = "a damaged cast.bin"; return false; } get(ref.data(), sizeof ref);
    for (uint32_t c = 0; c < nc && !bad; c++) { Clip k; k.name = text(16); k.kind = (int)u32(); k.frames = (int)u32(); k.secs = f32(); k.stride = f32(); if (k.frames < 1 || k.frames > 4096) { bad = true; break; } const auto q = plane16((size_t)k.frames * BONES * 4); k.q.resize((size_t)k.frames * BONES); for (int b = 0; b < BONES; b++) for (int e = 0; e < 4; e++) for (int f = 0; f < k.frames; f++) (&k.q[(size_t)(f * BONES + b)].x)[e] = (int16_t)q[(size_t)((b * 4 + e) * k.frames + f)] / 32767.f; k.root.resize((size_t)k.frames); get(k.root.data(), k.root.size() * sizeof(Vec)); k.foot.resize((size_t)k.frames * 2); get(k.foot.data(), k.foot.size()); clips.push_back(std::move(k)); }
    // the library's waiting and talking people stand astride: they get the legs of someone who just stands
    if (const int st = clip("standa"); st >= 0 && !bad) for (const char* n : {"wait", "talk"}) if (const int c = clip(n); c >= 0) { Clip& k = clips[(size_t)c]; const Clip& l = clips[(size_t)st]; for (int f = 0; f < k.frames; f++) { const size_t g = (size_t)(f * l.frames / k.frames); k.root[(size_t)f] = l.root[g]; for (int e = 0; e < 2; e++) k.foot[(size_t)f * 2 + e] = 3; for (int b = 0; b < BONES; b++) if (b == HIPS || b >= THIGH_A) k.q[(size_t)f * BONES + b] = l.q[g * BONES + b]; } }
    if (!bad) for (Clip& k : clips) upright(k);
    auto person = [&] {
      Person w; w.name = text(32); w.tags = text(8); w.height = f32(); w.male = f32(); w.age = f32(); w.african = f32(); get(w.hair, 12); get(w.wear, sizeof w.wear); get(w.joint.data(), sizeof w.joint);
      for (Mesh& m : w.lod) { const uint32_t nv = u32(), ni = u32(); if (bad || nv > 65536 || ni > 400000) { bad = true; break; } float lo[3], hi[3]; get(lo, 12); get(hi, 12); m.v.resize(nv); for (int e = 0; e < 3; e++) { auto a = plane16(nv); for (uint32_t i = 0; i < nv; i++) m.v[i].p[e] = lo[e] + (hi[e] - lo[e]) * a[i] / 65535.f; } for (int e = 0; e < 2; e++) { auto a = plane16(nv); for (uint32_t i = 0; i < nv; i++) m.v[i].uv[e] = a[i] / 65535.f; }
        uint8_t* first = m.v.empty() ? nullptr : &m.v[0].zones; auto bytes8 = [&](uint8_t* f) { auto a = plane8(nv); for (uint32_t i = 0; i < nv; i++) f[i * sizeof(Vertex)] = a[i]; }; if (!first) continue; Vertex& v = m.v[0]; bytes8(&v.zones); for (int e = 0; e < 3; e++) { bytes8((uint8_t*)&v.n[e]); for (auto& x : m.v) x.n[e] = (int8_t)((uint8_t)x.n[e] - 128); } bytes8(&v.mat); for (auto& b : v.bone) bytes8(&b); bytes8(&v.layer); bytes8(&v.ao); for (auto& b : v.w) bytes8(&b);
        auto ix = plane16(ni); m.i.assign(ix.begin(), ix.end()); for (uint32_t i : m.i) if (i >= nv) { bad = true; break; } for (auto& x : m.v) if (x.bone[0] >= BONES || x.bone[1] >= BONES || x.bone[2] >= BONES || x.layer >= layers) { bad = true; break; } }
      if (!bad) { measure(w); people.push_back(std::move(w)); }
    };
    for (uint32_t p = 0; p < np && !bad; p++) person();
    town = (int)people.size(); if (!bad && end - at >= 8 && u32() == 0x43414542u) for (uint32_t n2 = u32(), p = 0; p < std::min(n2, 256u) && !bad; p++) person();      // the beach's own, tag B
    kids = (int)people.size(); if (!bad) for (const ChildFrom& f : CHILD_FROM) for (int k = 0; k < town; k++) if (people[(size_t)k].name == f.name) for (int b = 0; b <= (f.bag ? 1 : 0); b++) { Person q = asChild(people[(size_t)k], b, f.girl, f.summer); measure(q); people.push_back(std::move(q)); }      // the children, tag K (town <= the beach's < kids <= children < sport <= runners)
    sport = (int)people.size(); if (!bad) for (const RunnerFrom& f : RUNNER_FROM) for (int k = 0; k < town; k++) if (people[(size_t)k].name == f.name) { Person q; if (!asRunner(people[(size_t)k], f.shorts, q)) continue; measure(q); people.push_back(std::move(q)); break; }      // tag J
    if (bad) { error = "a damaged cast.bin"; people.clear(); clips.clear(); return false; } return true;
  }
  // The recorded people bend: brisk ones 10 to 17 degrees at the waist, old ones 37, and nearly all look at their feet. Each motion keeps its own sway, about a mean that ordinary people have
  static constexpr float UPRIGHT[6] = {4, 4, 16, 11, 2, 5};      // how far the trunk leans, degrees: walking; in a hurry; old; running; standing. The last: how far down the face looks
  void upright(Clip& c) const {
    if (c.kind == SIT) return; const float R = 57.29578f; float lean = 0, face = 0; for (int f = 0; f < c.frames; f++) { const Q* q = &c.q[(size_t)f * BONES]; Vec at{}; for (int k = 1; k <= NECK; k++) at = at + turn(q[PARENT[k]], ref[k] - ref[PARENT[k]]); const Vec r = ref[NECK] - ref[HIPS], h = turn(q[HEAD], {0, 0, 1}); lean += (std::atan2(at.z, at.y) - std::atan2(r.z, r.y)) / c.frames; face += std::asin(std::clamp(-h.y, -1.f, 1.f)) / c.frames; }
    const bool old = c.name.rfind("old", 0) == 0, fast = c.name.rfind("rushed", 0) == 0 || c.name.rfind("brisk", 0) == 0; const float want = UPRIGHT[old ? 2 : c.kind == RUN ? 3 : c.kind != WALK ? 4 : fast ? 1 : 0] / R, back = std::max(0.f, lean - want), up = std::max(-back, face - back - (old ? 14 : UPRIGHT[5]) / R);      // (straightening the back lifts the face too: not up to the sky)
    const Vec X{1, 0, 0};
    for (int f = 0; f < c.frames; f++) { Q* q = &c.q[(size_t)f * BONES]; for (int k = SPINE; k < THIGH_A; k++) q[k] = norm(axis(X, -back * (k == SPINE ? .55f : 1.f) * 1.12f) * q[k]); q[NECK] = norm(axis(X, -up * .45f) * q[NECK]); q[HEAD] = norm(axis(X, -up) * q[HEAD]); }      // (1.12: the hips keep their share)
  }
  static float leg(const std::array<Vec, BONES>& r) { return std::hypot(r[14].y - r[13].y, r[14].x - r[13].x) + std::hypot(r[15].y - r[14].y, r[15].x - r[14].x); }
  void measure(Person& w) const {
    static const int TIP[BONES] = {-1, -1, -1, -1, -1, 6, 7, 8, -1, 10, 11, 12, -1, 14, 15, 16, -1, 18, 19, 20, -1}; for (int k = 0; k < BONES; k++) w.fit[k] = k <= HEAD ? Q{} : TIP[k] >= 0 ? arc(w.joint[TIP[k]] - w.joint[k], ref[TIP[k]] - ref[k]) : w.fit[k - 1];
    w.scale = leg(w.joint) / leg(ref); w.sole = 1; for (auto& v : w.lod[1].v) if (v.w[0] > 128 && (v.bone[0] == FOOT_A || v.bone[0] == TOES_A || v.bone[0] == FOOT_B || v.bone[0] == TOES_B)) w.sole = std::min(w.sole, v.p[1]); if (w.sole > .5f) { w.sole = 1; for (auto& v : w.lod[1].v) w.sole = std::min(w.sole, v.p[1]); }      // (the shoe's, not a long skirt's hem)
   
    for (auto& c : clips) { std::vector<float> l; if (c.kind == SIT) { w.low.push_back(0); continue; } for (int f = 0; f < c.frames; f += 2) { Pose p = at(w, c, (float)f / c.frames); Placed j = place(w, p); l.push_back(std::min(lowest(w, p, j, 0), lowest(w, p, j, 1))); } std::sort(l.begin(), l.end()); w.low.push_back(l[c.kind == RUN ? 0 : l.size() / 6]); }
  }
  // a clip as this body does it, phase 0..1
  Pose at(const Person& w, const Clip& c, float phase) const {
    float f = (phase - std::floor(phase)) * c.frames; int a = std::min((int)f, c.frames - 1), b = (a + 1) % c.frames; float u = f - a; Pose o; const Q *A = &c.q[(size_t)a * BONES], *B = &c.q[(size_t)b * BONES]; for (int k = 0; k < BONES; k++) o.q[k] = k > HEAD ? mix(A[k], B[k], u) * w.fit[k] : mix(A[k], B[k], u); o.root = (c.root[a] + (c.root[b] - c.root[a]) * u) * w.scale; return o;
  }
  Pose stand(const Person& w, int c, float phase) const { Pose p = at(w, clips[c], phase); p.root.y -= w.low[c]; return p; }
  static void blend(Pose& a, const Pose& b, float u) { if (u <= 0) return; if (u >= 1) { a = b; return; } for (int k = 0; k < BONES; k++) a.q[k] = mix(a.q[k], b.q[k], u); a.root = a.root + (b.root - a.root) * u; }
  static Placed place(const Person& w, const Pose& p) { Placed o; o.p[0] = p.root; for (int k = 1; k < BONES; k++) { const int q = PARENT[k]; o.p[k] = o.p[q] + turn(p.q[q], w.joint[k] - w.joint[q]); } return o; }
  // the two places a foot stands on: 0 the heel, 1 the ball
  static Vec sole(const Person& w, const Pose& p, const Placed& j, int side, int which) { const int a = side ? FOOT_B : FOOT_A; return which ? j.p[a + 1] + turn(p.q[a + 1], {0, w.sole - w.joint[a + 1].y, .02f}) : j.p[a] + turn(p.q[a], {0, w.sole - w.joint[a].y, -.05f}); }
  static float lowest(const Person& w, const Pose& p, const Placed& j, int side) { return std::min(sole(w, p, j, side, 0).y, sole(w, p, j, side, 1).y); }
  // bend a limb (thigh and shin, upper and lower arm) so that its end comes to `to`; the joint between keeps to its side, or goes toward `pole`
  static void reach(const Person& w, Pose& p, Placed& j, int top, Vec to, const Vec* pole = nullptr) {
    const int mid = top + 1, tip = top + 2; const Vec a = j.p[top], k0 = j.p[mid]; const float l1 = len(w.joint[mid] - w.joint[top]), l2 = len(w.joint[tip] - w.joint[mid]); Vec d = to - a; float L = std::clamp(len(d), std::fabs(l1 - l2) + .02f, (l1 + l2) * .9985f); d = norm(d); to = a + d * L;
    Vec side = pole ? *pole : k0 - a; side = side - d * dot(side, d); if (len(side) < .004f) side = pole ? Vec{0, -1, 0} : Vec{0, 0, .02f} - d * d.z * .02f; side = norm(side); const float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h = std::sqrt(std::max(0.f, l1 * l1 - x * x)); const Vec k = a + d * x + side * h;
    p.q[top] = norm(arc(k0 - a, k - a) * p.q[top]); const Vec e0 = turn(p.q[mid], w.joint[tip] - w.joint[mid]); p.q[mid] = norm(arc(e0, to - k) * p.q[mid]); j.p[mid] = k; j.p[tip] = to; if (tip + 1 < BONES && (top == THIGH_A || top == THIGH_B)) j.p[tip + 1] = to + turn(p.q[tip], w.joint[tip + 1] - w.joint[tip]);
  }
  // twelve numbers a bone (three rows), what the vertex shader reads. head, body: a child is a small body with a head less small
  static void matrices(const Person& w, const Pose& p, const Placed& j, float* o, float head = 1) {
    for (int k = 0; k < BONES; k++, o += 12) { const Q& q = p.q[k]; const float s = k == HEAD ? head : k == NECK ? .5f + .5f * head : 1, x = q.x, y = q.y, z = q.z, r = q.w, m[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * r), 2 * (x * z + y * r), 2 * (x * y + z * r), 1 - 2 * (x * x + z * z), 2 * (y * z - x * r), 2 * (x * z - y * r), 2 * (y * z + x * r), 1 - 2 * (x * x + y * y)}; const Vec &c = w.joint[k], &t = j.p[k]; const float T[3] = {t.x, t.y, t.z};
      for (int a = 0; a < 3; a++) { o[a * 4] = m[a * 3] * s; o[a * 4 + 1] = m[a * 3 + 1] * s; o[a * 4 + 2] = m[a * 3 + 2] * s; o[a * 4 + 3] = T[a] - (m[a * 3] * c.x + m[a * 3 + 1] * c.y + m[a * 3 + 2] * c.z) * s; } }
  }
};

// ---- clothes and colouring ------------------------------------------------------------------------------------------------------------
struct Dress { float dye[SLOTS][3]; float hair[3], skin[3]; int scheme = 0; bool bright = false, gloves = false; };      // hair, skin: what the picture is multiplied by
inline uint32_t hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ x >> 16; }
inline float unit(uint32_t id, uint32_t salt) { return (hash(id * 2654435761u ^ salt * 0x9e3779b9u) >> 8) / 16777216.f; }
/** How a person's clothes go together: outer (coat, suit, dress, or the top when nothing is over it), under it, below, leather. Each list is drawn from by chance, so one scheme gives dozens of outfits. */
struct Scheme { const char* name; std::vector<uint32_t> outer, under, below, denim, shoes; };
inline const std::vector<Scheme>& schemes() {
  static const std::vector<Scheme> S = {
    {"navy and camel", {0x2c3c63, 0x3d5688, 0xb08a5b, 0xc2a077}, {0xf1ede3, 0xdcd3c0, 0xa9bfd6}, {0xb59d78, 0x2a3350, 0xd8ccb4, 0x5a4a3a}, {0x2b3d5e, 0x1e2a40}, {0x5b3a22, 0x7a4e2c, 0x2a1b12}},
    {"greys", {0x3a3c40, 0x55585d, 0x7b7e83, 0x9aa0a6}, {0xf4f4f1, 0xc9cbce, 0x8b9099, 0x1c1c1e}, {0x2d2e31, 0x4c4f54, 0x8a8c90, 0x17171a}, {0x1c1d21, 0x6d7077}, {0x151515, 0x2b2b2b, 0xe9e8e4}},
    {"black", {0x2e2e33, 0x3b3a44, 0x4a4a50}, {0xb3a48c, 0xeeece6, 0x8b8c92, 0x9c3a48}, {0x2a2a2e, 0x4a4c55, 0x6a6660}, {0x14151a, 0x202229}, {0x101010, 0x141210}},
    {"earth", {0x6b4a2f, 0x8a5a34, 0x4a3626, 0x9c7a4e}, {0xe9ddc4, 0xc98f4e, 0xa8623a, 0xd9c49b}, {0x5b4632, 0x3b3027, 0x8c7450, 0x6b6248}, {0x46597a, 0x2e3a50}, {0x4a2c18, 0x6b4226, 0x2b1a10}},
    {"olive", {0x5b6340, 0x717a4e, 0x8a8f63}, {0xe8e2d2, 0xb9a67c, 0x8f9a74, 0x2a2d26}, {0x3a3b31, 0x7a6f52, 0xb8a988, 0x23241f}, {0x2f3a4a, 0x1b1d22}, {0x3a2616, 0x1a1512, 0xdad6cc}},
    {"burgundy", {0x7a2a39, 0x93384a, 0xa85560}, {0xefe6da, 0xc7b5a3, 0x9aa0a8, 0xd9a7a0}, {0x2b2b30, 0x47434a, 0x1e2233, 0x6a5b52}, {0x26324a, 0x16181e}, {0x2a1512, 0x141212, 0x4e2a1c}},
    {"blues", {0x2f4a6d, 0x5b7ea3, 0x20304c, 0x86a3bf}, {0xf3f2ee, 0xb7cbe0, 0x3b5a80, 0xe4dccb}, {0x232a38, 0xcfc5b0, 0x45536b, 0x8f8a80}, {0x3e5a82, 0x6f8fb5, 0x24314a}, {0xf0efeb, 0x4b3320, 0x20232b}},
    {"cream", {0xe6dcc6, 0xd9c9ab, 0xf0ebde, 0xcdb894}, {0xf5f2ea, 0xb99b74, 0x8d7a66, 0xc4cdbd}, {0xd8ccb5, 0x8a7961, 0x4d4238, 0xf0ece2}, {0x9fb4cc, 0xe9e6dd, 0x4a6186}, {0xa77b50, 0xe8e0d0, 0x5c3d26}},
    {"soft", {0xb7a6b5, 0x9fb0a1, 0xc9a7a0, 0x9db1c4}, {0xf3eee8, 0xd9cfd8, 0xe3d3c4}, {0x5d5964, 0x7d8a86, 0xe0d8cc, 0x39404d}, {0x7f9cbd, 0xb9c9da}, {0xe9e5de, 0xb08d78, 0x3a322e}},
    {"forest", {0x2f5c4a, 0x3f7a62, 0x5f9179}, {0xeee7d7, 0xc6ad7d, 0xa3b1a0}, {0x2b2f33, 0x6a5a45, 0xb5a582}, {0x2b3b55, 0x1a1f2a}, {0x4a2e1b, 0x1c1714}},
    // about one in five: something bright, the rest kept quiet
    {"red", {0xb3262b, 0xc7382f}, {0xf3f0ea, 0x1c1c20, 0xb3262b}, {0x1d1e24, 0x2b3550, 0xe5ddcd}, {0x24324e, 0x15161b}, {0x151313, 0xf0eeea}},
    {"yellow", {0xd9a21f, 0xe6bb3c}, {0xf4f1e8, 0x2b2e38, 0xd9a21f}, {0x2a3044, 0x3b3b3e, 0xe9e2d3}, {0x2c4367, 0x6d8db3}, {0xf0eee8, 0x3a2818}},
    {"bright blue", {0x1f5fae, 0x2b7cc9}, {0xf5f4f0, 0x1f5fae, 0xd6dbe2}, {0x1b2130, 0x8b8d92, 0xeae5da}, {0x1d2a44, 0xe7e6e2}, {0xf2f1ed, 0x16171a}},
    {"emerald", {0x12805c, 0x1c9a78}, {0xf3efe6, 0x12805c, 0x1f2226}, {0x1e2126, 0xd9ccb2, 0x3a3f4a}, {0x26364f, 0x16181d}, {0x1a1614, 0xc9a77a}},
    {"pink and orange", {0xd0587e, 0xe07a3f, 0xc94f8a, 0xe58fa5}, {0xf6f0ea, 0xd0587e, 0x3a3c46}, {0x2a2c38, 0xede4d6, 0x5a6172}, {0x5b7ea8, 0xa8bfd6, 0x23304a}, {0xf3f0ec, 0x2a1d18}}};
  return S;
}
constexpr int QUIET = 10; TUNE(float, BRIGHT_SHARE, .32f); TUNE(float, CLOTH_DARK, .034f); TUNE(float, OWN_SHARE, .1f); TUNE(float, SHADE_LO, .86f); TUNE(float, SHADE_HI, 1.14f); TUNE(float, HAIR_KEPT, .3f); TUNE(float, SKIN_LO, .84f); TUNE(float, SKIN_HI, 1.06f); TUNE(float, SKIN_DARK_LO, .8f); TUNE(float, SKIN_DARK_HI, 1.3f);      // how many wear something bright, or the clothes as they came; how light a cloth may come out; ...
TUNE(float, PALE, .34f);      // a cloth lighter than this is pale
inline float lum(const float* c) { return .3f * c[0] + .6f * c[1] + .1f * c[2]; }
/** black cloth sends back three or four per cent of the light, not half of one: below that a figure in the shade is a hole */
inline void lift(float* c, float least) { const float l = lum(c); if (l < least) for (int e = 0; e < 3; e++) c[e] += least - l; }
/** A colouring for id: one scheme for the whole person, each garment its own colour from it. Prints, stripes, buttons and soles are left alone (the picture says where dye takes). */
inline Dress dress(const Person& w, uint32_t id) {
  static const float HAIRS[7][3] = {{.012f, .009f, .007f}, {.03f, .018f, .011f}, {.075f, .04f, .02f}, {.16f, .085f, .04f}, {.34f, .22f, .105f}, {.15f, .045f, .018f}, {.40f, .39f, .37f}}; static const uint32_t DENIMS[7] = {0x2b3d5e, 0x3f5b85, 0x7393b8, 0x16171b, 0x5f646b, 0xe8e6df, 0x1d2940};
  Dress o; const auto& S = schemes(); o.bright = unit(id, 10) < BRIGHT_SHARE * 1.25f && !w.is('F') && w.wear[0].type != W_SUIT && w.wear[1].type != W_SUIT;      // (no yellow business suits)
   o.scheme = o.bright ? QUIET + (int)(unit(id, 12) * (S.size() - QUIET)) : (int)(unit(id, 12) * QUIET); const bool kid = w.is('K'); if (kid) o.scheme = 0, o.bright = true; static const Scheme CHILD = {"children", {0xc7382f, 0xe0a52b, 0x2b7cc9, 0x1c9a78, 0xd0587e, 0xe07a3f, 0x5a9bd0, 0x7a5aa6, 0x2f4a6d, 0x6fae5a}, {0xf3efe6, 0xd9c04a, 0x8fb8d8, 0xc7382f, 0x9fce9a, 0xe58fa5}, {0x26324f, 0x3a3c40, 0x7a6f52, 0x2f4a6d, 0x55585d}, {0x2b3d5e, 0x3f5b85, 0x5b7ea8}, {0xe9e8e4, 0xc7382f, 0x2b5ea3, 0x2b2b2b}};
  const Scheme& c = kid ? CHILD : S[o.scheme]; bool outer = false; const bool own = !kid && unit(id, 13) < OWN_SHARE;
  for (int k = 0; k < SLOTS; k++) { const Slot& s = w.wear[k]; const int t = (int)s.type; const float r = unit(id, 21 + (uint32_t)k), v = SHADE_LO + (SHADE_HI - SHADE_LO) * unit(id, 31 + (uint32_t)k); if (own || t == W_NONE) { for (int e = 0; e < 3; e++) o.dye[k][e] = std::min(.8f, s.c[e]); if (t && t != W_SHOES) outer = true; continue; }
    auto from = [&](const std::vector<uint32_t>& l) { return l[(size_t)(r * l.size())]; }; uint32_t h; const bool top = t == W_COAT || t == W_DRESS || t == W_SUIT || t == W_SHIRT;
    if (t == W_SHOES) h = from(c.shoes); else if (t == W_DENIM) h = r < .55f || kid ? c.denim[(size_t)((kid ? r : r / .55f) * c.denim.size())] : DENIMS[(int)((r - .55f) / .45f * 6.99f)]; else if (t == W_HAT) h = r < .5f ? from(c.outer) : from(c.below); else if (t == W_SKIRT || (t == W_SUIT && outer)) h = from(c.below); else if (t == W_SHIRT && outer) h = from(c.under); else if (top && !outer) h = from(t == W_SHIRT && !o.bright && r > .45f ? c.under : c.outer); else h = from(c.below);
    const float now[3] = {(h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f}; for (int e = 0; e < 3; e++) o.dye[k][e] = std::clamp(std::pow(now[e], 2.2f) * v, .006f, .8f);
    if (t == W_SUIT && k && (int)w.wear[k - 1].type == W_SUIT && w.is('F')) for (int e = 0; e < 3; e++) o.dye[k][e] = o.dye[k - 1][e];      // a suit is one cloth
    if (k && w.name == "chiffon dress" && t != W_SHOES && w.wear[k - 1].type != W_SHOES) for (int e = 0; e < 3; e++) o.dye[k][e] = o.dye[k - 1][e];      // so is this dress: its blouse shows in tatters at the collar, which read as trim in one colour and as scraps in two
    if (top) outer = true; }
  // nobody all in white or cream from neck to ankle: from across the street that is a figure without clothes or face. Two light garments: the lower one goes dark; a single one is toned down
  { int seen = 0, low = -1; bool pale = true; for (int k = 0; k < SLOTS; k++) { const int t = (int)w.wear[k].type; if (t == W_NONE || t == W_SHOES || t == W_HAT) continue; seen++; pale = pale && lum(o.dye[k]) > PALE; if (low < 0 || t == W_SKIRT || t == W_DENIM || (t == W_SUIT && (int)w.wear[low].type != W_SKIRT && (int)w.wear[low].type != W_DENIM)) low = k; }
    if (seen && pale) { const uint32_t h = seen > 1 ? *std::min_element(c.below.begin(), c.below.end(), [](uint32_t a, uint32_t b) { return (a & 0xff00) < (b & 0xff00); }) : c.outer[(size_t)(unit(id, 14) * c.outer.size())]; float q[3]; for (int e = 0; e < 3; e++) q[e] = std::pow((h >> (16 - 8 * e) & 255) / 255.f, 2.2f); const float l = lum(q), most = seen > 1 ? .16f : PALE; for (int e = 0; e < 3; e++) o.dye[low][e] = std::max(.006f, q[e] * std::min(1.f, most / std::max(.01f, l))); } }
  for (int k = 0; k < SLOTS; k++) lift(o.dye[k], (int)w.wear[k].type == W_SHOES ? CLOTH_DARK * .6f : CLOTH_DARK * (.8f + .5f * unit(id, 91 + (uint32_t)k)));
  float base[3]; for (int e = 0; e < 3; e++) base[e] = std::pow(std::max(.05f, w.hair[e]), 2.2f); const float r = unit(id, 41); int h = (int)(unit(id, 42) * (w.african > .5f ? 1.99f : 5.99f)); if (w.age > .65f) h = 6; const bool keep = r < HAIR_KEPT; for (int e = 0; e < 3; e++) o.hair[e] = keep ? 1 : std::clamp(HAIRS[h][e] / base[e], .1f, 12.f);
  const float light = w.african > .5f ? SKIN_DARK_LO + (SKIN_DARK_HI - SKIN_DARK_LO) * unit(id, 51) : SKIN_LO + (SKIN_HI - SKIN_LO) * unit(id, 51), warm = (unit(id, 52) - .5f) * .1f; o.skin[0] = light * (1 + warm * .3f); o.skin[1] = light; o.skin[2] = light * (1 - warm); return o;
}
/** rain (ride_port.cpp, by the weather; owner, 24 Dec: fewer people, and those in raincoats or under umbrellas): who has no umbrella wears a coat, and many coats take a raincoat's colour */
inline bool rainy = false; TUNE(float, RAIN_COLOUR, .85f);      // the share of the coats that do
inline bool coated(const Person& w) { for (const Slot& s : w.wear) if ((int)s.type == W_COAT) return true; return false; }
inline void raincoat(Dress& o, const Person& w, uint32_t id, const std::vector<uint32_t>& colours) {
  if (colours.empty() || unit(id, 421) > RAIN_COLOUR) return; const uint32_t h = colours[(int)(unit(id, 422) * ((float)colours.size() - .01f))];
  for (int k = 0; k < SLOTS; k++) if ((int)w.wear[k].type == W_COAT) { for (int e = 0; e < 3; e++) o.dye[k][e] = std::clamp(std::pow((h >> (16 - 8 * e) & 255) / 255.f, 2.2f), .006f, .8f); lift(o.dye[k], CLOTH_DARK); return; }      // (the outer one only)
}
/** what people run in: a clear, strong colour above, something quiet or matching below, light shoes */
inline void sporty(Dress& o, const Person& w, uint32_t id) {
  static const uint32_t TOP[14] = {0xd8432f, 0xf07a2a, 0xf2c230, 0x9ccc3c, 0x2fa866, 0x1fa5a8, 0x2f86d6, 0x4a5fd0, 0x8a55c0, 0xd44a8e, 0xf08aa0, 0xe8e8e4, 0x7fb6e0, 0xb9c0c6}, LOW[8] = {0x3a3d46, 0x2f4468, 0x55606e, 0x6b7078, 0x34586a, 0x4a4468, 0x3f5a4c, 0x8a8f96}, SHOE[5] = {0xe9e8e4, 0xd8553a, 0x5a9bd0, 0xb8d65a, 0xc9cbce};
  const auto put = [&](int k, uint32_t h, float v) { for (int e = 0; e < 3; e++) o.dye[k][e] = std::clamp(std::pow((h >> (16 - 8 * e) & 255) / 255.f, 2.2f) * v, .006f, .75f); }; const uint32_t top = TOP[(int)(unit(id, 301) * 13.99f)], low = LOW[(int)(unit(id, 302) * 7.99f)]; bool above = false; const bool one = w.name.find("outfit") != std::string::npos || w.name.find("suit") != std::string::npos;      // (a track suit: one cloth, its shirt only shows in slivers)
  for (int k = 0; k < SLOTS; k++) { const int t = (int)w.wear[k].type; if (t == W_NONE) continue; if (t == W_SHOES) put(k, SHOE[(int)(unit(id, 303) * 4.99f)], 1); else if (t == W_HAT) put(k, top, .9f); else if (one && t == W_DENIM) put(k, above ? low : top, 1), above = true; else if (one) put(k, top, .8f); else if (!above && t != W_DENIM && t != W_SKIRT) { put(k, top, 1); above = true; } else if (t == W_SHIRT || t == W_COAT) put(k, 0xdfe2e4, .9f); else put(k, low, 1); }
}
}  // namespace geo::cast
