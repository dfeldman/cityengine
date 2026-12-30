// ragged — torn edges between ground areas, seen from above. Every tile's drawn ground on a grid of G m: where a paving, road or lawn layer lies in plan, but the bare ground under it stands higher (it bursts through in
// shards), or where dropSteep took the layer's triangles away (the hole's edge is saw teeth).   bin/ragged CITY OUT.tsv [LAT,LON,HALF …]   PART=i/n one strip.   PIC=out.ppm with one box: the picture from above.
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
static const double G = 0.25; static double SEEN = 0.062;   // m: LAYER_PULL (PULL=k,c; .02,.2) lifts a layer by this much for a rider 12 m away, eye 1.7 m up
static bool has(const std::string& s, const char* p) { return s.find(p) != std::string::npos; }
static int layerOf(const TileMesh& m) {   // 0 base, 1 lawn or area paving, 2 paged square, 3 corridor, 4 carriageway, 5 pavement, 6 park path, -1 not ground
  if (m.name.rfind("markings:", 0) == 0 || m.name.rfind("flatroad:", 0) == 0 || m.name.rfind("lid", 0) == 0) return -1;
  if (m.mat == "facade:brutalist:ground") return 1; if (m.mat == "facade:brutalist:pavement") return 5; if (m.mat.rfind("road:", 0) != 0) return -1;
  if (has(m.mat, ":layer:corridor")) return 3; if (has(m.mat, ":layer:carriage")) return 4; if (m.name.rfind("trail:", 0) == 0) return 6; if (has(m.mat, ":layer:")) return 2; return 0; }
