// trace_grid_test — geo/trace_grid.hpp on the real cities, headless: rides 5 km at 30 km/h and checks the windows the light is traced through.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests -Iruntime/godot/src runtime/tests/trace_grid_test.cpp -lz -o runtime/build/trace_grid_test
//   runtime/build/trace_grid_test paris-centre | san-francisco      (ENGINE_REPO=<checkout with the city data>; PNG=<file>: the top-down picture)
// Tiles are built on a worker as the game does (ground, roads, buildings, bridge decks, furniture; trees from the plantings), the ride runs on a virtual clock.
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <set>
#include <thread>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "trace_grid.hpp"
#include "trace_grid_png.hpp"
using namespace geo;
using namespace geo::trace;
using Clock = std::chrono::steady_clock;
static double msSince(Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); }
static double cpuMs() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }   // (this thread's own time: a busy machine does not count)
static int failed = 0;
#define CHECK(ok, ...) do { if (!(ok)) { failed++; std::printf("FAIL  "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct World {
  std::string root; CityData cd; TilePrep prep; std::unique_ptr<City> city; BuildingsEnv env; std::set<std::pair<int, int>> in, avail; double buildMs = 0; int nBuilt = 0;
  std::map<std::pair<int, int>, Patch> done;
  void open(const std::string& r, const std::string& name) {
    root = r; prep.install(cd, root, name); cd.setup(root, name);
    for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
    loadHandLooks(*profile::load(root, "paris-centre")); if (cd.index["origin"].type == Json::Obj) setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n});
    city = std::make_unique<City>(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); env.city = &cd;
  }
  void read(int tx, int tz) {
    std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z});
    for (auto& lt : cd.readSome(need)) if (lt.present) { city->ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); }
  }
  struct Ground { int pri, kind, tx, tz; MeshBuilder b; }; std::vector<Ground>* keep = nullptr;   // (the seam test's own look at the meshes)
  Patch build(int tx, int tz) {
    read(tx, tz); const auto t0 = Clock::now(); const std::string key = tileKeyStr(tx, tz); const double T = cd.TILE;
    FurnitureOut F; std::string err; TileBuild tb = buildTileFull(*city, key, F, &err); std::map<std::string, MeshBuilder> by;
    { TileBuildGuard g; buildingsStep(env, key, by, {}, [](const BuildingCall&, const std::exception&) {}); }
    buildMs += msSince(t0); nBuilt++;
    TileRaster r(tx * T, tz * T, (tx + 1) * T, (tz + 1) * T, [&](double x, double z) { return city->terrain->heightAt(x, z); });
    if (const char* pt = std::getenv("PARTS")) { double px, pz; std::sscanf(pt, "%lf,%lf", &px, &pz);   // PARTS=x,z: every triangle over that point
      for (const TileMesh& m : tb.meshes) for (size_t i = 0; i + 2 < m.b.indices.size(); i += 3) { const double *A = &m.b.positions[m.b.indices[i] * 3], *B = &m.b.positions[m.b.indices[i + 1] * 3], *C = &m.b.positions[m.b.indices[i + 2] * 3];
        const double d = (B[0] - A[0]) * (C[2] - A[2]) - (B[2] - A[2]) * (C[0] - A[0]); if (std::abs(d) < 1e-9) continue; const double u = ((px - A[0]) * (C[2] - A[2]) - (pz - A[2]) * (C[0] - A[0])) / d, v = ((B[0] - A[0]) * (pz - A[2]) - (B[2] - A[2]) * (px - A[0])) / d; if (u < 0 || v < 0 || u + v > 1) continue;
        std::printf("  part %-46s cls %d y %.2f %s\n", (m.name + "|" + m.mat).c_str(), (int)partInfo(m.name, m.mat).cls, A[1] + u * (B[1] - A[1]) + v * (C[1] - A[1]), d < 0 ? "up" : "down"); } }
    for (const TileMesh& m : tb.meshes) r.add(partInfo(m.name, m.mat), m.b.positions.data(), m.b.positions.size() / 3, m.b.colors.data(), m.b.indices.data(), m.b.indices.size());
    if (std::getenv("WIND")) { std::map<std::string, std::array<double, 7>> t; const auto one = [&](const std::string& n, const MeshBuilder& b) { auto& a = t[n]; for (size_t i = 0; i + 2 < b.indices.size(); i += 3) { const double *A = &b.positions[b.indices[i] * 3], *B_ = &b.positions[b.indices[i + 1] * 3], *C = &b.positions[b.indices[i + 2] * 3]; const double ny = (B_[2] - A[2]) * (C[0] - A[0]) - (B_[0] - A[0]) * (C[2] - A[2]), v = b.normals[b.indices[i] * 3 + 1]; if (std::abs(v) > 0.5 && std::abs(ny) > 1e-4) { a[0]++; a[1] += (ny > 0) == (v > 0); a[2] += v > 0; } } for (size_t i = 0; i + 3 < b.colors.size(); i += 4) { for (int k = 0; k < 3; k++) a[3 + k] += b.colors[i + k]; a[6]++; } };
      for (const TileMesh& m : tb.meshes) one(m.name.substr(0, m.name.find(':')) + "|" + m.mat, m.b); for (auto& kv : by) one("b", kv.second); for (auto& kv : t) std::printf("  %-50s n %.0f agree %.2f up %.2f col %.2f %.2f %.2f\n", kv.first.c_str(), kv.second[0], kv.second[1] / kv.second[0], kv.second[2] / kv.second[0], kv.second[3] / kv.second[6], kv.second[4] / kv.second[6], kv.second[5] / kv.second[6]); }
    for (auto& kv : by) r.add(wallInfo(kv.first), kv.second.positions.data(), kv.second.positions.size() / 3, kv.second.colors.data(), kv.second.indices.data(), kv.second.indices.size());
    if (keep) { for (TileMesh& m : tb.meshes) { const Info i = partInfo(m.name, m.mat); if (i.cls == GROUND) keep->push_back({i.pri, i.kind, tx, tz, std::move(m.b)}); } }
    if (const TileData* td = cd.tileAt(key)) for (size_t i = 0; i + 2 < td->plantings.size(); i += PLANT) { const double x = td->plantings[i], z = td->plantings[i + 1], h = td->plantings[i + 2], y = city->terrain->heightAt(x, z); r.crown(x, z, y + h * 0.3, y + h, h * 0.28, 10, rgb565(0.25f, 0.36f, 0.18f)); }
    return r.finish();
  }
  static constexpr size_t PLANT = 5;
};

