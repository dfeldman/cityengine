// letter_signs.hpp — the famous large name signs (runtime/assets/signs/letters.json: where, what and how each looks): letters on a wall, letters standing on a steel frame on
// a roof edge, vertical blades, marquees with a bill, neon script. A sign finds its own place on the building as it is really drawn (Host: rays against the drawn triangles),
// so it never floats in front of a wall or sinks into a roof when a building's model changes. Drawn by shaders/letters-port.gdshaderinc (godot/src/letters_port.cpp).
// Vertices: alpha = how it shines, mode * 2 + strength (0 = not at all; mode 0 steady, 1 chasing, 2 blinking, 3 flickering); UV = (phase, 1 for the small parts that go far away); UV2 = the sign's place.
//
// A row: { name, city, host (the landmark's name; none = an ordinary building), at [lat, lon] on the front, face (compass, the way the front looks), parts [ ... ] }. A part (metres; y above the
// street at the front, u along the front to a reader's right):
//   kind wall | roof | blade | marquee;  text (string or list of lines);  font (letters3d_data STYLES);  h cap height (number or list);  y, u, out;  width: no longer than this;  track;  depth
//   colour, side, board, edge (#rrggbb);  glow 0..1.5 the letters after dark;  line: colour of the neon round them;  mode steady | chase | blink | flicker;  slant
//   fit: search this far (m) to both sides for the front's flat stretch, stand in its middle (aside -1..1: toward one end) and keep to `fill` of it; free: on its own two posts, read from both sides
//   wall:    shape none | rect | round | arch (a board behind the text), pad, arc: radius of the circle the line runs over;  round: radius of the round wall it follows (centre behind it)
//   roof:    set: how far behind the front's edge; rise: the letters' foot over the roof; y: a fixed height instead of the roof's;  backs true: the letters shine backward too
//   blade:   wide (out from the wall), thick, high (else from the text), shape rect | round | point | step | disc;  turned: the word runs up, not letter over letter;  foot / head: small words;  bulbs / border: colours
//   marquee: wide, deep, high, shape box | vee;  bill [lines];  name, name_h, name_colour, name_font: the letters standing on it;  bulbs, border
#pragma once
#include "json.hpp"
#include "letters3d.hpp"

