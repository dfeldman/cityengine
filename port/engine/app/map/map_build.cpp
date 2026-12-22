// map_build.cpp — triangles and labels for one view. Positions are px from the view's centre at its scale; the draw only scales and shifts them.
#include <algorithm>
#include <chrono>
#include <cmath>
#include "text.hpp"
#include "map_build.hpp"
#include "map_font.hpp"
namespace app::map {
// ---- primitives ------------------------------------------------------------------------------------------------------------
using V = eng::Vert2D;
static inline V vert(float x, float y, const uint8_t c[4], float u = WHITE_U, float v = WHITE_V, uint8_t a = 255) { return V{x, y, 0, {c[0], c[1], c[2], (uint8_t)(c[3] * a / 255)}, u, v}; }
static inline void quad(std::vector<V>& o, const V& a, const V& b, const V& c, const V& d) { o.push_back(a); o.push_back(b); o.push_back(c); o.push_back(a); o.push_back(c); o.push_back(d); }
static constexpr float THIN = 3.6f, MITER_MIN = 0.35f;
void disc(std::vector<V>& o, float x, float y, float r, const uint8_t c[4]) {
  const float h = r * (DISC_R + 1) / DISC_R, u0 = (float)DISC_X / ATLAS, u1 = (float)(DISC_X + 2 * DISC_R + 2) / ATLAS, v1 = (float)(2 * DISC_R + 2) / ATLAS;
  quad(o, vert(x - h, y - h, c, u0, 0), vert(x + h, y - h, c, u1, 0), vert(x + h, y + h, c, u1, v1), vert(x - h, y + h, c, u0, v1));
}
void stroke(std::vector<V>& o, const float* p, size_t n, float w, const uint8_t c[4], bool caps) {
  if (n < 2 || w <= 0) return;
  const bool thin = w <= THIN; const float h = thin ? w * 0.7f : (w - 1) / 2, f = (w + 1) / 2;
  const float u = (LINE_X + 2.f) / ATLAS, va = 0.5f / ATLAS, vb = (LINE_H - 0.5f) / ATLAS;
  float nx = 0, ny = 0; V pl{}, pr{}, pfl{}, pfr{};
  for (size_t i = 0; i < n; i++) {
    float ax = nx, ay = ny, bx = nx, by = ny;
    if (i + 1 < n) { const float dx = p[i * 2 + 2] - p[i * 2], dy = p[i * 2 + 3] - p[i * 2 + 1], l = std::hypot(dx, dy); if (l > 1e-4f) bx = -dy / l, by = dx / l; if (i == 0) ax = bx, ay = by; }
    nx = bx; ny = by;
    const float k = 1 / std::max(MITER_MIN * 2, 1 + ax * bx + ay * by), mx = (ax + bx) * k, my = (ay + by) * k, x = p[i * 2], y = p[i * 2 + 1];
    const V l = vert(x + mx * h, y + my * h, c, thin ? u : WHITE_U, thin ? va : WHITE_V), r = vert(x - mx * h, y - my * h, c, thin ? u : WHITE_U, thin ? vb : WHITE_V);
    V fl{}, fr{}; if (!thin) fl = vert(x + mx * f, y + my * f, c, WHITE_U, WHITE_V, 0), fr = vert(x - mx * f, y - my * f, c, WHITE_U, WHITE_V, 0);
    if (i) { quad(o, pl, l, r, pr); if (!thin) { quad(o, pfl, fl, l, pl); quad(o, pr, r, fr, pfr); } }
    pl = l; pr = r; pfl = fl; pfr = fr;
  }
  if (caps && w > 6) { disc(o, p[0], p[1], w / 2, c); disc(o, p[n * 2 - 2], p[n * 2 - 1], w / 2, c); }
}
void fill(std::vector<V>& o, const float* xy, const std::vector<uint32_t>& tri, const uint8_t c[4]) { for (uint32_t i : tri) o.push_back(vert(xy[i * 2], xy[i * 2 + 1], c)); }

// ---- style: a light web map ------------------------------------------------------------------------------------------------
struct Road { float metres, minPx, maxPx, minZ; uint32_t fill, casing; };   // minZ: logical px per metre below which the class is not drawn
static const Road ROADS[NCLS] = {
  /* motorway  */ {18, 2.0f, 34, 0.00f, 0xF6A885, 0xCF7A55},
  /* primary   */ {15, 1.7f, 30, 0.00f, 0xFBD57E, 0xD6A646},
  /* secondary */ {13, 1.3f, 27, 0.00f, 0xFDEB9C, 0xCFB45C},
  /* tertiary  */ {11, 0.9f, 24, 0.055f, 0xFFFFFF, 0xC3BBAE},
  /* residential */ {8.5f, 0.6f, 20, 0.14f, 0xFFFFFF, 0xCAC3B8},
  /* pedestrian */ {7, 0.6f, 18, 0.30f, 0xEFEDF5, 0xC9C5D4},
  /* service   */ {4, 0.5f, 10, 0.50f, 0xFFFFFF, 0xD3CDC3},
  /* cycleway  */ {2.4f, 1.1f, 6, 0.09f, 0x2E9E62, 0xFFFFFF},
  /* footway   */ {1.5f, 0.6f, 2.6f, 0.90f, 0xCDB5A6, 0},
};
static const uint32_t AREA_RGB[] = {0xA6D3E3, 0xC9E8B3, 0xD5ECBA, 0xB4DA9E, 0xF4E7BC, 0xAEDDBF, 0xE7E4DD, 0xEBE8E4, 0xE5DCCB, 0xDDD5CA, 0xDAD8D3};   // AreaKind
static constexpr uint32_t BUILD_EDGE = 0xC6BBAD, RAIL = 0x9B9892, TUNNEL = 0xE4E0D8, BIKE = 0x2E9E62;
static constexpr float TILE_Z = 0.42f, BUILD_Z = 0.75f, CASING_Z = 0.2f, MARGIN = 0.18f;
static constexpr int TILE_MAX = 180;   // tiles under one view: each is a file (a request on the web) and ~100 KB cached
static inline void rgb(uint32_t c, uint8_t out[4], uint8_t a = 255) { out[0] = c >> 16; out[1] = c >> 8 & 255; out[2] = c & 255; out[3] = a; }

// ---- labels ----------------------------------------------------------------------------------------------------------------
struct Box { float x0, y0, x1, y1; };
struct Collide {
  std::unordered_map<uint64_t, std::vector<Box>> g;
  static constexpr float C = 80;
  static uint64_t key(int x, int y) { return (uint64_t)(uint32_t)x << 32 | (uint32_t)y; }
  bool free(const Box& b) const { for (int y = (int)std::floor(b.y0 / C); y <= (int)std::floor(b.y1 / C); y++) for (int x = (int)std::floor(b.x0 / C); x <= (int)std::floor(b.x1 / C); x++) { auto it = g.find(key(x, y)); if (it != g.end()) for (const Box& o : it->second) if (b.x0 < o.x1 && b.x1 > o.x0 && b.y0 < o.y1 && b.y1 > o.y0) return false; } return true; }
  void add(const Box& b) { for (int y = (int)std::floor(b.y0 / C); y <= (int)std::floor(b.y1 / C); y++) for (int x = (int)std::floor(b.x0 / C); x <= (int)std::floor(b.x1 / C); x++) g[key(x, y)].push_back(b); }
};
struct Text { std::vector<uint32_t> cp; std::vector<float> at; float w = 0; };   // pen positions
static Text shape(const std::string& s, float px, bool bold, float track, std::unordered_map<uint64_t, float>& adv) {
  Text t;
  for (size_t i = 0; i < s.size();) {
    const uint32_t c = utf8Next(s, i); const uint64_t k = (uint64_t)c | (uint64_t)(int)(px * 4) << 24 | (uint64_t)bold << 48;
    auto it = adv.find(k); if (it == adv.end()) it = adv.emplace(k, eng::textWidth(utf8(c), px, bold)).first;
    t.cp.push_back(c); t.at.push_back(t.w); t.w += it->second + track;
  }
  t.at.push_back(t.w); return t;
}

std::shared_ptr<Scene> build(const BuildIn& in, std::vector<std::pair<int, int>>& missing) {
  const auto t0 = std::chrono::steady_clock::now();
  const Base& b = in.base; const View v = in.v; auto sc = std::make_shared<Scene>(); sc->v = v; auto& o = sc->verts; o.reserve(1 << 17);
  const float s = (float)v.s, dpi = v.dpi, z = s / dpi;
  const float hw = (float)(v.w / 2 / v.s) * (1 + 2 * MARGIN), hh = (float)(v.h / 2 / v.s) * (1 + 2 * MARGIN);
  const float X0 = (float)v.cx - hw, X1 = (float)v.cx + hw, Z0 = (float)v.cz - hh, Z1 = (float)v.cz + hh;
  auto seen = [&](float x0, float z0, float x1, float z1) { return x1 >= X0 && x0 <= X1 && z1 >= Z0 && z0 <= Z1; };
  auto sx = [&](float x) { return (float)((x - v.cx) * v.s); }; auto sy = [&](float zz) { return (float)((v.cz - zz) * v.s); };
  std::vector<float> xy;
  // a polyline to px, dropping points that move it less than `tol`
  auto line = [&](const float* p, size_t n, float tol) {
    xy.clear(); if (n < 2) return;
    for (size_t i = 0; i < n; i++) {
      const float x = sx(p[i * 2]), y = sy(p[i * 2 + 1]);
      if (i && i + 1 < n) {
        const float px = xy[xy.size() - 2], py = xy.back(), qx = sx(p[i * 2 + 2]), qy = sy(p[i * 2 + 3]);
        const float dx = qx - px, dy = qy - py, l = std::hypot(dx, dy);
        if (std::hypot(x - px, y - py) < tol || (l > 0 && std::fabs((x - px) * dy - (y - py) * dx) / l < tol * 0.5f && std::hypot(x - px, y - py) < l)) continue;
      }
      xy.push_back(x); xy.push_back(y);
    }
  };
  auto area = [&](const Area& a, uint32_t colour, bool edge) {
    if (!seen(a.x0, a.z0, a.x1, a.z1)) return;
    if ((a.x1 - a.x0) * s < 1.2f && (a.z1 - a.z0) * s < 1.2f) return;
    uint8_t c[4]; rgb(colour, c); xy.clear(); for (size_t i = 0; i + 1 < a.ring.size(); i += 2) { xy.push_back(sx(a.ring[i])); xy.push_back(sy(a.ring[i + 1])); }
    fill(o, xy.data(), a.tri, c);
    if (edge) { rgb(BUILD_EDGE, c); size_t from = 0; std::vector<float> r; for (size_t h = 0; h <= a.holeAt.size(); h++) { const size_t to = h < a.holeAt.size() ? a.holeAt[h] : xy.size() / 2; r.assign(xy.begin() + from * 2, xy.begin() + to * 2); if (r.size() >= 4) { r.push_back(r[0]); r.push_back(r[1]); stroke(o, r.data(), r.size() / 2, 0.9f * dpi, c, false); } from = to; } }
  };

  // ---- tiles wanted
  std::vector<const Tile*> tiles; bool want = z >= TILE_Z;
  if (want) {
    const double T = b.tileSize, iw = v.w / 2 / v.s, ih = v.h / 2 / v.s;
    const int ax = (int)std::floor((v.cx - iw) / T), bx = (int)std::floor((v.cx + iw) / T), az = (int)std::floor((v.cz - ih) / T), bz = (int)std::floor((v.cz + ih) / T);
    if ((bx - ax + 1) * (bz - az + 1) <= TILE_MAX) {
      for (int tz = az; tz <= bz; tz++) for (int tx = ax; tx <= bx; tx++) if (b.tiles.count({tx, tz})) { if (const Tile* t = in.tiles.get(tx, tz)) tiles.push_back(t); else missing.push_back({tx, tz}); }
      const double mx = v.cx / T - 0.5, mz = v.cz / T - 0.5;
      std::sort(missing.begin(), missing.end(), [&](const std::pair<int, int>& p, const std::pair<int, int>& q) { return std::hypot(p.first - mx, p.second - mz) < std::hypot(q.first - mx, q.second - mz); });
    } else want = false;
  }
  sc->complete = missing.empty();

  // ---- ground: sea and river, parks, then what the tiles know
  if (!want || !missing.empty()) for (const Area& a : b.greens) area(a, AREA_RGB[A_PARK], false);
  for (const Area& a : b.water) area(a, AREA_RGB[A_WATER], false);
  for (const Tile* t : tiles) for (const Area& a : t->areas) if (a.kind < A_BUILDING) area(a, AREA_RGB[a.kind], false);
  uint8_t c[4];
  for (const Tile* t : tiles) for (const Area& a : t->areas) if (a.kind == A_DECK) area(a, AREA_RGB[A_DECK], false);
  if (z >= BUILD_Z) for (const Tile* t : tiles) for (const Area& a : t->areas) if (a.kind == A_BUILDING) area(a, AREA_RGB[A_BUILDING], z >= BUILD_Z * 1.4f);

  // ---- roads
  struct R { const Line* l; uint32_t at, n; };   // simplified px points in `pool`
  std::vector<float> pool; std::vector<R> roads[NCLS], tunnels, bridges; std::vector<uint32_t> ids;
  for (int g = 0; g < 3; g++) {
    if ((g == 1 && z < ROADS[CYCLEWAY].minZ && z < ROADS[TERTIARY].minZ) || (g == 2 && z < ROADS[PEDESTRIAN].minZ)) continue;
    b.grid[g].find(X0, Z0, X1, Z1, ids);
    for (uint32_t i : ids) {
      const Line& l = b.lines[i]; if (z < ROADS[l.cls].minZ || !seen(l.x0, l.z0, l.x1, l.z1)) continue;
      if (z < 0.3f && l.cls >= RESIDENTIAL && (l.x1 - l.x0 + l.z1 - l.z0) * s < 2.5f * dpi) continue;
      line(&b.pts[l.first * 2], l.n, (z < 0.3f ? 1.6f : 0.7f) * dpi);
      R r{&l, (uint32_t)pool.size(), (uint32_t)xy.size() / 2}; pool.insert(pool.end(), xy.begin(), xy.end());
      (l.flags & L_TUNNEL ? tunnels : (l.flags & L_BRIDGE) && z >= CASING_Z ? bridges : roads[l.cls]).push_back(r);
    }
  }
  auto width = [&](int k) { const Road& r = ROADS[k]; return std::min(r.maxPx, std::max(r.minPx, r.metres * z)) * dpi; };
  // far out the minor streets are a grey thread, so the white of a close map does not vanish into the land
  auto fillColour = [&](int k) -> uint32_t { if (z < CASING_Z && (k == TERTIARY || k == RESIDENTIAL)) return k == TERTIARY ? 0xC9C2B7 : 0xD5CFC5; if (z < CASING_Z && k <= SECONDARY) return ROADS[k].casing; return ROADS[k].fill; };
  auto cased = [&](int k) { return ROADS[k].casing && z >= CASING_Z && (k == CYCLEWAY ? z > 0.5f : width(k) >= 2.4f * dpi); };
  auto dashed = [&](const float* p, size_t n, float w, const uint8_t* col, float on, float off) {
    float left = on; bool pen = true; std::vector<float> d{p[0], p[1]};
    for (size_t i = 1; i < n; i++) {
      float ax = p[i * 2 - 2], ay = p[i * 2 - 1]; const float bx = p[i * 2], by = p[i * 2 + 1]; float l = std::hypot(bx - ax, by - ay);
      while (l > left) { const float k = left / l; ax += (bx - ax) * k; ay += (by - ay) * k; l -= left; if (pen) { d.push_back(ax); d.push_back(ay); stroke(o, d.data(), d.size() / 2, w, col, false); } d = {ax, ay}; pen = !pen; left = pen ? on : off; }
      left -= l; if (pen) { d.push_back(bx); d.push_back(by); }
    }
    if (pen && d.size() >= 4) stroke(o, d.data(), d.size() / 2, w, col, false);
  };
  rgb(TUNNEL, c); for (const R& r : tunnels) if (z >= CASING_Z) dashed(&pool[r.at], r.n, width(r.l->cls), c, 8 * dpi, 4 * dpi);
  // rails under the streets
  if (z >= TILE_Z) for (const Tile* t : tiles) for (auto& rl : t->rails) { line(rl.data(), rl.size() / 2, 0.7f * dpi); if (xy.size() < 4) continue; rgb(RAIL, c); stroke(o, xy.data(), xy.size() / 2, std::max(1.2f, 2.6f * z) * dpi, c, false); if (z > 0.8f) { rgb(0xF4F2EE, c); dashed(xy.data(), xy.size() / 2, std::max(0.6f, 1.3f * z) * dpi, c, 7 * dpi, 7 * dpi); } }
  static const int ORDER[NCLS] = {FOOTWAY, SERVICE, PEDESTRIAN, RESIDENTIAL, TERTIARY, SECONDARY, PRIMARY, MOTORWAY, CYCLEWAY};
  auto casing = [&](const R& r, int k, bool bridge) { rgb(bridge ? 0x8F877B : ROADS[k].casing, c); stroke(o, &pool[r.at], r.n, width(k) + (bridge ? 3.6f : 2.0f) * dpi, c, !bridge); };
  auto body = [&](const R& r, int k) {
    rgb(fillColour(k), c);
    if (k == FOOTWAY) { dashed(&pool[r.at], r.n, width(k), c, 4.5f * dpi, 2.5f * dpi); return; }
    stroke(o, &pool[r.at], r.n, width(k), c, true);
  };
  for (int k : ORDER) { if (k == CYCLEWAY) continue; if (k == FOOTWAY) { for (const R& r : roads[k]) body(r, k); continue; } if (cased(k)) for (const R& r : roads[k]) casing(r, k, false); }
  for (int k : ORDER) if (k != FOOTWAY && k != CYCLEWAY) for (const R& r : roads[k]) body(r, k);
  for (int k : ORDER) for (const R& r : bridges) if (r.l->cls == k) { if (k != FOOTWAY) casing(r, k == CYCLEWAY ? (int)CYCLEWAY : k, true); body(r, k); }
  // bike paths on top: their own green, on a white edge close up; lanes painted on a street as a thin line
  if (cased(CYCLEWAY)) for (const R& r : roads[CYCLEWAY]) casing(r, CYCLEWAY, false);
  for (const R& r : roads[CYCLEWAY]) body(r, CYCLEWAY);
  if (z >= BUILD_Z) { rgb(BIKE, c, 200); for (const Tile* t : tiles) for (auto& bl : t->bikeLanes) { line(bl.data(), bl.size() / 2, 0.7f * dpi); if (xy.size() >= 4) dashed(xy.data(), xy.size() / 2, 1.6f * dpi, c, 6 * dpi, 3 * dpi); } }

  // ---- labels
  Collide hit; std::unordered_map<uint64_t, float> adv; std::unordered_map<std::string, std::vector<std::pair<float, float>>> used;
  const float ox = (float)(v.cx * v.s), oy = (float)(-v.cz * v.s);   // boxes in city pixels: the same view of the same place collides the same way
  auto near = [&](const std::string& n, float x, float y, float d) { auto it = used.find(n); if (it != used.end()) for (auto& q : it->second) if (std::hypot(q.first - x, q.second - y) < d) return true; return false; };
  auto point = [&](const Place& p, float px, bool bold, uint32_t colour, bool dot, float track, bool caps) {
    if (!seen(p.x, p.z, p.x, p.z)) return;
    std::string name = p.name; if (caps) for (size_t i = 0; i < name.size(); i++) { unsigned char ch = (unsigned char)name[i]; if (ch >= 'a' && ch <= 'z') name[i] = (char)(ch - 32); else if (ch == 0xC3 && i + 1 < name.size()) { unsigned char n = (unsigned char)name[i + 1]; if (n >= 0xA0 && n < 0xBF && n != 0xB7) name[i + 1] = (char)(n - 32); i++; } }
    const float x = sx(p.x), y = sy(p.z); if (near(p.key, x, y, 250 * dpi)) return;
    const Text t = shape(name, px, bold, track, adv); const float top = dot ? y + 5 * dpi : y - px * 0.6f;
    const Box box{x + ox - t.w / 2 - 4 * dpi, top + oy - 2 * dpi, x + ox + t.w / 2 + 4 * dpi, top + oy + px * 1.25f};
    const Box mark{x + ox - 5 * dpi, y + oy - 5 * dpi, x + ox + 5 * dpi, y + oy + 5 * dpi};
    if (!hit.free(box) || (dot && !hit.free(mark))) return;
    hit.add(box); if (dot) hit.add(mark); used[p.key].push_back({x, y});
    Label l{x, y, colour, 0xFFFFFF, px, bold, dot, (uint32_t)sc->glyphs.size(), (uint32_t)t.cp.size()};
    for (size_t i = 0; i < t.cp.size(); i++) sc->glyphs.push_back({t.cp[i], std::round(-t.w / 2 + t.at[i]), std::round(top - y + px * 0.95f), 1, 0});
    sc->labels.push_back(l);
  };
  // along a line: at fixed distances from its middle, where it is straight enough
  auto along = [&](const std::string& name, const float* pts, size_t n, float px, bool bold, uint32_t colour, uint32_t halo, float repeat) {
    if (n < 2) return; const Text t = shape(name, px, bold, 0.3f * dpi, adv); if (t.cp.empty()) return;
    static std::vector<float> p, d; p.clear(); d.clear();
    for (size_t i = 0; i < n; i++) { const float x = sx(pts[i * 2]), y = sy(pts[i * 2 + 1]); if (i) d.push_back(d.back() + std::hypot(x - p[p.size() - 2], y - p.back())); else d.push_back(0); p.push_back(x); p.push_back(y); }
    const float L = d.back(); if (L < t.w + 8 * dpi) return;
    auto at = [&](float u, float& x, float& y) { const size_t i = std::max<size_t>(1, std::min<size_t>(n - 1, std::upper_bound(d.begin(), d.end(), u) - d.begin())); const float k = d[i] > d[i - 1] ? (u - d[i - 1]) / (d[i] - d[i - 1]) : 0; x = p[i * 2 - 2] + (p[i * 2] - p[i * 2 - 2]) * k; y = p[i * 2 - 1] + (p[i * 2 + 1] - p[i * 2 - 1]) * k; };
    const int K = std::min(40, (int)(L / 2 / repeat));
    for (int k = -K; k <= K; k++) {
      const float mid = L / 2 + k * repeat, a = mid - t.w / 2, e = mid + t.w / 2; if (a < 0 || e > L) continue;
      float mx, my, ax, ay, ex, ey; at(mid, mx, my); at(a, ax, ay); at(e, ex, ey);
      if (mx < sx(X0) || mx > sx(X1) || my < sy(Z1) || my > sy(Z0) || near(name, mx, my, repeat * 0.8f)) continue;
      if (std::hypot(ex - ax, ey - ay) < t.w * 0.9f) continue;   // bent back on itself
      const bool back = ex < ax; Label l{mx, my, colour, halo, px, bold, false, (uint32_t)sc->glyphs.size(), (uint32_t)t.cp.size()};
      std::vector<Box> boxes; float prev = 0; bool ok = true;
      for (size_t i = 0; i < t.cp.size() && ok; i++) {
        const float w = t.at[i + 1] - t.at[i], u = back ? e - t.at[i] - w / 2 : a + t.at[i] + w / 2;
        float x, y, x0, y0, x1, y1; at(u, x, y); const float span = std::max(w, px * 0.8f) / 2; at(std::max(0.f, u - span), x0, y0); at(std::min(L, u + span), x1, y1);
        float cs = x1 - x0, sn = y1 - y0; const float ll = std::hypot(cs, sn); if (ll < 1e-3f) { ok = false; break; } cs /= ll; sn /= ll; if (back) cs = -cs, sn = -sn;
        const float ang = std::atan2(sn, cs); if (i && std::fabs(std::remainder(ang - prev, 6.2831853f)) > 0.45f) ok = false; prev = ang;
        const float drop = px * 0.36f, gx = x - cs * w / 2 - sn * drop, gy = y - sn * w / 2 + cs * drop;
        sc->glyphs.push_back({t.cp[i], gx - mx, gy - my, cs, sn});
        const float r = px * 0.55f; const Box box{x + ox - r, y + oy - r, x + ox + r, y + oy + r}; if (!hit.free(box)) ok = false; else boxes.push_back(box);
      }
      if (!ok) { sc->glyphs.resize(l.first); continue; }
      for (auto& q : boxes) hit.add(q); used[name].push_back({mx, my}); sc->labels.push_back(l);
    }
  };
  std::vector<const Place*> pts;
  for (const Place& p : in.places) if (p.kind != STREET && p.kind != COORDS && seen(p.x, p.z, p.x, p.z)) pts.push_back(&p);
  std::stable_sort(pts.begin(), pts.end(), [](const Place* a, const Place* c) { return a->rank != c->rank ? a->rank > c->rank : a->rank < 9 && a->key < c->key; });   // (the skyline keeps the bake's order: the Tower first)
  auto numbered = [](const std::string& n) { int run = 0; for (char c : n) if ((run = c >= '0' && c <= '9' ? run + 1 : 0) >= 5) return true; return false; };   // "ecole 64040249": an id, not a name
  auto landmarks = [&](int lo, int hi, float minZ, float px, size_t maxLen) { if (z >= minZ) for (const Place* p : pts) if (p->kind == LANDMARK && p->rank >= lo && p->rank <= hi && p->name.size() <= maxLen && p->name.find(':') == std::string::npos && !(p->name[0] >= '0' && p->name[0] <= '9') && !numbered(p->name)) point(*p, px * dpi, false, 0x6B4A2F, true, 0, false); };
  landmarks(9, 9, 0, 12.f, 40);   // the skyline before anything: a city is known by it
  if (z < 0.5f) for (const Place* p : pts) if (p->kind == DISTRICT) point(*p, (z < 0.08f ? 11.5f : 13.f) * dpi, true, 0x5E5870, false, 0.8f * dpi, true);
  for (const Place* p : pts) if (p->kind == WATER) point(*p, 13 * dpi, true, 0x3D7C99, false, 1.5f * dpi, false);
  if (!b.river.empty()) along(b.riverName == "Seine" ? "La Seine" : b.riverName, b.river.data(), b.river.size() / 2, 12.5f * dpi, true, 0x3D7C99, 0xC4E2EC, 650 * dpi);
  for (const Place* p : pts) if (p->kind == PARK) point(*p, 12 * dpi, true, 0x3C7A35, false, 0, false);
  landmarks(8, 8, 0, 11.5f, 40);
  // streets: big classes first, long runs first
  std::vector<const Chain*> ch; for (const Chain& k : b.chains) if (k.len * s > 50 * dpi && seen(k.x0, k.z0, k.x1, k.z1)) ch.push_back(&k);
  std::sort(ch.begin(), ch.end(), [](const Chain* a, const Chain* c) { return a->cls != c->cls ? a->cls < c->cls : a->len != c->len ? a->len > c->len : a->name < c->name; });
  static const float NAME_Z[NCLS] = {0.10f, 0.11f, 0.17f, 0.32f, 0.55f, 0.6f, 1.6f, 0.6f, 1.6f};
  auto streets = [&](int lo, int hi) { for (const Chain* k : ch) if (k->cls >= lo && k->cls <= hi && z >= NAME_Z[k->cls]) along(b.names[k->name], k->pts.data(), k->pts.size() / 2, std::round((z < 0.6f ? 11.f : 12.5f) * dpi), false, k->cls == CYCLEWAY ? 0x1F7044 : 0x45423D, k->cls >= TERTIARY ? 0xFFFFFF : 0xFFF3C4, 380 * dpi); };
  streets(MOTORWAY, SECONDARY);
  landmarks(3, 7, 0.16f, 11.f, 40);
  streets(TERTIARY, PEDESTRIAN);
  landmarks(2, 2, 0.45f, 11.f, 36);
  landmarks(0, 1, 1.1f, 10.5f, 32);
  streets(SERVICE, FOOTWAY);
  o.shrink_to_fit();
  sc->ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  return sc;
}
}