/** the window against one filled from nothing at the same place, from the same patches in another order, by its own addressing; and the mips against a plain maximum */
static long compare(const TraceGrid& g, const std::map<std::pair<int, int>, Patch>& patches, const std::shared_ptr<const FarField>& far, double x, double z) {
  TraceGrid f; f.setFar(far); for (auto it = patches.rbegin(); it != patches.rend(); ++it) f.put(tileKeyStr(it->first.first, it->first.second), it->second);
  while (f.update(x + 5, z - 5, 5), !f.idle()) {}
  long bad = 0, n = 0; trace::Block b;
  for (int w = 0; w < 2; w++) {
    const GridWindow &A = w ? g.coarse : g.fine, &F = w ? f.coarse : f.fine;
    for (int j = A.valid.z0; j < A.valid.z1; j++) for (int i = A.valid.x0; i < A.valid.x1; i++) { if (!F.valid.has(i, j)) continue; const size_t k = (size_t)(j & (N - 1)) * N + (size_t)(i & (N - 1)); n++; bad += std::memcmp(&A.H[k * 4], &F.H[k * 4], 8) || std::memcmp(&A.V[k * 4], &F.V[k * 4], 4) || std::memcmp(&A.C[k * 2], &F.C[k * 2], 4); }
    for (int bz = A.valid.z0 / B; bz < A.valid.z1 / B; bz += 7) for (int bx = A.valid.x0 / B; bx < A.valid.x1 / B; bx += 5) { A.make(bkey(bx, bz), *far, b); for (int q = 0; q < BB; q++) bad += b.h[0][q] != A.H[((size_t)((bz * B + q / B) & (N - 1)) * N + (size_t)((bx * B + q % B) & (N - 1))) * 4]; }
    std::vector<uint16_t> top((size_t)N * N); for (size_t k = 0; k < top.size(); k++) { const int cr = A.V[k * 4 + 1] ? A.H[k * 4] + A.V[k * 4 + 1] * 16 : 0; top[k] = (uint16_t)std::min(65535, std::max({(int)A.H[k * 4], (int)A.H[k * 4 + 1], (int)A.H[k * 4 + 2], cr})); }
    for (int l = 0; l < 10; l++) { const int W = 512 >> l, d = 2 << l; std::vector<uint16_t> m((size_t)W * W, 0); for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { uint16_t& q = m[(size_t)(j / d) * W + (size_t)(i / d)]; q = std::max(q, top[(size_t)j * N + (size_t)i]); } bad += m != A.mip[(size_t)l]; }
  }
  CHECK(n > 1500000, "compare: only %ld cells", n); return bad;
}