namespace geo { namespace letter_signs {
using letters3d::Look; using letters3d::Map; using letters3d::face; using letters3d::unit; using letters3d::cross; using letters3d::sub;

TUNE(double, BULB_R, 0.055);       // a bulb's radius and the step between two, metres
TUNE(double, BULB_STEP, 0.32);
TUNE(double, STEEL_POST, 2.4);     // the step between two posts of a roof frame
TUNE(double, REACH_OUT, 5.0);      // the front is looked for this far before and behind the place given
TUNE(double, REACH_IN, 6.0);

inline double code(const std::string& mode, double k) { return k <= 0 ? 0 : (mode == "chase" ? 2 : mode == "blink" ? 4 : mode == "flicker" ? 6 : 0) + std::min(k, 1.9); }
inline Rgb hexOf(const Json* j, const Rgb& d) {
  if (!j || j->type != Json::Str || j->s.size() < 7) return d;
  const unsigned long v = std::strtoul(j->s.c_str() + 1, nullptr, 16); return {(v >> 16 & 255) / 255.0, (v >> 8 & 255) / 255.0, (v & 255) / 255.0};
}

/** the drawn triangles round one sign, the city frame */
struct Host {
  std::vector<std::array<V3, 3>> t;
  /** the first thing met from (x, y, z) along the level direction (dx, dz), metres; NaN = nothing within `far` */
  double level(double x, double y, double z, double dx, double dz, double far) const {
    double best = NAN; const V3 o{x, y, z}, d{dx, 0, dz};
    for (const auto& q : t) {
      if ((q[0][1] < y && q[1][1] < y && q[2][1] < y) || (q[0][1] > y && q[1][1] > y && q[2][1] > y)) continue;
      const V3 e1 = sub(q[1], q[0]), e2 = sub(q[2], q[0]), p = cross(d, e2); const double det = letters3d::dot(e1, p); if (std::fabs(det) < 1e-9) continue;
      const V3 s = sub(o, q[0]); const double a = letters3d::dot(s, p) / det; if (a < -1e-6 || a > 1 + 1e-6) continue;
      const V3 r = cross(s, e1); const double b = letters3d::dot(d, r) / det; if (b < -1e-6 || a + b > 1 + 1e-6) continue;
      const double k = letters3d::dot(e2, r) / det; if (k >= 0 && k <= far && !(k >= best)) best = k;
    }
    return best;
  }
  /** the highest thing over (x, z) not above `hi`; NaN = nothing */
  double top(double x, double z, double hi) const {
    double best = NAN;
    for (const auto& q : t) {
      const double det = (q[1][0] - q[0][0]) * (q[2][2] - q[0][2]) - (q[2][0] - q[0][0]) * (q[1][2] - q[0][2]); if (std::fabs(det) < 1e-9) continue;
      const double u = ((x - q[0][0]) * (q[2][2] - q[0][2]) - (q[2][0] - q[0][0]) * (z - q[0][2])) / det, w = ((q[1][0] - q[0][0]) * (z - q[0][2]) - (x - q[0][0]) * (q[1][2] - q[0][2])) / det;
      if (u < -1e-3 || w < -1e-3 || u + w > 1.001) continue;
      const double y = q[0][1] + u * (q[1][1] - q[0][1]) + w * (q[2][1] - q[0][1]); if (y <= hi && !(y <= best)) best = y;
    }
    return best;
  }
};

/** where a part stands and how it reads: P on the wall at the street, n out of the wall, r a reader's right */
struct Frame {
  double x = 0, z = 0, y = 0, nx = 0, nz = 0; double rx() const { return -nz; } double rz() const { return nx; }
  V3 at(double u, double v, double d) const { return {x + rx() * u + nx * d, y + v, z + rz() * u + nz * d}; }
  V3 n() const { return {nx, 0, nz}; }
};

struct Report { std::string kind, text; double x = 0, y = 0, z = 0, bearing = 0, gap = NAN, rough = 0, hostY = NAN, hold = 1, over = 0; bool found = false; };   // hold: the share of the whole sign (board included) with its host right behind it; over: metres it stands above the host's top
// gap: letters to wall or feet to roof; rough: how far the wall (roof) under it goes in and out

inline double num(const Json& p, const char* k, double d) { const Json* j = p.find(k); return j && j->type == Json::Num ? j->n : d; }
inline std::string str(const Json& p, const char* k, const char* d = "") { const Json* j = p.find(k); return j && j->type == Json::Str ? j->s : d; }
inline std::vector<std::string> lines(const Json& p, const char* k) { std::vector<std::string> o; const Json* j = p.find(k); if (j && j->type == Json::Str) o.push_back(j->s); else if (j && j->type == Json::Arr) for (const Json& q : j->a) o.push_back(q.s); return o; }

struct Build {
  MeshBuilder& o; V2 anchor;
  void rect(const V3& a, const V3& b, const V3& c, const V3& d, const V3& n, const Rgb& col, double k = 0, double ph = 0, double fine = 0) { face(o, {a, b, c, d}, n, col, k, ph, fine); }
  /** a box u0..u1, v0..v1, d0..d1 in a frame */
  void box(const Frame& f, double u0, double u1, double v0, double v1, double d0, double d1, const Rgb& c, double fine = 0) {
    const V3 n = f.n(), m{-n[0], 0, -n[2]}, r{f.rx(), 0, f.rz()}, l{-r[0], 0, -r[2]};
    auto P = [&](double u, double v, double d) { return f.at(u, v, d); };
    rect(P(u0, v0, d1), P(u1, v0, d1), P(u1, v1, d1), P(u0, v1, d1), n, c, 0, 0, fine); rect(P(u0, v0, d0), P(u1, v0, d0), P(u1, v1, d0), P(u0, v1, d0), m, c, 0, 0, fine);
    rect(P(u1, v0, d0), P(u1, v0, d1), P(u1, v1, d1), P(u1, v1, d0), r, c, 0, 0, fine); rect(P(u0, v0, d0), P(u0, v0, d1), P(u0, v1, d1), P(u0, v1, d0), l, c, 0, 0, fine);
    rect(P(u0, v1, d0), P(u1, v1, d0), P(u1, v1, d1), P(u0, v1, d1), {0, 1, 0}, c, 0, 0, fine); rect(P(u0, v0, d0), P(u1, v0, d0), P(u1, v0, d1), P(u0, v0, d1), {0, -1, 0}, c, 0, 0, fine);
  }
  /** a steel bar between two points, `w` thick */
  void bar(const V3& a, const V3& b, double w, const Rgb& c, double fine = 0) {
    const V3 d = unit(sub(b, a)); V3 s = std::fabs(d[1]) > 0.95 ? V3{1, 0, 0} : unit(cross(d, {0, 1, 0})); const V3 t = unit(cross(s, d)); const double k = w / 2;
    auto off = [&](const V3& p, double i, double j) { return V3{p[0] + s[0] * i + t[0] * j, p[1] + s[1] * i + t[1] * j, p[2] + s[2] * i + t[2] * j}; };
    const double q[5][2] = {{-k, -k}, {k, -k}, {k, k}, {-k, k}, {-k, -k}};
    for (int i = 0; i < 4; i++) { const double mi = (q[i][0] + q[i + 1][0]) / w, mj = (q[i][1] + q[i + 1][1]) / w; const V3 n = unit(sub(off(a, mi, mj), a));
      rect(off(a, q[i][0], q[i][1]), off(b, q[i][0], q[i][1]), off(b, q[i + 1][0], q[i + 1][1]), off(a, q[i + 1][0], q[i + 1][1]), n, c, 0, 0, fine); }
  }
  /** a bulb on a face: a low pyramid toward the reader */
  void bulb(const V3& p, const V3& n, const Rgb& c, double k, double ph, double r = BULB_R) {
    const V3 s = std::fabs(n[1]) > 0.9 ? V3{1, 0, 0} : unit(cross(n, {0, 1, 0})), t = unit(cross(s, n)); const uint32_t b = (uint32_t)o.vertexCount();
    for (int i = 0; i < 4; i++) { const double a = i & 1 ? 1 : -1, e = i & 2 ? 1 : -1; const V3 q{(s[0] * a + t[0] * e), (s[1] * a + t[1] * e), (s[2] * a + t[2] * e)}; letters3d::vert(o, {p[0] + q[0] * r, p[1] + q[1] * r, p[2] + q[2] * r}, n, c, k, ph, 1); }
    letters3d::vert(o, {p[0] + n[0] * r * 1.4, p[1] + n[1] * r * 1.4, p[2] + n[2] * r * 1.4}, n, c, k, ph, 1);
    const int e[4][2] = {{0, 1}, {1, 3}, {3, 2}, {2, 0}}; for (auto& q : e) letters3d::tri(o, b + q[0], b + q[1], b + 4, n);
  }
  /** bulbs along a line, chasing if k says so */
  void bulbs(const V3& a, const V3& b, const V3& n, const Rgb& c, double k, double& run, double step = BULB_STEP) {
    const V3 d = sub(b, a); const double L = std::sqrt(letters3d::dot(d, d)); const int m = std::max(1, (int)std::lround(L / step));
    for (int i = 0; i < m; i++) { const double f = (i + 0.5) / m; bulb({a[0] + d[0] * f, a[1] + d[1] * f, a[2] + d[2] * f}, n, c, k, std::fmod((run + L * f) / (step * 4), 1.0)); }
    run += L;
  }
  /** a flat board of an outline (convex, or a star round its middle), d0..d1 thick, in a frame */
  void board(const Frame& f, const std::vector<V2>& q, double d0, double d1, const Rgb& c, const Rgb& edge, bool back) {
    double mu = 0, mv = 0; for (const V2& p : q) mu += p[0] / q.size(), mv += p[1] / q.size(); const V3 n = f.n();
    for (int s = 0; s < (back ? 2 : 1); s++) {
      const double d = s ? d0 : d1; const V3 m = s ? V3{-n[0], 0, -n[2]} : n; const uint32_t b = (uint32_t)o.vertexCount(); letters3d::vert(o, f.at(mu, mv, d), m, c, 0, 0, 0);
      for (const V2& p : q) letters3d::vert(o, f.at(p[0], p[1], d), m, c, 0, 0, 0);
      for (size_t i = 0; i < q.size(); i++) letters3d::tri(o, b, b + 1 + (uint32_t)i, b + 1 + (uint32_t)((i + 1) % q.size()), m);
    }
    for (size_t i = 0; i < q.size(); i++) { const V2 &a = q[i], &b = q[(i + 1) % q.size()]; const V3 p = f.at(a[0], a[1], d0), t = f.at(b[0], b[1], d0); V3 out = unit(sub(f.at(a[0] + (b[1] - a[1]), a[1] - (b[0] - a[0]), d0), p));
      if ((a[0] + b[0] - 2 * mu) * (b[1] - a[1]) - (a[1] + b[1] - 2 * mv) * (b[0] - a[0]) < 0) out = {-out[0], -out[1], -out[2]};
      rect(p, t, f.at(b[0], b[1], d1), f.at(a[0], a[1], d1), out, edge); }
  }
  /** a shining line just inside an outline */
  void border(const Frame& f, const std::vector<V2>& q, double in, double wide, double d, const Rgb& c, double k) {
    double mu = 0, mv = 0; for (const V2& p : q) mu += p[0] / q.size(), mv += p[1] / q.size();
    auto to = [&](const V2& p, double by) { const double a = p[0] - mu, b = p[1] - mv; auto less = [&](double e) { return e > 0 ? std::max(0.0, e - by) : std::min(0.0, e + by); }; return V2{mu + less(a), mv + less(b)}; };
    for (size_t i = 0; i < q.size(); i++) { const V2 a = to(q[i], in), b = to(q[(i + 1) % q.size()], in), g = to(q[(i + 1) % q.size()], in + wide), h = to(q[i], in + wide); rect(f.at(a[0], a[1], d), f.at(b[0], b[1], d), f.at(g[0], g[1], d), f.at(h[0], h[1], d), f.n(), c, k); }
  }
};
/** outlines, w wide and H high, foot at v = 0 (counter-clockwise) */
inline std::vector<V2> outline(const std::string& shape, double w, double H) {
  const double a = w / 2; std::vector<V2> q;
  auto arc = [&](double cu, double cv, double ru, double rv, double t0, double t1, int n) { for (int i = 0; i <= n; i++) { const double t = t0 + (t1 - t0) * i / n; q.push_back({cu + ru * std::cos(t), cv + rv * std::sin(t)}); } };
  if (shape == "round") { const double r = std::min(a, H / 2); if (w > H) { arc(a - r, H / 2, r, r, -M_PI / 2, M_PI / 2, 8); arc(-a + r, H / 2, r, r, M_PI / 2, 3 * M_PI / 2, 8); } else { arc(0, H - r, r, r, 0, M_PI, 10); arc(0, r, r, r, M_PI, 2 * M_PI, 10); } return q; }
  if (shape == "point") return {{-a * 0.3, 0}, {a * 0.3, 0}, {a, a * 0.8}, {a, H - a * 1.4}, {0, H}, {-a, H - a * 1.4}, {-a, a * 0.8}};
  if (shape == "step") return {{-a * 0.7, 0}, {a * 0.7, 0}, {a, a * 0.6}, {a, H - a * 1.2}, {a * 0.7, H - a * 1.2}, {a * 0.7, H - a * 0.6}, {a * 0.35, H - a * 0.6}, {a * 0.35, H}, {-a * 0.35, H}, {-a * 0.35, H - a * 0.6}, {-a * 0.7, H - a * 0.6}, {-a * 0.7, H - a * 1.2}, {-a, H - a * 1.2}, {-a, a * 0.6}};
  if (shape == "arch") { q.push_back({-a, 0}); q.push_back({a, 0}); arc(0, H * 0.72, a, H * 0.28, 0, M_PI, 12); return q; }
  return {{-a, 0}, {a, 0}, {a, H}, {-a, H}};
}

/** one part of a row, drawn on what stands there. `street`(x, z) = the ground's height. false: no host here */
inline bool part(const Json& p, const Host& H, double ax, double az, double bearing, const std::function<double(double, double)>& street, MeshBuilder& out, Report& rep) {
  const std::string kind = str(p, "kind", "wall"), mode = str(p, "mode"); const double b = bearing * M_PI / 180;
  Frame f; f.nx = std::sin(b); f.nz = std::cos(b); const double u0 = num(p, "u", 0); f.x = ax + f.rx() * u0; f.z = az + f.rz() * u0;
  const double seen = num(p, "reach", REACH_OUT); f.y = street(f.x + f.nx * 2, f.z + f.nz * 2);
  const letters3d::Font& F = letters3d::font(str(p, "font", "grotesqueB")); const std::vector<std::string> txt = lines(p, "text"); rep.kind = kind; rep.text = txt.empty() ? str(p, "name") : txt[0];
  std::vector<std::vector<uint32_t>> tx; for (const auto& s : txt) tx.push_back(letters3d::cps(s));
  std::vector<double> hs; if (const Json* j = p.find("h")) { if (j->type == Json::Arr) for (const Json& q : j->a) hs.push_back(q.n); else hs.push_back(j->n); } if (hs.empty()) hs.push_back(1); while (hs.size() < tx.size()) hs.push_back(hs.back());
  const double track = num(p, "track", 0.02), y = num(p, "y", 4); double W = 0, T = 0, maxW = num(p, "width", 0); const double gapL = num(p, "leading", 0.45);
  // the front, as drawn: rays along the way the reader looks
  auto wall = [&](double u, double v) { const V3 q = f.at(u, v, seen); const double k = H.level(q[0], q[1], q[2], -f.nx, -f.nz, seen + REACH_IN); return std::isnan(k) ? NAN : seen - k; };   // how far the wall stands before the line
  if (const double F0 = num(p, "fit", 0); F0 > 0) {   // the front's own middle and width: the longest stretch at that height without a step
    const double v = y + hs[0] / 2, st = 0.5; double u0 = NAN, last = NAN, bu = 0, bl = 0; for (double u = -F0; u <= F0 + st; u += st) { const double k = u > F0 ? NAN : wall(u, v); if (std::isnan(k) || (!std::isnan(last) && std::fabs(k - last) > num(p, "step", 0.7))) { if (!std::isnan(u0) && u - st - u0 > bl) bl = u - st - u0, bu = (u0 + u - st) / 2; u0 = std::isnan(k) ? NAN : u; } else if (std::isnan(u0)) u0 = u; last = k; }
    if (bl <= 0) return false; const V3 q = f.at(bu + num(p, "aside", 0) * bl / 2, 0, 0); f.x = q[0]; f.z = q[2]; maxW = std::min(maxW > 0 ? maxW : 1e9, bl * num(p, "fill", 0.85));
  }
  std::vector<double> lw; for (size_t i = 0; i < tx.size(); i++) { double w = letters3d::length(F, tx[i], track) * hs[i]; if (maxW > 0 && w > maxW) { if (p.find("fit")) hs[i] *= maxW / w; w = maxW; } lw.push_back(w); W = std::max(W, w); T += hs[i] + (i ? gapL * hs[i] : 0); }   // (fit: smaller letters; width alone: narrower ones)
  const bool free = p.find("free") != nullptr; const double span = kind == "blade" ? 0.3 : kind == "marquee" ? num(p, "wide", 6) : W; const double v0 = kind == "roof" ? 3 : y, v1 = kind == "roof" ? 3 : kind == "blade" ? y + num(p, "high", 6) : kind == "marquee" ? y + num(p, "high", 1.2) : y + T;
  if (!free && (kind != "roof" || !p.find("y"))) {
    std::vector<double> d; for (double v : {v0, (v0 + v1) / 2, v1}) for (int i = 0; i <= 8; i++) { const double k = wall((i / 8.0 - 0.5) * span * 0.96, v); if (!std::isnan(k)) d.push_back(k); }
    if (d.size() < 6) return false;
    std::sort(d.begin(), d.end()); const double mid = d[d.size() / 2]; double fr = mid; for (double k : d) if (k < mid + num(p, "proud", 0.9)) fr = std::max(fr, k);   // (an awning further out does not push the sign away)
    f.x += f.nx * fr; f.z += f.nz * fr; double back = fr; for (double k : d) back = std::min(back, k); rep.rough = fr - back;
  }
  rep.found = true; const double o0 = num(p, "out", 0.05), depth = num(p, "depth", std::max(0.06, 0.14 * hs[0])); rep.bearing = bearing; rep.gap = o0;
  Look k; k.face = hexOf(p.find("colour"), {0.93, 0.92, 0.88}); k.side = hexOf(p.find("side"), {k.face[0] * 0.55, k.face[1] * 0.55, k.face[2] * 0.55}); k.kFace = code(mode, num(p, "glow", 0)); k.slant = num(p, "slant", 0);
  if (const Json* l = p.find("line")) { k.line = true; k.neon = hexOf(l, {1, 0.2, 0.15}); k.kNeon = code(mode, 1.3); }
  const Rgb board = hexOf(p.find("board"), {0.12, 0.12, 0.13}), edge = hexOf(p.find("edge"), {board[0] * 0.7, board[1] * 0.7, board[2] * 0.7}), steel = hexOf(p.find("steel"), {0.27, 0.28, 0.29}), bulbC = hexOf(p.find("bulbs"), {1, 0.86, 0.6}), rim = hexOf(p.find("border"), {1, 0.3, 0.2});
  Build B{out, {f.x, f.z}}; const size_t first = out.vertexCount(); const double pad = num(p, "pad", 0.4) * hs[0]; const std::string shape = str(p, "shape", kind == "wall" ? "none" : "rect"); double run = 0;

  if (kind == "wall") {
    double d = o0; const double R = num(p, "round", 0), A = num(p, "arc", 0);
    if (shape != "none") { const double th = num(p, "thick", 0.16), bw = num(p, "wide", W + 2 * pad + (shape == "round" ? T * 0.6 : 0)), bh = num(p, "high", T * (shape == "arch" ? 1.35 : 1) + 2 * pad); Frame g = f; g.y += shape == "arch" ? y - pad : y - (bh - T) / 2; const auto q = outline(shape, bw, bh); B.board(g, q, o0, o0 + th, board, edge, free);
      if (free) for (double e : {-1.0, 1.0}) B.box(f, e * bw * 0.36 - 0.13, e * bw * 0.36 + 0.13, -0.3, y - (bh - T) / 2 + 0.1, o0 + th * 0.2, o0 + th * 0.8, steel);
      if (p.find("border")) B.border(g, q, 0.05, 0.07, o0 + th + 0.03, rim, code(mode, 1.3));
      if (p.find("bulbs")) for (size_t i = 0; i < q.size(); i++) { const V2 a = q[i], e = q[(i + 1) % q.size()]; auto in = [&](const V2& s) { return g.at(s[0] * (1 - 0.12 / std::max(0.2, bw / 2)), bh / 2 + (s[1] - bh / 2) * (1 - 0.12 / std::max(0.2, bh / 2)), o0 + th); }; B.bulbs(in(a), in(e), f.n(), bulbC, code("chase", 1.4), run); }
      d += th; }
    k.d0 = d; k.d1 = d + depth; const Frame f0 = f;
    for (int s = 0; s < (free ? 2 : 1); s++) { double v = y + T; if (s) { const V3 q = f0.at(0, 0, o0 + d); f.x = q[0]; f.z = q[2]; f.nx = -f0.nx; f.nz = -f0.nz; }
    for (size_t i = 0; i < tx.size(); i++) { v -= hs[i] + (i ? gapL * hs[i] : 0);
      const Map m = [&, v](double u, double w, double e) -> V3 {
        if (A > 0) { const double t = u / A, r = A + w; return f.at(r * std::sin(t), v + r * std::cos(t) - A, e); }
        if (R > 0) { const double t = u / R, r = R + e; return f.at(r * std::sin(t), v + w, r * std::cos(t) - R); }
        return f.at(u, v + w, e); };
      letters3d::line(out, F, tx[i], hs[i], track, lw[i], k, m); } }
    f = f0; rep.y = f.y + y; if (free) rep.gap = 0;
    else {   // measured, not promised: from the back of the finished sign to what stands behind it, over its whole face
      const double bw = shape != "none" ? num(p, "wide", W + 2 * pad + (shape == "round" ? T * 0.6 : 0)) : W, lo = shape != "none" ? y - pad : y, hi = y + T + (shape != "none" ? pad : 0); std::vector<double> gs; int n = 0;
      for (int j = 0; j < 4; j++) for (int i = 0; i <= 16; i++, n++) { const double u = (i / 16.0 - 0.5) * bw * 0.98, v = lo + (hi - lo) * (0.06 + 0.88 * j / 3.0); double back = o0, uu = u; if (R > 0) { const double t = u / R; uu = (R + o0) * std::sin(t); back = (R + o0) * std::cos(t) - R; } const double k = wall(uu, v); if (!std::isnan(k)) gs.push_back(back - k); }
      std::sort(gs.begin(), gs.end()); int near = 0; for (double g : gs) near += g < std::max(1.3, hs[0] * 0.7) && g > -0.6;   /* (tower letters stand on rails) */ rep.hold = near / (double)n; rep.gap = gs.empty() ? NAN : gs[gs.size() / 2]; rep.rough = gs.empty() ? NAN : gs.back() - gs.front(); }
  } else if (kind == "roof") {
    const double set = num(p, "set", 0.7), rise = num(p, "rise", 0.35); double base = NAN, low = NAN; const int n = std::max(1, (int)std::ceil(W / STEEL_POST)); std::vector<double> feet((size_t)n + 1);
    const double hi = f.y + num(p, "below", 400);
    for (int i = 0; i <= n; i++) { const V3 q = f.at((i / (double)n - 0.5) * W * 0.98, 0, -set); const double t = H.top(q[0], q[2], hi); feet[(size_t)i] = t; if (!std::isnan(t)) { if (!(t <= base)) base = t; if (!(t >= low)) low = t; } }
    const bool fixed = p.find("y") != nullptr; if (std::isnan(base)) { if (!fixed) return false; low = base = f.y + y; } if (fixed) base = f.y + y - rise;
    Frame g = f; g.y = 0; k.d0 = -set; k.d1 = -set + depth; k.back = true; if (p.find("backs")) k.kSide = k.kFace * 0.7; double v = base + rise + T; rep.hostY = low; rep.gap = base - std::max(low, base - 50); rep.rough = base - low; rep.y = base + rise; double air = 0;
    for (int i = 0; i <= n; i++) if (std::isnan(feet[(size_t)i])) air++; rep.gap = air ? NAN : 0; rep.hold = 1 - air / (n + 1);
    for (size_t i = 0; i < tx.size(); i++) { v -= hs[i] + (i ? gapL * hs[i] : 0); const Map m = [&, v](double u, double w, double e) { return g.at(u, v + w, e); }; letters3d::line(out, F, tx[i], hs[i], track, lw[i], k, m);
      for (double w : {0.12, 0.82}) B.box(g, -lw[i] / 2 - 0.2, lw[i] / 2 + 0.2, v + hs[i] * w - 0.05, v + hs[i] * w + 0.05, -set - 0.12, -set - 0.02, steel); }
    const double topV = base + rise + T * 0.95, br = std::max(0.8, T * 0.6);
    for (int i = 0; i <= n; i++) { const double u = (i / (double)n - 0.5) * W * 0.98, ft = std::isnan(feet[(size_t)i]) ? base : feet[(size_t)i]; B.bar(g.at(u, ft - 0.05, -set - 0.14), g.at(u, topV, -set - 0.14), 0.09, steel);
      const V3 q = g.at(u, 0, -set - br); const double t = H.top(q[0], q[2], base + T + 1); B.bar(g.at(u, topV - T * 0.15, -set - 0.14), g.at(u, (std::isnan(t) ? ft : t) - 0.05, -set - br), 0.07, steel, 1); }
    B.bar(g.at(-W / 2, base + rise * 0.6, -set - 0.14), g.at(W / 2, base + rise * 0.6, -set - 0.14), 0.08, steel);
  } else if (kind == "blade") {
    const double h = hs[0], step = num(p, "step", letters3d::SPACE_VERT), wide = num(p, "wide", h * 1.7), th = num(p, "thick", 0.35), so = num(p, "off", 0.35); const bool turned = p.find("turned") != nullptr;
    double col = 0; if (!tx.empty()) { if (turned) col = lw[0]; else { col = -(step - 1) * h; for (uint32_t c : tx[0]) col += (c == ' ' ? 0.6 : c == '\'' || c == 0x2019 ? 0 : 1) * step * h; } }
    const std::vector<std::string> head = lines(p, "head"), foot = lines(p, "foot"); const double sm = num(p, "small", h * 0.42); const double hx = head.size() * sm * 1.6, fx = foot.size() * sm * 1.6;
    const double tip = shape == "point" || shape == "step" || shape == "disc" ? wide * 0.6 : shape == "round" ? wide * 0.3 : 0, high = std::max(num(p, "high", 0), col + 2 * pad + tip * 1.4 + hx + fx), s0 = o0 + so; const double mid = pad + tip * 0.4 + fx + col / 2;
    const auto q = outline(shape == "disc" ? "rect" : shape, wide, high);
    for (int s = 0; s < 2; s++) {   // the two sides: a frame each, looking along the front
      Frame g; const double e = s ? 1 : -1; g.nx = f.rx() * e; g.nz = f.rz() * e; const V3 c = f.at(0, y, s0 + wide / 2); g.x = c[0]; g.y = c[1]; g.z = c[2];
      B.board(g, q, -0.001, th / 2, board, edge, false);
      if (shape == "disc") { const auto r = outline("round", wide * 1.25, wide * 1.25); Frame j = g; j.y += high - wide * 0.45; B.board(j, r, -0.001, th / 2 + 0.05, edge, edge, false); if (p.find("border")) B.border(j, r, 0.08, 0.08, th / 2 + 0.09, rim, code(mode, 1.3)); }
      if (p.find("border")) B.border(g, q, 0.05, 0.07, th / 2 + 0.03, rim, code(mode, 1.3));
      if (p.find("bulbs")) for (size_t i = 0; i < q.size(); i++) { const V2 a = q[i], t = q[(i + 1) % q.size()]; auto in = [&](const V2& w) { return g.at(w[0] * (1 - 0.16 / wide), high / 2 + (w[1] - high / 2) * (1 - 0.16 / high), th / 2); }; B.bulbs(in(a), in(t), g.n(), bulbC, code("chase", 1.4), run); }
      k.d0 = th / 2; k.d1 = th / 2 + std::min(depth, 0.18);
      if (!tx.empty()) { if (turned) letters3d::line(out, F, tx[0], h, track, lw[0], k, [&](double u, double v, double d) { return g.at(-(v - h / 2), mid + u, d); }); else letters3d::column(out, F, tx[0], h, step, k, [&](double u, double v, double d) { return g.at(u, mid + v, d); }); }
      auto small = [&](const std::vector<std::string>& w, double from) { for (size_t i = 0; i < w.size(); i++) { const auto c = letters3d::cps(w[i]); const double l = std::min(letters3d::length(F, c, track) * sm, wide * 0.86), v = from + (w.size() - 1 - i) * sm * 1.6; letters3d::line(out, F, c, sm, track, l, k, [&](double u, double a, double d) { return g.at(u, v + a, d); }); } };
      small(foot, pad * 0.8 + tip * 0.4); small(head, mid + col / 2 + sm * 0.8);
    }
    for (double v : {high * 0.18, high * 0.82}) { const double a = wall(0, y + v); if (std::isnan(a)) continue; B.bar(f.at(0, y + v, std::min(-0.05, a - 0.15)), f.at(0, y + v, s0 + 0.05), 0.1, steel); }   // (each arm as long as its wall is deep)
    rep.y = f.y + y; { const double a = wall(0, y + high * 0.18), b = wall(0, y + high * 0.82); rep.gap = -(std::isnan(a) ? b : a); rep.hold = ((std::isnan(a) || a < -1.3 ? 0 : 1) + (std::isnan(b) || b < -1.3 ? 0 : 1)) / 2.0;   // (its two arms: do they reach the wall)
      const V3 q = f.at(0, 0, -0.6); const double t = H.top(q[0], q[2], 1e9); rep.over = std::isnan(t) ? 0 : f.y + y + high - t; }
  } else if (kind == "marquee") {
    const double w = num(p, "wide", 6), D = num(p, "deep", 2.2), hi = num(p, "high", 1.3); const Rgb white = hexOf(p.find("paper"), {0.96, 0.95, 0.9}); const double kP = code("", num(p, "paper_glow", 0.55));
    std::vector<V2> plan = shape == "vee" ? std::vector<V2>{{-w / 2, 0}, {-w * 0.42, D * 0.35}, {-0.35, D}, {0.35, D}, {w * 0.42, D * 0.35}, {w / 2, 0}} : std::vector<V2>{{-w / 2, 0}, {-w / 2, D}, {w / 2, D}, {w / 2, 0}};   // (u, d) from a reader's left round to his right
    const std::vector<std::string> bill = lines(p, "bill"), name = lines(p, "name"); const letters3d::Font& BF = letters3d::font("condensed");
    for (double v : {0.0, hi}) for (size_t i = 0; i + 2 < plan.size(); i++) { const V3 n{0, v > 0 ? 1.0 : -1.0, 0}; const V3 a = f.at(0, y + v, 0), q1 = f.at(plan[i][0], y + v, plan[i][1]), q2 = f.at(plan[i + 1][0], y + v, plan[i + 1][1]), q3 = f.at(plan[i + 2][0], y + v, plan[i + 2][1]); if (i % 2 == 0) B.rect(a, q1, q2, q3, n, board); }
    for (size_t i = 0; i + 1 < plan.size(); i++) {   // each side its own frame, u from its middle
      const V2 a = plan[i], e = plan[i + 1]; const double L = std::hypot(e[0] - a[0], e[1] - a[1]); Frame g; const V3 pa = f.at(a[0], y, a[1]), pe = f.at(e[0], y, e[1]); const double rx = (pe[0] - pa[0]) / L, rz = (pe[2] - pa[2]) / L;
      g.nx = rz; g.nz = -rx; g.x = (pa[0] + pe[0]) / 2; g.z = (pa[2] + pe[2]) / 2; g.y = f.y + y; const double band = 0.16;
      B.box(g, -L / 2, L / 2, 0, hi, -0.08, 0, board);
      if (L > 1.2) { const double l = L / 2 - 0.18; B.rect(g.at(-l, band, 0.02), g.at(l, band, 0.02), g.at(l, hi - band, 0.02), g.at(-l, hi - band, 0.02), g.n(), white, kP);
        if (!bill.empty()) { const double lh = (hi - 2 * band) / (bill.size() * 1.35 + 0.35); Look t; t.face = hexOf(p.find("ink"), {0.09, 0.08, 0.09}); t.side = t.face; t.d0 = 0.02; t.d1 = 0.035;
          for (size_t j = 0; j < bill.size(); j++) { const auto c = letters3d::cps(bill[j]); const double len = std::min(letters3d::length(BF, c, 0.06) * lh, 2 * l * 0.92), v = hi - band - (j + 1) * lh * 1.35; letters3d::line(out, BF, c, lh, 0.06, len, t, [&](double u, double s, double d) { return g.at(u, v + s, d); }); } } }
      if (p.find("bulbs")) for (double v : {0.07, hi - 0.07}) B.bulbs(g.at(-L / 2, v, 0.01), g.at(L / 2, v, 0.01), g.n(), bulbC, code("chase", 1.4), run);
      if (p.find("border")) for (double v : {0.02, hi - 0.1}) B.rect(g.at(-L / 2, v, 0.03), g.at(L / 2, v, 0.03), g.at(L / 2, v + 0.08, 0.03), g.at(-L / 2, v + 0.08, 0.03), g.n(), rim, code(mode, 1.3));
      if (!name.empty() && L > 1.5 && (shape == "vee" || i == 1 || p.find("name_sides"))) { const double nh = num(p, "name_h", 0.7); const letters3d::Font& NF = letters3d::font(str(p, "name_font", str(p, "font", "grotesqueB").c_str())); Look t = k; t.d0 = -0.1; t.d1 = 0.05; t.back = true; const auto c = letters3d::cps(name[0]); const double len = std::min(letters3d::length(NF, c, track) * nh, L * 0.94);
        letters3d::line(out, NF, c, nh, track, len, t, [&](double u, double s, double d) { return g.at(u, hi + 0.1 + s, d); }); B.box(g, -len / 2, len / 2, hi, hi + 0.1, -0.08, 0, board); }
    }
    if (p.find("bulbs")) for (double d = 0.4; d < D * 0.85; d += 0.5) { const double hw = shape == "vee" ? w * 0.42 * (1 - d / D) + 0.1 : w / 2 - 0.3; double r2 = d * 3; if (hw > 0.3) B.bulbs(f.at(-hw, y - 0.01, d), f.at(hw, y - 0.01, d), {0, -1, 0}, bulbC, code("", 1.0), r2, 0.5); }
    rep.y = f.y + y;
  } else return false;
  rep.x = f.x; rep.z = f.z; out.uvs2.resize(out.vertexCount() * 2, 0.0); for (size_t i = first; i < out.vertexCount(); i++) { out.uvs2[i * 2] = f.x; out.uvs2[i * 2 + 1] = f.z; }
  return true;
}
}}  // namespace geo::letter_signs
