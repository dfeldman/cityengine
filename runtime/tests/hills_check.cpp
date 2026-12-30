// hills_check — do the drawn ground, the road on it, its paint, its pavements and the wheels agree on steep streets? Numbers from the real tiles, headless.
//   tools/ml1.sh build hills_check ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce bin/hills_check san-francisco [lat,lon,radius …]'       (no place: the steepest streets of the city; ALL=1: every tile)
// For every carriageway on the ground, each 2 m along and five places across: the base ground's mesh, the road's, the markings', the pavement's against heightAt (what people, cars and the rider stand on);
// a car posed as cars_port.cpp poses it (geo/carkit/car_ground.hpp): its wheels against heightAt; the street's own profile and its joints; how much one step of 0.5 m may rise.
#include <cstdio>
#include <cstdlib>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "carkit/car_ground.hpp"
#include "ground_conform.hpp"
#include "ride/free_world.hpp"
using namespace geo;

static const double LIFT[] = {0, 0.04, 0.10, 0.02, 0};   // ground_port.h LIFT_*: base, road, markings, corridor, walks
enum Cls { BASE, ROAD, MARK, CORR, WALK, NCLS };
static int clsOf(const TileMesh& m) {
  if (m.mat == "occluder") return -1; if (m.name.rfind("markings:", 0) == 0) return MARK; if (m.mat.rfind("road:", 0) == 0) { if (m.name.rfind("flatroad:", 0) == 0 || m.name.rfind("lidroad:", 0) == 0) return -1; if (m.mat.find(":layer:carriage") != std::string::npos) return ROAD; if (m.mat.find(":layer:corridor") != std::string::npos) return CORR; if (m.mat.find(":layer:") != std::string::npos) return -1; return BASE; }
  if (m.mat == "facade:brutalist:pavement") return WALK; return -1;
}
struct Tris {   // the triangles over a point, by 2 m squares
  static constexpr double C = 2; std::unordered_map<int64_t, std::vector<uint32_t>> at; const MeshBuilder* b = nullptr; double lift = 0; std::vector<MeshBuilder> own; std::vector<std::array<float, 9>> tri;
  static int64_t key(int a, int c) { return ((int64_t)a << 32) ^ (uint32_t)c; }
  void add(const MeshBuilder& m, double up) {
    for (size_t i = 0; i + 2 < m.indices.size(); i += 3) { std::array<float, 9> t; for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) t[k * 3 + q] = (float)(m.positions[m.indices[i + k] * 3 + q] + (q == 1 ? up : 0));
      const float x0 = std::min({t[0], t[3], t[6]}), x1 = std::max({t[0], t[3], t[6]}), z0 = std::min({t[2], t[5], t[8]}), z1 = std::max({t[2], t[5], t[8]}); if ((x1 - x0) * (z1 - z0) > 1e5) continue; const uint32_t id = (uint32_t)tri.size(); tri.push_back(t);
      for (int a = (int)std::floor(x0 / C); a <= (int)std::floor(x1 / C); a++) for (int c = (int)std::floor(z0 / C); c <= (int)std::floor(z1 / C); c++) at[key(a, c)].push_back(id); }
  }
  /** the highest one within 3 m of h; NAN: none */
  double y(double x, double z, double h, double* low = nullptr) const {
    auto it = at.find(key((int)std::floor(x / C), (int)std::floor(z / C))); double best = NAN; if (it == at.end()) return best;
    for (uint32_t i : it->second) { const auto& t = tri[i]; const double d = (double)(t[3] - t[0]) * (t[8] - t[2]) - (double)(t[5] - t[2]) * (t[6] - t[0]); if (std::fabs(d) < 1e-6) continue; const double u = ((x - t[0]) * (t[8] - t[2]) - (z - t[2]) * (t[6] - t[0])) / d, v = ((double)(t[3] - t[0]) * (z - t[2]) - (t[5] - t[2]) * (x - t[0])) / d; if (u < -1e-4 || v < -1e-4 || u + v > 1.0001) continue; const double q = t[1] + u * (t[4] - t[1]) + v * (t[7] - t[1]); if (std::fabs(q - h) >= 3) continue; if (!(q <= best)) best = q; if (low && !(q >= *low)) *low = q; }
    return best;
  }
};
struct Worst { double v, x, z, grade; std::string name; };
struct Stat { std::string what; double limit, least; std::vector<float> v[4]; std::vector<Worst> worst; long over[4] = {0, 0, 0, 0};
  void add(double q, double grade, double x, double z, const std::string& n) { if (!std::isfinite(q)) return; const int b = grade < .05 ? 0 : grade < .12 ? 1 : grade < .2 ? 2 : 3; v[b].push_back((float)q); if (q > limit || q < least) { over[b]++; for (auto& w : worst) if (std::hypot(w.x - x, w.z - z) < 40) { if (std::fabs(q) > std::fabs(w.v)) w = {q, x, z, grade, n}; return; } worst.push_back({q, x, z, grade, n}); } } };

