// bank_open — the holes in the ground of a whole city that nothing covers, and whether somebody on paving can see them.
//   bin/bank_open CITY OUT.tsv [lat,lon,half …]    without a place: the city; PART=i/n one strip of it.   BEFORE=1 without bank_close.hpp
//   a cell of STEP m is a hole when no drawn ground is over or under it; covered when anything else is (roof, wall cap, water, deck); seen when a straight line from an eye 1.6 m over paving within 60 m reaches it.
#include <cstdio>
#include <cstdlib>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "ground_conform.hpp"
using namespace geo;
struct BTri { float p[9]; int8_t kind; };      // 1 paving, 2 grass, 3 sand, 4 rock or earth, 0 anything else
struct BCell { float top = -1e9f, slope = 0; int8_t kind = 0; bool cover = false; };
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO"); const double STEP = .5, SEE = 60;
  tune::load(root + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in, want;
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});      // (row, column)
  City city(cd.index, cd.regions, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  if (std::getenv("BEFORE")) const_cast<bool&>(bankclose::ON) = false;
  if (argc > 3) for (int i = 3; i < argc; i++) { double la, lo, h; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &h); const double X = (lo - lon0) * KX, Z = (la - lat0) * KZ; for (int z = (int)std::floor((Z - h) / T); z <= (int)std::floor((Z + h) / T); z++) for (int x = (int)std::floor((X - h) / T); x <= (int)std::floor((X + h) / T); x++) if (avail.count({z, x})) want.insert({z, x}); }
  else { int a = 0, n = 1; if (const char* p = std::getenv("PART")) std::sscanf(p, "%d/%d", &a, &n); size_t i = 0; for (auto& k : avail) { if (i * n / avail.size() == (size_t)a) want.insert(k); i++; } }
  std::map<std::pair<int, int>, std::vector<BTri>> built;
  const auto load = [&](int tz, int tx) {
    std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tz + z, tx + x}) && in.insert({tz + z, tx + x}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  const auto build = [&](int tz, int tx) -> const std::vector<BTri>& { static const std::vector<BTri> none; if (!avail.count({tz, tx})) return none; auto it = built.find({tz, tx}); if (it != built.end()) return it->second;
    load(tz, tx);
    FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); conform::tile(tb, city); if (std::getenv("DIGEST")) for (auto& m : tb.meshes) { double q = 0; for (uint32_t i : m.b.indices) q += m.b.positions[i * 3] * .37 + m.b.positions[i * 3 + 1] * 1.7 + m.b.positions[i * 3 + 2] * .73; std::printf("D %d %d %s %zu %.3f\n", tz, tx, m.name.c_str(), m.b.indices.size(), q); }      // to compare two ways of building
    auto& out = built[{tz, tx}];
    for (auto& m : tb.meshes) { if (m.mat == "occluder") continue; const bool ground = m.mat.find("road:") == 0 || (m.mat.find(":ground") != std::string::npos && m.name.find("areas") == 0) || m.mat.find("ground") == 0 || m.mat.find("rock") != std::string::npos;
      const int8_t k = !ground ? 0 : m.mat.find("grass") != std::string::npos ? 2 : m.mat.find("sand") != std::string::npos ? 3 : m.mat.find("concrete") != std::string::npos || m.mat.find("asphalt") != std::string::npos ? 1 : 4;
      const auto& P = m.b.positions; const auto& I = m.b.indices; for (size_t t = 0; t + 2 < I.size(); t += 3) { BTri q; q.kind = k; for (int v = 0; v < 9; v++) q.p[v] = (float)P[I[t + v / 3] * 3 + v % 3]; out.push_back(q); } }
    return out; };
  FILE* o = std::fopen(argv[2], "w"); double sOpen = 0, sSeen = 0, sCover = 0, sFlat = 0, sTorn = 0, sLawn = 0, sKept = 0; size_t flat = 0; int nOpen = 0, nSeen = 0; const int N = (int)std::lround(T / STEP); size_t done = 0;
  for (auto& [tz, tx] : want) {
    { load(tz, tx); bool steep = false; Terrain& t = *city.terrain; for (double z = 1; z < T + 3 && !steep; z += 2) { double was = t.heightAt(tx * T, tz * T + z); for (double x = 2; x < T + 3; x += 2) { const double h = t.heightAt(tx * T + x, tz * T + z), v = t.heightAt(tx * T + x, tz * T + z - 2); if (std::max(std::fabs(h - was), std::fabs(h - v)) > .7) { steep = true; break; } was = h; } } if (!steep) { flat++; done++; continue; } }      // nothing steep: nothing taken out
    std::vector<const std::vector<BTri>*> near; for (int z = -1; z <= 1; z++) for (int x = -1; x <= 1; x++) near.push_back(&build(tz + z, tx + x));
    while (!built.empty() && built.begin()->first < std::make_pair(tz - 1, tx - 1)) built.erase(built.begin());
    const double X0 = tx * T, Z0 = tz * T; std::vector<BCell> G((size_t)N * N); const double BIN = 2; const int B = (int)std::ceil(3 * T / BIN); std::vector<std::vector<const BTri*>> bins; std::vector<std::array<float, 3>> eyes;
    for (auto* l : near) for (const BTri& q : *l) { const float* p = q.p; const double x0 = std::min({p[0], p[3], p[6]}), x1 = std::max({p[0], p[3], p[6]}), z0 = std::min({p[2], p[5], p[8]}), z1 = std::max({p[2], p[5], p[8]}); if (x1 < X0 || x0 > X0 + T || z1 < Z0 || z0 > Z0 + T) continue;
      const double ux = p[3] - p[0], uy = p[4] - p[1], uz = p[5] - p[2], vx = p[6] - p[0], vy = p[7] - p[1], vz = p[8] - p[2], D = ux * vz - uz * vx; if (std::fabs(D) < 1e-7) continue; const double sl = std::hypot((uy * vz - vy * uz) / D, (vy * ux - uy * vx) / D);
      for (int b = std::max(0, (int)std::ceil((z0 - Z0) / STEP - .5)); b < N; b++) { const double z = Z0 + (b + .5) * STEP; if (z > z1) break; for (int a = std::max(0, (int)std::ceil((x0 - X0) / STEP - .5)); a < N; a++) { const double x = X0 + (a + .5) * STEP; if (x > x1) break;
        const double s = ((x - p[0]) * vz - (z - p[2]) * vx) / D, r = (ux * (z - p[2]) - uz * (x - p[0])) / D; if (s < -1e-4 || r < -1e-4 || s + r > 1.0001) continue; BCell& c = G[(size_t)b * N + a]; if (!q.kind) { c.cover = true; continue; } const float y = (float)(p[1] + s * uy + r * vy); if (y > c.top) { c.top = y; c.slope = (float)sl; c.kind = q.kind; } } } }
    std::vector<char> seen(G.size());
    for (int b = 0; b < N; b++) for (int a = 0; a < N; a++) { const BCell& c = G[(size_t)b * N + a]; if (c.kind == 2 && c.slope > .75) sLawn += STEP * STEP;
      if (c.kind == 1) for (int d = 0; d < 4; d++) { const int e = a + (d == 0) - (d == 1), f = b + (d == 2) - (d == 3); if (e < 0 || f < 0 || e >= N || f >= N) continue; const BCell& q = G[(size_t)f * N + e]; if (q.kind != 1 && q.kind && c.top - q.top > 1 && !c.cover && !q.cover) { bool wall = false; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (a + i >= 0 && b + j >= 0 && a + i < N && b + j < N && G[(size_t)(b + j) * N + a + i].cover) wall = true; (wall ? sKept : sTorn) += STEP; break; } }
      if (c.kind || seen[(size_t)b * N + a]) continue;
      std::vector<int> st{b * N + a}, comp; seen[st[0]] = 1; while (!st.empty()) { const int k = st.back(); st.pop_back(); comp.push_back(k); for (int d = 0; d < 4; d++) { const int e = k % N + (d == 0) - (d == 1), f = k / N + (d == 2) - (d == 3); if (e < 0 || f < 0 || e >= N || f >= N) continue; const int j = f * N + e; if (!G[j].kind && G[j].cover == c.cover && !seen[j]) { seen[j] = 1; st.push_back(j); } } }
      const double m2 = comp.size() * STEP * STEP; if (c.cover) { sCover += m2; continue; } Terrain& t = *city.terrain; double lo = 1e9, hi = -1e9, steep = 0; const auto at = [&](int k) { return std::array<double, 3>{X0 + (k % N + .5) * STEP, 0, Z0 + (k / N + .5) * STEP}; };
      for (int k : comp) { const auto p = at(k); const double h = t.heightAt(p[0], p[2]); lo = std::min(lo, h); hi = std::max(hi, h); steep = std::max(steep, std::hypot(t.heightAt(p[0] + .5, p[2]) - t.heightAt(p[0] - .5, p[2]), t.heightAt(p[0], p[2] + .5) - t.heightAt(p[0], p[2] - .5))); }
      if (steep < .5) { sFlat += m2; continue; } sOpen += m2; if (m2 < .5) continue; nOpen++;
      if (bins.empty()) { bins.resize((size_t)B * B); for (auto* l : near) for (const BTri& q : *l) { const float* p = q.p; const auto bi = [&](double v, double o) { return std::clamp((int)std::floor((v - o + T) / BIN), 0, B - 1); }; const int a0 = bi(std::min({p[0], p[3], p[6]}), X0), a1 = bi(std::max({p[0], p[3], p[6]}), X0), b0 = bi(std::min({p[2], p[5], p[8]}), Z0), b1 = bi(std::max({p[2], p[5], p[8]}), Z0);
          for (int y = b0; y <= b1; y++) for (int x = a0; x <= a1; x++) bins[(size_t)y * B + x].push_back(&q); if (q.kind == 1 && std::hypot((p[3] - p[0]), (p[5] - p[2])) > .3) { const float ex = (p[0] + p[3] + p[6]) / 3, ey = (p[1] + p[4] + p[7]) / 3, ez = (p[2] + p[5] + p[8]) / 3; bool nearOne = false; for (auto& e : eyes) if (std::hypot(e[0] - ex, e[2] - ez) < 5) { nearOne = true; break; } if (!nearOne) eyes.push_back({ex, ey + 1.6f, ez}); } } }
      const auto clear = [&](const std::array<float, 3>& e, const std::array<double, 3>& h) { const double dx = h[0] - e[0], dy = h[1] - e[1], dz = h[2] - e[2], L = std::hypot(dx, dz); int was = -1; for (double s = 0; s <= L; s += .5) { const int a = (int)std::floor((e[0] + dx * s / L - X0 + T) / BIN), b = (int)std::floor((e[2] + dz * s / L - Z0 + T) / BIN); if (a < 0 || b < 0 || a >= B || b >= B) return false; if (b * B + a == was) continue; was = b * B + a;
          for (const BTri* q : bins[was]) { const float* p = q->p; const double ax = p[3] - p[0], ay = p[4] - p[1], az = p[5] - p[2], bx = p[6] - p[0], by = p[7] - p[1], bz = p[8] - p[2], cx = dy * bz - dz * by, cy = dz * bx - dx * bz, cz = dx * by - dy * bx, det = ax * cx + ay * cy + az * cz; if (std::fabs(det) < 1e-9) continue; const double tx_ = e[0] - p[0], ty_ = e[1] - p[1], tz_ = e[2] - p[2], u = (tx_ * cx + ty_ * cy + tz_ * cz) / det; if (u < 0 || u > 1) continue; const double gx = ty_ * az - tz_ * ay, gy = tz_ * ax - tx_ * az, gz = tx_ * ay - ty_ * ax, v = (dx * gx + dy * gy + dz * gz) / det; if (v < 0 || u + v > 1) continue; const double r = (bx * gx + by * gy + bz * gz) / det; if (r > .001 && r < .999) return false; } } return true; };
      int see = 0; double best = 1e9; std::array<float, 3> from{}; for (auto& e : eyes) { bool one = false; for (int s = 0; s < 3 && !one; s++) { auto p = at(comp[comp.size() * (2 * s + 1) / 6]); const double d = std::hypot(e[0] - p[0], e[2] - p[2]); if (d > SEE || d < 1) continue; p[1] = t.heightAt(p[0], p[2]); if (clear(e, p)) { one = true; if (d < best) best = d, from = e; } } see += one; }
      if (see) nSeen++, sSeen += m2; const auto p = at(comp[comp.size() / 2]); std::fprintf(o, "%.2f\t%s\t%.6f,%.6f\t%.1f\t%.1f\t%d\t%.1f\t%.6f,%.6f\t%.0f\n", m2, see ? "seen" : "unseen", lat0 + p[2] / KZ, lon0 + p[0] / KX, hi - lo, steep, see, see ? best : 0, see ? lat0 + from[2] / KZ : 0, see ? lon0 + from[0] / KX : 0, see ? std::fmod(std::atan2(p[0] - from[0], p[2] - from[2]) * 180 / M_PI + 360, 360) : 0); }
    if (++done % 50 == 0) std::fprintf(stderr, "%zu/%zu\n", done, want.size()); }
  std::fclose(o); std::printf("TILES %zu OPENm2 %.1f OPENn %d SEENm2 %.1f SEENn %d COVERED %.1f FLAT %.1f TORN %.1f LAWN %.1f WALLED %.1f SKIPPED %zu\n", want.size(), sOpen, nOpen, sSeen, nSeen, sCover, sFlat, sTorn, sLawn, sKept, flat); return 0;
}
