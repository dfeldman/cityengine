// treekit/lod.hpp — tools/treekit/lod.py + budget.py: LOD chain and triangle-budget fit, derived from the one full tree
#pragma once
#include <numeric>
#include <set>

#include "tree.hpp"

namespace geo {
namespace treekit {

struct LodSpec {  // lod.py:19
  double branch_keep = 1.0, leaf_keep = 1.0, grow = 1.0, radial_scale = 1.0;
  int ring_stride = 1, drop_levels = 0;
};

// lod.py:28 Mark keep flags in place and return the tree.
inline void apply_lod(Tree& tree, const LodSpec& lod) {
  for (auto& n : tree.nodes) { n->keep = true; n->drawn = true; }
  for (auto& l : tree.leaves) { l.keep = true; l.grow = 1.0; }
  std::set<int> lv;
  for (auto& n : tree.nodes) if (n->mesh && !n->trunk) lv.insert(n->level);
  std::vector<int> mesh_levels(lv.begin(), lv.end());
  if (lod.drop_levels > 0) {
    int64_t len = (int64_t)mesh_levels.size();
    int64_t start = len - lod.drop_levels;  // Python slice semantics for a negative start
    if (start < 0) start = std::max<int64_t>(0, start + len);
    for (int64_t i = start; i < len; i++)
      for (auto& n : tree.nodes) if (n->level == mesh_levels[i]) n->drawn = false;
  }
  std::vector<Node*> live;
  for (auto& n : tree.nodes) if (!n->trunk && n->mesh && n->keep) live.push_back(n.get());
  if (lod.branch_keep < 1.0 && !live.empty()) {
    std::vector<double> prio;
    for (Node* n : live) prio.push_back(n->size * (1.0 - 0.6 * n->hidden));
    std::vector<size_t> order(live.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return prio[a] < prio[b]; });  // np.argsort (ties: index order)
    int64_t drop = pyroundi((double)live.size() * (1 - lod.branch_keep));
    for (int64_t i = 0; i < drop && i < (int64_t)order.size(); i++) live[order[i]]->keep = false;
  }
  bool changed = true;
  while (changed) {
    changed = false;
    for (auto& n : tree.nodes)
      if (n->keep && n->parent != nullptr && !n->parent->keep) { n->keep = false; changed = true; }
  }
  std::vector<Leaf*> live_leaves;
  for (auto& l : tree.leaves) if (l.keep) live_leaves.push_back(&l);
  if (lod.leaf_keep < 1.0 && !live_leaves.empty()) {
    int64_t keep_n = pyroundi((double)live_leaves.size() * lod.leaf_keep);
    std::vector<Leaf*> order = live_leaves;
    std::stable_sort(order.begin(), order.end(), [](Leaf* a, Leaf* b) { return a->order < b->order; });
    for (size_t i = (size_t)keep_n; i < order.size(); i++) order[i]->keep = false;
  }
  for (auto& l : tree.leaves) if (l.keep) l.grow = lod.grow;
}

// lod.py:75 The standard chain. LOD0 is whatever the budget fit chose.
inline LodSpec derive_lod(int level, const LodSpec& b) {
  if (level <= 0) return b;
  LodSpec o;
  if (level == 1) { o.branch_keep = b.branch_keep * 0.55; o.leaf_keep = b.leaf_keep * 0.45; o.grow = b.grow * 1.45; o.radial_scale = b.radial_scale * 0.6; o.ring_stride = 2; o.drop_levels = 0; return o; }
  if (level == 2) { o.branch_keep = b.branch_keep * 0.3; o.leaf_keep = b.leaf_keep * 0.18; o.grow = b.grow * 2.2; o.radial_scale = b.radial_scale * 0.45; o.ring_stride = 3; o.drop_levels = 1; return o; }
  o.branch_keep = b.branch_keep * 0.12; o.leaf_keep = b.leaf_keep * 0.07; o.grow = b.grow * 3.4; o.radial_scale = 0.35; o.ring_stride = 4; o.drop_levels = 2;
  return o;
}

// budget.py:15 (bark triangles counted analytically; identical to assemble(..., with_leaves=False).triangles)
inline void budget_triangles(Tree& tree, const LodSpec& lod, int& bark, int& leaf) {
  apply_lod(tree, lod);
  bark = bark_triangles(tree, lod.radial_scale, lod.ring_stride);
  leaf = leaf_triangles(tree);
}

// budget.py:21 A LodSpec for LOD0 whose triangle count lands in [lo, hi], aiming at the middle.
inline LodSpec fit_budget(Tree& tree, double lo, double hi, double leaf_share = 0.55) {
  double target = (lo + hi) / 2;
  LodSpec lod;
  int bark, leaf;
  budget_triangles(tree, lod, bark, leaf);
  double bark_target = target * (1 - leaf_share);
  if (bark > bark_target) { lod.radial_scale = 0.8; budget_triangles(tree, lod, bark, leaf); }
  if (bark > bark_target) {
    double a = 0.1, b = 1.0;
    for (int i = 0; i < 8; i++) {
      lod.branch_keep = (a + b) / 2;
      budget_triangles(tree, lod, bark, leaf);
      if (bark > bark_target) b = lod.branch_keep; else a = lod.branch_keep;
    }
    lod.branch_keep = a;
    budget_triangles(tree, lod, bark, leaf);
  }
  static const double steps[4][2] = {{0.65, 1}, {0.65, 2}, {0.5, 2}, {0.5, 3}};
  for (auto& st : steps) {
    if (bark <= bark_target * 1.1) break;
    lod.radial_scale = st[0]; lod.ring_stride = (int)st[1];
    budget_triangles(tree, lod, bark, leaf);
  }
  double room = leaf_share > 0 ? std::max(target - bark, hi * 0.25) : 0.0;
  if (leaf > room && room > 0) {
    lod.leaf_keep = room / leaf;
    lod.grow = std::min(2.2, std::pow((double)leaf / room, 0.5));
  }
  return lod;
}

}  // namespace treekit
}  // namespace geo
