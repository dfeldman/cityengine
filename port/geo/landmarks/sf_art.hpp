// landmarks/sf/art.ts — paintedHeart (the twelve Hearts in San Francisco keys). Line-by-line; `// art.ts:N` tags.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_art_ts {

constexpr Rgb GRANITE{0.42, 0.4, 0.38};  // art.ts:30

// art.ts:224 heartRing
inline std::vector<P2> heartRing(double scale) {
  std::vector<P2> pts;
  const int n = 32;
  for (int i = 0; i < n; i++) {
    const double t = ((double)i / n) * M_PI * 2;
    const double x = 16 * std::pow(jsSin(t), 3);
    const double y = 13 * jsCos(t) - 5 * jsCos(2 * t) - 2 * jsCos(3 * t) - jsCos(4 * t);
    pts.push_back({(x / 16) * scale, (y / 17) * scale});
  }
  return pts;
}

enum class Design { stripes, dots, bands, rainbow, splotch, labyrinth, plain };
struct HeartPaint { Rgb base, accent; Design design; };

// art.ts:270 paintedHeart
inline void paintedHeart(MeshBuilder& out, const HeartPaint& paint) {
  const double GRAN_TAG = surfaceTag("granite"), METAL_TAG = surfaceTag("metal");
  const double plinthH = 0.8;
  box(out, 0, plinthH / 2, 0, 0.95, plinthH / 2, 0.75, GRANITE, GRAN_TAG);  // :272
  const double R = 1.6;
  const double depth = 0.55;
  const double baseY = plinthH + R;
  const std::vector<P2> ring = heartRing(R);
  const int K = 8;
  struct P3 { double x, y, z; };
  auto layer = [&](int k) -> std::vector<P3> {  // :281
    const double t = -0.9 + (1.8 * k) / K;
    const double sc = std::pow(jsMax(0, 1 - t * t), 0.35);
    std::vector<P3> r;
    for (const P2& p : ring) r.push_back({p.x * sc, baseY + (p.z + 0.2 * R) * sc - 0.2 * R, t * depth});
    return r;
  };
  const Rgb RAINBOW[6] = {{0.85, 0.15, 0.15}, {0.95, 0.55, 0.1}, {0.95, 0.85, 0.15}, {0.2, 0.65, 0.3}, {0.15, 0.4, 0.8}, {0.5, 0.25, 0.7}};  // :285
  auto colourAt = [&](double x, double y, double z) -> Rgb {  // :286
    const double h = y - plinthH;
    switch (paint.design) {
      case Design::stripes: return std::fmod(std::floor((x + h) * 2.2), 2) == 0 ? paint.base : paint.accent;
      case Design::dots: return (std::hypot((std::fmod(std::fmod(x * 2.4, 1) + 1, 1)) - 0.5, (std::fmod(std::fmod(h * 2.4, 1) + 1, 1)) - 0.5) < 0.22) ? paint.accent : paint.base;
      case Design::bands: return std::fmod(std::floor(h * 2.5), 2) == 0 ? paint.base : paint.accent;
      case Design::rainbow: return RAINBOW[(int)jsMax(0, jsMin(5, std::floor((h / (2 * R)) * 6)))];
      case Design::splotch: return (jsSin(x * 5.1 + z * 3) * jsSin(h * 4.3 + x * 2) > 0.35) ? paint.accent : paint.base;
      case Design::labyrinth: return (std::fabs(jsSin(std::hypot(x, h - R) * 7)) < 0.25) ? paint.accent : paint.base;
      default: return paint.base;
    }
  };
  for (int k = 0; k < K; k++) {  // :298
    const std::vector<P3> A = layer(k), B = layer(k + 1);
    for (size_t i = 0; i < ring.size(); i++) {
      const size_t j = (i + 1) % ring.size();
      std::array<V3, 4> q = {{{A[i].x, A[i].y, A[i].z}, {A[j].x, A[j].y, A[j].z}, {B[j].x, B[j].y, B[j].z}, {B[i].x, B[i].y, B[i].z}}};
      const double ux = q[1][0] - q[0][0], uy = q[1][1] - q[0][1], uz = q[1][2] - q[0][2];
      const double vx = q[3][0] - q[0][0], vy = q[3][1] - q[0][1], vz = q[3][2] - q[0][2];
      V3 n = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
      const double cx = (q[0][0] + q[2][0]) / 2, cy = (q[0][1] + q[2][1]) / 2 - baseY + 0.2 * R, cz = (q[0][2] + q[2][2]) / 2;
      std::array<V3, 4> quad = q;
      if (n[0] * cx + n[1] * cy + n[2] * cz < 0) { n = {-n[0], -n[1], -n[2]}; quad = {{q[0], q[3], q[2], q[1]}}; }  // :309
      const double L = jsOr1(jsHypot({n[0], n[1], n[2]}));
      out.quad(quad, {n[0] / L, n[1] / L, n[2] / L}, UVQ, colourAt(cx, (q[0][1] + q[2][1]) / 2, cz), METAL_TAG);
    }
  }
  for (int side : {-1, 1}) {  // :318
    const std::vector<P3> E = layer(side < 0 ? 0 : K);
    const V3 c = {0, baseY - 0.2 * R * 0.6, side * depth * 1.05};
    for (size_t i = 0; i < E.size(); i++) {
      const size_t j = (i + 1) % E.size();
      const V3 a = {E[i].x, E[i].y, E[i].z}, b = {E[j].x, E[j].y, E[j].z};
      const Rgb col = colourAt((a[0] + b[0]) / 3, (a[1] + b[1] + c[1]) / 3, side * depth);
      const std::array<V2, 4> uv = {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}};
      out.quad(side > 0 ? std::array<V3, 4>{{a, b, c, c}} : std::array<V3, 4>{{b, a, c, c}}, {0, 0, (double)side}, uv, col, METAL_TAG);
    }
  }
}