int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine";
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in, want;
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  const auto read = [&](int tx, int tz, int R) { std::vector<std::pair<int, int>> need; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  struct Spot { double x, z, r; }; std::vector<Spot> spots; for (int i = 2; i < argc; i++) { double la, lo, r = 120; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &r); spots.push_back({(lo - lon0) * KX, (la - lat0) * KZ, r}); }
  if (!spots.empty()) for (auto& s : spots) for (int a = (int)std::floor((s.x - s.r) / T); a <= (int)std::floor((s.x + s.r) / T); a++) for (int b = (int)std::floor((s.z - s.r) / T); b <= (int)std::floor((s.z + s.r) / T); b++) if (avail.count({a, b})) want.insert({a, b});
  if (spots.empty()) {   // the tiles with the most metres steeper than 15 %
    std::vector<std::pair<double, std::pair<int, int>>> by; for (auto& k : avail) { read(k.first, k.second, 0); const auto* l = city.edgesIn.find(tileKeyStr(k.first, k.second)); double m = 0; if (l) for (const PackedEdge& e : *l) if (!e.foot && !e.bridge && !e.tunnel && e.heights) for (size_t i = 1; i < e.heights->size(); i++) { const double d = std::hypot(e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1]); if (d > 1 && std::fabs((*e.heights)[i] - (*e.heights)[i - 1]) / d > .15) m += d; } by.push_back({m, k}); }
    std::sort(by.rbegin(), by.rend()); const size_t n = std::getenv("ALL") ? by.size() : std::min<size_t>(by.size(), std::getenv("N") ? std::atoi(std::getenv("N")) : 30); if (const char* ev = std::getenv("EVERY")) { const size_t k = std::atoi(ev); size_t i = 0; for (auto& q : avail) if (i++ % k == k / 2) want.insert(q); } else   // (a fair sample: every k-th tile by its place, so that the same are asked before and after a change of the heights)
      for (size_t i = 0; i < n; i++) want.insert(by[i].second); }
  enum { S_BASE, S_ROAD, S_MARK, S_HIDE, S_HIDEMARK, S_CORR, S_KERB, S_HIDECORR, S_TWO, S_PROF, S_ACROSS, S_CAR, S_DRIVE, S_BUMP, S_STALL, S_RIDE, S_JOINT, NS };
  Stat S[] = {{"base ground over heightAt (0 meant)", .04, -.04}, {"road over heightAt (.09 meant)", .13, .05}, {"markings over the road (.066 meant)", .11, .02}, {"BASE OVER THE ROAD: hides wheels and feet", 0, -1e9}, {"base over the road by more than its pull hides (.2)", .2, -1e9}, {"corridor over heightAt (.17 meant)", .21, .13},
    {"pavement over the road at the kerb (.1 meant)", .2, .02}, {"base over the pavement", 0, -1e9}, {"two roads drawn at one place: apart", .08, -1e9}, {"heightAt over the street's profile, centre", .15, -.15}, {"rise across the road, edge to edge", .3, -.3}, {"moving car (standing still): worst wheel over the ground", .05, -.05}, {"car driven at 40 km/h: worst wheel over the ground", .08, -.08}, {"car driven at 40 km/h: lowest point of the body's ends", 9, .03}, {"kerb car: worst wheel over the ground", .05, -.05}, {"rider's ground: rise in 0.25 m beyond the grade", .15, -.15}, {"joint of two streets: profiles apart", .15, -.15}};
  const carkit::CarLayout L = carkit::plainLayout(2.7, 1.55); std::map<std::string, double> steep; std::map<long, std::array<double, 4>> node; std::set<double> seen;
  std::map<std::string, conform::Counts> kinds; size_t nBefore = 0, nAfter = 0; double tMs = 0, tMost = 0; ride::CityFreeWorld fw([&](double x, double z) { return city.terrain->heightAt(x, z); }); std::set<std::pair<int, int>> fwIn;
  for (auto& k : want) {
    read(k.first, k.second, 2); for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (avail.count({k.first + a, k.second + b}) && fwIn.insert({k.first + a, k.second + b}).second) if (const TileData* td = cd.tileAt(tileKeyStr(k.first + a, k.second + b))) fw.add(ride::makeFreeTile(*td)); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(k.first, k.second), F, &err); { const auto t0 = std::chrono::steady_clock::now(); if (std::getenv("DBG")) for (const TileMesh& m : tb.meshes) if (conform::lies(m)) { MeshBuilder b = m.b; const auto n = conform::mesh(b, city, conform::nearOf(m)); auto& v = kinds[m.name.substr(0, m.name.find(':')) + "|" + m.mat]; v.before += n.before; v.after += n.after; } const conform::Counts q = conform::tile(tb, city); nBefore += q.before; nAfter += q.after; const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); tMs += ms; tMost = std::max(tMost, ms); } Tris look[NCLS]; for (const TileMesh& m : tb.meshes) if (const int c = clsOf(m); c >= 0) look[c].add(m.b, LIFT[c]);
    const auto H = [&](double x, double z) { return city.terrain->heightAt(x, z); }; const auto here = [&](double x, double z) { if ((int)std::floor(x / T) != k.first || (int)std::floor(z / T) != k.second) return false; if (spots.empty()) return true; for (auto& s : spots) if (std::hypot(x - s.x, z - s.z) < s.r) return true; return false; };
    for (const PackedEdge* ep : tb.aroundEdges) { const PackedEdge& e = *ep; if (e.foot || e.bridge || e.tunnel || e.ramp || e.cut || !e.heights || city.raisedIds.has(e.id)) continue; const std::string nm = (e.name ? *e.name : e.kind); const auto pts = pts2(e.points); std::vector<ProfPt> pp; for (auto& q : pts) pp.push_back({q.x, q.z}); double len = 0; for (size_t i = 1; i < pts.size(); i++) len += std::hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z); if (len < 1) continue;
      const auto prof = [&](double s) { return profileAt(pp, &*e.heights, std::clamp(s, 0.0, len)).y; }; 
      if (len > 14 && e.width > 4) { carkit::Pose last; bool has = false; const double V = 11, DT = 1. / 60; for (double s = 3; s < len - 3; s += V * DT) { const LinePoint m = alongLine(pts, s); const double x = m.x + m.uz * e.width / 4, z = m.z - m.ux * e.width / 4; const double slope = (prof(s + 1.5) - prof(s - 1.5)) / 3, yaw = std::atan2(m.ux, m.uz); if (!here(x, z)) { has = false; continue; }
          carkit::GroundPose g = carkit::carOnGround(L, x, z, yaw, 4.5, prof(s), slope, H); if (!has) last = g; else if (std::getenv("OLD_LAG")) { const double k = 1 - std::exp(-DT / .12); last.x = g.x; last.z = g.z; last.yaw = yaw; last.y += (g.y - last.y) * k; last.pitch += (g.pitch - last.pitch) * k; last.roll += (g.roll - last.roll) * k; } else carkit::easePose(last, g, DT, V * DT); has = true;
          double most = 0; for (double w : carkit::wheelsOff(L, last, H)) if (std::fabs(w) > std::fabs(most)) most = w; S[S_DRIVE].add(most, std::fabs(slope), x, z, nm); double low = 9; for (double a : {2.25, -2.25}) low = std::min(low, last.y + .2 - std::tan(last.pitch) * a - H(x + std::sin(yaw) * a, z + std::cos(yaw) * a)); S[S_BUMP].add(low, std::fabs(slope), x, z, nm); } }
      { double y = prof(0) + .1, was = NAN; for (double s = 0; s <= len; s += .25) { const LinePoint m = alongLine(pts, s); if (!here(m.x, m.z)) { was = NAN; y = prof(s) + .1; continue; } const ride::FreeGround g = fw.ground(m.x, m.z, y); const double yy = g.ok ? g.y : NAN, gr = std::fabs(prof(s + 1) - prof(s - 1)) / 2; if (std::isfinite(was)) S[S_RIDE].add(std::isfinite(yy) ? (yy - was) - (prof(s) - prof(s - .25)) : 9, gr, m.x, m.z, nm); was = yy; if (std::isfinite(yy)) y = yy; } }
      if (seen.insert(e.id).second) for (int w = 0; w < 2; w++) { const auto& q = w ? pts.back() : pts[0]; const double y = w ? e.heights->back() : (*e.heights)[0]; if (!here(q.x, q.z)) continue; auto [it, fresh] = node.try_emplace((long)(w ? e.b : e.a), std::array<double, 4>{y, q.x, q.z, 0}); if (!fresh && std::hypot(it->second[1] - q.x, it->second[2] - q.z) < 1) S[S_JOINT].add(y - it->second[0], 0, q.x, q.z, nm); }
      for (double s = 0; s <= len; s += 2) {
        const LinePoint m = alongLine(pts, s); const double h = H(m.x, m.z), p = prof(s);
        if (!here(m.x, m.z)) continue; const double g = std::fabs(prof(s + 2) - prof(s - 2)) / std::max(.5, std::min(len, s + 2) - std::max(0.0, s - 2)); steep[nm] = std::max(steep[nm], len > 8 ? g : 0); S[S_PROF].add(h - p, g, m.x, m.z, nm);
        const auto side = [&](double o) { return std::pair<double, double>{m.x - m.uz * o, m.z + m.ux * o}; }; { const auto a = side(-e.width * .45), b = side(e.width * .45); S[S_ACROSS].add(H(b.first, b.second) - H(a.first, a.second), g, m.x, m.z, nm); }
        for (double o : {-.9, -.45, 0., .45, .9}) { const auto q = side(o * e.width / 2); if (!here(q.first, q.second)) continue; const double hh = H(q.first, q.second), b = look[BASE].y(q.first, q.second, hh); double low = NAN; const double r = look[ROAD].y(q.first, q.second, hh, &low), mk = look[MARK].y(q.first, q.second, hh); S[S_BASE].add(b - hh, g, q.first, q.second, nm); S[S_ROAD].add(r - hh, g, q.first, q.second, nm); S[S_MARK].add(mk - r, g, q.first, q.second, nm); S[S_HIDE].add(b - r, g, q.first, q.second, nm); S[S_HIDEMARK].add(b - r, g, q.first, q.second, nm); if (r - low > 1e-3) S[S_TWO].add(r - low, g, q.first, q.second, nm); }
        if (e.walk > 0) for (double sd : {-1., 1.}) { const auto q = side(sd * (e.width + e.walk) / 2), i = side(sd * (e.width / 2 - .05)), o = side(sd * (e.width / 2 + .3)); if (!here(q.first, q.second)) continue; const double hh = H(q.first, q.second), cy = look[CORR].y(q.first, q.second, hh); S[S_CORR].add(cy - hh, g, q.first, q.second, nm); S[S_HIDECORR].add(look[BASE].y(q.first, q.second, hh) - cy, g, q.first, q.second, nm);
          if (s > 12 && s < len - 12) S[S_KERB].add(look[CORR].y(o.first, o.second, hh) - look[ROAD].y(i.first, i.second, hh), g, o.first, o.second, nm); }
        if (s > 5 && s < len - 5) for (double d : {-1., 1.}) { if (d < 0 && e.oneway) continue; const auto q = side(-d * e.width / 4); const double slope = (prof(s + d * 1.5) - prof(s - d * 1.5)) / 3, yaw = std::atan2(m.ux * d, m.uz * d);
          const carkit::GroundPose c = carkit::carOnGround(L, q.first, q.second, yaw, 4.5, prof(s), slope, H); double most = 0; const auto off = carkit::wheelsOff(L, c, H); for (double w : off) { if (std::fabs(w) > std::fabs(most)) most = w; } S[S_CAR].add(most, g, q.first, q.second, nm); }
      }
    }
    for (const Stall& st : stallsIn(city, tileKeyStr(k.first, k.second))) { if (!st.occupied || !here(st.x, st.z)) continue; const carkit::GroundPose c = carkit::carInStall(L, st, H); double most = 0; for (double w : carkit::wheelsOff(L, c, H)) if (std::fabs(w) > std::fabs(most)) most = w; S[S_STALL].add(most, st.grade ? std::fabs(*st.grade) : 0, st.x, st.z, "stall"); }
  }
  for (auto& q : kinds) std::printf("  %-50s %zu -> %zu\n", q.first.c_str(), q.second.before, q.second.after); std::printf("ground triangles %zu -> %zu, %.0f ms a tile, most %.0f\n", nBefore, nAfter, tMs / want.size(), tMost); std::printf("%zu tiles\n%-50s %28s %28s %28s %28s\n", want.size(), "metres: 5 %, middle, 95 %, 99.5 % (share over)", "< 5 %", "5-12 %", "12-20 %", "> 20 %");
  for (Stat& s : S) { std::printf("%-50s", s.what.c_str()); for (int b = 0; b < 4; b++) { auto& v = s.v[b]; if (v.empty()) { std::printf(" %28s", "-"); continue; } std::sort(v.begin(), v.end()); auto q = [&](double p) { return v[(size_t)(p * (v.size() - 1))]; }; std::printf(" %5.2f %5.2f %5.2f %5.2f %4.1f%%", q(.05), q(.5), q(.95), q(.995), 100. * s.over[b] / v.size()); } std::printf("\n"); }
  if (!std::getenv("QUIET")) for (Stat& s : S) { std::sort(s.worst.begin(), s.worst.end(), [](const Worst& a, const Worst& b) { return std::fabs(a.v) > std::fabs(b.v); }); std::printf("\n%s: %zu places over %.2f\n", s.what.c_str(), s.worst.size(), s.limit); for (size_t i = 0; i < std::min<size_t>(s.worst.size(), 8); i++) { const Worst& w = s.worst[i]; std::printf("  %6.2f  grade %2.0f %%  %.5f,%.5f  %s\n", w.v, w.grade * 100, lat0 + w.z / KZ, lon0 + w.x / KX, w.name.c_str()); } }
  std::vector<std::pair<double, std::string>> st; for (auto& q : steep) st.push_back({q.second, q.first}); std::sort(st.rbegin(), st.rend()); std::printf("\nsteepest:"); for (size_t i = 0; i < std::min<size_t>(st.size(), 14); i++) std::printf(" %s %.0f%%,", st[i].second.c_str(), st[i].first * 100); std::printf("\n");
}
