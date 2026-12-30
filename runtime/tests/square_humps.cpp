// square_humps — bumps in paved squares: every paved area of the map on a 1 m grid; a bump is a point more than LIM m off the middle of its neighbours 2 m either side (x, z or a diagonal), .15 in 4 m, on the DRAWN ground (top layer of the meshes); over .8 m it is a step, counted apart. FIELD=1: the asked height (heightAt) instead.
//   bin/square_humps CITY OUT.tsv [LAT,LON,HALF …]   PART=i/n one strip.   GRID=1 with one small box: prints the heights every metre.   BEFORE=1 without square_smooth.hpp   PLAZAS=1 with surfaces/plaza.hpp
#include <cstdio>
#include <cstdlib>
#include <set>
#include <map>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "ground_conform.hpp"
using namespace geo;
static bool in(const Flat& r, double x, double z) { bool q = false; for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) if ((r[i + 1] > z) != (r[j + 1] > z) && x < (r[j] - r[i]) * (z - r[i + 1]) / (r[j + 1] - r[i + 1]) + r[i]) q = !q; return q; }
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO"); const double LIM = std::getenv("LIM") ? std::atof(std::getenv("LIM")) : .15;
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  if (const char* p = std::getenv("PLAZAS")) const_cast<bool&>(surfaces::PLAZAS) = p[0] == '1';
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, got, want;
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
#ifdef SQUARE_SMOOTH
  if (std::getenv("BEFORE")) const_cast<bool&>(squares::ON) = false;
