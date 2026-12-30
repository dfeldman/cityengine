// treekit/tree.hpp — tools/treekit/tree.py: generators linked parent to child (trunk, boughs, branches, twigs, leaves)
#pragma once
#include <deque>
#include <memory>

#include "mesh.hpp"

namespace geo {
namespace treekit {

constexpr double GOLDEN = 137.508 * DEG2RAD;  // tree.py:27 np.deg2rad(137.508)

struct Node {  // tree.py:30
  int level = 0;
  Spine spine;
  Node* parent = nullptr;
  double t = 0;
  int index = 0;
  double radius = 0;
  double size = 0;
  double hidden = 0;
  bool trunk = false, mesh = true, keep = true, drawn = true;
  std::vector<Node*> children;
};

struct Leaf {  // tree.py:47
  V3 pos, along, across, normal;
  double width = 0, height = 0, fold = 0;
  int cell = 0;
  V4 color{};
  double hidden = 0, order = 0;
  Node* node = nullptr;
  bool keep = true;
  double grow = 1.0;
};

struct Tree {  // tree.py:65
  Json spec;
  int64_t seed = 0;
  double height = 0;
  std::vector<std::unique_ptr<Node>> nodes;
  std::deque<Leaf> leaves;  // (not a vector: half a million of 200 bytes, twice while it grew, 120 MB for a moment)
  V3 crown_center;
  double crown_radius = 0;
  int cells = 2;
};

struct Envelope {  // tree.py:81
  double base, top, width;
  Curve profile;
  V3 center;
  Envelope(const Json& spec, double height) {
    base = getnum(spec, "base", 0.3) * height;
    top = getnum(spec, "top", 1.05) * height;
    width = getnum(spec, "width", 0.4) * height;
    profile = Curve::of(getj(spec, "profile", "[0.5, 0.9, 1.0, 0.85, 0.4]"));
    center = V3{0.0, 0.0, (base + top) / 2};
  }
  double radius_at(double z) const {
    if (top <= base) return 0.0;
    double u = (z - base) / (top - base);
    if (u < 0 || u > 1) return 0.0;
    return width * profile(u);
  }
  bool inside(V3 p, double slack = 1.0) const {
    double r = radius_at(p.z);
    return std::hypot(p.x, p.y) <= r * slack;
  }
  double depth(V3 p) const {
    double r = radius_at(p.z);
    if (r <= 1e-6) return 0.0;
    return clip(1 - std::hypot(p.x, p.y) / r, 0, 1);
  }
};

// ---------------------------------------------------------------- distribution (tree.py:113)

inline std::vector<double> distribute(const std::string& mode, double parent_len, const Json& spec, Generator& rng) {
  double first = getnum(spec, "first", 0.0), last = getnum(spec, "last", 1.0);
  double span = std::max(last - first, 0.0);
  int64_t n;
  if (mode == "absolute") {
    n = pyroundi(Param::get(spec, "count", "4").at(0.5, rng));
  } else if (mode == "interval") {
    double step = std::max(Param::get(spec, "spacing", "0.5").at(0.5, rng), 0.01);
    n = (int64_t)(parent_len * span / step);
  } else {
    double density = Param::get(spec, "density", "3.0").at(0.5, rng);
    n = pyroundi(density * parent_len * span);
  }
  n = std::max<int64_t>(n, (int64_t)getnum(spec, "min", 0));
  if (n <= 0 || span <= 0) return {};
  double jitter = getnum(spec, "jitter", 0.6);
  std::vector<double> u((size_t)n);
  for (auto& x : u) x = rng.uniform(-0.5, 0.5);  // rng.uniform(-0.5, 0.5, n)
  std::vector<double> ts;
  for (int64_t i = 0; i < n; i++) {
    double v = first + span * (((double)i + 0.5) + u[i] * jitter) / (double)n;
    ts.push_back(clip(v, first, last));
  }
  return ts;
}

inline std::vector<std::pair<double, double>> whorls(double parent_len, const Json& spec, Generator& rng) {  // tree.py:134
  double first = getnum(spec, "first", 0.1), last = getnum(spec, "last", 0.98);
  double step = std::max(Param::get(spec, "step", "0.6").at(0.5, rng), 0.05);
  Param per = Param::get(spec, "per_whorl", "[5, 1]");
  double jitter = getnum(spec, "jitter", 0.25);
  std::vector<std::pair<double, double>> out;
  double s = first * parent_len;
  double phase = rng.uniform(0, 2 * PI);
  while (s <= last * parent_len) {
    double t = s / parent_len;
    int64_t n = std::max<int64_t>(1, pyroundi(per.at(t, rng)));
    phase += GOLDEN;
    for (int64_t i = 0; i < n; i++) {
      double tt = clip(t + rng.uniform(-0.01, 0.01), first, last);
      double rr = phase + (double)(i * 2) * PI / (double)n + rng.uniform(-0.25, 0.25);
      out.push_back({tt, rr});
    }
    s += step * (1 + rng.uniform(-jitter, jitter));
  }
  return out;
}

inline std::vector<double> roll_angles(int n, const Json& spec, Generator& rng) {  // tree.py:159
  std::string mode = spec.has("mode") ? spec["mode"].str() : "spiral";
  double var = deg2rad(getnum(spec, "var", 20));
  double start = rng.uniform(0, 2 * PI);
  std::vector<double> out;
  for (int i = 0; i < n; i++) {
    double a;
    if (mode == "opposite") a = start + (double)(i / 2) * PI / 2 + (double)(i % 2) * PI;
    else if (mode == "alternate") a = start + (double)i * PI + (double)(i / 2) * deg2rad(60);
    else a = start + (double)i * GOLDEN;
    out.push_back(a + rng.uniform(-var, var));
  }
  return out;
}

// ---------------------------------------------------------------- growing levels

// tree.py:178 _leaf_spec_defaults, as a typed struct (defaults identical)
struct LeafSpec {
  std::string mode = "cluster";
  Json size;
  double aspect = 1.0, spacing = 0.25, tip = 2, first = 0.3, fold = 0, overlap = 1.7, width = 0.6, cross = 0.0, droop = 0.0,
         leader = 0.0, tilt = 30, outward = 0.5, up = 0.3, anchor = 0.1, ao = 0.3, hue_var = 0.06, edge_lift = 0.5, scatter = 0.6,
         bough_first = 0.45, size_min = 0.55, light_var = 0.12, warm = 0.0;
  int cells = 2;
  bool hasLevels = false;
  std::vector<int> levels;
  V3 tint{1.0, 1.0, 1.0};
  bool none = false;
  explicit LeafSpec(const Json& s) {
    size = getj(s, "size", "[0.07, 0.015]");
    if (s.type == Json::Obj) {
      if (s.has("mode")) mode = s["mode"].str();
      aspect = getnum(s, "aspect", aspect); spacing = getnum(s, "spacing", spacing); tip = getnum(s, "tip", tip);
      first = getnum(s, "first", first); fold = getnum(s, "fold", fold); overlap = getnum(s, "overlap", overlap);
      width = getnum(s, "width", width); cross = getnum(s, "cross", cross); droop = getnum(s, "droop", droop);
      leader = getnum(s, "leader", leader); tilt = getnum(s, "tilt", tilt); outward = getnum(s, "outward", outward);
      up = getnum(s, "up", up); anchor = getnum(s, "anchor", anchor); ao = getnum(s, "ao", ao);
      hue_var = getnum(s, "hue_var", hue_var); edge_lift = getnum(s, "edge_lift", edge_lift); scatter = getnum(s, "scatter", scatter);
      bough_first = getnum(s, "bough_first", bough_first); size_min = getnum(s, "size_min", size_min);
      light_var = getnum(s, "light_var", light_var); warm = getnum(s, "warm", warm);
      cells = (int)getnum(s, "cells", cells);
      const Json* lv = s.find("levels");
      if (lv && lv->type == Json::Arr) { hasLevels = true; for (auto& e : lv->a) levels.push_back((int)e.n); }
      const Json* ti = s.find("tint");
      if (ti && ti->type == Json::Arr && ti->a.size() == 3) tint = V3{ti->a[0].n, ti->a[1].n, ti->a[2].n};
      none = getbool(s, "none", false);
    }
  }
};

inline V3 _child_direction(V3 parent_tangent, V3 parent_normal, double angle, double roll) {  // tree.py:189
  V3 n = rotate(parent_normal, parent_tangent, roll);
  return normalize(parent_tangent * std::cos(angle) + n * std::sin(angle));
}

// tree.py:195. Returns null when pruned away.
inline std::unique_ptr<Node> _grow_branch(const Json& ls, Node* parent, double t, double roll, int level, int index, double tree_height,
                                          const Envelope* envelope, int64_t seed) {
  Generator rng = stream(seed, {level + 1, index, 1});
  Spine::At pa = parent->spine.at(t);
  V3 p = pa.p, tg = pa.tg, nm = pa.nm;
  double pr = pa.r;
  double angle = deg2rad(Param::get(ls, "angle", "[55, 12]").at(t, rng));
  V3 direction = _child_direction(tg, nm, angle, roll);
  double length;
  if (ls.has("length_abs")) length = Param::of(ls["length_abs"]).at(t, rng) * tree_height;
  else length = Param::get(ls, "length", "[0.5, 0.1]").at(t, rng) * parent->spine.length;
  length = std::max(length, 0.02);
  double ratio = Param::get(ls, "radius", "[0.5, 0.1]").at(t, rng);
  double radius = std::min(pr * ratio, pr * 0.85);
  radius = std::max(radius, getnum(ls, "tip", 0.004));
  double tip = getnum(ls, "tip", 0.004);
  Curve taper = Curve::of(getj(ls, "taper", "[1.0, 0.75, 0.45, 0.15]"));
  Param tropism = Param::get(ls, "tropism", "0.0");
  Curve tro(tropism.curve.t, tropism.curve.v);
  if (tropism.var != 0.0) { double j = rng.uniform(-tropism.var, tropism.var); for (auto& x : tro.v) x += j; }
  double seg_len = getnum(ls, "segment", 0.6);
  int segments = (int)std::min<double>(std::max<double>(pyround(length / seg_len), (double)(int)getnum(ls, "min_segments", 2)), 24.0);
  Generator srng = stream(seed, {level + 1, index, 2});
  Spine spine = grow(p, direction, length, segments, radius, tip, taper, tro, getnum(ls, "wander", 0.3), getnum(ls, "gnarl", 0.0),
                     getnum(ls, "return", 0.0), srng);
  if (envelope && getbool(ls, "prune", true)) {
    double slack = getnum(ls, "slack", 1.0);
    double keep = 1.0;
    for (size_t i = 1; i < spine.points.size(); i++)
      if (!envelope->inside(spine.points[i], slack)) { keep = ((double)i - 0.5) / (double)(spine.points.size() - 1); break; }
    if (keep < getnum(ls, "min_keep", 0.35)) return nullptr;
    if (keep < 1.0) spine = spine.truncated(keep);
  }
  auto node = std::make_unique<Node>();
  node->level = level; node->spine = spine; node->parent = parent; node->t = t; node->index = index; node->radius = radius;
  node->mesh = getbool(ls, "mesh", true);
  node->size = spine.length * radius;
  return node;
}

// tree.py:236 the trunk, and its leaders if it splits. Level 0, all flagged trunk.
inline void _grow_trunk(Tree& tree, const Json& spec, double height, int64_t seed) {
  Json ts = spec.has("trunk") ? spec["trunk"] : Json::object();
  Generator rng = stream(seed, {0, 0, 1});
  double radius = Param::get(ts, "radius", "0.02").at(0.5, rng) * height;
  double tip = getnum(ts, "tip", 0.02);
  Curve taper = Curve::of(getj(ts, "taper", "[1.0, 0.85, 0.7, 0.5, 0.25]"));
  Param tropism = Param::get(ts, "tropism", "0.3");
  double seg_len = getnum(ts, "segment", 0.5);
  const Json* splits = ts.find("splits");
  double lean = deg2rad(Param::get(ts, "lean", "[0, 4]").at(0.5, rng));
  V3 d0 = rotate(UP, V3{1.0, 0.0, 0.0}, lean);
  d0 = rotate(d0, UP, has(ts, "lean_dir") ? deg2rad(getnum(ts, "lean_dir", 0)) : rng.uniform(0, 2 * PI));
  bool haveSplit = false;
  double split_at = 0;
  int n_leaders = 0;
  if (splits && truthy(*splits)) {
    n_leaders = (int)pyroundi(Param::get(*splits, "count", "0").at(0.5, rng));
    if (n_leaders >= 2) { haveSplit = true; split_at = clip(Param::get(*splits, "at", "[0.5, 0.1]").at(0.5, rng), 0.15, 0.9); }
  }
  double length = !haveSplit ? height : height * split_at;
  int segments = std::max(4, (int)pyroundi(length / seg_len));
  Curve tp = !haveSplit ? taper : Curve::of(Json::parse("[1.0, 0, 0]"));
  if (haveSplit) { tp = Curve({0.0, 0.5, 1.0}, {1.0, taper(split_at * 0.5), taper(split_at)}); }
  Generator trng = stream(seed, {0, 0, 2});
  Spine spine = grow(V3{0, 0, 0}, d0, length, segments, radius, !haveSplit ? tip : radius * 0.6, tp, tropism.curve,
                     getnum(ts, "wander", 0.15), getnum(ts, "gnarl", 0.0), getnum(ts, "return", 0.0), trng);
  auto trunk = std::make_unique<Node>();
  trunk->level = 0; trunk->spine = spine; trunk->parent = nullptr; trunk->t = 0.0; trunk->index = 0; trunk->radius = radius; trunk->trunk = true;
  trunk->size = 1e9;
  Node* tr = trunk.get();
  tree.nodes.push_back(std::move(trunk));
  if (!haveSplit) return;
  // leaders: the trunk continues as n thinner trunks (Leonardo: their sections add up to the cut section)
  Spine::At e = tr->spine.at(1.0);
  V3 p = e.p, tg = e.tg, nm = e.nm;
  double pr = tr->spine.radii.back();
  std::vector<double> weights;
  for (int i = 0; i < n_leaders; i++) weights.push_back(rng.uniform(0.7, 1.3));
  double wsum = np_sum(weights);
  for (auto& w : weights) w /= wsum;
  std::vector<double> rolls;
  if (n_leaders > 2) {
    Json rj = Json::object(); rj.set("mode", "spiral"); rj.set("var", 15);
    rolls = roll_angles(n_leaders, rj, rng);
  } else {
    for (int i = 0; i < n_leaders; i++) rolls.push_back(rng.uniform(0, 2 * PI) + (double)i * PI);
  }
  Param angle_p = Param::get(*splits, "angle", "[25, 8]");
  for (int i = 0; i < n_leaders; i++) {
    Generator lr = stream(seed, {0, i + 1, 1});
    double r_i = pr * std::sqrt(weights[i]);
    double ang = deg2rad(angle_p.at(0.5, lr));
    if (i == 0 && getbool(*splits, "extend", true)) ang *= 0.35;
    V3 d = _child_direction(tg, nm, ang, rolls[i]);
    double l_i = height * (1 - split_at) * Param::get(*splits, "length", "[1.0, 0.15]").at(0.5, lr) *
                 (i == 0 ? 1.0 : clip(weights[i] * (double)n_leaders, 0.6, 1.1));
    int segs = std::max(3, (int)pyroundi(l_i / seg_len));
    Generator lrng = stream(seed, {0, i + 1, 2});
    Spine lspine = grow(p, d, l_i, segs, r_i, tip, Curve::of(Json::parse("[1.0, 0.8, 0.55, 0.3, 0.1]")), tropism.curve,
                        getnum(ts, "wander", 0.15) * 1.3, getnum(ts, "gnarl", 0.0), 0.1, lrng);
    auto leader = std::make_unique<Node>();
    leader->level = 0; leader->spine = lspine; leader->parent = tr; leader->t = 1.0; leader->index = i + 1; leader->radius = r_i; leader->trunk = true;
    leader->size = 1e8;
    tr->children.push_back(leader.get());
    tree.nodes.push_back(std::move(leader));
  }
}

// tree.py:362
inline V4 _card_colour(const LeafSpec& ls, double hidden, Generator& rng) {
  double shade = 1 - ls.ao * hidden;
  double hv = ls.hue_var;
  double light = 1 + rng.uniform(-ls.light_var, ls.light_var);
  double warm = clip(ls.warm * rng.uniform(0.3, 1.0), 0, 1);
  double u0 = rng.uniform(-hv, hv), u1 = rng.uniform(-hv, hv), u2 = rng.uniform(-hv, hv);
  V3 col{shade * light * (1 + u0 * 1.0), shade * light * (1 + u1 * 0.6), shade * light * (1 + u2 * 1.0)};
  V3 f{1.0, 1 - 0.12 * warm, 1 - 0.55 * warm};
  col.x *= f.x * ls.tint.x; col.y *= f.y * ls.tint.y; col.z *= f.z * ls.tint.z;
  col.x = clip(col.x, 0, 1); col.y = clip(col.y, 0, 1); col.z = clip(col.z, 0, 1);
  return {col.x, col.y, col.z, 1.0};
}

inline bool inLevels(const LeafSpec& ls, int level, int maxLevel) {
  if (!ls.hasLevels) return level >= 1 && level <= maxLevel;
  for (int l : ls.levels) if (l == level) return true;
  return false;
}

// tree.py:374
inline void _grow_fronds(Tree& tree, const LeafSpec& ls, const Envelope& envelope, int64_t seed, int cells, double height, int maxLevel) {
  double fold = deg2rad(ls.fold);
  Param size = Param::of(ls.size);
  for (auto& nodep : tree.nodes) {
    Node* node = nodep.get();
    Generator rng = stream(seed, {99, node->level, node->index});
    if (node->trunk && node->parent == nullptr && ls.leader > 0) {
      Spine::At e = node->spine.at(1.0);
      double length = ls.leader * height;
      V3 base = e.p - e.tg * length * 0.85;
      for (int k = 0; k < 2; k++) {
        V3 across = rotate(e.nm, e.tg, (double)k * PI / 2);
        Leaf l;
        l.pos = base; l.along = e.tg; l.across = across; l.normal = normalize(across + UP * 0.5);
        l.width = length * ls.width * 1.4; l.height = length; l.fold = 0.0;
        l.cell = (int)rng.integers(0, (int64_t)cells * cells);
        l.color = _card_colour(ls, 0.0, rng);
        l.hidden = 0.0; l.order = rng.uniform(); l.node = node;
        tree.leaves.push_back(l);
      }
      continue;
    }
    if (!inLevels(ls, node->level, maxLevel)) continue;
    double L = node->spine.length;
    double spacing = ls.spacing;
    int64_t n = std::max<int64_t>(1, pyroundi((1 - ls.first) * L / spacing));
    double length = std::min(spacing * ls.overlap, L * 0.9);
    length = std::max(length, ls.size_min);
    double width = length * ls.width;
    for (int64_t k = 0; k < n; k++) {
      double t = ls.first + (1 - ls.first) * ((double)k + 0.5) / (double)n;
      Spine::At e = node->spine.at(t);
      V3 p = e.p, tg = e.tg, nm = e.nm;
      V3 along = normalize(tg - UP * ls.droop * t);
      V3 horiz = cross(along, UP);
      if (norm(horiz) < 1e-3) horiz = nm;
      double n0 = rng.normal(0, 0.12), n1 = rng.normal(0, 0.12), n2 = rng.normal(0, 0.12);
      V3 across = normalize(horiz + V3{n0, n1, n2});
      across = rotate(across, along, deg2rad(rng.uniform(-ls.tilt, ls.tilt)));
      V3 outward = p - envelope.center;
      outward.z = 0;
      outward = norm(outward) > 1e-6 ? normalize(outward) : nm;
      V3 normal = normalize(UP * 0.75 + outward * 0.35);
      double hidden = envelope.depth(p);
      double s = size.at(t, rng);
      V4 col = _card_colour(ls, hidden, rng);
      Leaf l;
      l.pos = p; l.along = along; l.across = across; l.normal = normal; l.width = width * s; l.height = length * s; l.fold = fold;
      l.cell = (int)rng.integers(0, (int64_t)cells * cells);
      l.color = col; l.hidden = hidden; l.order = rng.uniform(); l.node = node;
      tree.leaves.push_back(l);
      if (ls.cross > 0 && rng.uniform() < ls.cross) {
        V3 across2 = normalize(cross(along, across));
        Leaf l2;
        l2.pos = p; l2.along = along; l2.across = across2; l2.normal = normalize(outward + UP * 0.3);
        l2.width = width * s * 0.8; l2.height = length * s; l2.fold = fold;
        l2.cell = (int)rng.integers(0, (int64_t)cells * cells);
        l2.color = col; l2.hidden = hidden; l2.order = rng.uniform(); l2.node = node;
        tree.leaves.push_back(l2);
      }
    }
  }
}

// tree.py:295
inline void _grow_leaves(Tree& tree, const Json& spec, const Envelope& envelope, int64_t seed, int cells, double height) {
  LeafSpec ls(spec);
  int maxLevel = 0;
  for (auto& n : tree.nodes) maxLevel = std::max(maxLevel, n->level);
  Param size = Param::of(ls.size);
  double fold = deg2rad(ls.fold);
  const V3 baseCol{1.0, 1.0, 1.0};
  if (ls.mode == "frond") { _grow_fronds(tree, ls, envelope, seed, cells, height, maxLevel); return; }
  for (auto& nodep : tree.nodes) {
    Node* node = nodep.get();
    bool is_leader = node->trunk && node->parent != nullptr;
    if (!inLevels(ls, node->level, maxLevel) && !is_leader) continue;
    Generator rng = stream(seed, {99, node->level, node->index});
    double L = node->spine.length;
    double spacing = ls.spacing;
    double first = (node->level == 1 || is_leader) ? ls.bough_first : ls.first;
    int64_t n_along = (int64_t)std::max(0.0, (1 - first) * L / spacing);
    std::vector<double> ts;
    if (n_along) for (int64_t i = 0; i < n_along; i++) ts.push_back(first + (1 - first) * ((double)i + 0.5) / (double)std::max<int64_t>(n_along, 1));
    for (int i = 0; i < (int)ls.tip; i++) ts.push_back(1.0);
    double scatter = ls.scatter;
    for (size_t k = 0; k < ts.size(); k++) {
      double t = ts[k];
      Spine::At e = node->spine.at(std::min(t, 1.0));
      V3 p = e.p, tg = e.tg, nm = e.nm;
      bool at_tip = t >= 1.0;
      if (!at_tip && scatter > 0) {
        V3 rr = rotate(nm, tg, rng.uniform(0, 2 * PI));
        double u = rng.uniform(0.1, 1.0);
        p = p + rr * u * scatter * height * 0.05;
      }
      V3 outward = p - envelope.center;
      outward.z *= 0.5;
      outward = norm(outward) > 1e-6 ? normalize(outward) : UP;
      V3 along = normalize(tg * (1 - ls.outward) + outward * ls.outward + UP * ls.up - UP * ls.droop);
      V3 side = rotate(nm, tg, at_tip ? rng.uniform(0, 2 * PI) : (double)(k % 2) * PI + rng.uniform(-0.5, 0.5));
      along = normalize(along + side * (at_tip ? 0.9 : 0.5));
      double n0 = rng.normal(0, 0.15), n1 = rng.normal(0, 0.15), n2 = rng.normal(0, 0.15);
      V3 across = normalize(cross(along, outward * 0.6 + UP * 0.8 + V3{n0, n1, n2}));
      double hidden = envelope.depth(p);
      V3 normal = normalize(outward * (1 - ls.edge_lift) + UP * ls.edge_lift * 0.7 + cross(along, across) * 0.0);
      double sz = std::max(size.at(hidden, rng) * height, ls.size_min * (1 + rng.uniform(-0.2, 0.2)));
      sz *= (at_tip ? 1.0 : 0.85);
      double w = sz;
      double h = sz * ls.aspect;
      double shade = 1 - ls.ao * hidden;
      double hv = ls.hue_var;
      double light = 1 + rng.uniform(-ls.light_var, ls.light_var);
      double warm = clip(ls.warm * rng.uniform(0.3, 1.0), 0, 1);
      double u0 = rng.uniform(-hv, hv), u1 = rng.uniform(-hv, hv), u2 = rng.uniform(-hv, hv);
      V3 col{shade * light * (1 + u0 * 1.0), shade * light * (1 + u1 * 0.6), shade * light * (1 + u2 * 1.0)};
      V3 f{1.0, 1 - 0.12 * warm, 1 - 0.55 * warm};
      col.x *= f.x * ls.tint.x; col.y *= f.y * ls.tint.y; col.z *= f.z * ls.tint.z;
      col.x = clip(col.x, 0, 1); col.y = clip(col.y, 0, 1); col.z = clip(col.z, 0, 1);
      (void)baseCol;
      Leaf l;
      l.pos = p; l.along = along; l.across = across; l.normal = normal; l.width = w; l.height = h; l.fold = fold;
      l.cell = (int)rng.integers(0, (int64_t)cells * cells);
      l.color = {col.x, col.y, col.z, 1.0};
      l.hidden = hidden; l.order = rng.uniform(); l.node = node;
      tree.leaves.push_back(l);
    }
  }
}

// tree.py:433 Grow the whole structure at full detail. LOD and budgets remove from this; they never regrow.
inline void build_tree(Tree& tree, const Json& spec, int64_t seed) {
  Generator rng = stream(seed, {7});
  double height = Param::get(spec, "height", "[12, 2]").at(0.5, rng);
  Envelope envelope(spec.has("envelope") ? spec["envelope"] : Json::object(), height);
  tree.spec = spec;
  tree.seed = seed;
  tree.height = height;
  _grow_trunk(tree, spec, height, seed);
  const Json* levels = spec.find("levels");
  if (levels && levels->type == Json::Arr) {
    for (size_t li = 0; li < levels->a.size(); li++) {
      int level = (int)li + 1;
      const Json& ls = levels->a[li];
      std::vector<Node*> parents;
      for (auto& n : tree.nodes) if (n->level == level - 1) parents.push_back(n.get());
      int index = 0;
      double knockout = getnum(ls, "knockout", 0.0);
      for (Node* parent : parents) {
        Generator prng = stream(seed, {level, parent->index, 3});
        double plen = parent->spine.length;
        std::vector<std::pair<double, double>> pairs;
        std::string dist = ls.has("distribution") ? ls["distribution"].str() : "proportional";
        if (ls.has("distribution") && ls["distribution"].str() == "whorls") {
          pairs = whorls(plen, ls, prng);
        } else {
          std::vector<double> ts = distribute(dist, plen, ls, prng);
          std::vector<double> rolls = roll_angles((int)ts.size(), ls.has("roll") ? ls["roll"] : Json::object(), prng);
          for (size_t i = 0; i < ts.size(); i++) pairs.push_back({ts[i], rolls[i]});
        }
        for (auto& pr : pairs) {
          if (knockout != 0.0 && prng.uniform() < knockout) { index++; continue; }
          auto child = _grow_branch(ls, parent, pr.first, pr.second, level, index, height, &envelope, seed);
          index++;
          if (!child) continue;
          child->hidden = envelope.depth(child->spine.points.back());
          parent->children.push_back(child.get());
          tree.nodes.push_back(std::move(child));
        }
      }
    }
  }
  Json lsj = spec.has("leaves") ? spec["leaves"] : Json::object();
  LeafSpec lsd(lsj);
  tree.cells = lsd.cells;
  bool bare = getbool(lsj, "none", false);
  bool hasLevels = levels && levels->type == Json::Arr && !levels->a.empty();
  if (hasLevels && !bare) _grow_leaves(tree, lsj, envelope, seed, tree.cells, height);
  tree.crown_center = envelope.center;
  tree.crown_radius = envelope.width;
}

// ---------------------------------------------------------------- meshing (tree.py:472)

inline int leaf_triangles(const Tree& tree) {
  int n = 0;
  for (auto& l : tree.leaves) if (l.keep) n += (l.fold <= 0.001) ? 2 : 4;
  return n;
}

// tree.py:477 Everything kept in the tree, as a bark mesh and a leaf mesh.
inline void assemble(const Tree& tree, MeshData& bark, MeshData& leaves, double radial_scale = 1.0, int ring_stride = 1,
                     bool with_leaves = true, double bark_shade = 0.25) {
  double tile = getnum(tree.spec, "bark_tile", 1.2);
  Json ts = tree.spec.has("trunk") ? tree.spec["trunk"] : Json::object();
  double snow = getnum(tree.spec, "snow", 0.0);
  for (auto& np : tree.nodes) {
    const Node& node = *np;
    if (!(node.keep && node.mesh && node.drawn)) continue;
    int radial = radial_for(node.radius, radial_scale);
    double shade = 1 - bark_shade * node.hidden;
    V4 color{shade, shade, shade, 1.0};
    double flare = (node.trunk && node.parent == nullptr) ? getnum(ts, "flare", 0.0) : 0.0;
    int stride = !node.trunk ? ring_stride : std::max(1, ring_stride / 2 + (ring_stride > 1 ? 1 : 0));
    tube(bark, node.spine, radial, tile, color, flare, 0.15, stride, snow);
  }
  if (!with_leaves) return;
  int n = tree.cells;
  LeafSpec ls(tree.spec.has("leaves") ? tree.spec["leaves"] : Json::object());
  double anchor = ls.mode == "frond" ? 0.5 : ls.anchor;
  for (auto& leaf : tree.leaves) {
    if (!leaf.keep) continue;
    int cx = leaf.cell % n, cy = leaf.cell / n;
    double cell[4] = {(double)cx / n, (double)cy / n, (double)(cx + 1) / n, (double)(cy + 1) / n};
    card(leaves, leaf.pos, leaf.along, leaf.across, leaf.width * leaf.grow, leaf.height * leaf.grow, leaf.normal, cell, leaf.color, leaf.fold, anchor);
  }
}

// bark triangle count without building the mesh (budget.py only needs the count); equals assemble(...).triangles
inline int bark_triangles(const Tree& tree, double radial_scale, int ring_stride) {
  int n = 0;
  for (auto& np : tree.nodes) {
    const Node& node = *np;
    if (!(node.keep && node.mesh && node.drawn)) continue;
    int stride = !node.trunk ? ring_stride : std::max(1, ring_stride / 2 + (ring_stride > 1 ? 1 : 0));
    n += (int)tube_triangles(node.spine.points.size(), stride, radial_for(node.radius, radial_scale));
  }
  return n;
}

}  // namespace treekit
}  // namespace geo
