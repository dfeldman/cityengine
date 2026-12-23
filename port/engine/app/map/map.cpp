// map.cpp — the map's face: the worker thread that loads and builds, input, camera, and the per-frame draw.
#include <pthread.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <set>
#include "render.hpp"
#include "map.hpp"
#include "map_build.hpp"
#include "map_font.hpp"
#include "sokol_app.h"   // (the key codes only)
namespace app::map {
namespace {
constexpr size_t WORKER_STACK = 8u << 20;
constexpr double LOAD_SLICE_MS = 70, SETTLE_S = 0.18;      // tiles loaded between two rebuilds; a still view is rebuilt exactly
constexpr double MAX_Z = 9, FIT = 0.92;                     // closest zoom (logical px per metre); how much of the window a city fills
constexpr double WHEEL_K = 0.2, ZOOM_EASE = 14, GLIDE_DECAY = 4.5, GLIDE_MIN = 25, ARROW_PX = 90, KEY_ZOOM = 1.6;
constexpr double FLY_MIN_S = 0.5, FLY_MAX_S = 1.4, PLACE_Z = 1.6, STREET_Z = 0.9, AREA_Z = 0.35;
constexpr size_t UI_VERTS = 40000; constexpr float DRAG_PX = 5, SEARCH_W = 380, BAR_H = 44, ROW_H = 46; constexpr int ROWS = 8, HITS = 60;
constexpr uint32_t LAND = 0xF2EFE9, INK = 0x2B2B30, MUTED = 0x77737F, ACCENT = 0x1A73E8, ROUTE = 0x6A4CF5, VEIL = 0xE4E1DC, PIN = 0xE5453D;

double clockS() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Shared {
  std::mutex mu; std::condition_variable cv; bool quit = false, open = false, haveOrigin = false, failed = false, busy = false, placesDone = false;
  std::string root, city; geo::LatLon origin;
  View want; double wantAt = 0;
  std::shared_ptr<const Base> base; std::shared_ptr<const std::vector<Place>> places; std::shared_ptr<Scene> scene;
  double loadMs = 0, buildMs = 0; size_t tileBytes = 0, baseBytes = 0;
};

bool stale(const Scene& sc, const View& w) {
  const View& v = sc.v; if (v.w != w.w || v.h != w.h || v.dpi != w.dpi) return true;
  const double r = w.s / v.s; if (r > 1.3 || r < 0.8) return true;
  // the built rectangle holds the view with MARGIN to spare on each side; rebuild with half of it still in hand
  return std::fabs(w.cx - v.cx) + w.w / 2 / w.s > v.w / 2 / v.s * 1.2 || std::fabs(w.cz - v.cz) + w.h / 2 / w.s > v.h / 2 / v.s * 1.2;
}

void* worker(void* arg) {
  std::shared_ptr<Shared> sh = *static_cast<std::shared_ptr<Shared>*>(arg); delete static_cast<std::shared_ptr<Shared>*>(arg);
  try {
    geo::LatLon o; if (readOrigin(sh->root, sh->city, o)) { std::lock_guard<std::mutex> l(sh->mu); sh->origin = o; sh->haveOrigin = true; }
    std::shared_ptr<const Base> base; std::shared_ptr<std::vector<Place>> places; TileCache tiles; std::vector<std::pair<int, int>> missing; std::set<std::pair<int, int>> tried; View built; bool dirty = true, landmarks = false;
    while (true) {
      View want; double wantAt;
      {
        std::unique_lock<std::mutex> l(sh->mu);
        while (true) {
          if (sh->quit) return nullptr;
          if (!sh->open) { tiles.clear(); missing.clear(); tried.clear(); sh->scene.reset(); sh->tileBytes = 0; }
          else if (!sh->failed && (!base || (sh->want.w > 0 && (dirty || !sh->scene || stale(*sh->scene, sh->want) || !missing.empty() || !landmarks || (sh->scene->v.s != sh->want.s && clockS() - sh->wantAt > SETTLE_S))))) break;
          sh->busy = false; sh->cv.wait_for(l, std::chrono::milliseconds(60));
        }
        sh->busy = true; want = sh->want; wantAt = sh->wantAt;
      }
      if (!base) {
        const double t0 = clockS(); places = std::make_shared<std::vector<Place>>(); base = loadBase(sh->root, sh->city, *places);
        std::lock_guard<std::mutex> l(sh->mu);
        if (!base) { sh->failed = true; continue; }
        sh->base = base; sh->places = std::make_shared<const std::vector<Place>>(*places); sh->loadMs = (clockS() - t0) * 1000; sh->baseBytes = base->bytes(); continue;
      }
      if (want.w <= 0) continue;
      std::shared_ptr<Scene> cur; { std::lock_guard<std::mutex> l(sh->mu); cur = sh->scene; }
      if (dirty || !cur || stale(*cur, want) || (cur->v.s != want.s && clockS() - wantAt > SETTLE_S)) {
        if (std::fabs(built.cx - want.cx) + std::fabs(built.cz - want.cz) > 50 || built.s != want.s) tried.clear();
        missing.clear(); auto sc = build(BuildIn{*base, tiles, *places, want}, missing); built = want; dirty = false;
        missing.erase(std::remove_if(missing.begin(), missing.end(), [&](const std::pair<int, int>& k) { return tried.count(k) > 0; }), missing.end());   // (never chase a view bigger than the cache)
        std::lock_guard<std::mutex> l(sh->mu); sh->scene = sc; sh->buildMs = sc->ms; sh->tileBytes = tiles.bytes;
      } else if (!missing.empty()) {
        const double t0 = clockS(); size_t n = 0;
        while (n < missing.size() && (clockS() - t0) * 1000 < LOAD_SLICE_MS) { tiles.load(*base, missing[n].first, missing[n].second); tried.insert(missing[n]); n++; }
        missing.erase(missing.begin(), missing.begin() + n); tiles.trim(); dirty = true;
      } else if (!landmarks) {
        loadLandmarks(sh->root, *base, *places); landmarks = true; dirty = true;
        std::lock_guard<std::mutex> l(sh->mu); sh->places = std::make_shared<const std::vector<Place>>(*places); sh->placesDone = true;
      }
    }
  } catch (const std::exception& e) { std::fprintf(stderr, "map: %s\n", e.what()); std::lock_guard<std::mutex> l(sh->mu); sh->failed = true; sh->busy = false; }
  return nullptr;
}

// ---- the main thread's state ----
struct Rect { float x = 0, y = 0, w = 0, h = 0; bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
struct Choice { bool on = false; double x = 0, z = 0; std::string name, detail; };
struct State {
  std::shared_ptr<Shared> sh; bool isOpen = false, placed = false, seenRider = false;
  View cur; double zt = 0; float anchorX = 0, anchorY = 0; bool zooming = false;
  double vx = 0, vz = 0; bool down = false, dragged = false; float downX = 0, downY = 0, mx = 0, my = 0; double moveT = 0;
  struct { bool on = false; double t = 0, T = 1, x0, z0, s0, x1, z1, s1; } fly;
  bool searching = false; std::string query; size_t caret = 0, mark = 0; float textX = 0, textOff = 0; bool selecting = false;   // (caret and mark: byte offsets, what lies between them is selected; textX and textOff: where the text was drawn)
   std::vector<int> hits; std::shared_ptr<const std::vector<Place>> hitsIn; std::vector<std::string> subs; int focus = 0; float scroll = 0;
  Choice sel; Goto go; std::string copy; double copied = 0; Rider rider; double time = 0;
  Rect bar, list, card, bGo, bJump, bCopy, bCardX, bClose, bIn, bOut, bMe, bClear;
  Atlas atlas; std::vector<eng::Vert2D> out, ui;
};
State& S = *new State();   // never destroyed: its textures must not be freed after the renderer's own statics

float D() { return S.cur.dpi; }
void publish() {
  if (!S.sh || S.cur.w <= 0) return; std::lock_guard<std::mutex> l(S.sh->mu);
  const View& a = S.sh->want; if (a.cx != S.cur.cx || a.cz != S.cur.cz || a.s != S.cur.s || a.w != S.cur.w || a.h != S.cur.h || a.dpi != S.cur.dpi) { S.sh->want = S.cur; S.sh->wantAt = clockS(); S.sh->cv.notify_one(); }
}
std::shared_ptr<const Base> baseNow() { if (!S.sh) return nullptr; std::lock_guard<std::mutex> l(S.sh->mu); return S.sh->base; }
std::shared_ptr<const std::vector<Place>> placesNow() { if (!S.sh) return nullptr; std::lock_guard<std::mutex> l(S.sh->mu); return S.sh->places; }
double toWX(float px) { return S.cur.cx + (px - S.cur.w / 2.0) / S.cur.s; }
double toWZ(float py) { return S.cur.cz - (py - S.cur.h / 2.0) / S.cur.s; }
float toSX(double x) { return (float)(S.cur.w / 2.0 + (x - S.cur.cx) * S.cur.s); }
float toSY(double z) { return (float)(S.cur.h / 2.0 + (S.cur.cz - z) * S.cur.s); }
double minS() { auto b = baseNow(); if (!b || S.cur.w <= 0) return 0.01; return std::min(S.cur.w / (double)(b->x1 - b->x0), S.cur.h / (double)(b->z1 - b->z0)) * FIT; }
double clampS(double s) { return std::clamp(s, minS(), MAX_Z * D()); }
void stopMotion() { S.fly.on = false; S.zooming = false; S.vx = S.vz = 0; }
void zoomBy(double k, float x, float y) { S.fly.on = false; S.vx = S.vz = 0; S.zt = clampS((S.zooming ? S.zt : S.cur.s) * k); S.anchorX = x; S.anchorY = y; S.zooming = true; }
void zoomAt(double s, float x, float y) { const double wx = toWX(x), wz = toWZ(y); S.cur.s = s; S.cur.cx = wx - (x - S.cur.w / 2.0) / s; S.cur.cz = wz + (y - S.cur.h / 2.0) / s; }
void flyTo(double x, double z, double s) {
  stopMotion(); S.fly.on = true; S.fly.t = 0; S.fly.x0 = S.cur.cx; S.fly.z0 = S.cur.cz; S.fly.s0 = S.cur.s; S.fly.x1 = x; S.fly.z1 = z; S.fly.s1 = clampS(s);
  S.fly.T = std::clamp(0.35 + std::hypot(x - S.cur.cx, z - S.cur.cz) * std::min(S.cur.s, S.fly.s1) / std::max(1, S.cur.w) * 0.4, FLY_MIN_S, FLY_MAX_S);
}
void choose(double x, double z, const std::string& name, const std::string& detail) { S.sel = {true, x, z, name, detail}; S.copied = 0; }
constexpr double FAR_M = 3000, RIDE_MS = 5, DETOUR = 1.3;   // farther than this the jump comes first (and is what Enter does); the ride's minutes are a guess: 18 km/h, streets a third longer than the straight line
bool farOff() { return S.rider.valid && std::hypot(S.sel.x - S.rider.x, S.sel.z - S.rider.z) > FAR_M; }
void goThere(bool jump = false) {
  if (!S.sel.on) return; geo::LatLon o; { std::lock_guard<std::mutex> l(S.sh->mu); if (!S.sh->haveOrigin) return; o = S.sh->origin; }
  const geo::LatLon ll = geo::Projection(o).toLatLon({S.sel.x, S.sel.z}); S.go = {true, S.sel.x, S.sel.z, ll.lat, ll.lon, S.sel.name, jump}; open(false);
}
std::string districtNear(const std::vector<Place>& all, double x, double z) {
  const Place* best = nullptr; double bd = 2500;
  for (const Place& p : all) if (p.kind == DISTRICT) { const double d = std::hypot(p.x - x, p.z - z); if (d < bd) bd = d, best = &p; }
  return best ? best->name : "";
}
void refresh() {
  S.hits.clear(); S.subs.clear(); S.focus = 0; S.scroll = 0; S.hitsIn = placesNow(); if (!S.hitsIn) return;
  S.hits = search(*S.hitsIn, S.query, HITS); S.subs.clear();
  for (int i : S.hits) { const Place& p = (*S.hitsIn)[i]; std::string sub = p.detail; if (p.kind != DISTRICT && p.kind != WATER) { const std::string q = districtNear(*S.hitsIn, p.x, p.z); if (!q.empty()) sub += "  \xC2\xB7  " + q; } S.subs.push_back(std::move(sub)); }
}
/** a row of the results: -1 is the pasted coordinates */
std::vector<int> rows() { std::vector<int> r; double a, b; if (parseCoords(S.query, a, b)) r.push_back(-1); r.insert(r.end(), S.hits.begin(), S.hits.end()); return r; }
void pickRow(int i) {
  const std::vector<int> r = rows(); if (i < 0 || i >= (int)r.size()) return;
  double x, z, s = PLACE_Z; std::string name, detail;
  if (r[i] < 0) { double lat, lon; parseCoords(S.query, lat, lon); if (!toCity(lat, lon, x, z)) return; name = "Coordinates"; detail = "Typed location"; }
  else { const Place& p = (*S.hitsIn)[r[i]]; x = p.x; z = p.z; name = p.name; detail = p.detail; s = p.kind == STREET ? STREET_Z : p.kind == LANDMARK ? PLACE_Z : AREA_Z; }
  S.searching = false; choose(x, z, name, detail); flyTo(x, z, s * D());
}
void startSearch() { S.searching = true; S.caret = S.mark = S.query.size(); refresh(); }
float textW(const std::string& s, float px, bool bold);
// ---- the search box's text: a caret, a selection, the usual keys ----
size_t stepBack(size_t i) { if (!i) return 0; i--; while (i && ((unsigned char)S.query[i] & 0xC0) == 0x80) i--; return i; }
size_t stepOn(size_t i) { if (i >= S.query.size()) return S.query.size(); utf8Next(S.query, i); return std::min(i, S.query.size()); }
size_t wordBack(size_t i) { while (i && S.query[stepBack(i)] == ' ') i = stepBack(i); while (i && S.query[stepBack(i)] != ' ') i = stepBack(i); return i; }
size_t wordOn(size_t i) { while (i < S.query.size() && S.query[i] == ' ') i = stepOn(i); while (i < S.query.size() && S.query[i] != ' ') i = stepOn(i); return i; }
void setText(const std::string& q) { S.query = q; S.caret = S.mark = q.size(); }
void put(const std::string& t) { const size_t a = std::min(S.caret, S.mark), b = std::max(S.caret, S.mark); S.query.erase(a, b - a); std::string u = t.substr(0, S.query.size() < 200 ? 200 - S.query.size() : 0); S.query.insert(a, u); S.caret = S.mark = a + u.size(); S.time = 0; refresh(); }
size_t caretAt(float x) { size_t i = 0; float was = 0; x += S.textOff - S.textX; while (i < S.query.size()) { const size_t n = stepOn(i); const float w = textW(S.query.substr(0, n), 15 * D(), false); if (x < (was + w) / 2) break; was = w; i = n; } return i; }

/** what is at a point of the map: a labelled place under the pointer, else the nearest named street */
void clickMap(float px, float py) {
  const double x = toWX(px), z = toWZ(py); std::string name = "Dropped pin", detail = "";
  auto places = placesNow(); auto base = baseNow();
  if (places) {
    const Place* best = nullptr; double bd = 14 * D();
    for (const Place& p : *places) if (p.kind == LANDMARK) { const double d = std::hypot(toSX(p.x) - px, toSY(p.z) - py) - p.rank; if (d < bd) bd = d, best = &p; }
    if (best && S.cur.s / D() > 0.15) { choose(best->x, best->z, best->name, best->detail); return; }
  }
  if (base) {
    float bd = (float)(16 * D() / S.cur.s); const float r = bd; int hit = -1; std::vector<uint32_t> ids;
    for (int g = 0; g < 3; g++) { base->grid[g].find((float)x - r, (float)z - r, (float)x + r, (float)z + r, ids);
      for (uint32_t i : ids) { const Line& l = base->lines[i]; if (l.name < 0) continue;
        for (int k = 0; k + 1 < l.n; k++) { const float* a = &base->pts[(l.first + k) * 2]; const float dx = a[2] - a[0], dz = a[3] - a[1], q = dx * dx + dz * dz, t = q > 0 ? std::clamp(((float)(x - a[0]) * dx + (float)(z - a[1]) * dz) / q, 0.f, 1.f) : 0.f, d = std::hypot((float)x - a[0] - dx * t, (float)z - a[1] - dz * t); if (d < bd) bd = d, hit = l.name; } } }
    if (hit >= 0) { name = base->names[hit]; detail = "Street"; }
  }
  if (detail.empty() && places) detail = districtNear(*places, x, z);
  choose(x, z, name, detail);
}

// ---- drawing helpers: everything takes the atlas, so the frame is one batch or a few ----
using V = eng::Vert2D;
V vtx(float x, float y, uint32_t c, int a, float u = WHITE_U, float v = WHITE_V) { return V{x, y, 0, {(uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c, (uint8_t)a}, u, v}; }
void tri(std::vector<V>& o, float ax, float ay, float bx, float by, float cx, float cy, uint32_t c, int a = 255) { o.push_back(vtx(ax, ay, c, a)); o.push_back(vtx(bx, by, c, a)); o.push_back(vtx(cx, cy, c, a)); }
/** a rounded rectangle with a `feather` px edge (1 = antialiasing; wide and faint = a shadow) */
void rrect(std::vector<V>& o, Rect r, float rad, uint32_t c, int a = 255, float feather = 1) {
  constexpr int N = 6; float in[4 * (N + 1)][2], outp[4 * (N + 1)][2]; rad = std::min(rad, std::min(r.w, r.h) / 2);
  const float cx[4] = {r.x + r.w - rad, r.x + rad, r.x + rad, r.x + r.w - rad}, cy[4] = {r.y + r.h - rad, r.y + r.h - rad, r.y + rad, r.y + rad};
  int n = 0; for (int q = 0; q < 4; q++) for (int i = 0; i <= N; i++, n++) { const float t = (q + (float)i / N) * 1.5707963f, cs = std::cos(t), sn = std::sin(t), ri = std::max(0.f, rad - feather / 2), ro = rad + feather / 2; in[n][0] = cx[q] + cs * ri; in[n][1] = cy[q] + sn * ri; outp[n][0] = cx[q] + cs * ro; outp[n][1] = cy[q] + sn * ro; }
  const float mx = r.x + r.w / 2, my = r.y + r.h / 2;
  for (int i = 0; i < n; i++) { const int j = (i + 1) % n; tri(o, mx, my, in[i][0], in[i][1], in[j][0], in[j][1], c, a);
    o.push_back(vtx(in[i][0], in[i][1], c, a)); o.push_back(vtx(outp[i][0], outp[i][1], c, 0)); o.push_back(vtx(outp[j][0], outp[j][1], c, 0)); o.push_back(vtx(in[i][0], in[i][1], c, a)); o.push_back(vtx(outp[j][0], outp[j][1], c, 0)); o.push_back(vtx(in[j][0], in[j][1], c, a)); }
}
void panel(std::vector<V>& o, Rect r, float rad) { const float d = D(); rrect(o, {r.x, r.y + 2 * d, r.w, r.h}, rad, 0x000000, 42, 10 * d); rrect(o, r, rad, 0xFFFFFF); }
void glyphQuad(std::vector<V>& o, const Sprite& g, float px, float py, float c, float s, uint32_t rgb) {
  auto P = [&](float x, float y, float u, float v) { return vtx(px + x * c - y * s, py + x * s + y * c, rgb, 255, u, v); };
  const V a = P(g.x, g.y, g.u0, g.v0), b = P(g.x + g.w, g.y, g.u1, g.v0), e = P(g.x + g.w, g.y + g.h, g.u1, g.v1), f = P(g.x, g.y + g.h, g.u0, g.v1);
  o.push_back(a); o.push_back(b); o.push_back(e); o.push_back(a); o.push_back(e); o.push_back(f);
}
float textW(const std::string& s, float px, bool bold) { float w = 0; for (size_t i = 0; i < s.size();) w += S.atlas.glyph(utf8Next(s, i), (int)std::lround(px), bold, 0).adv; return w; }
/** one horizontal line from a baseline point, cut with an ellipsis at `maxW` */
void label(std::vector<V>& o, std::string s, float x, float y, float px, bool bold, uint32_t rgb, float maxW = 1e9f) {
  if (textW(s, px, bold) > maxW) { while (!s.empty() && textW(s + "\xE2\x80\xA6", px, bold) > maxW) { while (!s.empty() && ((unsigned char)s.back() & 0xC0) == 0x80) s.pop_back(); if (!s.empty()) s.pop_back(); } s += "\xE2\x80\xA6"; }
  x = std::round(x); y = std::round(y);
  for (size_t i = 0; i < s.size();) { const Sprite& g = S.atlas.glyph(utf8Next(s, i), (int)std::lround(px), bold, 0); glyphQuad(o, g, std::round(x), y, 1, 0, rgb); x += g.adv; }
}
void pin(std::vector<V>& o, float x, float y, uint32_t colour) {
  const float d = D(), r = 9 * d, cy = y - 20 * d; const uint8_t white[4] = {255, 255, 255, 255}, c[4] = {(uint8_t)(colour >> 16), (uint8_t)(colour >> 8), (uint8_t)colour, 255}, sh[4] = {0, 0, 0, 60};
  disc(o, x, y, 4 * d, sh); tri(o, x, y, x - r * 0.93f - 1.5f * d, cy + r * 0.45f, x + r * 0.93f + 1.5f * d, cy + r * 0.45f, 0xFFFFFF);
  disc(o, x, cy, r + 2 * d, white); tri(o, x, y - 2.5f * d, x - r * 0.9f, cy + r * 0.42f, x + r * 0.9f, cy + r * 0.42f, colour); disc(o, x, cy, r, c); disc(o, x, cy, 3.2f * d, white);
}
void button(std::vector<V>& o, Rect r, const std::string& text, bool primary) {
  const float d = D(); if (primary) rrect(o, r, 9 * d, ACCENT); else { rrect(o, r, 9 * d, 0xD5D3DC); rrect(o, {r.x + d, r.y + d, r.w - 2 * d, r.h - 2 * d}, 8 * d, 0xFFFFFF); }
  label(o, text, r.x + (r.w - textW(text, 13.5f * d, true)) / 2, r.y + r.h / 2 + 5 * d, 13.5f * d, true, primary ? 0xFFFFFF : ACCENT);
}

void drawMap(const Scene& sc) {
  const float k = (float)(S.cur.s / sc.v.s), ox = (float)(S.cur.w / 2.0 + (sc.v.cx - S.cur.cx) * S.cur.s), oy = (float)(S.cur.h / 2.0 + (S.cur.cz - sc.v.cz) * S.cur.s);
  const size_t n = sc.verts.size(), at = S.out.size(); if (S.out.capacity() < at + n + UI_VERTS) { std::vector<V> o; o.reserve(at + n + UI_VERTS); o.assign(S.out.begin(), S.out.end()); S.out.swap(o); } S.out.resize(at + n);   // (no doubling: the frame is MBs)
  for (size_t i = 0; i < n; i++) { V v = sc.verts[i]; v.x = v.x * k + ox; v.y = v.y * k + oy; S.out[at + i] = v; }
}
void drawLabels(const Scene& sc) {
  const float k = (float)(S.cur.s / sc.v.s), ox = (float)(S.cur.w / 2.0 + (sc.v.cx - S.cur.cx) * S.cur.s), oy = (float)(S.cur.h / 2.0 + (S.cur.cz - sc.v.cz) * S.cur.s), d = D(), W = (float)S.cur.w, H = (float)S.cur.h;
  for (const Label& l : sc.labels) {
    float x = l.x * k + ox, y = l.y * k + oy; if (x < -300 || y < -60 || x > W + 300 || y > H + 60) continue;
    if (l.n && sc.glyphs[l.first].c == 1 && sc.glyphs[l.first].s == 0) x = std::round(x), y = std::round(y);
    if (l.dot) { const uint8_t w[4] = {255, 255, 255, 255}, c[4] = {(uint8_t)(l.rgb >> 16), (uint8_t)(l.rgb >> 8), (uint8_t)l.rgb, 255}; disc(S.out, x, y, 4.6f * d, w); disc(S.out, x, y, 3.2f * d, c); }
    const int px = (int)std::lround(l.px), halo = std::max(2, (int)std::lround(1.7f * d));
    for (int pass = 0; pass < 2; pass++) for (uint32_t i = l.first; i < l.first + l.n; i++) { const Glyph& g = sc.glyphs[i]; if (g.cp == ' ') continue; glyphQuad(S.out, S.atlas.glyph(g.cp, px, l.bold, pass ? 0 : halo), x + g.x, y + g.y, g.c, g.s, pass ? l.rgb : l.halo); }
  }
}
void drawRider() {
  const Rider& r = S.rider; const float d = D(); auto& o = S.out;
  if (r.route.size() > 1) {
    static std::vector<float> xy; xy.clear();
    for (auto& p : r.route) { const float x = toSX(p.first), y = toSY(p.second); if (xy.empty() || std::hypot(x - xy[xy.size() - 2], y - xy.back()) > 2 * d) { xy.push_back(x); xy.push_back(y); } }
    const uint8_t edge[4] = {255, 255, 255, 230}, c[4] = {(uint8_t)(ROUTE >> 16), (uint8_t)(ROUTE >> 8), (uint8_t)ROUTE, 255};
    stroke(o, xy.data(), xy.size() / 2, 8 * d, edge, true); stroke(o, xy.data(), xy.size() / 2, 4.6f * d, c, true);
  }
  if (r.haveDest) { const float x = toSX(r.destX), y = toSY(r.destZ); pin(o, x, y, ROUTE); if (!r.destName.empty()) label(o, r.destName, x + 14 * d, y - 16 * d, 12.5f * d, true, INK); }
  if (S.sel.on) pin(o, toSX(S.sel.x), toSY(S.sel.z), PIN);
  if (r.valid) {
    const float x = toSX(r.x), y = toSY(r.z), fx = (float)std::sin(r.heading), fy = -(float)std::cos(r.heading), px = -fy, py = fx;
    const uint8_t halo[4] = {26, 115, 232, 50}, white[4] = {255, 255, 255, 255}, blue[4] = {26, 115, 232, 255};
    disc(o, x, y, 22 * d, halo);
    tri(o, x + fx * 21 * d, y + fy * 21 * d, x - fx * 2 * d + px * 12 * d, y - fy * 2 * d + py * 12 * d, x - fx * 2 * d - px * 12 * d, y - fy * 2 * d - py * 12 * d, 0xFFFFFF);
    disc(o, x, y, 10.5f * d, white); tri(o, x + fx * 18 * d, y + fy * 18 * d, x + px * 8 * d, y + py * 8 * d, x - px * 8 * d, y - py * 8 * d, ACCENT); disc(o, x, y, 8 * d, blue);
  }
}
void drawUI(bool loading, bool failed) {
  const float d = D(), W = (float)S.cur.w, H = (float)S.cur.h, m = 12 * d; auto& o = S.out;
  // scale bar: the longest round number of metres under 120 px
  { double want = 120 * d / S.cur.s, unit = std::pow(10, std::floor(std::log10(want))); const double len = unit * (want / unit >= 5 ? 5 : want / unit >= 2 ? 2 : 1); const float w = (float)(len * S.cur.s), x = m + 2 * d, y = H - m - 4 * d;
    char t[32]; if (len >= 1000) std::snprintf(t, sizeof t, "%g km", len / 1000); else std::snprintf(t, sizeof t, "%g m", len);
    rrect(o, {m - 4 * d, y - 22 * d, std::max(w, textW(t, 12 * d, true)) + 12 * d, 28 * d}, 6 * d, 0xFFFFFF, 200);
    label(o, t, x, y - 7 * d, 12 * d, true, INK); rrect(o, {x, y - d, w, 2 * d}, 0, INK); rrect(o, {x, y - 5 * d, 2 * d, 6 * d}, 0, INK); rrect(o, {x + w - 2 * d, y - 5 * d, 2 * d, 6 * d}, 0, INK); }
  { const std::string t = "\xC2\xA9 OpenStreetMap contributors"; const float w = textW(t, 10.5f * d, false); rrect(o, {W - w - 10 * d, H - 18 * d, w + 10 * d, 18 * d}, 0, 0xFFFFFF, 190); label(o, t, W - w - 5 * d, H - 5 * d, 10.5f * d, false, MUTED); }
  // buttons
  const float bs = 38 * d; S.bClose = {W - m - bs, m, bs, bs}; S.bMe = {W - m - bs, H - 30 * d - bs, bs, bs}; S.bOut = {W - m - bs, S.bMe.y - bs - 8 * d, bs, bs}; S.bIn = {W - m - bs, S.bOut.y - bs, bs, bs};
  auto bar = [&](Rect r, float len, float th, float ang) { const float cx = r.x + r.w / 2, cy = r.y + r.h / 2, c = std::cos(ang), s = std::sin(ang), a = len / 2, b = th / 2;
    auto X = [&](float x, float y) { return cx + x * c - y * s; }; auto Y = [&](float x, float y) { return cy + x * s + y * c; };
    tri(o, X(-a, -b), Y(-a, -b), X(a, -b), Y(a, -b), X(a, b), Y(a, b), INK); tri(o, X(-a, -b), Y(-a, -b), X(a, b), Y(a, b), X(-a, b), Y(-a, b), INK); };
  panel(o, S.bClose, 10 * d); bar(S.bClose, 17 * d, 2.2f * d, 0.785398f); bar(S.bClose, 17 * d, 2.2f * d, -0.785398f);
  panel(o, {S.bIn.x, S.bIn.y, bs, bs * 2}, 10 * d); bar(S.bIn, 15 * d, 2.2f * d, 0); bar(S.bIn, 15 * d, 2.2f * d, 1.570796f); bar(S.bOut, 15 * d, 2.2f * d, 0); rrect(o, {S.bOut.x + 7 * d, S.bOut.y - d / 2, bs - 14 * d, d}, 0, 0xD5D3DC);
  panel(o, S.bMe, 10 * d); { const float x = S.bMe.x + bs / 2, y = S.bMe.y + bs / 2; const uint8_t ring[4] = {26, 115, 232, 255}, white[4] = {255, 255, 255, 255}; disc(o, x, y, 9 * d, ring); disc(o, x, y, 6.8f * d, white); disc(o, x, y, 4 * d, ring); }
  // search box
  S.bar = {m, m, std::min(SEARCH_W * d, W - 3 * m - bs), BAR_H * d}; panel(o, S.bar, 12 * d);
  if (S.searching) { rrect(o, S.bar, 12 * d, ACCENT); rrect(o, {S.bar.x + 2 * d, S.bar.y + 2 * d, S.bar.w - 4 * d, S.bar.h - 4 * d}, 10 * d, 0xFFFFFF); }
  { const uint8_t ink[4] = {119, 115, 127, 255}, white[4] = {255, 255, 255, 255}; const float x = S.bar.x + 20 * d, y = S.bar.y + S.bar.h / 2 - 2 * d; disc(o, x, y, 7 * d, ink); disc(o, x, y, 5 * d, white);
    const float ln[4] = {x + 4.5f * d, y + 4.5f * d, x + 9 * d, y + 9 * d}; stroke(o, ln, 2, 2.2f * d, ink, false); }
  const float tx = S.bar.x + 40 * d, ty = S.bar.y + S.bar.h / 2 + 5.5f * d, room = S.bar.w - 76 * d;
  if (S.query.empty()) label(o, "Search places and streets", tx + (S.searching ? 3 * d : 0), ty, 15 * d, false, MUTED, room);
  {   // the part of the text that fits, with the caret in it
    S.caret = std::min(S.caret, S.query.size()); S.mark = std::min(S.mark, S.query.size()); auto upto = [&](size_t i) { return textW(S.query.substr(0, i), 15 * d, false); };
    size_t a = 0; if (S.searching) while (a < S.caret && upto(S.caret) - upto(a) > room) a = stepOn(a); size_t b = S.query.size(); while (b > a && upto(b) - upto(a) > room) b = stepBack(b);
    S.textX = tx; S.textOff = upto(a); if (S.searching && S.caret != S.mark) { const float l = std::max(0.f, upto(std::min(S.caret, S.mark)) - S.textOff), r = std::min(room, upto(std::max(S.caret, S.mark)) - S.textOff); rrect(o, {tx + l, ty - 14 * d, r - l, 18 * d}, 0, 0xB9D3FB); }
    label(o, S.query.substr(a, b - a), tx, ty, 15 * d, false, INK); if (S.searching && std::fmod(S.time, 1.0) < 0.6) rrect(o, {tx + upto(S.caret) - S.textOff, ty - 14 * d, 1.6f * d, 18 * d}, 0, ACCENT);
  }
  S.bClear = {};
  if (!S.query.empty()) { S.bClear = {S.bar.x + S.bar.w - 36 * d, S.bar.y + 6 * d, 30 * d, 32 * d}; bar(S.bClear, 12 * d, 1.8f * d, 0.785398f); bar(S.bClear, 12 * d, 1.8f * d, -0.785398f); }
  if (loading || failed) { const std::string t = failed ? "The map data could not be read" : "Loading map\xE2\x80\xA6"; const float w = textW(t, 14 * d, true); const Rect r{(W - w) / 2 - 14 * d, H / 2 - 18 * d, w + 28 * d, 36 * d}; panel(o, r, 10 * d); label(o, t, r.x + 14 * d, r.y + 23 * d, 14 * d, true, INK); }
  // the chosen place
  S.card = S.bGo = S.bJump = S.bCopy = S.bCardX = {};
  if (S.sel.on && !S.searching) {
    const float w = std::min(360 * d, W - 2 * m), h = 118 * d; S.card = {std::round((W - w) / 2), H - h - 34 * d, w, h}; const Rect& c = S.card; panel(o, c, 14 * d);
    label(o, S.sel.name, c.x + 16 * d, c.y + 27 * d, 16.5f * d, true, INK, w - 60 * d);
    std::string sub = coordsText(S.sel.x, S.sel.z); if (!S.sel.detail.empty()) sub = S.sel.detail + "  \xC2\xB7  " + sub;
    if (S.rider.valid) { const double km = std::hypot(S.sel.x - S.rider.x, S.sel.z - S.rider.z); char t[32]; std::snprintf(t, sizeof t, km < 1000 ? "%.0f m" : "%.1f km", km < 1000 ? km : km / 1000); sub += std::string("  \xC2\xB7  ") + t; }
    label(o, sub, c.x + 16 * d, c.y + 49 * d, 12 * d, false, MUTED, w - 24 * d);
    S.bCardX = {c.x + w - 36 * d, c.y + 8 * d, 28 * d, 28 * d}; bar(S.bCardX, 12 * d, 1.8f * d, 0.785398f); bar(S.bCardX, 12 * d, 1.8f * d, -0.785398f);
    const bool far = farOff(); std::string ride = "Ride there"; if (S.rider.valid) ride += ", " + std::to_string(std::max(1, (int)std::lround(std::hypot(S.sel.x - S.rider.x, S.sel.z - S.rider.z) * DETOUR / RIDE_MS / 60))) + " min";
    const Rect a{c.x + 16 * d, c.y + 66 * d, (far ? 96 : 140) * d, 36 * d}, b{a.x + a.w + 8 * d, a.y, (far ? 140 : 96) * d, 36 * d};
    S.bGo = far ? b : a; S.bJump = far ? a : b; button(o, S.bGo, ride, !far); button(o, S.bJump, "Jump there", far);
    S.bCopy = {b.x + b.w + 8 * d, S.bGo.y, 76 * d, 36 * d}; button(o, S.bCopy, S.time - S.copied < 1.6 && S.copied > 0 ? "Copied" : "Copy", false);
  }
}
/** the results, in their own batch so the list clips */
void drawResults() {
  S.list = {}; S.ui.clear(); if (!S.searching || S.query.empty()) return;
  const float d = D(), rh = ROW_H * d; const std::vector<int> r = rows(); auto places = S.hitsIn;
  const int vis = std::max(1, std::min({(int)r.size(), ROWS, (int)((S.cur.h - S.bar.y - S.bar.h - 30 * d) / rh)}));
  S.list = {S.bar.x, S.bar.y + S.bar.h + 6 * d, S.bar.w, vis * rh + 8 * d};
  std::vector<V> back; panel(back, S.list, 12 * d); eng::draw2D(back, S.atlas.texture());
  S.scroll = std::clamp(S.scroll, 0.f, std::max(0.f, r.size() * rh - vis * rh));
  if (r.empty()) { label(S.ui, "Nothing by that name here", S.list.x + 16 * d, S.list.y + 31 * d, 13.5f * d, false, MUTED); return; }
  for (int i = (int)(S.scroll / rh); i < (int)r.size() && i * rh - S.scroll < vis * rh; i++) {
    const float y = S.list.y + 4 * d + i * rh - S.scroll, x = S.list.x + 16 * d;
    if (i == S.focus) rrect(S.ui, {S.list.x + 4 * d, y + d, S.list.w - 8 * d, rh - 2 * d}, 8 * d, 0xE5EFFD);
    std::string name, sub;
    if (r[i] < 0) { double a, b; parseCoords(S.query, a, b); char t[64]; std::snprintf(t, sizeof t, "%.6f, %.6f", a, b); name = t; double cx, cz; sub = toCity(a, b, cx, cz) ? "Go to these coordinates" : ""; }
    else { name = (*places)[r[i]].name; const size_t h = (size_t)i - (r.size() - S.hits.size()); if (h < S.subs.size()) sub = S.subs[h]; }
    label(S.ui, name, x, y + 20 * d, 14 * d, true, INK, S.list.w - 32 * d); label(S.ui, sub, x, y + 37 * d, 11.5f * d, false, MUTED, S.list.w - 32 * d);
  }
}
}  // namespace

// ---- the interface ----
void start(const std::string& root, const std::string& city) {
  if (S.sh) { if (S.sh->root == root && S.sh->city == city) return; std::lock_guard<std::mutex> l(S.sh->mu); S.sh->quit = true; S.sh->cv.notify_one(); }
  S.sh = std::make_shared<Shared>(); S.sh->root = root; S.sh->city = city; S.sh->open = S.isOpen; S.placed = false; S.sel = {}; S.query.clear(); S.hits.clear(); S.hitsIn.reset(); S.searching = false; stopMotion();
  pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, WORKER_STACK); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
  auto* arg = new std::shared_ptr<Shared>(S.sh); pthread_t t; if (pthread_create(&t, &a, worker, arg) != 0) { delete arg; S.sh->failed = true; } pthread_attr_destroy(&a);
}
bool isOpen() { return S.isOpen; }
void open(bool on) {
  if (on == S.isOpen || !S.sh) return; S.isOpen = on; stopMotion(); S.down = false;
  { std::lock_guard<std::mutex> l(S.sh->mu); S.sh->open = on; S.sh->cv.notify_one(); }
  if (on) { S.searching = false; S.seenRider = false; }
  else { S.atlas.release(); std::vector<V>().swap(S.out); std::vector<V>().swap(S.ui); S.hits.clear(); S.hitsIn.reset(); S.searching = false; S.rider = {}; }
}
bool mouse(int button, bool down, float x, float y) {
  if (!S.isOpen) return false; S.mx = x; S.my = y; if (button != 0) return true;
  if (down) {
    stopMotion(); S.down = true; S.dragged = false; S.downX = x; S.downY = y; S.moveT = clockS(); return true;
  }
  if (!S.down) return true; S.down = false;
  if (S.dragged) { if (clockS() - S.moveT > 0.08) S.vx = S.vz = 0; return true; }
  S.vx = S.vz = 0;
  if (S.bClose.has(x, y)) open(false);
  else if (S.bClear.has(x, y)) { S.query.clear(); startSearch(); }
  else if (S.bar.has(x, y)) { if (!S.searching) startSearch(); S.caret = S.mark = caretAt(x); S.time = 0; }
  else if (S.searching && S.list.has(x, y)) pickRow((int)((y - S.list.y - 4 * D() + S.scroll) / (ROW_H * D())));
  else if (S.bCardX.has(x, y)) S.sel.on = false;
  else if (S.bGo.has(x, y)) goThere();
  else if (S.bJump.has(x, y)) goThere(true);
  else if (S.bCopy.has(x, y)) { S.copy = coordsText(S.sel.x, S.sel.z); S.copied = S.time; }
  else if (S.card.has(x, y)) {}
  else if (S.bIn.has(x, y)) zoomBy(KEY_ZOOM, S.cur.w / 2.f, S.cur.h / 2.f);
  else if (S.bOut.has(x, y)) zoomBy(1 / KEY_ZOOM, S.cur.w / 2.f, S.cur.h / 2.f);
  else if (S.bMe.has(x, y)) { if (S.rider.valid) flyTo(S.rider.x, S.rider.z, std::max(S.cur.s, 0.8 * D())); }
  else if (S.searching) S.searching = false;
  else clickMap(x, y);
  return true;
}
bool move(float x, float y) {
  if (!S.isOpen) return false; const float dx = x - S.mx, dy = y - S.my; S.mx = x; S.my = y;
  if (S.searching && S.list.has(x, y) && (dx != 0 || dy != 0)) S.focus = (int)((y - S.list.y - 4 * D() + S.scroll) / (ROW_H * D()));
  if (!S.down) return true;
  if (!S.dragged && std::hypot(x - S.downX, y - S.downY) < DRAG_PX * D()) return true;
  if (S.list.has(S.downX, S.downY)) { S.scroll -= dy; S.dragged = true; return true; }
  if (S.searching && S.bar.has(S.downX, S.downY)) { S.mark = caretAt(S.downX); S.caret = caretAt(x); S.dragged = true; return true; }   // (select)
  const float mx = S.dragged ? dx : x - S.downX, my = S.dragged ? dy : y - S.downY; S.dragged = true;
  S.cur.cx -= mx / S.cur.s; S.cur.cz += my / S.cur.s;
  const double t = clockS(), dt = std::max(1.0 / 240, t - S.moveT); S.moveT = t;
  S.vx += (-dx / S.cur.s / dt - S.vx) * 0.5; S.vz += (dy / S.cur.s / dt - S.vz) * 0.5;
  publish(); return true;
}
bool wheel(float dy, float x, float y) {
  if (!S.isOpen) return false;
  if (S.searching && S.list.has(x, y)) { S.scroll -= dy * 30 * D(); return true; }
  zoomBy(std::exp(std::clamp(dy, -4.f, 4.f) * WHEEL_K), x, y); return true;
}
bool pinch(float scale, float cx, float cy, float dx, float dy) {
  if (!S.isOpen || !(scale > 0)) return S.isOpen; stopMotion(); S.down = false;
  S.cur.cx -= dx / S.cur.s; S.cur.cz += dy / S.cur.s; zoomAt(clampS(S.cur.s * scale), cx, cy); publish(); return true;
}
bool key(int k, bool down, int mods) {
  if (!S.isOpen) return false; if (!down) return true; const bool cmd = mods & 1, shift = mods & 2, alt = mods & 4;
  if (cmd && !S.searching) return true;
  if (S.searching) {
    if (cmd && k == SAPP_KEYCODE_A) { S.mark = 0; S.caret = S.query.size(); return true; }
    if (cmd && (k == SAPP_KEYCODE_C || k == SAPP_KEYCODE_X)) { const size_t a = std::min(S.caret, S.mark), b = std::max(S.caret, S.mark); if (b > a) { S.copy = S.query.substr(a, b - a); if (k == SAPP_KEYCODE_X) put(""); } return true; }
    if (k == SAPP_KEYCODE_LEFT || k == SAPP_KEYCODE_RIGHT || k == SAPP_KEYCODE_HOME || k == SAPP_KEYCODE_END) {
      const bool back = k == SAPP_KEYCODE_LEFT || k == SAPP_KEYCODE_HOME, all = cmd || k == SAPP_KEYCODE_HOME || k == SAPP_KEYCODE_END; const size_t a = std::min(S.caret, S.mark), b = std::max(S.caret, S.mark);
      S.caret = all ? (back ? 0 : S.query.size()) : alt ? (back ? wordBack(S.caret) : wordOn(S.caret)) : a != b && !shift ? (back ? a : b) : back ? stepBack(S.caret) : stepOn(S.caret); if (!shift) S.mark = S.caret; S.time = 0; return true;
    }
    if (k == SAPP_KEYCODE_DELETE) { if (S.caret == S.mark) S.mark = stepOn(S.caret); put(""); return true; }
    const int n = (int)rows().size();
    if (k == SAPP_KEYCODE_ESCAPE) { if (S.query.empty()) { S.searching = false; if (!S.sel.on) open(false); } else { S.query.clear(); refresh(); } }
    else if (k == SAPP_KEYCODE_BACKSPACE) { if (S.caret == S.mark) S.mark = cmd ? 0 : alt ? wordBack(S.caret) : stepBack(S.caret); put(""); }
    else if (k == SAPP_KEYCODE_ENTER || k == SAPP_KEYCODE_KP_ENTER) pickRow(S.focus);
    else if (n && (k == SAPP_KEYCODE_DOWN || k == SAPP_KEYCODE_UP || k == SAPP_KEYCODE_PAGE_DOWN || k == SAPP_KEYCODE_PAGE_UP)) {
      S.focus = std::clamp(S.focus + (k == SAPP_KEYCODE_DOWN ? 1 : k == SAPP_KEYCODE_UP ? -1 : k == SAPP_KEYCODE_PAGE_DOWN ? ROWS : -ROWS), 0, n - 1);
      const float rh = ROW_H * D(), h = std::max(rh, S.list.h - 8 * D()); S.scroll = std::clamp(S.scroll, (S.focus + 1) * rh - h, S.focus * rh); }
    return true;
  }
  const float cx = S.cur.w / 2.f, cy = S.cur.h / 2.f;
  if (k == SAPP_KEYCODE_ESCAPE) { if (S.sel.on) S.sel.on = false; else open(false); }
  else if (k == SAPP_KEYCODE_M) open(false);
  else if (k == SAPP_KEYCODE_ENTER || k == SAPP_KEYCODE_KP_ENTER) goThere(farOff());
  else if (k == SAPP_KEYCODE_EQUAL || k == SAPP_KEYCODE_KP_ADD) zoomBy(KEY_ZOOM, cx, cy);
  else if (k == SAPP_KEYCODE_MINUS || k == SAPP_KEYCODE_KP_SUBTRACT) zoomBy(1 / KEY_ZOOM, cx, cy);
  else if (k == SAPP_KEYCODE_C) { if (S.rider.valid) flyTo(S.rider.x, S.rider.z, S.cur.s); }
  else if (k == SAPP_KEYCODE_LEFT || k == SAPP_KEYCODE_RIGHT || k == SAPP_KEYCODE_UP || k == SAPP_KEYCODE_DOWN) { stopMotion(); const double m = ARROW_PX * D() / S.cur.s; S.cur.cx += (k == SAPP_KEYCODE_RIGHT ? m : k == SAPP_KEYCODE_LEFT ? -m : 0); S.cur.cz += (k == SAPP_KEYCODE_UP ? m : k == SAPP_KEYCODE_DOWN ? -m : 0); publish(); }
  return true;
}
bool text(uint32_t c) {
  if (!S.isOpen) return false; if (c < 32 || c == 127) return true;
  if (!S.searching) { if (c == '/') { S.query.clear(); startSearch(); } return true; }
  put(utf8(c));
  return true;
}
void paste(const std::string& t) {
  if (!S.isOpen) return; if (!S.searching) { S.query.clear(); startSearch(); }
  std::string u; for (char ch : t) if ((unsigned char)ch >= 32) u += ch; put(u);
}
std::string queryText() { std::string q = S.query; q.insert(std::min(S.caret, q.size()), "|"); return q; }   // for the scripted test: | is the caret
std::string takeCopy() { std::string s; s.swap(S.copy); return s; }
Goto takeGoto() { Goto g = S.go; S.go = {}; return g; }

std::string coordsText(double x, double z) {
  if (!S.sh) return ""; geo::LatLon o; { std::lock_guard<std::mutex> l(S.sh->mu); if (!S.sh->haveOrigin) return ""; o = S.sh->origin; }
  const geo::LatLon ll = geo::Projection(o).toLatLon({x, z}); char t[64]; std::snprintf(t, sizeof t, "%.6f, %.6f", ll.lat, ll.lon); return t;
}
bool toCity(double lat, double lon, double& x, double& z) {
  if (!S.sh) return false; geo::LatLon o; { std::lock_guard<std::mutex> l(S.sh->mu); if (!S.sh->haveOrigin) return false; o = S.sh->origin; }
  const geo::Point p = geo::Projection(o).toLocal({lat, lon}); x = p.x; z = p.z; return std::hypot(x, z) < 60000;   // another city's point is not on this map
}
void view(double x, double z, double s) { stopMotion(); S.placed = true; S.seenRider = true; S.cur.cx = x; S.cur.cz = z; S.cur.s = s; publish(); }
MapStats mapStats() {
  MapStats m; if (!S.sh) return m; m.atlasResets = S.atlas.resets; std::lock_guard<std::mutex> l(S.sh->mu); const Shared& h = *S.sh;
  m.ready = h.scene && h.scene->complete && h.placesDone && !stale(*h.scene, S.cur) && h.scene->v.s == S.cur.s; m.busy = h.busy; m.buildMs = h.buildMs; m.loadMs = h.loadMs; m.places = h.places ? h.places->size() : 0;
  m.verts = S.out.size(); m.bytes = h.tileBytes + h.baseBytes + S.atlas.bytes() + S.out.capacity() * sizeof(V) * 2;
  if (h.places) for (auto& p : *h.places) m.bytes += sizeof p + p.name.size() + p.key.size() + p.also.size() + p.detail.size();
  if (h.scene) m.bytes += h.scene->verts.capacity() * sizeof(V) + h.scene->glyphs.capacity() * sizeof(Glyph) + h.scene->labels.capacity() * sizeof(Label);
  return m;
}

void draw(int w, int h, float dpi, double dt, const Rider& r) {
  if (!S.isOpen || !S.sh) return; dt = std::clamp(dt, 0.0, 0.1); S.time += dt; S.rider = r;
  S.cur.w = w; S.cur.h = h; S.cur.dpi = dpi > 0 ? dpi : 1;
  auto base = baseNow(); std::shared_ptr<Scene> sc; bool failed; { std::lock_guard<std::mutex> l(S.sh->mu); sc = S.sh->scene; failed = S.sh->failed; }
  // the first view: on the rider, else the whole city; each opening comes back to the rider at the zoom last used
  if (!S.placed) { if (r.valid) { S.cur.cx = r.x; S.cur.cz = r.z; S.cur.s = 0.45 * D(); S.placed = S.seenRider = true; } else if (base) { S.cur.cx = (base->x0 + base->x1) / 2; S.cur.cz = (base->z0 + base->z1) / 2; S.cur.s = minS(); S.placed = true; } else if (S.cur.s <= 0) S.cur.s = 0.05; }
  else if (!S.seenRider && r.valid) { S.cur.cx = r.x; S.cur.cz = r.z; S.seenRider = true; }
  if (S.fly.on) {
    S.fly.t = std::min(1.0, S.fly.t + dt / S.fly.T); const double t = S.fly.t, e = t * t * (3 - 2 * t);
    // far hops pull back on the way, so the eye can follow
    const double span = std::hypot(S.fly.x1 - S.fly.x0, S.fly.z1 - S.fly.z0), mid = std::min(1.0, std::min(S.fly.s0, S.fly.s1) * span / (0.7 * w + 1)) , dip = 1 - std::sin(e * 3.14159265) * (1 - 1 / std::max(1.0, std::min(S.fly.s0, S.fly.s1) * span / (0.7 * w + 1))) * (mid >= 1 ? 1 : 0);
    S.cur.s = clampS(std::exp(std::log(S.fly.s0) + (std::log(S.fly.s1) - std::log(S.fly.s0)) * e) * dip);
    const double p = e * e * (3 - 2 * e); S.cur.cx = S.fly.x0 + (S.fly.x1 - S.fly.x0) * p; S.cur.cz = S.fly.z0 + (S.fly.z1 - S.fly.z0) * p;
    if (t >= 1) S.fly.on = false;
  }
  if (S.zooming) { const double k = 1 - std::exp(-dt * ZOOM_EASE); double s = std::exp(std::log(S.cur.s) + (std::log(S.zt) - std::log(S.cur.s)) * k); if (std::fabs(s / S.zt - 1) < 0.004) s = S.zt, S.zooming = false; zoomAt(s, S.anchorX, S.anchorY); }
  if (!S.down && (S.vx != 0 || S.vz != 0)) { S.cur.cx += S.vx * dt; S.cur.cz += S.vz * dt; const double k = std::exp(-dt * GLIDE_DECAY); S.vx *= k; S.vz *= k; if (std::hypot(S.vx, S.vz) * S.cur.s < GLIDE_MIN * D()) S.vx = S.vz = 0; }
  if (base) { S.cur.cx = std::clamp(S.cur.cx, (double)base->x0, (double)base->x1); S.cur.cz = std::clamp(S.cur.cz, (double)base->z0, (double)base->z1); }
  publish();
  if (S.searching && S.hitsIn != placesNow()) refresh();

  S.atlas.newFrame(); S.out.clear();
  rrect(S.out, {0, 0, (float)w, (float)h}, 0, LAND, 255, 0);
  if (sc) { drawMap(*sc); }
  if (base) { const float x0 = toSX(base->bx0), x1 = toSX(base->bx1), y0 = toSY(base->bz1), y1 = toSY(base->bz0), W = (float)w, H = (float)h;
    if (x0 > 0) rrect(S.out, {0, 0, x0, H}, 0, VEIL, 255, 0); if (x1 < W) rrect(S.out, {x1, 0, W - x1, H}, 0, VEIL, 255, 0); if (y0 > 0) rrect(S.out, {0, 0, W, y0}, 0, VEIL, 255, 0); if (y1 < H) rrect(S.out, {0, y1, W, H - y1}, 0, VEIL, 255, 0); }
  if (sc) drawLabels(*sc);
  drawRider();
  drawUI(!sc && !failed, failed);
  eng::draw2D(S.out, S.atlas.texture());
  drawResults();
  if (!S.ui.empty()) eng::draw2D(S.ui, S.atlas.texture(), eng::Clip2D{(int)S.list.x, (int)(S.list.y + 4 * D()), (int)S.list.w, (int)(S.list.h - 8 * D())});
}
}