#endif
  double bx0 = -1e18, bz0 = -1e18, bx1 = 1e18, bz1 = 1e18;
  if (argc > 3) for (int i = 3; i < argc; i++) { double la, lo, h; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &h); const double X = (lo - lon0) * KX, Z = (la - lat0) * KZ; if (argc == 4) bx0 = X - h, bx1 = X + h, bz0 = Z - h, bz1 = Z + h;
      for (int z = (int)std::floor((Z - h) / T); z <= (int)std::floor((Z + h) / T); z++) for (int x = (int)std::floor((X - h) / T); x <= (int)std::floor((X + h) / T); x++) if (avail.count({z, x})) want.insert({z, x}); }
  else { int a = 0, n = 1; if (const char* p = std::getenv("PART")) std::sscanf(p, "%d/%d", &a, &n); size_t i = 0; for (auto& k : avail) { if (i * n / avail.size() == (size_t)a) want.insert(k); i++; } }
  FILE* o = std::fopen(argv[2], "w"); size_t squares = 0, bad = 0; double area = 0, bump = 0, atStreet = 0, atWall = 0, steps = 0; size_t tris = 0;
  for (auto& [tz, tx] : want) {
    std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tz + z, tx + x}) && got.insert({tz + z, tx + x}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) city.ingest(lt.t);
    Terrain& t = *city.terrain; const auto* ap = city.areasIn.find(tileKeyStr(tx, tz)); if (!ap) continue;
    static const double G = .5; const int N = (int)std::lround(T / G); std::vector<float> H; const double X0 = tx * T, Z0 = tz * T;
    if (!std::getenv("FIELD")) { FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); conform::tile(tb, city); H.assign(size_t(N) * N, -1e9f);
      for (auto& m : tb.meshes) { if (m.name.rfind("markings:", 0) == 0 || m.name.rfind("lid", 0) == 0 || !(m.mat == "facade:brutalist:ground" || m.mat == "facade:brutalist:pavement" || m.mat.rfind("road:", 0) == 0)) continue; const auto& P = m.b.positions; tris += m.b.indices.size() / 3;
        for (size_t q = 0; q + 2 < m.b.indices.size(); q += 3) { const double *A = &P[m.b.indices[q] * 3], *B = &P[m.b.indices[q + 1] * 3], *C = &P[m.b.indices[q + 2] * 3]; const double d = (B[0] - A[0]) * (C[2] - A[2]) - (C[0] - A[0]) * (B[2] - A[2]); if (std::fabs(d) < 1e-9) continue;
          const int i0 = std::max(0, (int)std::ceil((std::min({A[0], B[0], C[0]}) - X0) / G)), i1 = std::min(N - 1, (int)std::floor((std::max({A[0], B[0], C[0]}) - X0) / G)), j0 = std::max(0, (int)std::ceil((std::min({A[2], B[2], C[2]}) - Z0) / G)), j1 = std::min(N - 1, (int)std::floor((std::max({A[2], B[2], C[2]}) - Z0) / G));
          for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { const double x = X0 + i * G, z = Z0 + j * G, u = ((x - A[0]) * (C[2] - A[2]) - (C[0] - A[0]) * (z - A[2])) / d, v = ((B[0] - A[0]) * (z - A[2]) - (x - A[0]) * (B[2] - A[2])) / d; if (u < -1e-9 || v < -1e-9 || u + v > 1 + 1e-9) continue; float& h = H[size_t(j) * N + i]; h = std::max(h, (float)(A[1] + (B[1] - A[1]) * u + (C[1] - A[1]) * v)); } } } }
    const auto Y = [&](double x, double z) -> double { if (H.empty()) return t.heightAt(x, z); const int i = (int)std::lround((x - X0) / G), j = (int)std::lround((z - Z0) / G); return i < 0 || j < 0 || i >= N || j >= N ? NAN : H[size_t(j) * N + i] < -1e8 ? NAN : H[size_t(j) * N + i]; };
    const auto graded = [&](double x, double z) { return city.gradeAt(x, z).has_value() || city.grade.cutAt(x, z).has_value(); };
    for (const AreaIn& a : *ap) { if (a.kind != "paved" && a.kind != "lot" || a.ring.size() < 6) continue; double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (size_t i = 0; i < a.ring.size(); i += 2) x0 = std::min(x0, (double)a.ring[i]), x1 = std::max(x1, (double)a.ring[i]), z0 = std::min(z0, (double)a.ring[i + 1]), z1 = std::max(z1, (double)a.ring[i + 1]);
      double n = 0, b = 0, st = 0, wa = 0, most = 0, mx = 0, mz = 0; const auto pav = [&](double x, double z) { if (!in(a.ring, x, z)) return false; for (const Flat& h : a.holes) if (h.size() >= 6 && in(h, x, z)) return false; return true; };
      for (double z = std::floor(z0) + .5; z < z1; z++) for (double x = std::floor(x0) + .5; x < x1; x++) { if (x < bx0 || x > bx1 || z < bz0 || z > bz1 || !pav(x, z)) continue; n++; double w = 0; bool s = false; const double h = Y(x, z);
        for (auto [dx, dz] : {std::pair<double, double>{2, 0}, {0, 2}, {1.414, 1.414}, {1.414, -1.414}}) { if (!pav(x + dx, z + dz) || !pav(x - dx, z - dz)) continue; const double q = std::fabs(h - (Y(x + dx, z + dz) + Y(x - dx, z - dz)) / 2); if (q > w) w = q, s = graded(x, z) || graded(x + dx, z + dz) || graded(x - dx, z - dz); }
        if (w > .8) steps++; else if (w > LIM) { b++; if (s) st++; if (t.walls() && t.walls()->side(x, z, t.stepAt(x, z)) != 0) wa++; if (w > most) most = w, mx = x, mz = z; } }
      if (n < 1) continue; squares++; area += n; bump += b; atStreet += st; atWall += wa; if (b >= 4) { bad++; std::fprintf(o, "%.0f\t%.0f\t%.0f\t%.0f\t%.2f\t%.6f,%.6f\t%s step %.0f\n", b, n, st, wa, most, lat0 + mz / KZ, lon0 + mx / KX, a.surface ? a.surface->c_str() : "", t.stepAt(mx, mz)); } }
    if (std::getenv("GRID") && argc == 4) for (double z = std::ceil(bz1); z >= bz0; z -= 1) { if (z < tz * T || z >= (tz + 1) * T) continue; for (double x = std::ceil(bx0); x <= bx1; x++) if (x >= tx * T && x < (tx + 1) * T) std::printf("%s%d", graded(x, z) ? " g" : "  ", (int)std::lround(t.heightAt(x, z) * 100) % 1000); std::printf("\n"); }
  }
  std::printf("SUM squares %zu bumpy %zu | m2 %.0f bumps %.0f at a street %.0f at a wall %.0f steps %.0f tris %zu\n", squares, bad, area, bump, atStreet, atWall, steps, tris); std::fclose(o); std::fflush(nullptr); std::_Exit(0);
}
