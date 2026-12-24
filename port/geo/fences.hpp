// fences.hpp — PORT-ONLY: where the fences of fence_parts.hpp stand, by rule: mapped railings first, then round greens, then round courts. No drawing here: panels and posts are handed to `put`.
// A panel is left out wherever a way (road with its pavements, path, track across a square) or a house comes near: those are the gates. Raised, bridge and tunnel ways do not count.
#pragma once
#include <cmath>
#include <functional>
#include <vector>
#include "tune.hpp"
namespace geo {
namespace fence {
TUNE(double, FENCE_DENSITY, 0.7);     // share of the greens and courts that get one, 0 .. 1 (mapped railings always)
TUNE(double, FENCE_WAY_CLEAR, 0.35); TUNE(double, FENCE_HOUSE_CLEAR, 0.5); TUNE(double, FENCE_INSET, 0.45); TUNE(double, FENCE_MIN_RUN, 3.5); TUNE(double, FENCE_GREEN_MIN, 60); TUNE(double, FENCE_GREEN_LOW, 500);   // m; m2: below LOW only hoops
struct Pt { double x, z; };
struct Way { std::vector<Pt> p; double half, walk; };
struct Line { std::vector<Pt> p; bool closed; int part, post; double seed; bool mapped; };
struct Put { int part; double x, y, z, yaw, wide; Pt a, b; bool mapped; };
inline double h01(double s) { const double q = std::sin(s * 12.9898 + 78.233) * 43758.5453; return q - std::floor(q); }
inline double pd(Pt p, Pt a, Pt b) { const double x = b.x - a.x, z = b.z - a.z, l = x * x + z * z, t = l > 0 ? std::fmax(0, std::fmin(1, ((p.x - a.x) * x + (p.z - a.z) * z) / l)) : 0; return std::hypot(a.x + x * t - p.x, a.z + z * t - p.z); }
inline bool cross(Pt a, Pt b, Pt c, Pt d) { const auto s = [](Pt p, Pt q, Pt r) { return (q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x); }; return s(a, b, c) * s(a, b, d) <= 0 && s(c, d, a) * s(c, d, b) <= 0 && std::fmax(a.x, b.x) >= std::fmin(c.x, d.x) && std::fmax(c.x, d.x) >= std::fmin(a.x, b.x) && std::fmax(a.z, b.z) >= std::fmin(c.z, d.z) && std::fmax(c.z, d.z) >= std::fmin(a.z, b.z); }
inline double apart(Pt a, Pt b, Pt c, Pt d) { return cross(a, b, c, d) ? 0 : std::fmin(std::fmin(pd(a, c, d), pd(b, c, d)), std::fmin(pd(c, a, b), pd(d, a, b))); }
inline double area2(const std::vector<Pt>& r) { double s = 0; for (size_t i = 0; i < r.size(); i++) { const Pt &a = r[i], &b = r[(i + 1) % r.size()]; s += a.x * b.z - b.x * a.z; } return s; }
/** which fence a green gets: its part, or -1 */
inline int greenPart(bool paris, double m2, double seed) { if (m2 < FENCE_GREEN_MIN || h01(seed) >= FENCE_DENSITY) return -1; const double q = h01(seed + 3); return paris ? (m2 < FENCE_GREEN_LOW ? 4 : q < .55 ? 2 : q < .85 ? 0 : 4) : (m2 < FENCE_GREEN_LOW ? 13 : q < .7 ? 13 : 11); }
inline int postOf(int part) { return part == 0 ? 1 : part == 2 ? 3 : part == 5 ? 6 : part == 8 ? 9 : part == 11 ? 12 : part == 13 ? 14 : -1; }
inline void lay(const std::vector<Line>& lines, const std::vector<Way>& ways, const std::vector<std::vector<Pt>>& houses, const std::function<double(double, double)>& ground, const std::function<bool(double, double)>& mine, double tile, const std::function<void(const Put&)>& put) {
  for (const Line& l : lines) { const size_t n = l.p.size(); const double in = l.closed && !l.mapped ? FENCE_INSET * (area2(l.p) > 0 ? 1 : -1) : 0;
    for (size_t i = 0; i + (l.closed ? 0 : 1) < n; i++) { Pt a = l.p[i], b = l.p[(i + 1) % n]; const double L = std::hypot(b.x - a.x, b.z - a.z); if (L < .8) continue; const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
      const auto seam = [&](double p, double q) { return std::fabs(p - q) < .05 && std::fabs(p / tile - std::round(p / tile)) * tile < .1; }; if (l.closed && tile > 0 && (seam(a.x, b.x) || seam(a.z, b.z))) continue;   // (a green cut by its tile's edge)
      a.x -= uz * in; a.z += ux * in; const int k = std::max(1, (int)std::lround(L / 2)); const double s = L / k; std::vector<char> ok((size_t)k);
      const auto at = [&](double t) { return Pt{a.x + ux * t, a.z + uz * t}; };
      for (int j = 0; j < k; j++) { const Pt c = at(j * s), d = at((j + 1) * s); bool good = mine((c.x + d.x) / 2, (c.z + d.z) / 2);
        for (size_t w = 0; w < ways.size() && good; w++) for (size_t q = 1; q < ways[w].p.size() && good; q++) good = apart(c, d, ways[w].p[q - 1], ways[w].p[q]) > ways[w].half + (l.mapped ? 0 : ways[w].walk) + FENCE_WAY_CLEAR;
        if (!l.mapped) for (const auto& h : houses) { if (!good) break; for (size_t q = 0; q < h.size() && good; q++) good = apart(c, d, h[q], h[(q + 1) % h.size()]) > FENCE_HOUSE_CLEAR; }
        ok[(size_t)j] = good; }
      for (int j = 0; j < k;) { if (!ok[(size_t)j]) { j++; continue; } int e = j; while (e < k && ok[(size_t)e]) e++; if ((e - j) * s >= FENCE_MIN_RUN || (e - j == k && k > 1) || l.mapped) for (int t = j; t <= e; t++) { const double yaw = std::atan2(-uz, ux); const Pt c = at(t * s);
            if (l.post >= 0) put({l.post, c.x, ground(c.x, c.z), c.z, yaw, 1, c, c, l.mapped}); if (t == e) break; const Pt d = at((t + 1) * s), m{(c.x + d.x) / 2, (c.z + d.z) / 2}; put({l.part, m.x, (ground(c.x, c.z) + ground(d.x, d.z)) / 2, m.z, yaw, s / 2, c, d, l.mapped}); }
        j = e; } } }
}
}  // namespace fence
}  // namespace geo