int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "paris-centre", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine"; const bool paris = name.rfind("paris", 0) == 0;
  const auto tAll = Clock::now(); World w; w.open(root, name); const double T = w.cd.TILE;
  auto far = std::make_shared<FarField>(); { const PackedTerrain* p = w.cd.terrain->coarse(); far->x0 = p->x0; far->z0 = p->z0; far->step = p->step; far->cols = (long)p->cols; far->rows = (long)p->rows; far->posts(p->heights.data(), w.cd.terrain->coarseShared()); std::string b; if (datafs::read(root + "/public/cities/" + name + "/v3/farmass.bin", b)) far->massing(b); }
  CHECK(far->nRoofs > 10000, "far roofs %zu", far->nRoofs);
  TraceGrid g; g.setFar(far);
  // the way: 2.4 km out, across, back: 5 km with a U-turn (over the Seine and back in Paris; up and down the hills in San Francisco)
  const double ax = paris ? -1500 : -1900, az = paris ? 700 : -300, bx = paris ? 700 : 300, bz = paris ? -260 : 100; const double L = std::hypot(bx - ax, bz - az), ux = (bx - ax) / L, uz = (bz - az) / L, side = 200, V = 30 / 3.6, DT = 1.0 / 60;
  const double total = std::getenv("KM") ? std::atof(std::getenv("KM")) * 1000 : 5000;
  const auto where = [&](double s, double& x, double& z) { if (s < L) { x = ax + ux * s; z = az + uz * s; } else if (s < L + side) { x = bx - uz * (s - L); z = bz + ux * (s - L); } else { const double r = s - L - side; x = bx - uz * side - ux * r; z = bz + ux * side - uz * r; } };
  std::map<std::pair<int, int>, Patch> live, kept;   // kept: a tile ridden past again is not built twice (time)
  std::deque<std::pair<double, std::pair<int, int>>> onWay; double busy = 0, raster = 0, maxRaster = 0; size_t bytes = 0, maxStore = 0; std::set<std::pair<int, int>> asked;
  const int R = 2; long holes = 0, thin = 0, frames = 0; std::vector<double> ms; double nextCheck = 600; int compared = 0; double tCompare = 0; bool turned = false; size_t maxDirty = 0;
  double sx, sz; where(0, sx, sz); const auto lacking = [&](double x, double z, std::pair<int, int>& k) { const int tx = (int)std::floor(x / T), tz = (int)std::floor(z / T); double best = 1e9; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const std::pair<int, int> q{tx + i, tz + j}; if (!w.avail.count(q) || asked.count(q)) continue; const double qx = std::max({q.first * T - x, x - (q.first + 1) * T, 0.0}), qz = std::max({q.second * T - z, z - (q.second + 1) * T, 0.0}), d = std::hypot(qx, qz); if (d < 300 && d < best) { best = d; k = q; } } return best < 1e9; };
  const auto build = [&](std::pair<int, int> k) { const auto t0 = Clock::now(); if (const auto it = kept.find(k); it != kept.end()) { asked.insert(k); live[k] = it->second; return 0.3; } Patch p = w.build(k.first, k.second); kept[k] = p; raster += p.rasterMs; maxRaster = std::max(maxRaster, p.rasterMs); bytes += p.bytes; asked.insert(k); live[k] = std::move(p); return msSince(t0) / 1000; };
  std::pair<int, int> k; while (lacking(sx, sz, k)) { build(k); g.put(tileKeyStr(k.first, k.second), live[k]); } const auto tl = Clock::now(); int startFrames = 0; while (g.update(sx, sz), !g.idle()) startFrames++; const double tStart = msSince(tl); g.stats.maxMs = g.stats.sumMs = 0; g.stats.frames = g.stats.blocks = 0; g.stats.over2 = 0;
  for (double s = 0; s < total; s += V * DT) {
    const double t = s / V; double x, z; where(s, x, z);
    while (!onWay.empty() && onWay.front().first <= t) { const auto q = onWay.front().second; g.put(tileKeyStr(q.first, q.second), live[q]); onWay.pop_front(); maxStore = std::max(maxStore, g.stats.storeBytes.load()); }
    if (busy <= t && lacking(x, z, k)) { busy = t + build(k); onWay.push_back({busy, k}); }
    if (frames % 600 == 0) { const int tx = (int)std::floor(x / T), tz = (int)std::floor(z / T); g.forgetTiles(tx, tz, 4); for (auto it = live.begin(); it != live.end();) if (std::max(std::abs(it->first.first - tx), std::abs(it->first.second - tz)) > 4) { asked.erase(it->first); it = live.erase(it); } else ++it; }
    const double c0 = cpuMs(); g.update(x, z); ms.push_back(cpuMs() - c0); frames++; size_t d = 0; for (const GridWindow* W : {&g.fine, &g.coarse}) for (const Rect& r : W->dirty) d += (size_t)(r.x1 - r.x0) * (r.z1 - r.z0); maxDirty = std::max(maxDirty, d);
    if (frames % 40 == 0) {   // round the rider: loaded, built, with a ground
      for (int a = 0; a < 720; a++) { const double an = a * 0.0087266 * 1, r = 4 + 196 * std::fmod(a * 0.61803, 1.0); const TraceGrid::Cell c = g.at(x + std::sin(an * 1) * r, z + std::cos(an) * r); if (!c.fine || c.kind == UNBUILT || c.ground < -250) holes++; if (std::abs(c.ground - far->ground(x + std::sin(an) * r, z + std::cos(an) * r)) > 25) thin++; }
      const Rect& v = g.fine.valid; if ((v.x1 - v.x0) < N - 2 * B || (v.z1 - v.z0) < N - 2 * B) holes++;
    }
    const bool uturn = !turned && s > L + side + 40;
    if (s > nextCheck || uturn) { if (uturn) turned = true; else nextCheck += 1100; const auto t0 = Clock::now(); for (auto& q : onWay) g.put(tileKeyStr(q.second.first, q.second.second), live[q.second]); onWay.clear(); TraceGrid::Stats& st = g.stats; const double sm = st.sumMs, mx = st.maxMs; const long fr = st.frames, bl = st.blocks, o2 = st.over2; while (g.update(x, z), !g.idle()) {} st.sumMs = sm; st.maxMs = mx; st.frames = fr; st.blocks = bl; st.over2 = o2;
      const long bad = compare(g, live, far, x, z); CHECK(bad == 0, "%ld cells differ from a fresh window at %.0f m", bad, s); compared++; tCompare += msSince(t0); }
  }
  double x, z; where(total, x, z); std::sort(ms.begin(), ms.end());
  CHECK(holes == 0, "%ld holes round the rider", holes); CHECK(thin * 1000 < frames / 40 * 720, "%ld grounds 25 m off the terrain", thin); CHECK(compared >= 4 || total < 5000, "compared %d", compared);
  double avg = 0; for (double v : ms) avg += v / ms.size(); CHECK(avg < 0.5, "main thread %.3f ms a frame", avg); CHECK(ms[(size_t)(ms.size() * 0.9995)] < 2, "main thread p99.95 %.2f ms", ms[(size_t)(ms.size() * 0.9995)]);

  // seams. The drawn ground itself breaks at some tile borders (a coarse chord beside a fine one, in yards): the grid must follow what is drawn, no more. So: along the borders
  // of the tiles in the window, the grid against the meshes looked up point by point (another way of finding the height); and along the ways, which one tile draws whole, no break
  { std::vector<double> way, off; std::vector<World::Ground> gr; w.keep = &gr; const int tx = (int)std::floor(x / T), tz = (int)std::floor(z / T); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (live.count({tx + i, tz + j})) g.put(tileKeyStr(tx + i, tz + j), live[{tx + i, tz + j}] = w.build(tx + i, tz + j)); while (g.update(x, z), !g.idle()) {} w.keep = nullptr;
    struct Tri { const World::Ground* g; double p[9]; }; std::map<std::pair<int, int>, std::vector<Tri>> at;   // by 4 m squares
    for (const World::Ground& m : gr) for (size_t i = 0; i + 2 < m.b.indices.size(); i += 3) { Tri t; t.g = &m; for (int q = 0; q < 3; q++) for (int c = 0; c < 3; c++) t.p[q * 3 + c] = m.b.positions[m.b.indices[i + (size_t)q] * 3 + (size_t)c]; for (int cz = (int)std::floor(std::min({t.p[2], t.p[5], t.p[8]}) / 4); cz <= (int)std::floor(std::max({t.p[2], t.p[5], t.p[8]}) / 4); cz++) for (int cx = (int)std::floor(std::min({t.p[0], t.p[3], t.p[6]}) / 4); cx <= (int)std::floor(std::max({t.p[0], t.p[3], t.p[6]}) / 4); cx++) at[{cx, cz}].push_back(t); }
    const auto drawn = [&](double X, double Z, int& pri) { std::vector<std::pair<double, int>> h; const auto it = at.find({(int)std::floor(X / 4), (int)std::floor(Z / 4)}); if (it != at.end()) for (const Tri& t : it->second) { if (t.g->pri == 0 && (std::floor(X / T) != t.g->tx || std::floor(Z / T) != t.g->tz)) continue; const double* p = t.p; const double d = (p[5] - p[8]) * (p[0] - p[6]) + (p[6] - p[3]) * (p[2] - p[8]); if (std::abs(d) < 1e-9) continue; const double u = ((p[5] - p[8]) * (X - p[6]) + (p[6] - p[3]) * (Z - p[8])) / d, v = ((p[8] - p[2]) * (X - p[6]) + (p[0] - p[6]) * (Z - p[8])) / d; if (u >= 0 && v >= 0 && u + v <= 1) h.push_back({u * p[1] + v * p[4] + (1 - u - v) * p[7], t.g->pri}); }
      if (h.empty()) return -1e9; double hi = -1e9; for (auto& q : h) hi = std::max(hi, q.first); std::pair<int, double> best{-1, 0}; for (auto& q : h) if (hi - q.first < PAINT) best = std::max(best, {q.second, q.first}); pri = best.first; return best.second; };
    for (int a = 0; a < 2; a++) for (int line = 0; line <= 1; line++) for (double q = 0.25; q < T; q += 0.5) {
      double h[4]; int pr[4] = {-1, -1, -1, -1}; TraceGrid::Cell c[4]; bool ok = true; for (int i = 0; i < 4; i++) { const double e = line * T + (i - 1.5) * FINE, X = tx * T + (a ? q : e), Z = tz * T + (a ? e : q); c[i] = g.at(X, Z); h[i] = drawn(X, Z, pr[i]); ok &= c[i].fine && h[i] > -1e8 && c[i].deckTop < -1e8 && c[i].solid < -1e8; if (ok) { off.push_back(std::abs(c[i].ground - h[i])); } }
      if (ok && c[0].kind == ROAD && c[1].kind == ROAD && c[2].kind == ROAD && c[3].kind == ROAD) way.push_back(std::abs((c[1].ground * 1.5 - c[0].ground * 0.5) - (c[2].ground * 1.5 - c[3].ground * 0.5))); }
    std::sort(way.begin(), way.end()); std::sort(off.begin(), off.end()); CHECK(way.size() > 60 && off.size() > 1500, "seams: %zu way cells, %zu cells", way.size(), off.size());
    if (!way.empty() && !off.empty()) { const double p99 = off[(size_t)(off.size() * 0.99)], wp = way[(size_t)(way.size() * 0.95)]; CHECK(p99 < 0.02, "borders: the grid is %.3f m off the drawn ground (p99)", p99); CHECK(wp < 0.05, "ways break by %.3f m at tile borders", wp);
      std::printf("tile borders: grid against the drawn ground, %zu cells: median %.3f m, p99 %.3f, worst %.3f; carriageways across them, %zu places: median break %.3f m, p95 %.3f, worst %.3f\n", off.size(), off[off.size() / 2], p99, off.back(), way.size(), way[way.size() / 2], wp, way.back()); } }

  if (const char* pr = std::getenv("PROBE")) {   // PROBE=x,z: what stands there, a letter a 1 m cell: . ground or water, a figure (then a letter) the height of a deck's underside, ~ a deck as mist, s solid from the ground up, b both; then the solid ones' heights
    double px, pz; std::sscanf(pr, "%lf,%lf", &px, &pz); while (lacking(px, pz, k)) { build(k); g.put(tileKeyStr(k.first, k.second), live[k]); } while (g.update(px, pz), !g.idle()) {}
    int said = 0; for (int j = 30; j >= -30; j--) { for (int i = -60; i < 60; i++) { const TraceGrid::Cell c = g.at(px + i, pz + j); const bool s = c.solid > c.ground + 2, dk = c.deckTop > c.ground + 2; std::putchar(s && dk ? 'b' : s ? 's' : dk ? (c.deckCover > 7 ? "0123456789abcdefghijklmnopqrstuvwxyz"[std::max(0, std::min(35, (int)c.deckUnder))] : '~') : '.'); } std::putchar('\n'); }
    for (int j = 30; j >= -30 && said < 24; j--) for (int i = -60; i < 60 && said < 24; i++) { const TraceGrid::Cell c = g.at(px + i, pz + j); if (c.solid > c.ground + 2) { said++; std::printf("%d,%d ground %.1f solid %.1f deck %.1f..%.1f\n", i, j, c.ground, c.solid, c.deckUnder, c.deckTop); } } return 0; }
  // over and under a bridge: real ones, with a way crossing beneath
  x = paris ? -2255 : -352; z = paris ? 333 : -2594;   // the pont de l'Alma over the quay's expressway; the Central Freeway over Folsom Street
  { while (lacking(x, z, k)) { build(k); g.put(tileKeyStr(k.first, k.second), live[k]); } while (g.update(x, z), !g.idle()) {}
    int n = 0, good = 0; struct Br { double x, z; }; std::vector<Br> br; std::vector<const PackedEdge*> up, dn;
    for (auto& kv : live) { const auto* es = w.city->edgesIn.find(tileKeyStr(kv.first.first, kv.first.second)); if (es) for (const PackedEdge& e : *es) (e.bridge ? up : dn).push_back(&e); }
    for (const PackedEdge* u : up) for (const PackedEdge* e : dn) { if (e->tunnel || e->surface.empty()) continue; for (size_t i = 0; i + 3 < u->points.size(); i += 2) for (size_t j = 0; j + 3 < e->points.size(); j += 2) { const double *p = &u->points[i], *q = &e->points[j], rx = p[2] - p[0], rz = p[3] - p[1], sx2 = q[2] - q[0], sz2 = q[3] - q[1], den = rx * sz2 - rz * sx2; if (std::abs(den) < 1e-6) continue; const double a = ((q[0] - p[0]) * sz2 - (q[1] - p[1]) * sx2) / den, b = ((q[0] - p[0]) * rz - (q[1] - p[1]) * rx) / den; if (a > 0.02 && a < 0.98 && b > 0.02 && b < 0.98) br.push_back({p[0] + rx * a, p[1] + rz * a}); } }
    for (const Br& q : br) { const TraceGrid::Cell c = g.at(q.x, q.z); if (!c.fine) continue; n++; const double lo = c.ground, hi = c.deckTop; const bool ok = hi > lo + 2 && std::abs(g.ground(q.x, q.z, hi + 0.1) - hi) < 0.3 && std::abs(g.ground(q.x, q.z, lo + 0.1) - lo) < 0.3 && g.solid(q.x, q.z, lo + 0.6, std::min(lo + 1.8, c.deckUnder - 0.05)) == 0 && g.solid(q.x, q.z, hi + 0.6, hi + 1.8) == 0 && g.solid(q.x, q.z, c.deckUnder + 0.1, hi - 0.05) > 0; good += ok;
      if (!ok && std::getenv("LOG")) std::printf("  bridge %.0f,%.0f ground %.2f solid %.2f deck %.2f..%.2f\n", q.x, q.z, lo, c.solid, c.deckUnder, hi); }
    std::printf("(%zu bridge ways, %zu others) ", up.size(), dn.size()); std::printf("bridges with a way beneath: %d of %d right\n", good, n); CHECK(n > 0 && good * 10 >= n * 7, "bridges: %d of %d", good, n); }
  if (const char* e = std::getenv("AT")) { std::sscanf(e, "%lf,%lf", &x, &z); while (lacking(x, z, k)) { build(k); g.put(tileKeyStr(k.first, k.second), live[k]); } while (g.update(x, z), !g.idle()) {} }
  if (const char* e = std::getenv("PNG")) picture(g, e, x, z);
  std::printf("%s: %.1f km, %d tiles; worker a tile: build %.0f ms, raster %.0f (max %.0f), %.0f KB kept; compose %.1f ms a patch, most kept %.1f MB\n", name.c_str(), total / 1000, w.nBuilt, w.buildMs / w.nBuilt, raster / w.nBuilt, maxRaster, bytes / 1024.0 / w.nBuilt, g.stats.composeMs / g.stats.patches, maxStore / 1e6);
  std::printf("main thread: %.4f ms a frame, p99 %.2f, worst %.2f of its own time (wall: worst %.2f, %ld frames of %ld over 2 ms), %.2f blocks a frame, most %zu KB to upload in one; first fill %.0f ms in %d frames; windows %.1f MB\n", avg, ms[(size_t)(ms.size() * 0.99)], ms.back(), g.stats.maxMs, g.stats.over2, frames, (double)g.stats.blocks / frames, maxDirty * 16 / 1024, tStart, startFrames, g.memory() / 1e6);
  std::printf("%s in %.1f s (%.1f comparing)\n", failed ? "FAIL" : "ok, 0 failed,", msSince(tAll) / 1000, tCompare / 1000);
  return failed ? 1 : 0;
}
