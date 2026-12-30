// surfaces/holes.hpp — the holes of a city (kind Hole of post/surfaces.bin): where the ground is open, how deep the floor lies, and the
// rim. The height field knows nothing of them: it runs on over a hole at the height of its rim. The way in and out is a mapped street that
// goes down through the rim (ride/free_world.hpp `rims`); without one a hole is closed for wheels. Drawn by hole_cut.hpp.
// Not thread safe: one for each thread; the file's bytes are shared.
#pragma once
#include <memory>
#include <unordered_map>
#include "file.hpp"
#include "tune.hpp"

namespace geo {
namespace surfaces {
TUNE(bool, HOLES, true);
TUNE(double, HOLE_RAIL, 1.0);       // m over the ground at the rim that a rider is held back
TUNE(double, HOLE_ON_FLOOR, 1.0);   // m over a hole's floor that still counts as standing on it
TUNE(double, HOLE_TILES, 2000);     // tiles whose lists are kept before it starts afresh

class Holes {
 public:
  using List = std::vector<std::shared_ptr<const Surface>>;
  Holes() = default;
  explicit Holes(std::shared_ptr<const File> f) : file(std::move(f)) {}
  Holes(const Holes& o) : file(o.file), own(o.own) {}          // (without the lists kept so far: `last` points into the other's)
  Holes& operator=(const Holes& o) { if (this != &o) { file = o.file; own = o.own; tiles.clear(); last = nullptr; ex0 = ex1 = ez0 = ez1 = 0; } return *this; }

  /** one that is in no file (tests) */
  void add(Surface s) { s.kind = Kind::Hole; s.box(); own.push_back(std::make_shared<const Surface>(std::move(s))); }

  /** those that reach into the box; each once */
  List in(double x0, double z0, double x1, double z1) const {
    List out;
    const auto take = [&](const List& l) {
      for (const auto& s : l) {
        if (s->x1 < x0 || s->x0 > x1 || s->z1 < z0 || s->z0 > z1) continue;
        bool had = false; for (const auto& o : out) had = had || o->id == s->id;
        if (!had) out.push_back(s);
      }
    };
    take(own);
    if (!HOLES || !file || file->empty()) return out;
    const double T = file->tile();
    for (int a = (int)std::floor(x0 / T); a <= (int)std::floor(x1 / T); a++)
      for (int b = (int)std::floor(z0 / T); b <= (int)std::floor(z1 / T); b++) take(tile(a, b));
    return out;
  }

  /** the hole at a place, or null; floor: its height there */
  const Surface* at(double x, double z, double& floor) const {
    for (const auto& s : own) if (s->covers(x, z, floor)) return s.get();
    if (!HOLES || !file || file->empty()) return nullptr;
    const double T = file->tile();
    for (const auto& s : tile((int)std::floor(x / T), (int)std::floor(z / T))) if (s->covers(x, z, floor)) return s.get();
    return nullptr;
  }

  /** the one question of whatever is put or walks at the ground's height: is the ground open there, under something at y? (the floor and
      what stands on it belong to the hole; y: left out for the ground's own height) */
  bool open(double x, double z, double y = INFINITY) const { double floor; return at(x, z, floor) && y > floor + HOLE_ON_FLOOR; }

  /** the ground for someone at about y: the floor for whoever has come down to it, else what the height field says (nobody falls in) */
  double ground(double x, double z, double y, double field) const {
    double floor; return at(x, z, floor) && floor < field && y < (floor + field) / 2 ? floor : field;
  }

