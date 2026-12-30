// arc_dump CITY lat,lon,radius …: which house made each face round a point, with the outlines the map has there (RINGS=1: the outlines only). The first step for "what is that wall?"
//   tools/ml1.sh build arc_dump ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce bin/arc_dump paris-centre 48.872143,2.301235,25'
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
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO"); CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); loadHandLooks(*cd.profile); setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n}); std::vector<std::pair<int, int>> all; for (const Json& t : cd.index["tiles"].a) all.push_back({(int)t["tx"].n, (int)t["ty"].n});
  cd.ingest(cd.readSome(all));
  const double la0 = cd.index["origin"]["lat"].n, lo0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(la0 * M_PI / 180); const auto ll = [&](double x, double z) { char b[48]; std::snprintf(b, 48, "%.5f,%.5f", la0 + z / KZ, lo0 + x / KX); return std::string(b); };
  for (int i = 2; i < argc; i++) { double la, lo, r; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &r); const double x = (lo - lo0) * KX, z = (la - la0) * KZ; std::printf("== %s\n", argv[i]);
    for (auto& kv : cd.tiles) for (int cl = 0; cl < 2; cl++) for (const PackedBuilding& b : cl ? kv.claimedBuildings : kv.buildings) { const auto p = unpackPoints(b.ring); double d = 1e9; for (auto& q : p) d = std::min(d, std::hypot(q.x - x, q.z - z)); if (d < r + 4) { std::printf(" %s %.0f %s h %.1f min %.1f part %.0f:", cl ? "CLAIMED" : "house", b.id, b.style.c_str(), b.height.value_or(-1), b.minHeight.value_or(0), b.partOf.value_or(0)); for (auto& q : p) std::printf(" %.1f,%.1f", q.x - x, q.z - z); std::printf("\n"); } }
    if (std::getenv("RINGS")) continue;
    for (auto& kv : cd.buildingsIn) { bool nr = false; for (const PackedBuilding& b : kv.second) { const auto p = unpackPoints(b.ring); for (auto& q : p) nr = nr || std::hypot(q.x - x, q.z - z) < r + 30; } if (!nr) continue;
      BuildingsEnv env; env.city = &cd; env.galleries = true; env.off.insert("apart"); std::map<std::string, MeshBuilder> by; std::map<std::string, std::vector<std::pair<size_t, double>>> who;
      buildingsStep(env, kv.first, by, [&](const BuildingCall& c) { who[c.styleId].push_back({by[c.styleId].vertexCount(), c.b.id}); });
      std::map<std::string, std::array<double, 8>> g; for (auto& m : by) { const auto& P = m.second.positions; const auto& I = m.second.indices; for (size_t t = 0; t + 2 < I.size(); t += 3) { double lo[3] = {1e9, 1e9, 1e9}, hi[3] = {-1e9, -1e9, -1e9}; for (int k = 0; k < 3; k++) for (int a = 0; a < 3; a++) { const double v = P[I[t + k] * 3 + a] - (a == 0 ? x : a == 2 ? z : 0); lo[a] = std::min(lo[a], v); hi[a] = std::max(hi[a], v); }
          const double nx = std::max({lo[0], -hi[0], 0.0}), nz = std::max({lo[2], -hi[2], 0.0}); if (std::hypot(nx, nz) > r) continue; double id = 0; for (auto& w : who[m.first]) if (w.first <= I[t]) id = w.second; const double* A = &P[I[t] * 3]; const double* B = &P[I[t + 1] * 3]; const double* C = &P[I[t + 2] * 3]; V3 n{(B[1]-A[1])*(C[2]-A[2])-(B[2]-A[2])*(C[1]-A[1]), (B[2]-A[2])*(C[0]-A[0])-(B[0]-A[0])*(C[2]-A[2]), (B[0]-A[0])*(C[1]-A[1])-(B[1]-A[1])*(C[0]-A[0])}; const double l = std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]); if (l < 1e-6) continue; const double yb = cd.heightAt(x, z); if (lo[1] > yb + 9) continue;
          char key[160]; std::snprintf(key, 160, "%s %.0f n %.1f,%.1f,%.1f at %.1f", m.first.c_str(), id, n[0]/l + 0.0, n[1]/l + 0.0, n[2]/l + 0.0, (n[0]*(A[0]-x)+n[1]*(A[1]-yb)+n[2]*(A[2]-z))/l); auto it = g.find(key); if (it == g.end()) it = g.insert({key, {1e9, -1e9, 1e9, -1e9, 1e9, -1e9, 0, 0}}).first; auto& b = it->second; b[0] = std::min(b[0], lo[0]); b[1] = std::max(b[1], hi[0]); b[2] = std::min(b[2], lo[1] - yb); b[3] = std::max(b[3], hi[1] - yb); b[4] = std::min(b[4], lo[2]); b[5] = std::max(b[5], hi[2]); b[6] += l / 2; b[7]++; } }
      std::vector<std::pair<double, std::string>> o; for (auto& q : g) { char c[260]; auto& b = q.second; std::snprintf(c, 260, "%6.1f m2 %4.0f f x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f  %s", b[6], b[7], b[0], b[1], b[2], b[3], b[4], b[5], q.first.c_str()); o.push_back({b[6], c}); } std::sort(o.rbegin(), o.rend()); for (size_t k = 0; k < std::min<size_t>(45, o.size()); k++) std::printf("%s\n", o[k].second.c_str()); } }
}
