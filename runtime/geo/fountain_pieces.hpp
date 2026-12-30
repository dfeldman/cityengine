// fountain_pieces.hpp — src/render/fountains.ts: the manifest's fountain pieces (jet, arc, sheet, lip, foam) as quads for the `fountains` shader,
// plus the public/landmarks/<region>-fountains.json parse. Colour channels (CUSTOM0 in the shader): r = kind (0 flowing, 1 slow sheet, 2 foam, 3 boat wake), g = shimmer.
// fountains.ts:99 buildPieces, :263 fountainManifest. The placement (Fountains.update) is in godot/src/extras_port.cpp.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "js_trig.hpp"
#include "json.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"

namespace geo {
namespace fountains {
using P3 = std::array<double, 3>;
struct Piece {  // fountains.ts:30 Piece
  enum Kind { Jet, Arc, Sheet, Lip, Foam, Pool } kind = Jet;
  P3 at{}, from{}, to{}, a{}, b{};
  double w = 0, d = 0;  // Pool: a flat water of w x d (sides >= 3: round), for the generic basins
  double height = 0, r = 0, rise = 0, radius = 0, drop = 0, out = 0; int sides = 24;
};
struct Spec {  // fountains.ts:40 FountainSpec
  std::string landmark; bool hasLatLon = false; double lat = 0, lon = 0, bearing = 0; bool onWater = false; double probe = 40; bool drape = false; std::vector<Piece> pieces;
};

inline P3 p3(const Json& j) { return {j[0].n, j[1].n, j[2].n}; }
inline std::vector<Spec> parseManifest(const std::string& text) {
  std::vector<Spec> out;
  const Json a = Json::parse(text);
  if (a.type != Json::Arr) return out;
  for (const Json& f : a.a) {
    Spec s;
    if (f.has("landmark")) s.landmark = f["landmark"].s;
    if (f.has("lat") && f.has("lon")) { s.hasLatLon = true; s.lat = f["lat"].n; s.lon = f["lon"].n; }
    s.bearing = f["bearing"].num(0); s.onWater = f.has("onWater") && f["onWater"].b; s.probe = f.has("probe") ? f["probe"].n : 40; s.drape = f.has("drape") && f["drape"].b;
    for (const Json& q : f["pieces"].a) {
      Piece p; const std::string& k = q["kind"].s;
      if (k == "jet") { p.kind = Piece::Jet; p.at = p3(q["at"]); p.height = q["height"].n; p.r = q["r"].n; }
      else if (k == "arc") { p.kind = Piece::Arc; p.from = p3(q["from"]); p.to = p3(q["to"]); p.rise = q["rise"].n; p.r = q["r"].n; }
      else if (k == "sheet") { p.kind = Piece::Sheet; p.at = p3(q["at"]); p.radius = q["radius"].n; p.drop = q["drop"].n; if (q.has("sides")) p.sides = (int)q["sides"].n; }
      else if (k == "lip") { p.kind = Piece::Lip; p.a = p3(q["a"]); p.b = p3(q["b"]); p.drop = q["drop"].n; p.out = q["out"].n; }
      else if (k == "foam") { p.kind = Piece::Foam; p.at = p3(q["at"]); p.r = q["r"].n; }
      else if (k == "pool") { p.kind = Piece::Pool; p.at = p3(q["at"]); p.w = q["w"].n; p.d = q["d"].n; p.sides = q.has("sides") ? (int)q["sides"].n : 4; }
      else continue;
      s.pieces.push_back(p);
    }
    out.push_back(std::move(s));
  }
  return out;
}

/** fountains.ts:99: pieces into a builder, each point through `to` (the landmark's frame to the world) */
inline void buildPieces(MeshBuilder& out, const std::vector<Piece>& pieces, const std::function<P3(const P3&)>& to) {
  using UV = std::array<double, 2>;
  const auto quad = [&](const std::array<P3, 4>& p, const std::array<UV, 4>& uv, double kind, double shimmer) {
    out.quad({to(p[0]), to(p[1]), to(p[2]), to(p[3])}, {0, 1, 0}, uv, {kind, shimmer, 0}, 0);
  };
  const double TAU = 6.283185307179586;
  for (const Piece& q : pieces) {
    if (q.kind == Piece::Pool) {
      const int N = q.sides; const double c = 1 / std::cos(TAU / 2 / N);
      const auto P = [&](int i) -> P3 { const double a = (i + 0.5) / N * TAU; return {q.at[0] + jsSin(a) * c * q.w / 2, q.at[1], q.at[2] + jsCos(a) * c * q.d / 2}; };
      for (int i = 0; i < N; i++) { const P3 a = P(i), b = P(i + 1); quad({q.at, a, b, b}, {UV{0, 0}, UV{a[0] - q.at[0], a[2] - q.at[2]}, UV{b[0] - q.at[0], b[2] - q.at[2]}, UV{b[0] - q.at[0], b[2] - q.at[2]}}, 1, 0.3); }
    } else if (q.kind == Piece::Jet) {
      const int N = 8, steps = 10;
      for (int s = 0; s < steps; s++) {
        const double t0 = (double)s / steps, t1 = (double)(s + 1) / steps;
        const auto r = [&](double t) { return q.r * (t < 0.8 ? 1 - 0.35 * t : 0.72 + (t - 0.8) * 7); };  // narrows as it climbs, flares into the plume
        for (int i = 0; i < N; i++) {
          const double a0 = ((double)i / N) * TAU, a1 = ((double)(i + 1) / N) * TAU;
          const auto P = [&](double a, double t) -> P3 { return {q.at[0] + jsSin(a) * r(t), q.at[1] + q.height * t, q.at[2] + jsCos(a) * r(t)}; };
          quad({P(a0, t0), P(a1, t0), P(a1, t1), P(a0, t1)}, {UV{(double)i / N, t0}, UV{(double)(i + 1) / N, t0}, UV{(double)(i + 1) / N, t1}, UV{(double)i / N, t1}}, 0, t1);
        }
      }
      Piece pl; pl.kind = Piece::Sheet; pl.at = {q.at[0], q.at[1] + q.height, q.at[2]}; pl.radius = q.r * 2.2; pl.drop = q.height * 0.85; pl.sides = 10;  // the plume falling back round it
      buildPieces(out, {pl}, to);
    } else if (q.kind == Piece::Arc) {
      const int steps = 16, N = 6;
      const auto P = [&](double t) -> P3 { return {q.from[0] + (q.to[0] - q.from[0]) * t, q.from[1] + (q.to[1] - q.from[1]) * t + 4 * q.rise * t * (1 - t), q.from[2] + (q.to[2] - q.from[2]) * t}; };
      for (int s = 0; s < steps; s++) {
        const P3 a = P((double)s / steps), b = P((double)(s + 1) / steps);
        const double dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];
        const double l = jsOr1(jsHypot({dx, dy, dz}));
        double sx = -dz, sz = dx;
        const double hl = jsOr1(jsHypot({sx, sz}));
        sx /= hl; sz /= hl;
        const double ux = (sz * dy) / l, uy = (sx * dz - sz * dx) / l, uz = (-sx * dy) / l;  // two axes across the stream
        const auto rr = [&](double t) { return q.r * (1 + t * 1.6); };
        for (int i = 0; i < N; i++) {
          const double a0 = ((double)i / N) * TAU, a1 = ((double)(i + 1) / N) * TAU;
          const auto ring = [&](const P3& c, double ang, double r) -> P3 { return {c[0] + (sx * jsCos(ang) + ux * jsSin(ang)) * r, c[1] + uy * jsSin(ang) * r, c[2] + (sz * jsCos(ang) + uz * jsSin(ang)) * r}; };
          const double t0 = (double)s / steps, t1 = (double)(s + 1) / steps;
          quad({ring(a, a0, rr(t0)), ring(a, a1, rr(t0)), ring(b, a1, rr(t1)), ring(b, a0, rr(t1))}, {UV{(double)i / N, t0}, UV{(double)(i + 1) / N, t0}, UV{(double)(i + 1) / N, t1}, UV{(double)i / N, t1}}, 0, 0.5 + t1);
        }
      }
      Piece fo; fo.kind = Piece::Foam; fo.at = q.to; fo.r = q.r * 4;
      buildPieces(out, {fo}, to);
    } else if (q.kind == Piece::Sheet) {
      const int N = q.sides;
      for (int i = 0; i < N; i++) {
        const double a0 = ((double)i / N) * TAU, a1 = ((double)(i + 1) / N) * TAU;
        const auto P = [&](double a, double t) -> P3 { const double r = q.radius + 0.35 * std::sqrt(t); return {q.at[0] + jsSin(a) * r, q.at[1] - q.drop * t, q.at[2] + jsCos(a) * r}; };  // leaves the rim a little outward and falls on a curve
        for (int s = 0; s < 4; s++) {
          const double t0 = s / 4.0, t1 = (s + 1) / 4.0;
          quad({P(a0, t0), P(a1, t0), P(a1, t1), P(a0, t1)}, {UV{(double)i / N, t0}, UV{(double)(i + 1) / N, t0}, UV{(double)(i + 1) / N, t1}, UV{(double)i / N, t1}}, 1, t1);
        }
      }
      Piece fo; fo.kind = Piece::Foam; fo.at = {q.at[0], q.at[1] - q.drop + 0.02, q.at[2]}; fo.r = q.radius + 0.6;
      buildPieces(out, {fo}, to);
    } else if (q.kind == Piece::Lip) {
      const double dx = q.b[0] - q.a[0], dz = q.b[2] - q.a[2];
      const double l = jsOr1(jsHypot({dx, dz}));
      const double nx = dz / l * q.out, nz = -dx / l * q.out;
      const auto P = [&](const P3& p, double t) -> P3 { return {p[0] + nx * 0.4 * std::sqrt(t), p[1] - q.drop * t, p[2] + nz * 0.4 * std::sqrt(t)}; };
      for (int s = 0; s < 4; s++) {
        const double t0 = s / 4.0, t1 = (s + 1) / 4.0;
        quad({P(q.a, t0), P(q.b, t0), P(q.b, t1), P(q.a, t1)}, {UV{0, t0}, UV{1, t0}, UV{1, t1}, UV{0, t1}}, 1, t1);
      }
    } else {  // foam: a flat ring, lifted a hair above the water
      const int N = 16;
      for (int i = 0; i < N; i++) {
        const double a0 = ((double)i / N) * TAU, a1 = ((double)(i + 1) / N) * TAU;
        const auto P = [&](double a, double r) -> P3 { return {q.at[0] + jsSin(a) * r, q.at[1] + 0.03, q.at[2] + jsCos(a) * r}; };
        quad({P(a0, q.r * 0.35), P(a1, q.r * 0.35), P(a1, q.r), P(a0, q.r)}, {UV{(double)i / N, 0}, UV{(double)(i + 1) / N, 0}, UV{(double)(i + 1) / N, 1}, UV{(double)i / N, 1}}, 2, 0);
      }
    }
  }
}
}  // namespace fountains
}  // namespace geo
