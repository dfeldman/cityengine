// surfaces/surfaces.hpp — the one question: what can be stood on at x, z near the height y, and what hangs over it. Not thread safe: each
// thread's Terrain or world has its own Surfaces; the file's bytes are shared.
#pragma once
#include <memory>
#include <unordered_map>
#include "file.hpp"
#include "tune.hpp"

namespace geo {
namespace surfaces {
TUNE(double, STEP, 0.6);        // m one gets up without a ramp: a surface higher than nearY + STEP is overhead, not underfoot
TUNE(double, TILES_KEPT, 400);  // unpacked tiles a Surfaces holds before it starts afresh

struct Stand {
  bool ok = false, wall = false;               // wall: a house stands here on a deck
  double y = 0; Kind kind = Kind::Plaza; int tag = 0;
  double over = 1e9;                           // the underside of the lowest thing above
  const Surface* what = nullptr;               // null: the bare ground
};

class Surfaces {
 public:
  using List = std::vector<std::shared_ptr<const Surface>>;
  Surfaces() = default;
  explicit Surfaces(std::shared_ptr<const File> f) : file(std::move(f)) {}

  /** one that is in no file: a model's own floor */
  void add(Surface s) { s.box(); own.push_back(std::make_shared<const Surface>(std::move(s))); }
  bool empty() const { return own.empty() && (!file || file->empty()); }
  const List& added() const { return own; }

  /** the file's surfaces that reach into the tile of a place */
  const List& near(double x, double z) const {
    static const List none; if (!file || file->empty()) return none;
    const int tx = (int)std::floor(x / file->tile()), tz = (int)std::floor(z / file->tile());
    const int64_t key = ((int64_t)tx << 32) ^ (uint32_t)tz;
    if (last && key == lastKey) return *last;
    auto it = tiles.find(key);
    if (it == tiles.end()) {
      if (tiles.size() >= (size_t)TILES_KEPT) tiles.clear();
      List l; for (uint32_t i : file->in(tx, tz)) if (auto s = file->read(i)) l.push_back(std::move(s));
      it = tiles.emplace(key, std::move(l)).first;
    }
    lastKey = key; last = &it->second; return it->second;
  }

  /** ground: the height field there (plazas are part of it: plaza.hpp); NAN: do not count it. step: how far up counts as underfoot */
  Stand at(double x, double z, double nearY, double ground = NAN, double step = STEP) const {
    Stand s; bool open = false;
    each(x, z, [&](const Surface& q, double y) {
      if (q.kind == Kind::Plaza) return;
      if (q.kind == Kind::Hole) open = true;
      if (q.wall) { if (nearY < y - 0.1 && nearY >= y - q.thick) s.wall = true; return; }
      if (y > nearY + step) { if (q.kind == Kind::Deck) s.over = std::min(s.over, y - q.thick); return; }
      if (s.ok && s.y >= y) return;
      s.ok = true; s.y = y; s.kind = q.kind; s.tag = q.tag; s.what = &q;
    });
    if (std::isnan(ground) || open) return s;
    const bool below = s.ok && s.kind == Kind::Tunnel && nearY + step < s.y + s.what->clear && ground > s.y + s.what->clear;
    if (below) s.over = std::min(s.over, s.y + s.what->clear);
    else if (ground <= nearY + step && (!s.ok || ground > s.y)) { s.ok = true; s.y = ground; s.kind = Kind::Plaza; s.tag = 0; s.what = nullptr; }
    return s;
  }

  /** is a place within a deck, or a house on one; over: how far above its top still counts */
  bool solid(double x, double y, double z, double over = 0.1) const {
    bool in = false;
    each(x, z, [&](const Surface& q, double top) { in = in || (q.kind == Kind::Deck && y < top + over && y > top - q.thick); });
    return in;
  }

  /** is the drawn ground open here: a hole, or a tunnel whose roof would stand out of the ground (its mouth) */
  bool cutsGround(double x, double z, double ground) const {
    bool cut = false;
    each(x, z, [&](const Surface& q, double y) { cut = cut || q.kind == Kind::Hole || (q.kind == Kind::Tunnel && ground < y + q.clear); });
    return cut;
  }

 private:
  std::shared_ptr<const File> file; List own;
  mutable std::unordered_map<int64_t, List> tiles; mutable int64_t lastKey = 0; mutable const List* last = nullptr;
  template <class F> void each(double x, double z, F&& f) const {
    double y; for (const List* l : {&own, &near(x, z)}) for (const auto& s : *l) if (s->covers(x, z, y)) f(*s, y);
  }
};

}  // namespace surfaces
}  // namespace geo
