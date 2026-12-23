// engine/gltf.cpp — GLB files as a node tree (cgltf): positions / normals / uvs / colours of any accessor type, base colour textures, cut-out and double-sided flags
#include <cstring>
#include "engine/gd.hpp"
#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
namespace godot {
GLTFState::~GLTFState() { if (data) cgltf_free((cgltf_data*)data); }
Error GLTFDocument::append_from_buffer(const PackedByteArray& b, const String&, const Ref<GLTFState>& st, uint32_t) {
  st->bytes = b; cgltf_options o{}; cgltf_data* d = nullptr;
  if (cgltf_parse(&o, st->bytes.ptr(), (cgltf_size)st->bytes.size(), &d) != cgltf_result_success) return ERR_FILE_CORRUPT;
  st->data = d; return cgltf_load_buffers(&o, d, nullptr) == cgltf_result_success ? OK : ERR_FILE_CORRUPT;   // (GLBs only: no outside buffers)
}
static Ref<Texture2D> texOf(const cgltf_texture_view& v, std::map<const cgltf_image*, Ref<Texture2D>>& seen) {
  if (!v.texture) return {}; const cgltf_image* im = v.texture->has_webp && v.texture->webp_image ? v.texture->webp_image : v.texture->image; if (!im || !im->buffer_view) return {};
  auto it = seen.find(im); if (it != seen.end()) return it->second;
  PackedByteArray a; a.resize((int64_t)im->buffer_view->size); std::memcpy(a.ptrw(), (const uint8_t*)im->buffer_view->buffer->data + im->buffer_view->offset, im->buffer_view->size);
  Ref<Image> i; i.instantiate(); Ref<Texture2D> t; if (i->load_any(a) == OK) { i->generate_mipmaps(); i->compress(Image::COMPRESS_ASTC); t = ImageTexture::create_from_image(i); } return seen[im] = t;
}
static Ref<Mesh> meshOf(const cgltf_mesh* m, std::map<const cgltf_image*, Ref<Texture2D>>& seen) {
  Ref<ArrayMesh> out; out.instantiate();
  for (cgltf_size p = 0; p < m->primitives_count; p++) {
    const cgltf_primitive& pr = m->primitives[p]; if (pr.type != cgltf_primitive_type_triangles) continue;
    Array a; a.resize(Mesh::ARRAY_MAX); size_t nv = 0; bool haveN = false; PackedVector3Array P;
    for (cgltf_size k = 0; k < pr.attributes_count; k++) {
      const cgltf_attribute& at = pr.attributes[k]; const cgltf_accessor* ac = at.data; const cgltf_size n = ac->count; const cgltf_size nc = cgltf_num_components(ac->type); if (at.index != 0) continue;
      std::vector<float> f(n * nc); cgltf_accessor_unpack_floats(ac, f.data(), f.size());
      if (at.type == cgltf_attribute_type_position || at.type == cgltf_attribute_type_normal) { PackedVector3Array v; v.resize((int64_t)n); std::memcpy((void*)v.ptrw(), f.data(), n * 12); if (at.type == cgltf_attribute_type_position) { a[Mesh::ARRAY_VERTEX] = v; P = v; nv = n; } else { a[Mesh::ARRAY_NORMAL] = v; haveN = true; } }
      else if (at.type == cgltf_attribute_type_texcoord) { PackedVector2Array v; v.resize((int64_t)n); std::memcpy((void*)v.ptrw(), f.data(), n * 8); a[Mesh::ARRAY_TEX_UV] = v; }
      else if (at.type == cgltf_attribute_type_color) { PackedColorArray v; v.resize((int64_t)n); Color* c = v.ptrw(); for (cgltf_size i = 0; i < n; i++) c[i] = Color(f[i * nc], f[i * nc + 1], f[i * nc + 2], nc > 3 ? f[i * nc + 3] : 1); a[Mesh::ARRAY_COLOR] = v; }
    }
    if (!nv) continue;
    if (!a[Mesh::ARRAY_COLOR].as<PackedColorArray>(Variant::PACKED_COLOR_ARRAY)) { PackedColorArray v; v.resize((int64_t)nv); Color* c = v.ptrw(); for (size_t i = 0; i < nv; i++) c[i] = Color(1, 1, 1, 1); a[Mesh::ARRAY_COLOR] = v; }   // (no colours in the file: white, as glTF says; the shaders multiply by them, and every statue was black)
    PackedInt32Array I; const cgltf_size ni = pr.indices ? pr.indices->count : nv; I.resize((int64_t)ni); int32_t* ix = I.ptrw(); for (cgltf_size i = 0; i < ni; i++) ix[i] = pr.indices ? (int32_t)cgltf_accessor_read_index(pr.indices, i) : (int32_t)i;
    if (!haveN) { PackedVector3Array N; N.resize((int64_t)nv); Vector3* q = N.ptrw(); const Vector3* pp = P.ptr(); for (cgltf_size i = 0; i + 2 < ni; i += 3) { const Vector3 c = (pp[ix[i + 1]] - pp[ix[i]]).cross(pp[ix[i + 2]] - pp[ix[i]]); for (int k = 0; k < 3; k++) q[ix[i + k]] += c; } for (size_t i = 0; i < nv; i++) q[i].normalize(); a[Mesh::ARRAY_NORMAL] = N; }
    for (cgltf_size i = 0; i + 2 < ni; i += 3) std::swap(ix[i + 1], ix[i + 2]);   // glTF fronts are counter-clockwise, Godot's clockwise
    a[Mesh::ARRAY_INDEX] = I; out->addSurface(a);
    Ref<StandardMaterial3D> mt; mt.instantiate();
    if (const cgltf_material* g = pr.material) {
      if (g->has_pbr_metallic_roughness) { const auto& r = g->pbr_metallic_roughness; mt->set_albedo(Color(r.base_color_factor[0], r.base_color_factor[1], r.base_color_factor[2], r.base_color_factor[3]).linear_to_srgb()); mt->set_metallic(r.metallic_roughness_texture.texture && !texOf(r.metallic_roughness_texture, seen).is_valid() ? 0.f : r.metallic_factor); /* (a metal map it cannot read: not all metal, which drew black) */ mt->set_roughness(r.roughness_factor);
        if (Ref<Texture2D> t = texOf(r.base_color_texture, seen); t.is_valid()) mt->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, t); else if (r.base_color_texture.texture) mt->set_albedo(Color(0.62f, 0.60f, 0.54f));   /* a KTX2 picture, which this engine cannot read yet: a plain weathered stone instead of white */
        if (Ref<Texture2D> t = texOf(r.metallic_roughness_texture, seen); t.is_valid()) mt->set_texture(BaseMaterial3D::TEXTURE_METALLIC, t); }
      if (g->double_sided) mt->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
      if (g->alpha_mode == cgltf_alpha_mode_mask) { mt->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA_SCISSOR); mt->set_alpha_scissor_threshold(g->alpha_cutoff); } else if (g->alpha_mode == cgltf_alpha_mode_blend) mt->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    }
    out->surface_set_material(out->get_surface_count() - 1, mt);
  }
  return out;
}
Node* GLTFDocument::generate_scene(const Ref<GLTFState>& st, float, bool, bool) {
  const cgltf_data* d = (const cgltf_data*)st->data; if (!d) return nullptr; std::map<const cgltf_image*, Ref<Texture2D>> seen; std::map<const cgltf_mesh*, Ref<Mesh>> meshes;
  Node3D* root = new Node3D(); root->set_name("scene");
  std::function<void(const cgltf_node*, Node*)> add = [&](const cgltf_node* n, Node* p) {
    Node3D* q; if (n->mesh) { MeshInstance3D* mi = new MeshInstance3D(); Ref<Mesh>& m = meshes[n->mesh]; if (m.is_null()) m = meshOf(n->mesh, seen); mi->set_mesh(m); q = mi; } else q = new Node3D();
    if (n->name) q->set_name(n->name); float t[16]; cgltf_node_transform_local(n, t); q->set_transform(Transform3D(Basis(Vector3(t[0], t[1], t[2]), Vector3(t[4], t[5], t[6]), Vector3(t[8], t[9], t[10])), Vector3(t[12], t[13], t[14]))); p->add_child(q);
    for (cgltf_size i = 0; i < n->children_count; i++) add(n->children[i], q);
  };
  const cgltf_scene* s = d->scene ? d->scene : d->scenes_count ? &d->scenes[0] : nullptr; if (s) for (cgltf_size i = 0; i < s->nodes_count; i++) add(s->nodes[i], root);
  return root;
}
}  // namespace godot
