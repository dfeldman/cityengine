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
  /** only the file's surfaces of one kind */
  Surfaces(std::shared_ptr<const File> f, Kind k) : file(std::move(f)), one(true), kind(k) {}
  /** what was added is kept, the file is another */
  void read(Surfaces from) { file = std::move(from.file); one = from.one; kind = from.kind; tiles.clear(); last = nullptr; }

  /** one that is in no file: a model's own floor */
  void add(Surface s) { s.box(); ownAt.take(s); own.push_back(std::make_shared<const Surface>(std::move(s))); }
  bool empty() const { return own.empty() && (!file || file->empty()); }
  const List& added() const { return own; }

  /** the file's surfaces that reach into the tile of a place */
  const List& near(double x, double z) const { return tileAt(x, z).list; }
  /** where a list's surfaces lie: their boxes side by side, and one round all, so that a place far from all of them costs next to nothing */
  struct Boxes {
    struct Box { double x0, x1, z0, z1; bool has(double x, double z) const { return x >= x0 && x <= x1 && z >= z0 && z <= z1; } };
    Box all{1e18, -1e18, 1e18, -1e18}; std::vector<Box> each;
    void take(const Surface& s) {
      each.push_back({s.x0, s.x1, s.z0, s.z1});
      all = {std::min(all.x0, s.x0), std::max(all.x1, s.x1), std::min(all.z0, s.z0), std::max(all.z1, s.z1)};
    }
  };
  struct Tile { List list; Boxes at; };
  const Tile& tileAt(double x, double z) const {
    static const Tile none; if (!file || file->empty()) return none;
    if (last && x >= lx0 && x < lx1 && z >= lz0 && z < lz1) return *last;
    const int tx = (int)std::floor(x / file->tile()), tz = (int)std::floor(z / file->tile());
    const int64_t key = ((int64_t)tx << 32) ^ (uint32_t)tz;
    auto it = tiles.find(key);
    if (it == tiles.end()) {
      if (tiles.size() >= (size_t)TILES_KEPT) tiles.clear();
      Tile l; for (uint32_t i : file->in(tx, tz)) if (auto s = file->read(i)) if (!one || s->kind == kind) l.at.take(*s), l.list.push_back(std::move(s));
      it = tiles.emplace(key, std::move(l)).first;
    }
    const double T = file->tile(); lx0 = tx * T; lx1 = lx0 + T; lz0 = tz * T; lz1 = lz0 + T; last = &it->second; return it->second;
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

  /** is a place within a deck, or a house on one; over: how far above its top still counts. withFile false: of the added ones alone */
  bool solid(double x, double y, double z, double over = 0.1, bool withFile = true) const {
    bool in = false; const auto ask = [&](const Surface& q, double top) { in = in || (q.kind == Kind::Deck && y < top + over && y > top - q.thick); };
    if (withFile) { each(x, z, ask); return in; }
    Surfaces::ask(own, ownAt, x, z, ask); return in;
  }

  /** is the drawn ground open here: a hole, or a tunnel whose roof would stand out of the ground (its mouth) */
  bool cutsGround(double x, double z, double ground) const {
    bool cut = false;
    each(x, z, [&](const Surface& q, double y) { cut = cut || q.kind == Kind::Hole || (q.kind == Kind::Tunnel && ground < y + q.clear); });
    return cut;
  }

 private:
  std::shared_ptr<const File> file; List own; bool one = false; Kind kind = Kind::Plaza;
  Boxes ownAt;
  mutable std::unordered_map<int64_t, Tile> tiles; mutable const Tile* last = nullptr; mutable double lx0 = 0, lx1 = 0, lz0 = 0, lz1 = 0;   // the tile last asked for, and its square
  template <class F> void each(double x, double z, F&& f) const {
    ask(own, ownAt, x, z, f); const Tile& t = tileAt(x, z); ask(t.list, t.at, x, z, f);
  }
  template <class F> static void ask(const List& l, const Boxes& b, double x, double z, F&& f) {
    if (!b.all.has(x, z)) return;
    double y; for (size_t i = 0; i < l.size(); i++) if (b.each[i].has(x, z) && l[i]->covers(x, z, y)) f(*l[i], y);
  }
};

}  // namespace surfaces
}  // namespace geo
