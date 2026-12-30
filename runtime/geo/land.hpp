// land.hpp — what stands on empty ground (rail land, yards): stacks of shipping containers, lamp masts. Placed by tools/land (`bake`) where 2 m of road, rail, house and water are clear, and read from
// assets/land/<city>.txt: rows "kind x z yaw tone level". INVENTED: no map says that these containers are there. The ground itself: code() in the ground mesh's colour, shaders/land.gdshaderinc. GP_LAND=0: none of it.
// Both the drawing (ground_port.h) and the free rider (ride/free_world.hpp) ask at(key), so what is seen is what is solid.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "furniture_marks.hpp"
#include "tune.hpp"
namespace geo { namespace land {
TUNE(double, CONT_H, 2.59); TUNE(double, CONT_W, 2.44); TUNE(double, CONT_L40, 12.19); TUNE(double, CONT_L20, 6.06); TUNE(double, MAST_H, 18);
enum Ground : int { BALLAST = 8, CARPARK = 9 };   // on from the setts' kinds 0 to 7 (setts.hpp code())
struct Thing { int kind = 0; double x = 0, z = 0, yaw = 0; int tone = 0, level = 0; };   // kind 0: 40 ft, 1: 20 ft, 2: mast
inline bool on() { static const bool q = [] { const char* e = std::getenv("GP_LAND"); return !(e && std::string(e) == "0"); }(); return q; }
using Tiles = std::map<std::pair<int, int>, std::vector<Thing>>;
inline std::mutex& guard() { static std::mutex m; return m; }
inline std::shared_ptr<const Tiles>& store() { static std::shared_ptr<const Tiles> s; return s; }
inline void load(const std::string& file, double tile) {
  auto t = std::make_shared<Tiles>(); if (on()) if (FILE* f = std::fopen(file.c_str(), "r")) { Thing q; while (std::fscanf(f, "%d %lf %lf %lf %d %d", &q.kind, &q.x, &q.z, &q.yaw, &q.tone, &q.level) == 6) (*t)[{(int)std::floor(q.x / tile), (int)std::floor(q.z / tile)}].push_back(q); std::fclose(f); }
  std::lock_guard<std::mutex> l(guard()); store() = t;
}
inline std::vector<Thing> at(const std::string& key) {
  std::shared_ptr<const Tiles> t; { std::lock_guard<std::mutex> l(guard()); t = store(); } int x, z; if (!t || (std::sscanf(key.c_str(), "%d,%d", &x, &z) != 2 && std::sscanf(key.c_str(), "%d_%d", &x, &z) != 2)) return {};
  const auto it = t->find({x, z}); return it == t->end() ? std::vector<Thing>{} : it->second;
}
/** weathered paint: ox red, rust, blue, dark blue, green, grey, white, orange */
inline fine::Tint paint(int tone) { static const double P[8][3] = {{.26, .07, .05}, {.29, .13, .07}, {.07, .17, .30}, {.05, .08, .17}, {.07, .20, .14}, {.27, .28, .28}, {.40, .40, .38}, {.38, .16, .04}}; const auto& p = P[tone & 7]; const double k = .82 + .06 * ((tone >> 3) & 7); return {p[0] * k, p[1] * k, p[2] * k}; }
inline void marks(const std::string& key, std::vector<fine::Mark>& out) {
  for (const Thing& t : at(key)) { fine::Mark m; m.kind = t.kind == 0 ? fine::CONTAINER : t.kind == 1 ? fine::CONTAINER20 : fine::YARD_MAST; m.x = t.x; m.z = t.z; m.y = t.level * CONT_H; m.yaw = t.yaw; m.a = m.b = paint(t.tone); out.push_back(m); }
}
/** put(ring, high): the outline of each thing that stands on the ground, and how high it blocks */
template <class F> void solids(const std::string& key, const F& put) {
  for (const Thing& t : at(key)) if (!t.level) { const double a = t.kind == 0 ? CONT_L40 / 2 : t.kind == 1 ? CONT_L20 / 2 : .3, b = t.kind == 2 ? .3 : CONT_W / 2, c = std::cos(t.yaw), s = std::sin(t.yaw); std::vector<double> r;
    for (auto& q : {std::pair<double, double>{-a, -b}, {a, -b}, {a, b}, {-a, b}}) { r.push_back(t.x + q.first * c + q.second * s); r.push_back(t.z - q.first * s + q.second * c); } put(r, t.kind == 2 ? 6.0 : CONT_H); }
}
} }  // namespace geo::land
