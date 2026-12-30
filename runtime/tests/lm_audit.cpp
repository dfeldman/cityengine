// lm_audit — what the landmarks are made of: every manifest entry of a city built once as the game builds it, its faces sorted by the material the shader gives them (shaders/landmark-surface.gdshaderinc
// lmLook; the guesses for faces with no surface id are repeated here), with how far the nearest road and the nearest tour stop are. One line per builder and colour, tab separated:
//   builder  entries  road m  tour m  area m2 (upright, sloped, level)  r g b  tag  guess
//   lm_audit paris-centre|san-francisco  > out.tsv        (ENGINE_REPO=<checkout with the city data>; linked with the pieces of landmarks_port.cpp: tools in build/live/HELPERS.md)
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include "city_data.hpp"
#include "../geo/places/tours.hpp"
#include "test_profile.hpp"
#include "landmarks_port.h"
#include "prepare.hpp"
#include "shop_interiors.hpp"
#include "landmarks/shop_glass.hpp"
#include "shop_steps.hpp"
using namespace geo;
static V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
static V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
static const char* guess(double r, double g, double b, double up, double least) {
  const double hi = std::max({r, g, b}), lo = std::min({r, g, b}), sat = (hi - lo) / std::max(hi, .01), L = .3 * r + .59 * g + .11 * b, cool = b / std::max(r, .004), au = std::fabs(up);
  if (r > .6 && b < .45 * r && g > .66 * r && g < .86 * r) return "gilt";
  if (g > 1.08 * r && g > 1.08 * b && L > .12 && L < .36 && sat < .45) return "bronze";
  if (cool > 1.03 && L > .125 && (L < .34 || (cool > 1.10 && L < .62)) && sat < .5 && g > .92 * r && au < .93) return least < .3 ? "iron" : au < .35 ? "PANE" : up > 0 && sat < .36 ? (L < .44 ? "slate" : "zinc") : "plaster3";
  if (up > .93 && sat < .36 && L < .42) return "felt";
  if (g > 1.12 * r && b > .82 * g && b < 1.12 * g && L > .3 && sat > .12) return "copper";
  if (sat < .36 && L > .42 && cool < 1.03) return "STONE";
  if (up > .2 && sat < .36 && L > .14) return up > .93 ? "concrete" : L < .44 ? "slate" : "zinc";
  if (up > .2 && r > 1.35 * b && g < .8 * r && L > .2) return "tile";
  if (au < .7 && r > 1.5 * b && g < .74 * r && L > .2 && L < .6 && least > 1.2 && sat < .75) return "brick";
  if (au < .7 && L < .29 && sat < .3) return "dark";
  if (L < .14) return "darkmetal";
  if (sat < .3) return "CONCRETE";
  return "PLASTER";
}
struct Sum { double a[3] = {0, 0, 0}, rgb[3] = {0, 0, 0}, w = 0; };
struct Proc { int n = 0, failed = 0; double road = 1e9, tour = 1e9; std::string name; std::map<std::tuple<int, int, int, int, std::string>, Sum> by; };
int main(int argc, char** argv) {
  const std::string root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "..", city = argc > 1 ? argv[1] : "paris-centre"; CityData cd; cd.setup(root, city); const bool paris = city != "san-francisco";
  std::vector<std::pair<int, int>> ks; for (const Json& t : cd.index["tiles"].a) ks.push_back({(int)t["tx"].n, (int)t["ty"].n});
  std::unordered_map<double, PackedBuilding> ring; std::map<std::pair<int, int>, std::vector<std::pair<double, double>>> road;
  for (size_t i = 0; i < ks.size(); i += 64) for (auto& lt : cd.readSome({ks.begin() + i, ks.begin() + std::min(ks.size(), i + 64)}, 6)) if (lt.present) {
    for (auto* v : {&lt.t.buildings, &lt.t.claimedBuildings}) for (auto& b : *v) { auto it = ring.find(b.id); if (it == ring.end() || it->second.ring.size() < b.ring.size()) ring[b.id] = b; }
    for (auto& e : lt.t.edges) if (!e.foot && !e.tunnel) for (size_t k = 0; k + 1 < e.points.size(); k += 2) road[{(int)std::floor(e.points[k] / 100), (int)std::floor(e.points[k + 1] / 100)}].push_back({e.points[k], e.points[k + 1]});
    cd.terrain->addTile(lt.tx, lt.ty, lt.t.terrain);
  }
  std::vector<std::pair<double, double>> stops; const auto& T = testProfile(paris ? "paris-centre" : "san-francisco").places<geo::places::Tours>(); for (auto& t : T.tours) for (auto& s : t.stops) { const Point p = cd.proj->toLocal({s.lat, s.lon}); stops.push_back({p.x, p.z}); } for (auto& s : T.sights) { const Point p = cd.proj->toLocal({s.lat, s.lon}); stops.push_back({p.x, p.z}); }
  std::fprintf(stderr, "%zu tiles, %zu buildings, %zu stops\n", ks.size(), ring.size(), stops.size());
  std::vector<Json> want; std::function<void(const std::string&, int)> rd = [&](const std::string& f, int d) { if (d > 4) return; Json a; try { a = Json::parse(cityReadFile(root + "/public/landmarks/" + f)); } catch (...) { return; }
    if (a.type == Json::Arr) for (const Json& e : a.a) { if (e.has("include")) rd(e["include"].s, d + 1); else if (e.has("procedural") && lmk::isPorted(e["procedural"].s)) want.push_back(e); } }; rd(cd.profile->id + ".json", 0);
  std::map<std::string, Proc> P; std::mutex mu; std::atomic<size_t> next{0}; const char* only = std::getenv("ONLY");
  auto work = [&] { for (;;) { const size_t i = next++; if (i >= want.size()) return; const Json& j = want[i]; lmk::Input I; I.proc = j["procedural"].s; I.haussmann = paris; if (only && I.proc != only) continue;
    if (j.has("front") && j["front"].type == Json::Num) { I.hasFront = true; I.front = j["front"].n; } if (j.has("size")) { I.hasSize = true; I.sx = j["size"][0].n; I.sz = j["size"][1].n; } if (j.has("height")) { I.hasHeight = true; I.height = j["height"].n; }
    if (j.has("kit") && j["kit"].type == Json::Obj) I.kitJson = j["kit"].dump(); if (j.has("scale")) I.scale = j["scale"].n;
    double x = 0, z = 0; const PackedBuilding* best = nullptr; size_t bn = 0; for (double id : lm::packedIds(j)) if (auto it = ring.find(id); it != ring.end() && it->second.ring.size() > bn) { best = &it->second; bn = it->second.ring.size(); }
    if (best && !(j.has("lat") && I.hasSize)) { I.hasRing = true; I.ring = best->ring; I.buildingHeight = best->height ? *best->height : 30; for (size_t k = 0; k + 1 < bn; k += 2) { x += I.ring[k] * 2 / bn; z += I.ring[k + 1] * 2 / bn; } }
    else if (j.has("lat")) { const Point p = cd.proj->toLocal({j["lat"].n, j["lon"].n}); x = I.pointX = p.x; z = I.pointZ = p.z; I.atPoint = I.hasSize; } else continue;
    double dr = 1e9, dt = 1e9; const int cx = (int)std::floor(x / 100), cz = (int)std::floor(z / 100); for (int a = -2; a <= 2; a++) for (int b = -2; b <= 2; b++) if (auto it = road.find({cx + a, cz + b}); it != road.end()) for (auto& q : it->second) dr = std::min(dr, std::hypot(q.first - x, q.second - z)); for (auto& q : stops) dt = std::min(dt, std::hypot(q.first - x, q.second - z));
    lmk::Output o; bool ok = false; try { ok = lmk::build(I, [&](double, double) { return 20.0; }, o); } catch (...) {} 
    if (std::getenv("SUNK")) {   // SUNK=1: its shop windows against the pavement in front (geo/shop_steps.hpp): builder, place, windows, sunk over 0.3 m before / after, taken away, the deepest before / after
      lmk::Output q; const auto hAt = [&](double a, double b) { return cd.terrain->heightAt(a, b); }; try { lmk::build(I, hAt, q); } catch (...) {} if (q.shopPanes.empty()) continue; int n0 = 0, n1 = 0, gone = 0; double d0 = 0, d1 = 0; V3 at{};
      for (auto o : q.shopPanes) { double g = -1e9; for (double f : {0.0, .5, 1.0}) g = std::max(g, hAt(o.a[0] + (o.b[0] - o.a[0]) * f + o.n[0] * .8, o.a[2] + (o.b[2] - o.a[2]) * f + o.n[1] * .8)); const double under = g - o.a[1]; n0 += under > .3; if (under > d0) { d0 = under; at = {o.a[0], 0, o.a[2]}; }
        double y = o.a[1], h = o.h, fl = o.foot; if (!shop_steps::seat(y, h, fl, g, *cd.profile, o.top)) { gone++; continue; } n1 += g - y > .3; d1 = std::max(d1, g - y); }
      const auto ll = cd.proj->toLatLon({at[0], at[2]}); std::lock_guard<std::mutex> lk(mu); std::printf("SUNK\t%s\t%.6f,%.6f\t%zu\t%d\t%d\t%d\t%.2f\t%.2f\n", I.proc.c_str(), ll.lat, ll.lon, q.shopPanes.size(), n0, n1, gone, d0, d1); continue; }
    if (std::getenv("PANES")) {   // PANES=1: the rooms behind its shop glass (geo/landmarks/shop_glass.hpp), against what the shader and an ordinary shop (geo/shopfront.hpp) take for granted: one line a pane and one a landmark, no colours
      const auto R = paris ? shop_interiors::Region::French : shop_interiors::Region::American; int bad[7] = {0, 0, 0, 0, 0, 0, 0}, any = 0, lit = 0, thin = 0;
      for (const auto& q : o.shopPanes) { const double ux = q.b[0] - q.a[0], uz = q.b[2] - q.a[2], w = std::hypot(ux, uz), nl = std::hypot(q.n[0], q.n[1]), lo = q.a[1] - q.foot, nx = q.n[0], nz = q.n[1], mx = (q.a[0] + q.b[0]) / 2, mz = (q.a[2] + q.b[2]) / 2;
        const bool shut = shop_glass::hidden(o.positions, o.indices, {q.a[0], q.a[1], q.a[2]}, {q.b[0], q.b[1], q.b[2]}, q.h, nx, nz);
        const uint32_t h = shop_interiors::mix32((uint32_t)(int64_t)std::lround(q.seed * 100)); const int room = shop_interiors::roomOfKind(R, shop_interiors::kindSaid(R, q.name, q.kind), h);
        const bool f[7] = {std::fabs(nl - 1) > .001 || std::fabs(q.a[1] - q.b[1]) > .001 || std::fabs(ux * nx + uz * nz) > .01 * w, ux * -nz + uz * nx <= 0, std::max(w, 4.2) > 5, q.h < 2 || q.h > 5, lo < -.05 || lo + q.h > 3.45, shut, room < 0}; bool b = false; for (int k = 0; k < 7; k++) { bad[k] += f[k]; b |= f[k]; } any += b; thin += w < 2; lit += !shut && room >= 0;
        if (only) std::fprintf(stderr, "PANE\t%s\t%.2f %.2f %.2f\tn %.3f %.3f\tw %.2f h %.2f over floor %.2f\t%s room %d\t%d%d%d%d%d%d%d\n", I.proc.c_str(), q.a[0], q.a[1], q.a[2], nx, nz, w, q.h, lo, q.kind.c_str(), room, f[0], f[1], f[2], f[3], f[4], f[5], f[6]); }
      const auto ll = cd.proj->toLatLon({x, z}); if (!o.shopPanes.empty() || shop_glass::kinds().count(I.proc)) std::fprintf(stderr, "PANES\t%s\t%.5f,%.5f\tpanes %zu\tseen %d\tfail any %d: skew %d  backwards %d  width %d  height %d  over the ceiling %d  shut in %d  no room %d  (glass under 2 m wide: %d)\n", I.proc.c_str(), ll.lat, ll.lon, o.shopPanes.size(), lit, any, bad[0], bad[1], bad[2], bad[3], bad[4], bad[5], bad[6], thin);
      continue; }
    if (std::getenv("SHEETS")) {   // SHEETS=1: walls that are one coded sheet of glass (tower.hpp glassCode): builder, place, m2 in all, m2 of them a street level's (lobby)
      double all = 0, foot = 0; for (size_t t = 0; ok && t + 2 < o.indices.size(); t += 3) { const uint32_t* v = &o.indices[t]; const double al = o.colors[v[0] * 4 + 3]; if (al > .5 || (int)(al * 64 + .5) != 6 || o.uvs[v[0] * 2] < 127.5) continue; V3 p[3]; for (int k = 0; k < 3; k++) p[k] = {o.positions[v[k] * 3], o.positions[v[k] * 3 + 1], o.positions[v[k] * 3 + 2]}; const V3 n = cross(sub(p[1], p[0]), sub(p[2], p[0])); const double A = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) / 2; all += A; if (o.uvs[v[0] * 2 + 1] > 511.5) foot += A; }
      if (all > 0) { const auto ll = cd.proj->toLatLon({x, z}); std::lock_guard<std::mutex> lk(mu); std::printf("SHEET\t%s\t%.6f,%.6f\t%.0f\t%.0f\n", I.proc.c_str(), ll.lat, ll.lon, all, foot); }
      continue; }
    std::map<std::tuple<int, int, int, int, std::string>, Sum> by; if (ok) for (size_t t = 0; t + 2 < o.indices.size(); t += 3) { const uint32_t* v = &o.indices[t]; V3 p[3]; for (int k = 0; k < 3; k++) p[k] = {o.positions[v[k] * 3], o.positions[v[k] * 3 + 1], o.positions[v[k] * 3 + 2]};
      const V3 u = sub(p[1], p[0]), w = sub(p[2], p[0]), e = sub(p[2], p[1]), n = cross(u, w); const double nl = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (nl < 1e-9) continue; const auto len = [](const V3& q) { return std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]); };
      const double up = std::fabs(n[1] / nl) * (o.normals[v[0] * 3 + 1] < 0 ? -1 : 1), least = std::min({len(u), len(w), len(e)}), r = o.colors[v[0] * 4], g = o.colors[v[0] * 4 + 1], b = o.colors[v[0] * 4 + 2], al = o.colors[v[0] * 4 + 3];
      const int tag = al > .5 ? 99 : (int)(al * 64 + .5); auto& s = by[{(int)(r * 20), (int)(g * 20), (int)(b * 20), tag, tag ? "" : guess(r, g, b, up, least)}]; const double A = nl / 2; s.a[std::fabs(up) < .35 ? 0 : std::fabs(up) < .93 ? 1 : 2] += A; s.w += A; s.rgb[0] += r * A; s.rgb[1] += g * A; s.rgb[2] += b * A; }
    if (std::getenv("TRI")) { const auto ll = cd.proj->toLatLon({x, z}); std::fprintf(stderr, "TRI\t%s\t%s\t%zu\t%zu\t%.6f,%.6f\n", I.proc.c_str(), j.has("name") ? j["name"].s.c_str() : "", o.indices.size() / 3, o.water.size(), ll.lat, ll.lon); }   // TRI=1: triangles and pieces of water of every entry
    double top = 0, rad = 0, low = 1e9; for (size_t k = 0; k + 2 < o.positions.size(); k += 3) { top = std::max(top, o.positions[k + 1]); low = std::min(low, o.positions[k + 1]); rad = std::max(rad, std::hypot(o.positions[k] - x, o.positions[k + 2] - z)); }
    std::string shot; if (std::getenv("WIN")) { double bd = 1e9; for (size_t k = 0; k + 15 < o.positions.size(); k += 3) { const double u = o.uvs[k / 3 * 2]; if (u > -98.9 || u < -108.5) continue; const double px = o.positions[k], py = o.positions[k + 1] - low, pz = o.positions[k + 2], nx = o.normals[k], nz = o.normals[k + 2]; if (py > 5 || std::fabs(o.normals[k + 1]) > .1) continue;   // the camera's place before a window low on a front that looks at a street
      for (double dd : {9.0, 13.0, 17.0}) { const double ex = px + nx * dd, ez = pz + nz * dd; const int a0 = (int)std::floor(ex / 100), b0 = (int)std::floor(ez / 100); for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) if (auto it = road.find({a0 + a, b0 + b}); it != road.end()) for (auto& w : it->second) { const double d = std::hypot(w.first - ex, w.second - ez) + .1 * dd; if (d < bd) { bd = d; struct { double lat, lon; } g; { const double la = paris ? 48.86 : 37.77, lo = paris ? 2.34 : -122.42; const Point p0 = cd.proj->toLocal({la, lo}), p1 = cd.proj->toLocal({la + .01, lo}), p2 = cd.proj->toLocal({la, lo + .01}); g = {la + .01 * (pz - p0.z) / (p1.z - p0.z), lo + .01 * (px - p0.x) / (p2.x - p0.x)}; } char t[200]; std::snprintf(t, 200, "ll=%.6f,%.6f bearing=%.0f dist=%.0f up=1.8 aim=5 fov=62", g.lat, g.lon, std::fmod(std::atan2(nx, nz) * 57.2958 + 360, 360), dd); shot = t; } } } } if (shot.size()) std::fprintf(stderr, "WIN\t%s\t%.1f\t%s\t%s\n", I.proc.c_str(), bd, shot.c_str(), j.has("name") ? j["name"].s.c_str() : ""); }
    std::lock_guard<std::mutex> lk(mu); Proc& q = P[I.proc]; if (std::getenv("POS")) { double bd = 1e9, bb = 0, bl = 0; for (int a = -3; a <= 3; a++) for (int b = -3; b <= 3; b++) if (auto it = road.find({cx + a, cz + b}); it != road.end()) for (auto& q : it->second) { double near = 1e9; for (size_t k = 0; k + 2 < o.positions.size(); k += 9) near = std::min(near, std::hypot(o.positions[k] - q.first, o.positions[k + 2] - q.second)); const double want = std::fabs(near - 16); if (want < bd) { bd = want; bb = std::atan2(q.first - x, q.second - z) * 57.2958; bl = std::hypot(q.first - x, q.second - z); } } std::fprintf(stderr, "CAM\t%s\t%.0f\t%.0f\n", I.proc.c_str(), std::fmod(bb + 360, 360), bl); const auto ll = cd.proj->toLatLon({x, z}); std::fprintf(stderr, "POS\t%s\t%.6f\t%.6f\t%.0f\t%.0f\t%s\n", I.proc.c_str(), ll.lat, ll.lon, top - 20, rad, j["name"].s.c_str()); } q.n++; q.failed += !ok; q.road = std::min(q.road, dr); q.tour = std::min(q.tour, dt); if (q.name.empty()) q.name = j["name"].s; for (auto& kv : by) { auto& s = q.by[kv.first]; for (int k = 0; k < 3; k++) { s.a[k] += kv.second.a[k]; s.rgb[k] += kv.second.rgb[k]; } s.w += kv.second.w; } } };
  std::vector<std::thread> th; for (int i = 0; i < 6; i++) th.emplace_back(work); for (auto& t : th) t.join();
  for (auto& [n, q] : P) { if (q.by.empty()) std::printf("%s\t%d\tfailed\t%s\n", n.c_str(), q.n, q.name.c_str()); for (auto& [k, s] : q.by) std::printf("%s\t%d\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.3f\t%.3f\t%.3f\t%d\t%s\t%s\n", n.c_str(), q.n, q.road, q.tour, s.a[0], s.a[1], s.a[2], s.rgb[0] / s.w, s.rgb[1] / s.w, s.rgb[2] / s.w, std::get<3>(k), std::get<4>(k).c_str(), q.name.c_str()); }
}