  /** this way (points with x and z, a height each) goes through the air of a hole; one that lies on the floor there is the way down */
  template <class P, class H> bool bars(const P& points, const H& heights, double side = 0) const {   // side: and the two lines this far beside it (the pavements)
    constexpr double STEP = 0.5, ON_FLOOR = 1;
    if (own.empty() && (!HOLES || !file || file->empty())) return false;
    for (size_t i = 0; i + 1 < points.size(); i++) {
      const double ax = points[i].x, az = points[i].z, dx = points[i + 1].x - ax, dz = points[i + 1].z - az;
      if (in(std::min(ax, ax + dx) - side, std::min(az, az + dz) - side, std::max(ax, ax + dx) + side, std::max(az, az + dz) + side).empty()) continue;
      for (double L = std::hypot(dx, dz), s = 0; s <= L; s += STEP) {
        const double u = L > 0 ? s / L : 0; double floor;
        for (int k = 0, n = side > 0 && L > 0 ? 3 : 1; k < n; k++) {
          const double o = k == 0 ? 0 : k == 1 ? side / L : -side / L;
          if (!at(ax + dx * u - dz * o, az + dz * u + dx * o, floor)) continue;
          if (i + 1 >= heights.size() || std::fabs(heights[i] + (heights[i + 1] - heights[i]) * u - floor) > ON_FLOOR) return true;
        }
      }
    }
    return false;
  }

  /** does the box of one of the file's meet this box? (no list made: asked at every step of a rider) */
  bool meets(double x0, double z0, double x1, double z1) const {
    if (x0 >= ex0 && x1 < ex1 && z0 >= ez0 && z1 < ez1) return false;   // (still in the tile last found without one)
    const double T = file->tile();
    const int a0 = (int)std::floor(x0 / T), a1 = (int)std::floor(x1 / T), b0 = (int)std::floor(z0 / T), b1 = (int)std::floor(z1 / T);
    if (a0 == a1 && b0 == b1 && tile(a0, b0).empty()) { ex0 = a0 * T; ex1 = ex0 + T; ez0 = b0 * T; ez1 = ez0 + T; return false; }
    for (int a = a0; a <= a1; a++)
      for (int b = b0; b <= b1; b++)
        for (const auto& s : tile(a, b)) if (!(s->x1 < x0 || s->x0 > x1 || s->z1 < z0 || s->z0 > z1)) return true;
    return false;
  }

  /** every side of a rim within R of a place: fn(ax, az, bx, bz, px, pz, distance, floor), p the nearest point */
  template <class F> void rims(double x, double z, double R, F&& fn) const {
    if (own.empty() && (!HOLES || !file || file->empty() || !meets(x - R, z - R, x + R, z + R))) return;   // (the way out where none is near)
    for (const auto& s : in(x - R, z - R, x + R, z + R)) for (const auto& r : s->rings)
      for (size_t n = r.size(), i = 0, j = n - 2; i < n; j = i, i += 2) {
        const double ax = s->x + r[j], az = s->z + r[j + 1], bx = s->x + r[i], bz = s->z + r[i + 1];
        const double dx = bx - ax, dz = bz - az, l = dx * dx + dz * dz; if (l < 1e-6) continue;
        const double t = std::clamp(((x - ax) * dx + (z - az) * dz) / l, 0., 1.), px = ax + dx * t, pz = az + dz * t;
        const double d = std::hypot(x - px, z - pz); if (d <= R) fn(ax, az, bx, bz, px, pz, d, s->plane(px, pz));
      }
  }

 private:
  std::shared_ptr<const File> file; List own;
  mutable double ex0 = 0, ex1 = 0, ez0 = 0, ez1 = 0;
  mutable std::unordered_map<int64_t, List> tiles; mutable int64_t lastKey = 0; mutable const List* last = nullptr;
  const List& tile(int a, int b) const {
    const int64_t key = ((int64_t)a << 32) ^ (uint32_t)b;
    if (last && key == lastKey) return *last;
    auto it = tiles.find(key);
    if (it == tiles.end()) {
      if (tiles.size() >= (size_t)HOLE_TILES) tiles.clear();
      List l; for (uint32_t i : file->in(a, b)) if (auto s = file->read(i)) if (s->kind == Kind::Hole) l.push_back(std::move(s));
      it = tiles.emplace(key, std::move(l)).first;
    }
    lastKey = key; last = &it->second; return it->second;
  }
};

}  // namespace surfaces
}  // namespace geo
