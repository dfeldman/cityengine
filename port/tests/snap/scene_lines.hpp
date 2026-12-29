// snap/scene_lines.hpp — the lines of the running game: the rider, the simulations, and every node the ride put into the scene
// (cars, crowds, trams, boats, skyline, wheel, balloons, lamps ...), with the materials of the tiles.
#pragma once
#include "mesh_hash.hpp"

namespace snap {

/** a material: its shader's text and its numbers; a picture counts by its size. Without the running time and the hands of the clocks. */
inline void put(Hash& h, const Material& m) {
  h << m.priority;
  if (m.shader.is_valid()) h << m.shader->code;
  std::map<std::string, const ParamValue*> sorted;
  for (const auto& e : m.params) sorted[*e.first] = &e.second;
  for (const auto& [name, v] : sorted) {
    if (name == "time" || name == "uTime" || name == "grassTime" || name == "angles") continue;
    h << name << v->n;
    for (float f : v->v) h << f;
    if (v->arr) h << *v->arr;
    if (v->tex.is_valid()) h << v->tex->get_width() << v->tex->get_height();
  }
}

inline void putNode(Hash& h, long long& n, Node* node) {
  h << node->name << (int)node->kind;
  if (node->kind >= Node::SPATIAL && node->kind <= Node::LIGHT) {
    const Node3D* d = static_cast<const Node3D*>(node);
    put(h, d->xf);
    h << d->vis;
  }
  if (node->kind == Node::MESH) {
    const auto* m = static_cast<const MeshInstance3D*>(node);
    if (m->mesh.is_valid()) n += put(h, *m->mesh.ptr());
  }
  if (node->kind == Node::MULTIMESH) {
    const auto* m = static_cast<const MultiMeshInstance3D*>(node);
    if (m->mm.is_valid()) n += put(h, *m->mm.ptr()), h << m->mm->visible;
  }
  for (Node* k : node->kids) putNode(h, n, k);
}

/** a line for each node right under `root` that is no tile (their meshes are in the tile lines). Not the bags in the wind: they fly by the count of frames */
inline void nodeLines(Lines& L, const std::string& kind, Node* root) {
  for (Node* k : root->kids) {
    if (k->name == "sims" || k->name == "bags" || std::isdigit((unsigned char)k->name[0]) || k->name[0] == '-') continue;
    Hash h;
    long long n = 0;
    putNode(h, n, k);
    L.add(kind + (k->name.empty() ? "unnamed" : k->name), n, h);
  }
}

template <class Map> void materialLines(Lines& L, const std::string& kind, const Map& mats) {
  for (const auto& kv : mats) {
    if (!kv.second.is_valid()) continue;
    Hash h;
    put(h, *kv.second.ptr());
    L.add(kind + kv.first, 1, h);
  }
}

}  // namespace snap