static const double LIFT[7] = {0, .02, .02, .02, .04, 0, .02}; static const char* NAMES[7] = {"base", "paving", "lawn", "corridor", "road", "walk", "path"};
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO");
  if (const char* p = std::getenv("PULL")) { double k, c; std::sscanf(p, "%lf,%lf", &k, &c); SEEN = (k * 12 + c) * 1.7 / 12; }
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in, want;
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});
  std::printf("ground %s ", cd.index["ground"].type == Json::Str ? cd.index["ground"].s.c_str() : "grass(default)");
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  double bx0 = -1e18, bz0 = -1e18, bx1 = 1e18, bz1 = 1e18;
  if (argc > 3) for (int i = 3; i < argc; i++) { double la, lo, h; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &h); const double X = (lo - lon0) * KX, Z = (la - lat0) * KZ; if (argc == 4) bx0 = X - h, bx1 = X + h, bz0 = Z - h, bz1 = Z + h;
      for (int z = (int)std::floor((Z - h) / T); z <= (int)std::floor((Z + h) / T); z++) for (int x = (int)std::floor((X - h) / T); x <= (int)std::floor((X + h) / T); x++) if (avail.count({z, x})) want.insert({z, x}); }
  else { int a = 0, n = 1; if (const char* p = std::getenv("PART")) std::sscanf(p, "%d/%d", &a, &n); size_t i = 0; for (auto& k : avail) { if (i * n / avail.size() == (size_t)a) want.insert(k); i++; } }
  if (std::getenv("BEFORE")) const_cast<bool&>(conform::UNDER_LAYERS) = false;
  const char* pic = std::getenv("PIC"); const int PW = pic ? (int)((bx1 - bx0) / G) : 0, PH = pic ? (int)((bz1 - bz0) / G) : 0; std::vector<unsigned char> img(size_t(PW) * PH * 3, 30);
  FILE* o = std::fopen(argv[2], "w"); double sumA[7] = {}, sumE[7] = {}, dropA = 0, dropE = 0, openA = 0; size_t tris = 0; std::vector<std::array<double, 10>> dropped; DROPPED = &dropped; const int N = (int)std::lround(T / G);
  for (auto& [tz, tx] : want) {
    std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tz + z, tx + x}) && in.insert({tz + z, tx + x}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) city.ingest(lt.t);
    dropped.clear(); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); conform::tile(tb, city);
    std::vector<float> H(size_t(N) * N * 7, -1e9f), D(size_t(N) * N, -1e9f); const double X0 = tx * T, Z0 = tz * T;
    const auto fill = [&](const double* A, const double* B, const double* C, float* out, double up) {
      const double d = (B[0] - A[0]) * (C[2] - A[2]) - (C[0] - A[0]) * (B[2] - A[2]); if (std::fabs(d) < 1e-9) return;
      const int i0 = std::max(0, (int)std::ceil((std::min({A[0], B[0], C[0]}) - X0) / G - .5)), i1 = std::min(N - 1, (int)std::floor((std::max({A[0], B[0], C[0]}) - X0) / G - .5)), j0 = std::max(0, (int)std::ceil((std::min({A[2], B[2], C[2]}) - Z0) / G - .5)), j1 = std::min(N - 1, (int)std::floor((std::max({A[2], B[2], C[2]}) - Z0) / G - .5));
      for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { const double x = X0 + (i + .5) * G, z = Z0 + (j + .5) * G, u = ((x - A[0]) * (C[2] - A[2]) - (C[0] - A[0]) * (z - A[2])) / d, v = ((B[0] - A[0]) * (z - A[2]) - (x - A[0]) * (B[2] - A[2])) / d;
        if (u < -1e-9 || v < -1e-9 || u + v > 1 + 1e-9) continue; float& h = out[size_t(j) * N + i]; h = std::max(h, (float)(A[1] + (B[1] - A[1]) * u + (C[1] - A[1]) * v + up)); } };
    for (auto& m : tb.meshes) { const int L = layerOf(m); if (L < 0) continue; if (L == 0 && std::getenv("MATS")) std::fprintf(stderr, "MAT %s | %s\n", m.name.c_str(), m.mat.c_str()); const auto& P = m.b.positions; tris += m.b.indices.size() / 3; for (size_t q = 0; q + 2 < m.b.indices.size(); q += 3) { const double* K = &m.b.colors[m.b.indices[q] * 4]; const int M = L == 1 && K[1] > K[0] * 1.08 ? 2 : L; fill(&P[m.b.indices[q] * 3], &P[m.b.indices[q + 1] * 3], &P[m.b.indices[q + 2] * 3], &H[size_t(M) * N * N], LIFT[M]); } }
    for (auto& d : dropped) fill(&d[0], &d[3], &d[6], D.data(), 0);
    // what each cell shows: 0..6 the top layer, 10+L that layer burst by the bare ground, 20 a dropped triangle's hole
    std::vector<int> S(size_t(N) * N, 0); static const int ORDER[6] = {5, 4, 6, 3, 2, 1};
    for (size_t k = 0; k < S.size(); k++) { int top = 0; for (int L : ORDER) if (H[size_t(L) * N * N + k] > -1e8) { top = L; break; } const float b = H[k]; if (top == 0) { S[k] = D[k] > -1e8 && b > -1e8 ? 20 : 0; if (D[k] > -1e8 && b < -1e8) openA += G * G; continue; } S[k] = H[size_t(top) * N * N + k] > b - SEEN || b - H[size_t(top) * N * N + k] > 3 ? top : 10 + top; }
    std::map<std::pair<int, int>, std::array<double, 8>> cell; // 8 m cells: burst m2, edge m, most, hole m2, layer
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { const size_t k = size_t(j) * N + i; const int s = S[k];
      if (pic) { const int px = (int)((X0 + (i + .5) * G - bx0) / G), py = PH - 1 - (int)((Z0 + (j + .5) * G - bz0) / G); static const unsigned char COL[7][3] = {{70, 110, 50}, {150, 140, 110}, {190, 180, 160}, {120, 120, 125}, {70, 70, 80}, {170, 170, 175}, {160, 120, 80}}; if (px >= 0 && py >= 0 && px < PW && py < PH) { unsigned char* c = &img[(size_t(py) * PW + px) * 3]; if (s == 20) c[0] = 255, c[1] = 0, c[2] = 255; else if (s >= 10) c[0] = 255, c[1] = 40, c[2] = 0; else for (int q = 0; q < 3; q++) c[q] = COL[s][q]; } }
      if (s < 10) continue; const double x = X0 + (i + .5) * G, z = Z0 + (j + .5) * G; if (x < bx0 || x > bx1 || z < bz0 || z > bz1) continue; int e = 0; for (int q = 0; q < 4; q++) { const int a = i + (q == 0) - (q == 1), b = j + (q == 2) - (q == 3); if (a >= 0 && b >= 0 && a < N && b < N && S[size_t(b) * N + a] < 10) e++; }
      auto& c = cell[{j / 32, i / 32}]; const double E = e * G * .785; if (s == 20) { dropA += G * G; dropE += E; c[3] += G * G; } else { const int L = s - 10; sumA[L] += G * G; sumE[L] += E; c[0] += G * G; const double up = H[k] - H[size_t(L) * N * N + k]; if (up > c[2]) c[2] = up, c[4] = L, c[5] = x, c[6] = z; } c[1] += E; if (s == 20 && c[5] == 0) c[5] = x, c[6] = z; }
    for (auto& [key, c] : cell) if (c[1] > 1) { const double x = c[5], z = c[6], h = city.terrain->heightAt(x, z); const size_t k = size_t(std::min(N - 1.0, (z - Z0) / G)) * N + size_t(std::min(N - 1.0, (x - X0) / G)); const int L = (int)c[4];
      std::fprintf(o, "%.1f\t%.2f\t%.2f\t%.2f\t%s\t%.6f,%.6f\tbase%+.2f layer%+.2f raw%+.2f grass%+.2f deck%d wall%d\n", c[1], c[0], c[2], c[3], L ? NAMES[L] : "hole", lat0 + z / KZ, lon0 + x / KX, H[k] - h, L ? H[size_t(L) * N * N + k] - h : 0., city.terrain->rawHeightAt(x, z) - h, city.terrain->grassHeightAt(x, z) - h, (int)city.grade.deckAt(x, z).has_value(), city.terrain->walls() ? (int)city.terrain->walls()->side(x, z, city.terrain->stepAt(x, z)) : 0); }
  }
  std::printf("SUM tiles %zu tris %zu hole %.0f m2 %.0f m", want.size(), tris, dropA, dropE); std::printf(" open %.0f m2", openA);   // open: a layer's triangles gone and no bare ground there either for (int L = 1; L < 7; L++) std::printf(" | %s %.0f m2 %.0f m", NAMES[L], sumA[L], sumE[L]); std::printf("\n");
  if (pic) { FILE* f = std::fopen(pic, "wb"); std::fprintf(f, "P6\n%d %d\n255\n", PW, PH); std::fwrite(img.data(), 1, img.size(), f); std::fclose(f); }
  std::fclose(o); std::fflush(nullptr); std::_Exit(0);
}
