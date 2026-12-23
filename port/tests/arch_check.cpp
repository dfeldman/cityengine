// arch_check CITY [lat,lon,radius …] — holes that ways cut in houses: how many have no jamb, no soffit or no wall behind (paper), as the TypeScript game had them and as passage_solid.hpp makes them;
// the walks opened behind street walls; and what the map says round a place.   tools/ml1.sh build arch_check ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce bin/arch_check paris-centre 48.872143,2.301235,25'
#include <cstdio>
#include <set>
#include "mesh_builder.hpp"
#include "city_buildings.hpp"
#include "tile_full.hpp"
using namespace geo;
static double hit(const MeshBuilder& m, const V3& o, const V3& d, double far_) {
  double best = far_; const auto& P = m.positions;
  for (size_t q = 0; q + 2 < m.indices.size(); q += 3) { const double *A = &P[m.indices[q] * 3], *B = &P[m.indices[q + 1] * 3], *C = &P[m.indices[q + 2] * 3]; if (std::fabs(A[0] - o[0]) > 40 || std::fabs(A[2] - o[2]) > 40) continue;
    const V3 e{B[0] - A[0], B[1] - A[1], B[2] - A[2]}, f{C[0] - A[0], C[1] - A[1], C[2] - A[2]}, h{d[1] * f[2] - d[2] * f[1], d[2] * f[0] - d[0] * f[2], d[0] * f[1] - d[1] * f[0]}; const double a = e[0] * h[0] + e[1] * h[1] + e[2] * h[2]; if (std::fabs(a) < 1e-9) continue;
    const V3 s{o[0] - A[0], o[1] - A[1], o[2] - A[2]}; const double u = (s[0] * h[0] + s[1] * h[1] + s[2] * h[2]) / a; if (u < -1e-6 || u > 1 + 1e-6) continue; const V3 k{s[1] * e[2] - s[2] * e[1], s[2] * e[0] - s[0] * e[2], s[0] * e[1] - s[1] * e[0]}; const double v = (d[0] * k[0] + d[1] * k[1] + d[2] * k[2]) / a; if (v < -1e-6 || u + v > 1 + 1e-6) continue;
    const double t = (f[0] * k[0] + f[1] * k[1] + f[2] * k[2]) / a; if (t > 0 && t < best) best = t; }
  return best;
}
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO"); CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); loadHandLooks(cityReadFile(root + "/src/city/paris-looks.json")); setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n}); std::vector<std::pair<int, int>> all; for (const Json& t : cd.index["tiles"].a) all.push_back({(int)t["tx"].n, (int)t["ty"].n});
  cd.ingest(cd.readSome(all));
  const double la0 = cd.index["origin"]["lat"].n, lo0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(la0 * M_PI / 180); const auto ll = [&](double x, double z) { char b[48]; std::snprintf(b, 48, "%.5f,%.5f", la0 + z / KZ, lo0 + x / KX); return std::string(b); };
  for (int i = 2; i < argc; i++) { double la, lo, r; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &r); const double x = (lo - lo0) * KX, z = (la - la0) * KZ; std::printf("round %s = %.1f,%.1f\n", argv[i], x, z);
    for (auto& kv : cd.tiles) { for (const PackedBuilding& b : kv.buildings) { const auto p = unpackPoints(b.ring); double d = 1e9; for (auto& q : p) d = std::min(d, std::hypot(q.x - x, q.z - z)); if (d < r) std::printf("  house %.0f %s h %.1f min %.1f part %d holes %zu near %.0f m ring %zu\n", b.id, b.style.c_str(), b.height.value_or(-1), b.minHeight.value_or(0), (int)b.partOf.has_value(), b.holes.size(), d, p.size()); }
      for (const PackedEdge& e : kv.edges) { const auto p = unpackPoints(e.points); double d = 1e9; for (auto& q : p) d = std::min(d, std::hypot(q.x - x, q.z - z)); if (d < r) { std::printf("  way %.0f %s%s%s w %.1f %s:", e.id, e.kind.c_str(), e.passage ? " PASSAGE" : "", e.tunnel ? " tunnel" : "", e.width, e.name ? e.name->c_str() : ""); for (auto& q : p) std::printf(" %.0f,%.0f", q.x - x, q.z - z); std::printf("\n"); } } } }
  if (std::getenv("LOOK")) return 0;
  long now = 0, holes = 0, paper[2] = {}, houses = 0, rows = 0, bays = 0, inset = 0, ends = 0; std::vector<std::string> where, bad;
  for (int pass = 0; pass < 2; pass++) for (auto& kv : cd.buildingsIn) {
    struct Hole { V3 c; double ux, uz, nx, nz, half, top; }; std::vector<Hole> hs; BuildingsEnv env; env.city = &cd; env.galleries = pass; std::map<std::string, MeshBuilder> by;
    bool any = false; for (const PackedBuilding& b : kv.second) { (void)b; any = true; } if (!any) continue;
    buildingsStep(env, kv.first, by, [&](const BuildingCall& c) { if (c.plan.dress && c.plan.dress->postwar && c.plan.dress->postwar->inset.value_or(false) && !pass) inset++; ArchesFn fn = c.arches; if (!fn) return; std::shared_ptr<through::Plan> pl; if (pass) { const auto pe = passagesAt(env, c.b, c.ring); if (pe.empty()) return; pl = through::plan(c.ring, c.holes, pe, c.plan.height, [&](int i) { return c.streetOf && c.streetOf(i).has_value(); }, false); if (!pl) return; fn = through::arches(pl); } bool some = false;
      for (size_t i = 0; i < c.ring.size(); i++) for (const Arch& h : fn((int)i)) { const P2 &a = c.ring[i], &b = c.ring[(i + 1) % c.ring.size()]; const double L = std::hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L; if (h.t - h.half < 0.05 || h.t + h.half > L - 0.05) ends += pass; hs.push_back({{a.x + ux * h.t, c.baseY + 1.5, a.z + uz * h.t}, ux, uz, uz, -ux, h.half, h.top}); some = true; }
      if (some && pass) houses++; 
      if (pass) { BuildingsEnv& e = env; const auto pe = passagesAt(e, c.b, c.ring); if (!pe.empty()) if (auto p = through::plan(c.ring, c.holes, pe, c.plan.height, [&](int i) { return c.streetOf && c.streetOf(i).has_value(); }, false)) for (auto& r : p->rows) { rows++; const P2 &a = c.ring[(size_t)r.wall], &b = c.ring[((size_t)r.wall + 1) % c.ring.size()]; const double L = std::hypot(b.x - a.x, b.z - a.z), m = (r.t0 + r.t1) / 2 / L; char s[120]; std::snprintf(s, 120, "row %4.0f m %-10s %s facing %.0f", r.t1 - r.t0, c.plan.style.c_str(), ll(a.x + (b.x - a.x) * m, a.z + (b.z - a.z) * m).c_str(), std::fmod(std::atan2((b.z - a.z), -(b.x - a.x)) * 180 / M_PI + 360, 360)); where.push_back(s); } } });
    if (hs.empty()) continue; MeshBuilder M; for (auto& q : by) { const uint32_t v = (uint32_t)M.vertexCount(); M.positions.insert(M.positions.end(), q.second.positions.begin(), q.second.positions.end()); for (uint32_t i : q.second.indices) M.indices.push_back(v + i); }
    for (const Hole& h : hs) { (pass ? now : holes)++; MeshBuilder m; m.positions = M.positions.size() ? std::vector<double>() : std::vector<double>(); for (size_t q = 0; q + 2 < M.indices.size(); q += 3) { bool nr = false; for (int k = 0; k < 3; k++) { const double* v = &M.positions[M.indices[q + (size_t)k] * 3]; nr = nr || std::hypot(v[0] - h.c[0], v[2] - h.c[2]) < h.half + 8; } if (nr) for (int k = 0; k < 3; k++) { const double* v = &M.positions[M.indices[q + (size_t)k] * 3]; m.indices.push_back((uint32_t)(m.positions.size() / 3)); m.positions.insert(m.positions.end(), v, v + 3); } } const V3 o{h.c[0] - h.nx * 0.2, h.c[1], h.c[2] - h.nz * 0.2}; const bool ok = hit(m, o, {h.ux, 0, h.uz}, 99) < h.half + 0.1 && hit(m, o, {-h.ux, 0, -h.uz}, 99) < h.half + 0.1 && hit(m, o, {0.01, 1, 0.01}, 99) < h.top - 1.3; if (!ok) { paper[pass]++; if (pass) bad.push_back(ll(h.c[0], h.c[2])); } }
  }
  std::printf("%s: %ld holes, now %ld in %ld houses; paper before %ld, now %ld; holes at a wall's very end %ld; walks opened %ld; postwar houses on coin-toss columns %ld\n", name.c_str(), holes, now, houses, paper[0], paper[1], ends, rows, inset); (void)bays;
  std::sort(where.rbegin(), where.rend()); for (size_t i = 0; i < std::min<size_t>(14, where.size()); i++) std::printf("  %s\n", where[i].c_str()); for (size_t i = 0; i < std::min<size_t>(6, bad.size()); i++) std::printf("  still paper %s\n", bad[i].c_str());
}
