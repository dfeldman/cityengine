#pragma once
// fpv_arms.hpp — (port) the player's own hands and sleeves in first person. The scanned people's hands are mittens and their cuffs tear, and this is what he looks at all the time: so they are modelled here. A hand is one smooth skin round capsules
// (four fingers and a thumb closed round the grip), and hangs on what steers: it cannot leave the bar. The sleeve runs from the wrist to a shoulder that keeps to the camera, below the picture. Hung on the bicycle by crowd_port.cpp riderArms, drawn by shaders/city-bike.gdshaderinc (SKIN, CLOTH).
#include "city_bike.hpp"
namespace geo::fpv {
using cast::Vec; using cast::dot; using cast::cross; using cast::norm; using cast::len; using citybike::Kit; using citybike::Part;
constexpr int SKIN = 16, CLOTH = 17;
TUNE(float, FINE, .0034f);                                   // m: the net the skin is drawn on
TUNE(float, HAND_X, .270f); TUNE(float, BAR_R, .0178f);      // where on the bar a hand's middle is; the grip's radius (city_bike.hpp)
TUNE(float, FOREARM, .27f); TUNE(float, UPPER, .5f);         // the sleeve's lower part; the length the upper part is modelled at (then stretched)
TUNE(float, DOWN, 1.3f); TUNE(float, AHEAD, .3f); TUNE(float, WIDE, .21f); TUNE(float, FURTHER, .8f); TUNE(float, ELBOW_OUT, .16f);      // the shoulders from the eye, by the camera's axes; how much longer the arm then is, for a picture lying on its side; how far elbows stand out
inline const Vec GRIP{HAND_X, 1.0344f, .3135f}, WRIST{.004f, .017f, -.077f};      // the bar's middle under the hand (right side, frame of the bicycle); the wrist from there
inline float smin(float a, float b, float k) { const float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
inline float capsule(Vec p, Vec a, Vec b, float ra, float rb) { const Vec d = b - a, q = p - a; const float t = std::clamp(dot(q, d) / dot(d, d), 0.f, 1.f); return len(q - d * t) - (ra + (rb - ra) * t); }
/** a place round the bar: degrees from straight ahead over the top, r from its middle */
inline Vec round(float x, float deg, float r) { const float a = deg * .01745329f; return {x, r * std::sin(a), r * std::cos(a)}; }
struct Finger { Vec j[4]; float r; };
inline const std::array<Finger, 4>& fingers() {      // index (towards the middle of the bicycle) to little: knuckle, middle joint, last joint, tip
  static const std::array<Finger, 4> F = [] { std::array<Finger, 4> f; const float R[4] = {.0092f, .0096f, .0091f, .0080f}, high[4] = {.0365f, .0390f, .0375f, .0335f}, on[4] = {84, 80, 84, 92}, x[4] = {-.0305f, -.0095f, .0110f, .0298f}, tip[4] = {-.0275f, -.0085f, .0098f, .0268f};
    for (int i = 0; i < 4; i++) { const float r = R[i], c = BAR_R + r - .0012f; f[i] = {{round(x[i], on[i], high[i]), round(x[i] * .97f, 6.f - i, c + .0065f), round((x[i] + tip[i]) * .5f, -58, c + .001f), round(tip[i], -108, c)}, r}; } return f; }(); return F;
}
/** the hand's skin: how far p is outside it (m); right hand, from GRIP */
inline float skin(Vec p) {
  float f = 1; for (const Finger& g : fingers()) { float d = capsule(p, g.j[0], g.j[1], g.r * 1.08f, g.r); d = smin(d, capsule(p, g.j[1], g.j[2], g.r * 1.02f, g.r * .93f), .003f); d = smin(d, capsule(p, g.j[2], g.j[3], g.r * .93f, g.r * .80f), .003f); d = smin(d, len(p - g.j[1]) - g.r * 1.07f, .004f); f = smin(f, d, .0028f); }
  float m = 1; const float from[4] = {-.013f, -.004f, .005f, .013f}; for (int i = 0; i < 4; i++) { const Finger& g = fingers()[i]; const Vec w = WRIST + Vec{from[i], .004f, .010f}; m = smin(m, capsule(p, w, g.j[0], .0135f, g.r * 1.16f), .007f); m = smin(m, capsule(p, w + Vec{0, -.010f, .004f}, round(g.j[0].x, 128, BAR_R + .010f), .013f, .0115f), .012f); }
  m = smin(m, capsule(p, WRIST + Vec{.010f, -.003f, .012f}, {.034f, .012f, -.026f}, .0145f, .0125f), .014f);                    // the edge by the little finger
  const Vec t0 = WRIST + Vec{-.015f, -.003f, .018f}, t1{-.0440f, .0040f, -.0300f}, t2{-.0530f, -.0200f, -.0135f}, t3{-.0465f, -.0268f, .0110f};
  m = smin(m, capsule(p, t0, t1, .0155f, .0125f), .014f); m = smin(m, capsule(p, {-.026f, .020f, -.026f}, t1, .0085f, .0085f), .014f);      // the ball of the thumb, and the web to the first finger
  float t = capsule(p, t1, t2, .0118f, .0104f); t = smin(t, capsule(p, t2, t3, .0104f, .0090f), .003f); m = smin(m, t, .008f);
  for (float s : {-.0075f, .0075f}) m = smin(m, capsule(p, WRIST + Vec{s, 0, -.006f}, WRIST + Vec{s, .001f, .014f}, .0205f, .0195f), .010f);
  return smin(f, m, .0075f);
}
inline Vec side(Vec p) { const float e = .0008f; return norm(Vec{skin(p + Vec{e, 0, 0}) - skin(p - Vec{e, 0, 0}), skin(p + Vec{0, e, 0}) - skin(p - Vec{0, e, 0}), skin(p + Vec{0, 0, e}) - skin(p - Vec{0, 0, e})}); }
/** both hands, in the frame of the bicycle, as its steering part (surface nets) */
inline Part hands(uint32_t colour) {
  Kit k; const Vec lo{-.076f, -.046f, -.112f}; const float h = FINE; const int nx = (int)(.140f / h) + 1, ny = (int)(.110f / h) + 1, nz = (int)(.170f / h) + 1; std::vector<float> d((size_t)nx * ny * nz); auto id = [&](int x, int y, int z) { return ((size_t)z * ny + y) * nx + x; }; auto at = [&](int x, int y, int z) { return lo + Vec{x * h, y * h, z * h}; };
  for (int z = 0; z < nz; z++) for (int y = 0; y < ny; y++) for (int x = 0; x < nx;) { const float v = skin(at(x, y, z)); const int n = std::max(1, (int)(std::fabs(v) / h) - 2); for (int e = 0; e < n && x < nx; e++, x++) d[id(x, y, z)] = v; }      // (far from the skin only the sign matters)
  std::vector<Vec> P; std::vector<int> cell((size_t)nx * ny * nz, -1);
  for (int z = 0; z + 1 < nz; z++) for (int y = 0; y + 1 < ny; y++) for (int x = 0; x + 1 < nx; x++) { Vec s; int n = 0; float c[8]; for (int i = 0; i < 8; i++) c[i] = d[id(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2))]; for (int a = 0; a < 8; a++) for (int e = 1; e < 8; e <<= 1) if (!(a & e) && (c[a] < 0) != (c[a | e] < 0)) { const float t = c[a] / (c[a] - c[a | e]); s = s + at(x + (a & 1), y + (a >> 1 & 1), z + (a >> 2)) + Vec{e == 1 ? h * t : 0, e == 2 ? h * t : 0, e == 4 ? h * t : 0}; n++; } if (n) { cell[id(x, y, z)] = (int)P.size(); Vec p = s * (1.f / n); p = p - side(p) * skin(p); P.push_back(p); } }
  std::vector<std::array<int, 4>> Q; for (int z = 1; z + 1 < nz; z++) for (int y = 1; y + 1 < ny; y++) for (int x = 1; x + 1 < nx; x++) { const bool in = d[id(x, y, z)] < 0; if (in != (d[id(x + 1, y, z)] < 0)) Q.push_back({cell[id(x, y - 1, z - 1)], cell[id(x, y, z - 1)], cell[id(x, y, z)], cell[id(x, y - 1, z)]}); if (in != (d[id(x, y + 1, z)] < 0)) Q.push_back({cell[id(x - 1, y, z - 1)], cell[id(x, y, z - 1)], cell[id(x, y, z)], cell[id(x - 1, y, z)]}); if (in != (d[id(x, y, z + 1)] < 0)) Q.push_back({cell[id(x - 1, y - 1, z)], cell[id(x, y - 1, z)], cell[id(x, y, z)], cell[id(x - 1, y, z)]}); }
  float base[3]; for (int e = 0; e < 3; e++) base[e] = (colour >> (16 - 8 * e) & 255) / 255.f; std::vector<std::array<float, 3>> tint; std::vector<Vec> N;
  for (const Vec& p : P) { const Vec n = side(p); float open = std::clamp(skin(p + n * .007f) / .007f, 0.f, 1.f), red = 0, fold = 0; for (const Finger& g : fingers()) { for (int j = 0; j < 3; j++) { const float q = len(p - g.j[j]) / (g.r * 1.7f); red = std::max(red, std::exp(-q * q)); } const Vec along = norm(g.j[2] - g.j[0]); for (int j = 1; j < 3; j++) if (len(p - g.j[j]) < g.r * 1.35f) for (float o : {-.0022f, 0.f, .0024f}) { const float q = (dot(p - g.j[j], along) - o) / .0007f; fold = std::max(fold, std::exp(-q * q)); } }      // the skin over a joint: redder, finely creased
    const float ao = .55f + .45f * open; const float RED[3] = {1.03f, .87f, .84f}; std::array<float, 3> c; for (int e = 0; e < 3; e++) c[e] = std::clamp(base[e] * ao * (1 + (RED[e] - 1) * red) * (1 - .14f * fold), 0.f, 1.f); c[0] = std::min(1.f, c[0] * (1 + .06f * (1 - open))); tint.push_back(c); N.push_back(n); }
  k.at = 1; k.mat(SKIN); for (int s = -1; s < 2; s += 2) { const float f = (float)s; std::vector<uint32_t> ix; for (size_t i = 0; i < P.size(); i++) { for (int e = 0; e < 3; e++) k.c[e + 1] = tint[i][e]; ix.push_back(k.v({f * (GRIP.x + P[i].x), GRIP.y + P[i].y, GRIP.z + P[i].z}, {f * N[i].x, N[i].y, N[i].z})); } for (auto& q : Q) if (q[0] >= 0 && q[1] >= 0 && q[2] >= 0 && q[3] >= 0) k.quad(ix[q[0]], ix[q[1]], ix[q[2]], ix[q[3]]); }
  return k.p[1];
}
/** the sleeve from the wrist (0) along +z to the elbow, with the wrist's skin inside it, so that nobody sees into a cuff */
inline Part forearm(uint32_t skinColour, uint32_t cloth) {
  Kit k; k.mat(SKIN, skinColour); k.turned({0, 0, 0}, {0, 0, 1}, {{-.0225f, 0}, {-.020f, .010f}, {-.012f, .0185f}, {0, .0225f}, {.03f, .0235f}, {.09f, .026f}}, 24, 0, 6.2831853f, true);
  k.mat(CLOTH, cloth); std::vector<std::array<float, 2>> f{{.030f, .0275f}, {-.004f, .0290f}, {-.0125f, .0295f}, {-.0150f, .0310f}, {-.0150f, .0330f}, {-.0120f, .0348f}, {-.004f, .0352f}, {.0155f, .0356f}, {.0170f, .0346f}, {.0185f, .0357f}};      // the cuff's inside, its edge, its seam
  for (int i = 1; i <= 26; i++) { const float t = i / 26.f, z = .0185f + (FOREARM - .0185f) * t; f.push_back({z, .0357f + .0135f * (1 - (1 - t) * (1 - t)) + .0016f * std::sin(z * 95 + 2 * std::sin(z * 31)) * (.35f + .65f * t)}); } for (int i = 1; i <= 6; i++) { const float a = 1.5707963f * i / 6; f.push_back({FOREARM + .0492f * std::sin(a), .0492f * std::cos(a)}); }
  k.turned({0, 0, 0}, {0, 0, 1}, f, 32, 0, 6.2831853f, true); return k.p[0];
}
/** from the elbow (0) along +z, UPPER long */
inline Part upper(uint32_t cloth) { Kit k; k.mat(CLOTH, cloth); std::vector<std::array<float, 2>> f; for (int i = 0; i <= 5; i++) { const float a = 1.5707963f * (1 - i / 5.f); f.push_back({-.0480f * std::sin(a), .0480f * std::cos(a)}); } for (int i = 1; i <= 20; i++) { const float t = i / 20.f; f.push_back({UPPER * t, .0480f + .012f * t + .0014f * std::sin(t * 38)}); } f.push_back({UPPER, 0}); k.turned({0, 0, 0}, {0, 0, 1}, f, 32, 0, 6.2831853f, true); return k.p[0]; }
struct Arm { Vec wrist, elbow, shoulder; };
/** where an arm goes, in the frame of the bicycle as it is drawn (`shift`: how far ahead first person draws it); s: 0 left, 1 right; R, U, F: the camera's axes in that frame */
inline Arm arm(int s, float size, float steer, float shift, Vec eye, Vec R, Vec U, Vec F) {
  const float g = s ? 1.f : -1.f; const Vec h = citybike::onAxis(.62f) * size, w = Vec{g * (GRIP.x + WRIST.x), GRIP.y + WRIST.y, GRIP.z + WRIST.z} * size; Arm a; a.wrist = h + cast::turn(cast::axis(citybike::AXIS, steer), w - h) + Vec{0, 0, shift};
  a.shoulder = eye - U * DOWN + F * AHEAD + R * (g * WIDE); a.elbow = a.wrist + norm(norm(a.shoulder - a.wrist) + R * (g * ELBOW_OUT)) * (FOREARM * size); a.shoulder = a.shoulder + norm(a.shoulder - a.elbow) * FURTHER; return a;
}
}  // namespace geo::fpv
