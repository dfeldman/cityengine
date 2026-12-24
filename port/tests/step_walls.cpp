// step_walls — the unmapped retaining walls of a whole city (geo/step_walls.hpp): metres laid and refused, time a tile, the 20 longest, and ride edges they lie across (must be 0; bridges over a wall apart).
//   tools/ml1.sh build step_walls -Itests ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce bin/step_walls paris-centre'   (ALL=1 every wall piece)
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <map>
#include <set>
#include <fstream>
#include <sstream>
#include "city_data.hpp"
#include "ride/ridebin.hpp"
#include "ride/stairs.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "paris-centre", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine", dir = root + "/public/cities/" + name + "/v3";
  tune::load(root + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  if (std::getenv("STEPWALLS")) stepwall::ON = true;
  CityData cd; cd.setup(root, name); std::vector<std::pair<int, int>> ks; for (const Json& t : cd.index["tiles"].a) ks.push_back({(int)t["tx"].n, (int)t["ty"].n});
  stepwall::Stat S; double ms = 0, worst = 0; int tiles = 0, with = 0; std::vector<QuayWall> all; double kind[4] = {0, 0, 0, 0}; const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  int wrong = 0; for (size_t i = 0; i < ks.size(); i += 64) { std::vector<std::pair<int, int>> some(ks.begin() + i, ks.begin() + std::min(ks.size(), i + 64)); for (auto& lt : cd.readSome(some)) if (lt.present) { const auto t0 = std::chrono::steady_clock::now(); auto w = stepwall::find(lt.t, &S); const double d = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); ms += d; worst = std::max(worst, d); tiles++; with += !w.empty();
      WallGround g(w); for (auto& q : w) { const double L = std::hypot(q.bx - q.ax, q.bz - q.az), nx = (q.bz - q.az) / L, nz = -(q.bx - q.ax) / L; if (g.side((q.ax + q.bx) / 2 + nx * 1.3, (q.az + q.bz) / 2 + nz * 1.3, 1) != 1 || !(q.top > q.low)) wrong++; kind[q.found] += L; } all.insert(all.end(), w.begin(), w.end()); } }
  std::printf("%s: %d tiles, %d with walls, %.0f m laid (limestone %.0f, rendered %.0f, concrete %.0f) of %.0f m of step; refused: short %.0f, crooked %.0f, slopes %.0f; %.2f ms a tile, worst %.1f; wrong side %d\n", name.c_str(), tiles, with, S.laid, kind[1], kind[2], kind[3], S.cand, S.shortRun, S.wiggle, S.sloped, ms / std::max(1, tiles), worst, wrong);
  // joined into walls: a piece's end is the next one's start
  std::map<std::pair<long, long>, size_t> from; const auto K = [](double x, double z) { return std::make_pair(std::lround(x), std::lround(z)); }; for (size_t i = 0; i < all.size(); i++) from[K(all[i].ax, all[i].az)] = i; std::vector<char> hasPrev(all.size(), 0), seen(all.size(), 0); const auto nextOf = [&](size_t i) -> long { for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { auto k = K(all[i].bx, all[i].bz); auto it = from.find({k.first + a, k.second + b}); if (it != from.end() && it->second != i && std::hypot(all[it->second].ax - all[i].bx, all[it->second].az - all[i].bz) < 1) return (long)it->second; } return -1; };
  for (size_t i = 0; i < all.size(); i++) if (long n = nextOf(i); n >= 0) hasPrev[n] = 1; struct Run { double len, hi; size_t a, b, m; }; std::vector<Run> runs; for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i < all.size(); i++) { if (seen[i] || (!pass && hasPrev[i])) continue; Run r{0, 0, i, i, i}; std::vector<size_t> c; for (long k = (long)i; k >= 0 && !seen[k]; k = nextOf(k)) { seen[k] = 1; r.len += std::hypot(all[k].bx - all[k].ax, all[k].bz - all[k].az); r.hi = std::max(r.hi, all[k].top - all[k].low); r.b = k; c.push_back(k); } r.m = c[c.size() / 2]; runs.push_back(r); }
  std::sort(runs.begin(), runs.end(), [](auto& a, auto& b) { return a.len > b.len; }); std::printf("%zu walls\n", runs.size()); for (size_t i = 0; i < std::min<size_t>(runs.size(), std::getenv("N") ? std::atoi(std::getenv("N")) : 20); i++) { const auto& r = runs[i]; const QuayWall& m = all[r.m]; std::printf("LONG %.0f m, %.1f high, middle %.6f,%.6f (x %.0f z %.0f)\n", r.len, r.hi, lat0 - m.az / KZ, lon0 + m.ax / KX, m.ax, m.az); }
  if (std::getenv("ALL")) for (auto& q : all) std::printf("W %.2f %.2f %.2f %.2f %.2f %.2f %d\n", q.ax, q.az, q.bx, q.bz, q.low, q.top, q.found);
  std::unordered_map<int64_t, std::vector<size_t>> at; const auto cell = [](double v) { return (int)std::floor(v / 16); }; for (size_t i = 0; i < all.size(); i++) for (int a = cell(std::min(all[i].ax, all[i].bx)); a <= cell(std::max(all[i].ax, all[i].bx)); a++) for (int b = cell(std::min(all[i].az, all[i].bz)); b <= cell(std::max(all[i].az, all[i].bz)); b++) at[stepwall::Segs::key(a, b)].push_back(i);
  const ride::RideGraph g = ride::loadRide(dir); int bad = 0, over = 0; const auto o = [](double ax, double az, double bx, double bz, double x, double z) { return (bx - ax) * (z - az) - (bz - az) * (x - ax); };
  for (const auto& e : g.edgeList) { const size_t n = e.points.size(); for (size_t i = 1; i < n; i++) { const double ax = e.points[i - 1].x, az = e.points[i - 1].z, bx = e.points[i].x, bz = e.points[i].z; std::set<size_t> c; const int m = std::max(1, (int)std::ceil(std::hypot(bx - ax, bz - az) / 4)); for (int k = 0; k <= m; k++) { auto it = at.find(stepwall::Segs::key(cell(ax + (bx - ax) * k / m), cell(az + (bz - az) * k / m))); if (it != at.end()) c.insert(it->second.begin(), it->second.end()); }
      for (size_t q : c) { const QuayWall& w = all[q]; const double s0 = o(ax, az, bx, bz, w.ax, w.az), s1 = o(ax, az, bx, bz, w.bx, w.bz), s2 = o(w.ax, w.az, w.bx, w.bz, ax, az), s3 = o(w.ax, w.az, w.bx, w.bz, bx, bz); if (s0 * s1 > 0 || s2 * s3 > 0 || s2 == s3) continue; const double u = s2 / (s2 - s3), y = e.heights.size() == n ? e.heights[i - 1] + (e.heights[i] - e.heights[i - 1]) * u : NAN; if (y >= w.top + 1.5 || y < w.low - 2) { over++; continue; } if (bad++ < 12) std::printf("ACROSS x %.1f z %.1f ride at %.1f, wall %.1f to %.1f\n", ax + (bx - ax) * u, az + (bz - az) * u, y, w.low, w.top); } } }
  std::printf("ride edges crossing a wall: %d (over or under it: %d)\n", bad, over);
}
