// engine/collect.inl — ENGINE_COLLECT=1: writes every shader the scene holds. Part of render.cpp, namespace eng.
// ENGINE_COLLECT=1 (native, with --headless --pack-sweep): writes every shader the scene holds, drawn or not, to shaders/variants, for the web's bundle, which cannot bake what it lacks
static void collect(Node* n) {
  static std::unordered_map<uint64_t, bool> seen; auto put = [](const std::string& t) { const uint64_t k = fnv(t); if (!seen.emplace(k, true).second) return; const std::string f = geo::datafs::root() + "/runtime/engine/shaders/variants/" + hex(k) + ".gdshader"; if (std::ifstream(f)) return; std::ofstream(f, std::ios::binary) << t; std::fprintf(stderr, "engine: collected %s\n", hex(k).c_str()); };
  if (n->kind == Node::MESH || n->kind == Node::MULTIMESH) {
    auto* g = static_cast<GeometryInstance3D*>(n); Mesh* mesh = n->kind == Node::MESH ? static_cast<MeshInstance3D*>(n)->mesh.ptr() : static_cast<MultiMeshInstance3D*>(n)->mm.is_valid() ? static_cast<MultiMeshInstance3D*>(n)->mm->mesh.ptr() : nullptr;
    if (mesh) for (size_t i = 0; i < mesh->surfaces.size(); i++) {
      Surface& q = mesh->surfaces[i]; Material* m = g->over.ptr(); if (!m && n->kind == Node::MESH) { auto& so = static_cast<MeshInstance3D*>(n)->surfOver; if (i < so.size()) m = so[i].ptr(); } if (!m) m = q.mat.ptr(); if (!m || m->shader.is_null()) continue;
      put(m->shader->code); if (q.off[Surface::BONES] >= 0) put("#define ENGINE_SKIN\n" + m->shader->code);
    }
  } else if (n->kind == Node::CANVAS) { auto* c = static_cast<CanvasItem*>(n); if (c->mat.is_valid() && c->mat->shader.is_valid()) put(c->mat->shader->code); }
  for (Node* k : n->kids) collect(k);
}
