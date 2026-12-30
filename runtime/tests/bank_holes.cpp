// bank_holes — what closes the ground at steep edges: a grid over a place, looked at straight down through every drawn ground layer of the tiles round it.
//   hole: no layer at all; back: the topmost face looks down (drawn dark, or not at all); torn: paving that ends within .6 m of a drop of 1 m with another layer over .3 m under it; lawn: grass on top steeper than LAWN
//   bin/bank_holes CITY lat,lon,half[,step] …      (MAP=1 draws it: # paving, " grass, . sand, ~ rock or earth, O hole, X back; EVERY=n only every n-th tile of a strip)
#include <cstdio>
#include <cstdlib>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "ground_conform.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : ENGINE_REPO;
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  if (std::getenv("BEFORE")) const_cast<bool&>(bankclose::ON) = false;      // as it was before bank_close.hpp
  struct Cell { float top = -1e9f, slope = 0; int8_t kind = 0; bool down = false; float under = -1e9f; }; double sum[5] = {};
  for (int i = 2; i < argc; i++) { double la, lo, half = 20, step = .5; std::sscanf(argv[i], "%lf,%lf,%lf,%lf", &la, &lo, &half, &step); const double X = (lo - lon0) * KX, Z = (la - lat0) * KZ; const int N = (int)(2 * half / step); std::vector<Cell> G((size_t)N * N);
    std::map<std::string, int> mats; for (int tz = (int)std::floor((Z - half) / T); tz <= (int)std::floor((Z + half) / T); tz++) for (int tx = (int)std::floor((X - half) / T); tx <= (int)std::floor((X + half) / T); tx++) { if (!avail.count({tx, tz})) continue;
      std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); }
      FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); const auto backs = [&](const char* w) { if (!std::getenv("MATS")) return; for (auto& m : tb.meshes) { if (m.mat.find("road:") != 0 && m.name.find("areas") != 0) continue; const auto& P = m.b.positions; const auto& I = m.b.indices; double up = 0, dn = 0; for (size_t t = 0; t + 2 < I.size(); t += 3) { const double *a = &P[I[t] * 3], *b = &P[I[t + 1] * 3], *c = &P[I[t + 2] * 3], D = ((b[0] - a[0]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[0] - a[0])) / 2; (D > 0 ? up : dn) += std::fabs(D); } std::printf("   %s %s: %.1f m2 one way, %.1f the other, %zu triangles\n", w, m.name.c_str(), up, dn, I.size() / 3); } };
      backs("built"); if (!std::getenv("NOCONFORM")) conform::tile(tb, city); backs("conformed");
      for (auto& m : tb.meshes) { if (m.mat == "occluder") continue; const bool ground = m.mat.find("road:") == 0 || (m.mat.find(":ground") != std::string::npos && m.name.find("areas") == 0) || m.mat.find("ground") == 0 || m.mat.find("rock") != std::string::npos; if (!ground) { if (std::getenv("MATS")) mats[m.mat + " @" + m.name]++; continue; } mats[m.mat + " @" + m.name]++;
        const int8_t k = m.mat.find("grass") != std::string::npos ? 2 : m.mat.find("sand") != std::string::npos ? 3 : m.mat.find("concrete") != std::string::npos || m.mat.find("asphalt") != std::string::npos ? 1 : 4; const auto& P = m.b.positions; const auto& I = m.b.indices;
        for (size_t t = 0; t + 2 < I.size(); t += 3) { double p[3][3]; for (int q = 0; q < 3; q++) for (int c = 0; c < 3; c++) p[q][c] = P[I[t + q] * 3 + c]; const double ux = p[1][0] - p[0][0], uz = p[1][2] - p[0][2], vx = p[2][0] - p[0][0], vz = p[2][2] - p[0][2], D = ux * vz - uz * vx; if (std::fabs(D) < 1e-9) continue;
          const double uy = p[1][1] - p[0][1], vy = p[2][1] - p[0][1], gx = (uy * vz - vy * uz) / D, gz = (vy * ux - uy * vx) / D, sl = std::hypot(gx, gz); const double x0 = std::min({p[0][0], p[1][0], p[2][0]}), x1 = std::max({p[0][0], p[1][0], p[2][0]}), z0 = std::min({p[0][2], p[1][2], p[2][2]}), z1 = std::max({p[0][2], p[1][2], p[2][2]});
          for (int b = std::max(0, (int)std::ceil((z0 - Z + half) / step - .5)); b < N; b++) { const double z = Z - half + (b + .5) * step; if (z > z1) break; for (int a = std::max(0, (int)std::ceil((x0 - X + half) / step - .5)); a < N; a++) { const double x = X - half + (a + .5) * step; if (x > x1) break;
            const double s = ((x - p[0][0]) * vz - (z - p[0][2]) * vx) / D, r = (ux * (z - p[0][2]) - uz * (x - p[0][0])) / D; if (s < -1e-6 || r < -1e-6 || s + r > 1 + 1e-6) continue; const float y = (float)(p[0][1] + s * uy + r * vy); Cell& c = G[(size_t)b * N + a]; if (y > c.top) { c.under = c.top; c.top = y; c.slope = (float)sl; c.kind = k; c.down = D < 0; } else c.under = std::max(c.under, y); } } } } }
    long n[5] = {}, up = 0; for (auto& c : G) up += c.kind && !c.down; const bool flip = up < (long)G.size() / 3; double worst = 0; for (int b = 0; b < N; b++) for (int a = 0; a < N; a++) { Cell& c = G[(size_t)b * N + a]; if (!c.kind) { n[0]++; continue; } if (c.down != flip) n[1]++; if (c.kind == 2 && c.slope > .75) n[3]++; if (c.slope > 1.6) n[4]++;
      if (c.kind == 1) for (int d = 0; d < 4; d++) { const int e = a + (d == 0) - (d == 1), f = b + (d == 2) - (d == 3); if (e < 0 || f < 0 || e >= N || f >= N) continue; const Cell& q = G[(size_t)f * N + e]; if (q.kind != 1 && q.kind && c.top - q.top > 1) { n[2]++; worst = std::max(worst, (double)(c.top - q.top)); break; } } }
    const double A = step * step; std::printf("== %s x %.1f z %.1f: hole %.1f m2, back %.1f, torn edge %.1f m (worst %.1f), lawn over 37 deg %.1f, over 58 deg %.1f\n", argv[i], X, Z, n[0] * A, n[1] * A, n[2] * step, worst, n[3] * A, n[4] * A); for (int k = 0; k < 5; k++) sum[k] += n[k] * (k == 2 ? step : A);
    if (std::getenv("MATS")) for (auto& m : mats) std::printf("   %s %d\n", m.first.c_str(), m.second);
    if (std::getenv("MAP")) for (int b = N - 1; b >= 0; b--) { std::string s; for (int a = 0; a < N; a++) { const Cell& c = G[(size_t)b * N + a]; s += !c.kind ? 'O' : c.down != flip ? 'X' : c.slope > 1.6 ? '|' : " #\".~"[c.kind]; } std::puts(s.c_str()); }
  }
  std::printf("SUM hole %.1f back %.1f torn %.1f lawn %.1f steep %.1f\n", sum[0], sum[1], sum[2], sum[3], sum[4]); return 0;
}