inline const std::vector<std::pair<const char*, HeartPaint>>& hearts() {
  static const std::vector<std::pair<const char*, HeartPaint>> H = {  // :330
    {"heartLabyrinthine", {{0.12, 0.2, 0.45}, {0.95, 0.82, 0.3}, Design::labyrinth}},
    {"heartButterflight", {{0.55, 0.78, 0.9}, {0.92, 0.45, 0.15}, Design::splotch}},
    {"heartUnionSquare", {{0.8, 0.1, 0.15}, {0.97, 0.95, 0.9}, Design::dots}},
    {"heartMyHeart", {{0.9, 0.85, 0.75}, {0.75, 0.12, 0.18}, Design::stripes}},
    {"heartOpen", {{0.6, 0.8, 0.85}, {0.85, 0.95, 0.98}, Design::bands}},
    {"heartRichmond", {{0.2, 0.55, 0.35}, {0.95, 0.9, 0.3}, Design::stripes}},
    {"heartPanhandle", {{0.7, 0.2, 0.5}, {0.2, 0.6, 0.9}, Design::rainbow}},
    {"heartHaight", {{0.95, 0.93, 0.88}, {0.1, 0.1, 0.12}, Design::splotch}},
    {"heartBronze", {{0.45, 0.3, 0.18}, {0.45, 0.3, 0.18}, Design::plain}},
    {"heartMetal", {{0.62, 0.64, 0.66}, {0.62, 0.64, 0.66}, Design::plain}},
    {"heartMigrant", {{0.85, 0.55, 0.2}, {0.2, 0.35, 0.6}, Design::stripes}},
    {"heartWave", {{0.2, 0.45, 0.7}, {0.92, 0.95, 0.97}, Design::bands}},
  };
  return H;
}

inline bool has(const std::string& key) {
  for (const auto& h : hearts()) if (key == h.first) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit&) {
  for (const auto& h : hearts()) if (key == h.first) { paintedHeart(out, h.second); return true; }
  return false;
}

}  // namespace sf_art_ts
}  // namespace geo
