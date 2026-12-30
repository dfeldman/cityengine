#pragma once
// affiches_port.h — the street ads: render/affiches.ts (the furniture's faces, geo::AFFICHES) and render/posters.ts (the Morris columns), one textured mesh a tile for the lit and one
// for the paper. The pages are public/affiches/<set>.webp, their cells packed as affiches-layout.ts packs them. On by GP / quality `affiches`.
#include "tune.hpp"
#include <cstdio>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "../../geo/city_helpers.hpp"
#include "../../geo/city_data.hpp"
#include "../../geo/ad_plan.hpp"
#include "../../geo/kiosk_racks.hpp"
#include "../../geo/mesh_builder.hpp"

namespace gp::affiches {
TUNE(int, PAGE_W, 2048); TUNE(int, GUTTER, 6); TUNE(int, PAGE_STEP, 256);
struct Family { const char* name; int w, h; };
constexpr Family FAMILIES[] = {{"portrait", 214, 315}, {"landscape", 328, 246}, {"wide", 500, 147}, {"flyer", 112, 146}};
TUNE(double, LIT_DAY, 0.9); TUNE(double, LIT_NIGHT, 1.0); TUNE(double, PAPER_DAY, 0.7); TUNE(double, PAPER_NIGHT, 0.22); TUNE(double, RIGHT, -1);
TUNE(double, DRUM_R, 0.625); TUNE(double, DRUM_FOOT, 0.65); TUNE(double, POSTER_H, 0.93); TUNE(double, BIG_W, 0.97); TUNE(double, KIOSK_LIT, 0.40);   // how much of a lit box a kiosk's racks are after dark
constexpr int ROUND = 6, FACETS = 4, FACETS_BIG = 8;   // posters.ts: six posters a tier, two tiers, bent in four

struct Page {
  struct Rect { double x, y, w, h; }; std::map<std::string, std::vector<Rect>> rects; std::map<std::string, std::vector<int>> byKind; double height = 1; geo::ad_plan::Plan plan; std::vector<geo::ad_plan::Ad> ads; std::vector<int> nth;   // ads: in the list's order, nth: each one's number in its family
  void load(const std::string& root, const std::string& set) {
    const geo::Json j = geo::Json::parse(geo::cityReadFile(root + "/runtime/data/posters/" + set + ".json")); std::map<std::string, int> count;
    auto str = [](const geo::Json& e, const char* k) { const geo::Json* v = e.find(k); return v && v->type == geo::Json::Str ? v->s : std::string(); };
    for (const geo::Json& e : j.a) { const std::string f = str(e, "family"); const int i = count[f]++; ads.push_back({f, str(e, "kind"), str(e, "topic"), str(e, "id")}); nth.push_back(i); byKind[f].push_back(i); byKind[f + ":" + str(e, "kind")].push_back(i); }
    double y = 0;
    for (const Family& f : FAMILIES) { const int per = PAGE_W / (f.w + GUTTER * 2), n = count[f.name]; for (int i = 0; i < n; i++) rects[f.name].push_back({(double)(i % per * (f.w + GUTTER * 2) + GUTTER), y + i / per * (f.h + GUTTER * 2) + GUTTER, (double)f.w, (double)f.h}); y += (n + per - 1) / per * (f.h + GUTTER * 2); }
    height = std::ceil(y / PAGE_STEP) * PAGE_STEP;
  }
  std::array<double, 4> uv(const Rect& r) const { return {r.x / PAGE_W, 1 - (r.y + r.h) / height, (r.x + r.w) / PAGE_W, 1 - r.y / height}; }
  std::array<double, 4> uvOf(int ad) const { return uv(rects.at(ads[(size_t)ad].family)[(size_t)nth[(size_t)ad]]); }
  /** u0 v0 u1 v1 of the ad a face with this seed wears, v up */
  std::array<double, 4> cell(const std::string& family, double seed, const std::string& kind) const {
    const std::string fam = byKind.count(family) ? family : "portrait"; auto it = kind.empty() ? byKind.end() : byKind.find(family + ":" + kind); if (it == byKind.end()) it = byKind.find(fam); if (it == byKind.end()) return {0, 0, 1, 1};
    const Rect& r = rects.at(fam)[(size_t)it->second[(uint32_t)(int64_t)seed % it->second.size()]]; return {r.x / PAGE_W, 1 - (r.y + r.h) / height, (r.x + r.w) / PAGE_W, 1 - r.y / height};
  }
};
struct Meshes { geo::MeshBuilder lit, paper, kiosk; long faces = 0; bool round = false; };
template <class Ground> void furniture(const Page& page, const std::vector<geo::AfficheFace>& faces, Ground ground, Meshes& out) {
  geo::ad_plan::Plan::Tile tile(page.plan);
  for (const geo::AfficheFace& f : faces) {
    if (f.family == "kiosk") { geo::newskiosk::racks(out.kiosk, f.x, ground(f.ax.value_or(f.x), f.az.value_or(f.z)) + f.y, f.z, f.nx, f.nz, f.seed); continue; }   // (a news kiosk: its covers, papers, signs)
    if (f.family == "kiosk-round") { geo::newskiosk::racksRound(out.kiosk, f.x, ground(f.ax.value_or(f.x), f.az.value_or(f.z)) + f.y, f.z, f.nx, f.nz, f.seed); out.round = true; continue; }
    geo::MeshBuilder& o = f.lit ? out.lit : out.paper; const double g = ground(f.ax.value_or(f.x), f.az.value_or(f.z)); const std::string fam = page.byKind.count(f.family) ? f.family : "portrait"; const int ad = tile.wear(f.ax.value_or(f.x), f.az.value_or(f.z), fam, f.kind.value_or(""), f.seed + f.k * 7, f.lit); const auto uv = ad >= 0 ? page.uvOf(ad) : page.cell(f.family, f.seed + f.k * 7, f.kind.value_or(""));
    if (std::getenv("GP_AFFICHELOG")) std::fprintf(stderr, "AFFICHE wears %s %.2f,%.2f,%.2f n=%.2f,%.2f size=%.2fx%.2f ad=%d nth=%d lit=%d\n", fam.c_str(), f.x, g + f.y, f.z, f.nx, f.nz, f.hw * 2, f.hh * 2, ad, ad >= 0 ? page.nth[(size_t)ad] : -1, (int)f.lit);
    const double rx = f.nz * RIGHT, rz = -f.nx * RIGHT, c = std::cos(f.tilt.value_or(0)), sn = std::sin(f.tilt.value_or(0)); auto at = [&](double s, double t) { const double a = f.hw * s * c - f.hh * t * sn, h = f.hw * s * sn + f.hh * t * c; return geo::V3{f.x + rx * a, g + f.y + h, f.z + rz * a}; };
    o.quad({at(-1, -1), at(1, -1), at(1, 1), at(-1, 1)}, {f.nx, 0, f.nz}, {{{uv[0], uv[1]}, {uv[2], uv[1]}, {uv[2], uv[3]}, {uv[0], uv[3]}}}, {1, 1, 1}, 0); out.faces++;
  }
}
template <class Ground> void column(const Page& page, double x, double z, Ground ground, Meshes& out) {
  const double g = ground(x, z) + DRUM_FOOT, seed = std::fabs(std::floor(x * 13 + z * 7 + 0.5)), TAU = 6.283185307179586; const std::vector<int> wear = page.plan.columnWear(x, z);
  // (geo/ad_plan.hpp) three great bills round it, both tiers high; or a third, two thirds, all of it in small ones, four a third
  const size_t n = wear.size(); const int small = n >= 3 ? std::min(3, (int)(n - 3) / 3) : 3; struct Bill { double from, to, y0, y1; std::array<double, 4> uv; }; std::vector<Bill> bills;
  for (int t = 0; t < 3; t++) if (t >= small) bills.push_back({t / 3.0, (t + BIG_W) / 3.0, g, g + 1 + POSTER_H, page.uvOf(wear[(size_t)t])});
    else for (int i = 0; i < 4; i++) { const int tier = i / 2, k = t * 4 + i; const double f = t * 2 + i % 2 + (small == 3 ? tier * 0.5 : 0); bills.push_back({f / ROUND, (f + 0.94) / ROUND, g + tier, g + tier + POSTER_H, n >= 3 ? page.uvOf(wear[(size_t)(i ? 2 + 3 * t + i : t)]) : page.cell("portrait", seed + k * 5, "event")}); }
  for (const Bill& b : bills) {
    const double a0 = b.from * TAU, a1 = b.to * TAU, y0 = b.y0, y1 = b.y1; const auto& uv = b.uv; const int FACETS = b.to - b.from > 0.2 ? FACETS_BIG : gp::affiches::FACETS; out.faces++;
    if (std::getenv("GP_AFFICHELOG")) { const double m = (a0 + a1) / 2; std::fprintf(stderr, "AFFICHE column portrait %.2f,%.2f,%.2f n=%.2f,%.2f bills=%d\n", x + std::sin(m) * DRUM_R, (y0 + y1) / 2, z + std::cos(m) * DRUM_R, std::sin(m), std::cos(m), (int)bills.size()); }
    for (int q = 0; q < FACETS; q++) {   // bent round the drum: one flat chord cut into it
      const double b0 = a0 + (a1 - a0) * q / FACETS, b1 = a0 + (a1 - a0) * (q + 1) / FACETS, bm = (b0 + b1) / 2, ua = uv[2] + (uv[0] - uv[2]) * q / FACETS, ub = uv[2] + (uv[0] - uv[2]) * (q + 1) / FACETS, R = DRUM_R;
      out.paper.quad({geo::V3{x + std::sin(b0) * R, y0, z + std::cos(b0) * R}, geo::V3{x + std::sin(b1) * R, y0, z + std::cos(b1) * R}, geo::V3{x + std::sin(b1) * R, y1, z + std::cos(b1) * R}, geo::V3{x + std::sin(b0) * R, y1, z + std::cos(b0) * R}},
                     {std::sin(bm), 0, std::cos(bm)}, {{{ua, uv[1]}, {ub, uv[1]}, {ub, uv[3]}, {ua, uv[3]}}}, {1, 1, 1}, 0);
    }
  }
}
}  // namespace gp::affiches
