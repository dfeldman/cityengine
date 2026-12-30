#pragma once
// engine/gd.hpp — the scene, resources and singletons the game glue uses (runtime/SOKOL.md). A small retained scene over sokol_gfx: nodes, meshes, multimeshes,
// by-name materials, textures. Everything here is CPU-side and may be made on any thread; engine/render.cpp uploads on first draw, on the main thread.
#include <cstdlib>
#include <functional>
#include <map>
#include <mutex>
#include <typeindex>
#include <unordered_map>
#include "variant.hpp"

namespace godot {
enum Error { OK = 0, FAILED = 1, ERR_UNAVAILABLE = 2, ERR_FILE_NOT_FOUND = 7, ERR_FILE_CANT_OPEN = 12, ERR_FILE_UNRECOGNIZED = 15, ERR_FILE_CORRUPT = 16, ERR_INVALID_PARAMETER = 31 };
enum HorizontalAlignment { HORIZONTAL_ALIGNMENT_LEFT, HORIZONTAL_ALIGNMENT_CENTER, HORIZONTAL_ALIGNMENT_RIGHT, HORIZONTAL_ALIGNMENT_FILL };
enum VerticalAlignment { VERTICAL_ALIGNMENT_TOP, VERTICAL_ALIGNMENT_CENTER, VERTICAL_ALIGNMENT_BOTTOM, VERTICAL_ALIGNMENT_FILL };
enum PropertyHint { PROPERTY_HINT_NONE, PROPERTY_HINT_RANGE, PROPERTY_HINT_ENUM, PROPERTY_HINT_FILE, PROPERTY_HINT_DIR, PROPERTY_HINT_GLOBAL_DIR };

struct RID { uint64_t id = 0; bool is_valid() const { return id != 0; } bool operator==(const RID& o) const { return id == o.id; } bool operator<(const RID& o) const { return id < o.id; } };

class Object {
  uint64_t oid;
 public:
  Object();
  virtual ~Object();
  Object(const Object&) = delete;
  Object& operator=(const Object&) = delete;
  uint64_t get_instance_id() const { return oid; }
  template <class T> static T* cast_to(Object* o) { return dynamic_cast<T*>(o); }
  template <class T> static const T* cast_to(const Object* o) { return dynamic_cast<const T*>(o); }
  std::map<std::string, std::function<void()>> signals;   // connect: signals["built"] = [..]{..}
  template <class... A> void emit_signal(const char* n, A...) { auto it = signals.find(n); if (it != signals.end() && it->second) it->second(); }
};
struct ObjectDB { static Object* get_instance(uint64_t id); static Object* get_instance(ObjectID id) { return get_instance(id.id); } static size_t count(); };

class RefCounted : public Object { public: std::atomic<int> refs{0}; void ref_() { refs.fetch_add(1, std::memory_order_relaxed); } void unref_() { if (refs.fetch_sub(1, std::memory_order_acq_rel) == 1) delete this; } };
template <class T> void Ref<T>::set(T* o) { if (o == p) return; if (o) o->ref_(); T* q = p; p = o; if (q) q->unref_(); }

#define GDCLASS(C, B) \
 public: \
  static void _register_class() { ::godot::ClassDB::cur() = typeid(C).name(); C::_bind_methods(); } \
 private:
#define memnew(X) (new X)
#define memdelete(X) (delete (X))
#define D_METHOD(...) #__VA_ARGS__
#define ADD_PROPERTY(...) ((void)0)
#define ADD_SIGNAL(...) ((void)0)
#define GDREGISTER_CLASS(C) C::_register_class()

/** by-name calls: only what WorkerThreadPool tasks need (a void method with no argument or one int) */
struct ClassDB {
  typedef std::function<void(Object*, int)> Fn;
  static std::map<std::pair<std::string, std::string>, Fn>& table();
  static std::string& cur();
  static std::string nameOf(const char* d) { std::string s(d); const size_t a = s.find('"'), b = s.find('"', a + 1); return s.substr(a + 1, b - a - 1); }
  template <class C> static void bind_method(const char* d, void (C::*m)()) { table()[{cur(), nameOf(d)}] = [m](Object* o, int) { (dynamic_cast<C*>(o)->*m)(); }; }
  template <class C> static void bind_method(const char* d, void (C::*m)(int)) { table()[{cur(), nameOf(d)}] = [m](Object* o, int a) { (dynamic_cast<C*>(o)->*m)(a); }; }
  template <class M> static void bind_method(const char*, M) {}
  template <class M> static void bind_static_method(const char*, const char*, M) {}
};
struct Callable {
  Object* o = nullptr; std::string m; int arg = 0;
  Callable() {}
  Callable(Object* ob, const char* name) : o(ob), m(name) {}
  Callable bind(int a) const { Callable c = *this; c.arg = a; return c; }
  void call() const { auto it = ClassDB::table().find({typeid(*o).name(), m}); if (it != ClassDB::table().end()) it->second(o, arg); else std::fprintf(stderr, "engine: no method %s\n", m.c_str()); }
};

struct UtilityFunctions {
  template <class... A> static void print(const A&... a) { std::string s; (void)std::initializer_list<int>{(s += Variant(a).str().s, 0)...}; s += "\n"; std::fputs(s.c_str(), stdout); std::fflush(stdout); }
  template <class... A> static void printerr(const A&... a) { std::string s; (void)std::initializer_list<int>{(s += Variant(a).str().s, 0)...}; s += "\n"; std::fputs(s.c_str(), stderr); }
  static bool is_instance_id_valid(uint64_t id) { return ObjectDB::get_instance(id) != nullptr; }
  static Object* instance_from_id(uint64_t id) { return ObjectDB::get_instance(id); }
};

// ---- resources ----------------------------------------------------------------------------------------------------------------
class Resource : public RefCounted { public: std::string name, path; virtual Ref<Resource> duplicate(bool = false) const; void set_name(const String& n) { name = n.s; } String get_name() const { return name; } };

class Image : public Resource {
 public:
  enum Format { FORMAT_L8 = 0, FORMAT_LA8 = 1, FORMAT_R8 = 2, FORMAT_RG8 = 3, FORMAT_RGB8 = 4, FORMAT_RGBA8 = 5, FORMAT_RF = 8, FORMAT_RGBAF = 11, FORMAT_DXT1 = 17, FORMAT_DXT5 = 19, FORMAT_ETC2_RGB8 = 30, FORMAT_ETC2_RGBA8 = 31, FORMAT_ASTC_4x4 = 35, FORMAT_ASTC_8x8 = 37 };
  enum CompressMode { COMPRESS_S3TC, COMPRESS_ETC, COMPRESS_ETC2, COMPRESS_BPTC, COMPRESS_ASTC };
  enum CompressSource { COMPRESS_SOURCE_GENERIC, COMPRESS_SOURCE_SRGB, COMPRESS_SOURCE_NORMAL };
  enum ASTCFormat { ASTC_FORMAT_4x4, ASTC_FORMAT_8x8 };
  enum Interpolation { INTERPOLATE_NEAREST, INTERPOLATE_BILINEAR, INTERPOLATE_CUBIC, INTERPOLATE_TRILINEAR, INTERPOLATE_LANCZOS };
  int w = 0, h = 0; bool mips = false; Format fmt = FORMAT_RGBA8; PackedByteArray data;
  static int64_t levelBytes(Format f, int w, int h);
  static int levels(int w, int h) { int n = 1; while (w > 1 || h > 1) { w = std::max(1, w >> 1); h = std::max(1, h >> 1); n++; } return n; }
  static Ref<Image> create(int w, int h, bool mips, Format f);
  static Ref<Image> create_empty(int w, int h, bool mips, Format f) { return create(w, h, mips, f); }
  static Ref<Image> create_from_data(int w, int h, bool mips, Format f, const PackedByteArray& d);
  static Ref<Image> load_from_file(const String& p);
  Error load_any(const PackedByteArray& b);
  Error load_png_from_buffer(const PackedByteArray& b) { return load_any(b); }
  Error load_jpg_from_buffer(const PackedByteArray& b) { return load_any(b); }
  Error load_webp_from_buffer(const PackedByteArray& b);
  Error load_tga_from_buffer(const PackedByteArray& b) { return load_any(b); }
  Error load_bmp_from_buffer(const PackedByteArray& b) { return load_any(b); }
  Error load_ktx_from_buffer(const PackedByteArray&) { return ERR_UNAVAILABLE; }
  int get_width() const { return w; }
  int get_height() const { return h; }
  Vector2i get_size() const { return {w, h}; }
  Format get_format() const { return fmt; }
  PackedByteArray get_data() const { return data; }
  int64_t get_data_size() const { return data.size(); }
  bool is_empty() const { return w == 0 || h == 0; }
  bool has_mipmaps() const { return mips; }
  bool is_compressed() const { return fmt >= FORMAT_DXT1; }
  void flip_y();
  void convert(Format f);
  void resize(int nw, int nh, Interpolation i = INTERPOLATE_BILINEAR);
  Error generate_mipmaps(bool renormalize = false);
  void clear_mipmaps();
  Error compress(CompressMode m, CompressSource s = COMPRESS_SOURCE_GENERIC, ASTCFormat a = ASTC_FORMAT_4x4);
  void fill(const Color& c);
  void set_pixel(int x, int y, const Color& c);
  Color get_pixel(int x, int y) const;
  Error save_png(const String& p) const;
};

struct GpuTexture;   // render.cpp
class Texture : public Resource {};
class Texture2D : public Texture {
 public:
  std::vector<Ref<Image>> pending; int w = 0, h = 0, layers = 1; bool array = false; std::mutex mu; std::atomic<bool> dirty{false};
  GpuTexture* gpu = nullptr;
  ~Texture2D() override;
  int get_width() const { return w; }
  int get_height() const { return h; }
  Vector2 get_size() const { return {(float)w, (float)h}; }
  virtual void prepare() {}   // (a SubViewport's page draws itself here)
};
class ImageTexture : public Texture2D {
 public:
  static Ref<ImageTexture> create_from_image(const Ref<Image>& im) { Ref<ImageTexture> t; t.instantiate(); t->set_image(im); return t; }
  void set_image(const Ref<Image>& im) { std::lock_guard<std::mutex> g(mu); pending = {im}; w = im->w; h = im->h; dirty = true; }
  void update(const Ref<Image>& im) { set_image(im); }
};
class Texture2DArray : public Texture2D {
 public:
  Error create_from_images(const Array& ims) { std::lock_guard<std::mutex> g(mu); pending.clear(); for (int64_t i = 0; i < ims.size(); i++) pending.push_back(ims[i].ref<Image>()); array = true; layers = (int)pending.size(); if (layers) { w = pending[0]->w; h = pending[0]->h; } dirty = true; return OK; }
  void update_layer(const Ref<Image>& im, int layer);   // (only before the first draw: after it the layers are on the card alone)
  std::vector<std::pair<int, Ref<Image>>> layerUpdates;
};
typedef Texture2D ViewportTexture;

struct GpuShader;
class Shader : public Resource {
 public:
  std::string code; GpuShader* gpu = nullptr; uint64_t key = 0;
  void set_code(const String& c);
  String get_code() const { return code; }
};

struct ParamValue { uint8_t n = 0; float v[4] = {0, 0, 0, 0}; std::shared_ptr<std::vector<float>> arr; Ref<Texture2D> tex; };   // n: floats a element (0 = texture)
struct MaterialGpu;
class Material : public Resource {
 public:
  int priority = 0; Ref<Shader> shader; std::vector<std::pair<const std::string*, ParamValue>> params; std::atomic<uint32_t> version{1}; MaterialGpu* gpu = nullptr;
  ~Material() override;
  void set_render_priority(int p) { priority = p; }
  int get_render_priority() const { return priority; }
  void setParam(const StringName& n, const Variant& v);
  const ParamValue* param(const std::string* n) const { for (auto& e : params) if (e.first == n) return &e.second; return nullptr; }
};
class ShaderMaterial : public Material {
 public:
  void set_shader(const Ref<Shader>& s) { shader = s; version++; }
  Ref<Shader> get_shader() const { return shader; }
  void set_shader_parameter(const StringName& n, const Variant& v) { setParam(n, v); }
  Ref<Resource> duplicate(bool = false) const override { ShaderMaterial* m = new ShaderMaterial(); m->shader = shader; m->params = params; m->priority = priority; return Ref<Resource>(m); }
};
class BaseMaterial3D : public Material {
 public:
  enum CullMode { CULL_BACK, CULL_FRONT, CULL_DISABLED };
  enum Flags { FLAG_DISABLE_DEPTH_TEST, FLAG_ALBEDO_FROM_VERTEX_COLOR, FLAG_SRGB_VERTEX_COLOR };
  enum TextureParam { TEXTURE_ALBEDO, TEXTURE_METALLIC, TEXTURE_ROUGHNESS, TEXTURE_EMISSION, TEXTURE_NORMAL };
  enum Transparency { TRANSPARENCY_DISABLED, TRANSPARENCY_ALPHA, TRANSPARENCY_ALPHA_SCISSOR, TRANSPARENCY_ALPHA_HASH, TRANSPARENCY_ALPHA_DEPTH_PRE_PASS };
  enum AlphaAntiAliasing { ALPHA_ANTIALIASING_OFF, ALPHA_ANTIALIASING_ALPHA_TO_COVERAGE, ALPHA_ANTIALIASING_ALPHA_TO_COVERAGE_AND_TO_ONE };
  enum ShadingMode { SHADING_MODE_UNSHADED, SHADING_MODE_PER_PIXEL };
  Color albedo{1, 1, 1, 1}; float rough = 1, metal = 0, spec = 0.5f, scissor = 0.5f; CullMode cull = CULL_BACK; bool vcol = false, srgbVcol = false; Transparency transp = TRANSPARENCY_DISABLED; ShadingMode shading = SHADING_MODE_PER_PIXEL; Ref<Texture2D> tex[5];
  BaseMaterial3D() { build(); }
  void build();   // picks the shader (standard.gdshader variants) and sets its parameters
  void set_albedo(const Color& c) { albedo = c; build(); }
  Color get_albedo() const { return albedo; }
  void set_roughness(float v) { rough = v; build(); }
  void set_metallic(float v) { metal = v; build(); }
  float get_metallic() const { return metal; }
  void set_specular(float v) { spec = v; build(); }
  void set_cull_mode(CullMode m) { cull = m; build(); }
  CullMode get_cull_mode() const { return cull; }
  void set_flag(Flags f, bool on) { if (f == FLAG_ALBEDO_FROM_VERTEX_COLOR) vcol = on; if (f == FLAG_SRGB_VERTEX_COLOR) srgbVcol = on; build(); }
  void set_texture(TextureParam p, const Ref<Texture2D>& t) { tex[p] = t; build(); }
  Ref<Texture2D> get_texture(TextureParam p) const { return tex[p]; }
  void set_transparency(Transparency t) { transp = t; build(); }
  Transparency get_transparency() const { return transp; }
  void set_alpha_scissor_threshold(float v) { scissor = v; build(); }
  void set_alpha_antialiasing(AlphaAntiAliasing) {}
  void set_shading_mode(ShadingMode m) { shading = m; build(); }
};
typedef BaseMaterial3D StandardMaterial3D;

// ---- meshes -------------------------------------------------------------------------------------------------------------------
struct GpuSurface;
/** one surface: interleaved vertices with only the attributes the arrays brought, an index list, optional coarser index lists */
struct Surface {
  enum Attr { POS, NRM, COL, UV, UV2, CUS0, CUS1, CUS2, BONES, WEIGHTS, N_ATTR };
  int16_t off[N_ATTR]; int stride = 0; int64_t nv = 0, ni = 0; bool wide = false;
  std::vector<uint8_t> vb, ib;       // freed after the upload
  size_t vbSize = 0, ibSize = 0; void park(), unpark();   // vbSize > 0: vb and ib are packed without loss (a third to a half) till the first draw
  struct Lod { float error; uint32_t first, count; };   // error in metres; indices follow LOD 0's
  std::vector<Lod> lods; std::vector<uint32_t> plain;   // plain: of LOD 0 and each of lods, how many indices need no holes (render.cpp surfaceSplit)
  AABB box; Ref<Material> mat; std::shared_ptr<GpuSurface> gpu;
};
class Mesh : public Resource {
 public:
  enum ArrayType { ARRAY_VERTEX = 0, ARRAY_NORMAL = 1, ARRAY_TANGENT = 2, ARRAY_COLOR = 3, ARRAY_TEX_UV = 4, ARRAY_TEX_UV2 = 5, ARRAY_CUSTOM0 = 6, ARRAY_CUSTOM1 = 7, ARRAY_CUSTOM2 = 8, ARRAY_CUSTOM3 = 9, ARRAY_BONES = 10, ARRAY_WEIGHTS = 11, ARRAY_INDEX = 12, ARRAY_MAX = 13 };
  enum PrimitiveType { PRIMITIVE_POINTS, PRIMITIVE_LINES, PRIMITIVE_LINE_STRIP, PRIMITIVE_TRIANGLES, PRIMITIVE_TRIANGLE_STRIP };
  enum ArrayCustomFormat { ARRAY_CUSTOM_RGBA8_UNORM = 0, ARRAY_CUSTOM_RGBA_FLOAT = 7 };
  enum ArrayFormat : uint64_t { ARRAY_FORMAT_CUSTOM0_SHIFT = 13, ARRAY_FORMAT_CUSTOM1_SHIFT = 16, ARRAY_FORMAT_CUSTOM2_SHIFT = 19, ARRAY_FORMAT_CUSTOM3_SHIFT = 22 };
  void park() { for (auto& s : surfaces) s.park(); }   // for bodies that may wait long for their first draw (boats, trams, cars, people): call it when the mesh is made, before anyone draws it
  std::vector<Surface> surfaces; AABB customBox; bool hasBox = false;
  void set_custom_aabb(const AABB& b) { customBox = b; hasBox = b.has_surface(); }
  int get_surface_count() const { return (int)surfaces.size(); }
  AABB get_aabb() const { if (hasBox) return customBox; AABB b; for (size_t i = 0; i < surfaces.size(); i++) b = i ? b.merge(surfaces[i].box) : surfaces[i].box; return b; }
  void surface_set_material(int i, const Ref<Material>& m) { surfaces[(size_t)i].mat = m; }
  Ref<Material> surface_get_material(int i) const { return surfaces[(size_t)i].mat; }
  int64_t surface_get_array_len(int i) const { return surfaces[(size_t)i].nv; }
  int64_t surface_get_array_index_len(int i) const { return surfaces[(size_t)i].ni; }
  void clear_surfaces() { surfaces.clear(); }
  void addSurface(const Array& arr, const std::vector<std::pair<float, PackedInt32Array>>* lods = nullptr);
};
class ArrayMesh : public Mesh { public: void add_surface_from_arrays(PrimitiveType, const Array& arr, const Array& = Array(), const Dictionary& = Dictionary(), uint64_t = 0) { addSurface(arr); } };
class PrimitiveMesh : public Mesh { public: void set_material(const Ref<Material>& m) { mat_ = m; if (!surfaces.empty()) surfaces[0].mat = m; } Ref<Material> mat_; };
class BoxMesh : public PrimitiveMesh { public: Vector3 size{1, 1, 1}; BoxMesh() { gen(); } void set_size(const Vector3& s) { size = s; gen(); } void gen(); };
class CapsuleMesh : public PrimitiveMesh { public: float radius = 0.5f, height = 2; CapsuleMesh() { gen(); } void set_radius(float r) { radius = r; gen(); } void set_height(float h) { height = h; gen(); } void gen(); };
class ImporterMesh : public Resource {
  Array arr; std::vector<std::pair<float, PackedInt32Array>> lods;
 public:
  void add_surface(Mesh::PrimitiveType, const Array& a, const Array& = Array(), const Dictionary& = Dictionary(), const Ref<Material>& = Ref<Material>(), const String& = String(), uint64_t = 0) { arr = a; }
  void generate_lods(float mergeDeg, float splitDeg, const Array&);
  int get_surface_lod_count(int) const { return (int)lods.size(); }
  PackedInt32Array get_surface_lod_indices(int, int i) const { return lods[(size_t)i].second; }
  Ref<ArrayMesh> get_mesh() { Ref<ArrayMesh> m; m.instantiate(); m->addSurface(arr, &lods); return m; }
};
struct GpuInstances;
class MultiMesh : public Resource {
 public:
  enum TransformFormat { TRANSFORM_2D, TRANSFORM_3D };
  Ref<Mesh> mesh; bool colors = false, custom = false; int count = 0, visible = -1; PackedFloat32Array buf; bool dirty = true, boxDirty = true, hasBox = false; AABB box, customBox; GpuInstances* gpu = nullptr;
  ~MultiMesh() override;
  int stride() const { return 12 + (colors ? 4 : 0) + (custom ? 4 : 0); }
  void set_transform_format(TransformFormat) {}
  void set_custom_aabb(const AABB& b) { customBox = b; hasBox = b.has_surface(); }
  void set_use_colors(bool on) { colors = on; }
  void set_use_custom_data(bool on) { custom = on; }
  void set_mesh(const Ref<Mesh>& m) { mesh = m; boxDirty = true; }
  Ref<Mesh> get_mesh() const { return mesh; }
  void set_instance_count(int n) { count = n; buf = PackedFloat32Array(); buf.resize((int64_t)n * stride()); dirty = boxDirty = true; }
  int get_instance_count() const { return count; }
  void set_visible_instance_count(int n) { if (n != visible) { visible = n; boxDirty = true; } }
  int get_visible_instance_count() const { return visible; }
  int shown() const { return visible < 0 ? count : std::min(visible, count); }
  void set_buffer(const PackedFloat32Array& b) { buf = b; dirty = boxDirty = true; }
  PackedFloat32Array get_buffer() const { return buf; }
  void set_instance_transform(int i, const Transform3D& t);
  Transform3D get_instance_transform(int i) const;
  void set_instance_color(int i, const Color& c);
  void set_instance_custom_data(int i, const Color& c);
  const AABB& bounds();
};

// ---- nodes --------------------------------------------------------------------------------------------------------------------
class SceneTree; class Viewport; class World3D; class Window;
class Node : public Object {
 public:
  std::string name; Node* parent = nullptr; std::vector<Node*> kids; bool inTree = false, readyDone = false, dying = false; enum Kind : uint8_t { PLAIN, SPATIAL, MESH, MULTIMESH, LIGHT, WORLDENV, CANVAS } kind = PLAIN;   // (what the renderer's walk asks)
  std::vector<std::string> groups;
  ~Node() override;
  static void _bind_methods() {}
  virtual void _ready() {}
  virtual void _process(double) {}
  virtual void _exit_tree() {}
  virtual void set_process(bool) {}
  virtual Node* duplicate(int = 15) const;
  void set_name(const String& n) { name = n.s; }
  String get_name() const { return name; }
  void add_child(Node* n, bool = false, int = 0);
  void remove_child(Node* n);
  Node* get_parent() const { return parent; }
  int get_child_count(bool = false) const { return (int)kids.size(); }
  Node* get_child(int i, bool = false) const { return kids[(size_t)i]; }
  void queue_free();
  bool is_inside_tree() const { return inTree; }
  void add_to_group(const StringName& g, bool = false);
  Viewport* get_viewport() const;
  Window* get_window() const;
  SceneTree* get_tree() const;
  void enter(bool in);
};
class Node3D : public Node {
 public:
  Node3D() { kind = SPATIAL; }
  Transform3D xf; bool vis = true; mutable bool gdirty = true; mutable Transform3D gxf;
  void touch() { if (gdirty) return; gdirty = true; for (Node* k : kids) if (k->kind >= SPATIAL && k->kind <= LIGHT) static_cast<Node3D*>(k)->touch(); }
  void set_transform(const Transform3D& t) { xf = t; touch(); }
  Transform3D get_transform() const { return xf; }
  void set_position(const Vector3& p) { xf.origin = p; touch(); }
  Vector3 get_position() const { return xf.origin; }
  void set_basis(const Basis& b) { xf.basis = b; touch(); }
  Basis get_basis() const { return xf.basis; }
  void set_scale(const Vector3& s) { Basis r = xf.basis; for (int i = 0; i < 3; i++) { const Vector3 c = r.get_column(i); const float l = c.length(); r.set_column(i, l > 0 ? c * (s[i] / l) : Vector3(i == 0 ? s.x : 0, i == 1 ? s.y : 0, i == 2 ? s.z : 0)); } xf.basis = r; touch(); }
  Vector3 get_scale() const { return xf.basis.get_scale(); }
  void set_rotation(const Vector3& e) { const Vector3 s = xf.basis.get_scale_abs(); xf.basis = Basis::from_euler(e).scaled_local(s); touch(); }
  Vector3 get_rotation() const { return xf.basis.orthonormalized().get_euler(); }
  const Transform3D& get_global_transform() const { if (gdirty) { const Node3D* p = parent && parent->kind >= SPATIAL && parent->kind <= LIGHT ? static_cast<const Node3D*>(parent) : nullptr; gxf = p ? p->get_global_transform() * xf : xf; gdirty = false; } return gxf; }
  void set_global_transform(const Transform3D& t) { const Node3D* p = dynamic_cast<const Node3D*>(parent); set_transform(p ? p->get_global_transform().affine_inverse() * t : t); }
  Vector3 get_global_position() const { return get_global_transform().origin; }
  void set_global_position(const Vector3& v) { Transform3D t = get_global_transform(); t.origin = v; set_global_transform(t); }
  void look_at_from_position(const Vector3& p, const Vector3& target, const Vector3& up = Vector3(0, 1, 0), bool = false) { const Vector3 s = xf.basis.get_scale_abs(); set_global_transform(Transform3D(Basis::looking_at(target - p, up).scaled_local(s), p)); }
  void look_at(const Vector3& target, const Vector3& up = Vector3(0, 1, 0), bool = false) { look_at_from_position(get_global_position(), target, up); }
  void set_visible(bool v) { vis = v; }
  bool is_visible() const { return vis; }
  bool is_visible_in_tree() const { for (const Node* n = this; n; n = n->parent) if (const Node3D* q = dynamic_cast<const Node3D*>(n)) if (!q->vis) return false; return inTree; }
  void hide() { vis = false; }
  void show() { vis = true; }
  Ref<World3D> get_world_3d() const;
};
class GeometryInstance3D : public Node3D {
 public:
  enum ShadowCastingSetting { SHADOW_CASTING_SETTING_OFF, SHADOW_CASTING_SETTING_ON, SHADOW_CASTING_SETTING_DOUBLE_SIDED, SHADOW_CASTING_SETTING_SHADOWS_ONLY };
  enum VisibilityRangeFadeMode { VISIBILITY_RANGE_FADE_DISABLED, VISIBILITY_RANGE_FADE_SELF };
  Ref<Material> over; AABB customBox; bool hasBox = false; float rangeBegin = 0, rangeEnd = 0, lodBias = 1; RID skel;
  void set_material_override(const Ref<Material>& m) { over = m; }
  Ref<Material> get_material_override() const { return over; }
  void set_custom_aabb(const AABB& b) { customBox = b; hasBox = b.has_surface(); }
  bool noShadow = false;   // throws none. (Godot's own setting below is not read: the port says OFF for much that throws one now)
  void set_cast_shadows_setting(ShadowCastingSetting) {}
  void set_visibility_range_end(float v) { rangeEnd = v; }
  void set_visibility_range_begin(float v) { rangeBegin = v; }
  void set_extra_cull_margin(float) {}
  void set_lod_bias(float v) { lodBias = v; }
  RID get_instance() const { return RID{get_instance_id()}; }
};
class MeshInstance3D : public GeometryInstance3D {
 public:
  MeshInstance3D() { kind = MESH; }
  Ref<Mesh> mesh; std::vector<Ref<Material>> surfOver;
  void set_mesh(const Ref<Mesh>& m) { mesh = m; }
  Ref<Mesh> get_mesh() const { return mesh; }
  void set_surface_override_material(int i, const Ref<Material>& m) { if ((size_t)i >= surfOver.size()) surfOver.resize((size_t)i + 1); surfOver[(size_t)i] = m; }
};
class MultiMeshInstance3D : public GeometryInstance3D { public: MultiMeshInstance3D() { kind = MULTIMESH; } Ref<MultiMesh> mm; void set_multimesh(const Ref<MultiMesh>& m) { mm = m; } Ref<MultiMesh> get_multimesh() const { return mm; } };
class Camera3D : public Node3D {
 public:
  float fov = 75, near_ = 0.05f, far_ = 4000; bool cur = false;
  void set_fov(float v) { fov = v; }
  float get_fov() const { return fov; }
  void set_near(float v) { near_ = v; }
  void set_far(float v) { far_ = v; }
  float get_near() const { return near_; }
  float get_far() const { return far_; }
  void make_current();
  void set_current(bool on) { if (on) make_current(); }
  bool is_current() const { return cur; }
};
class Light3D : public Node3D {
 public:
  enum Param { PARAM_ENERGY, PARAM_INDIRECT_ENERGY, PARAM_SPECULAR, PARAM_SHADOW_MAX_DISTANCE, PARAM_SHADOW_SPLIT_1_OFFSET, PARAM_SHADOW_BIAS, PARAM_SHADOW_NORMAL_BIAS, PARAM_SHADOW_BLUR, PARAM_MAX };
  Color color{1, 1, 1, 1}; float p[PARAM_MAX] = {1, 1, 1, 100, 0.1f, 0.1f, 2, 1};
  void set_color(const Color& c) { color = c; }
  void set_param(Param k, float v) { p[k] = v; }
  void set_shadow(bool) {}
};
class DirectionalLight3D : public Light3D { public: DirectionalLight3D() { kind = LIGHT; } enum ShadowMode { SHADOW_ORTHOGONAL, SHADOW_PARALLEL_2_SPLITS, SHADOW_PARALLEL_4_SPLITS }; void set_shadow_mode(ShadowMode) {} };

class Environment : public Resource {
 public:
  enum BGMode { BG_CLEAR_COLOR, BG_COLOR, BG_SKY };
  enum AmbientSource { AMBIENT_SOURCE_BG, AMBIENT_SOURCE_DISABLED, AMBIENT_SOURCE_COLOR, AMBIENT_SOURCE_SKY };
  enum ToneMapper { TONE_MAPPER_LINEAR };
  enum GlowBlendMode { GLOW_BLEND_MODE_ADDITIVE, GLOW_BLEND_MODE_SCREEN };
  Color bg{0, 0, 0, 1}, ambient{0, 0, 0, 1}, fogCol{0.5f, 0.6f, 0.7f, 1}; float ambientEnergy = 1, fogDensity = 0.01f, exposure = 1; bool fog = false, glow = false, glowNorm = false;
  float glowLevel[7] = {0, 0, 1, 0, 1, 0, 0}, glowIntensity = 0.8f, glowStrength = 1, glowBloom = 0, glowThresh = 1, glowScale = 2; GlowBlendMode glowMode = GLOW_BLEND_MODE_SCREEN;
  void set_background(BGMode) {}
  void set_bg_color(const Color& c) { bg = c; }
  void set_ambient_source(AmbientSource) {}
  void set_ambient_light_color(const Color& c) { ambient = c; }
  void set_ambient_light_energy(float v) { ambientEnergy = v; }
  void set_fog_enabled(bool v) { fog = v; }
  void set_fog_light_color(const Color& c) { fogCol = c; }
  void set_fog_density(float v) { fogDensity = v; }
  float get_fog_density() const { return fogDensity; }
  void set_fog_sun_scatter(float) {}
  void set_tonemapper(ToneMapper) {}
  void set_tonemap_exposure(float v) { exposure = v; }
  void set_glow_enabled(bool v) { glow = v; }
  void set_glow_level(int i, float v) { glowLevel[i] = v; }
  void set_glow_normalized(bool v) { glowNorm = v; }
  void set_glow_intensity(float v) { glowIntensity = v; }
  void set_glow_strength(float v) { glowStrength = v; }
  void set_glow_bloom(float v) { glowBloom = v; }
  void set_glow_blend_mode(GlowBlendMode m) { glowMode = m; }
  void set_glow_hdr_bleed_threshold(float v) { glowThresh = v; }
  void set_glow_hdr_bleed_scale(float v) { glowScale = v; }
};
class World3D : public Resource { public: Ref<Environment> env; Ref<Environment> get_environment() const { return env; } };
class WorldEnvironment : public Node { public: void set_environment(const Ref<Environment>& e); Ref<Environment> env; };

// ---- 2D: only what the grade pass and the car lettering use --------------------------------------------------------------------
class Font : public Resource { public: float embolden = 0; Vector2 get_string_size(const String& t, HorizontalAlignment = HORIZONTAL_ALIGNMENT_LEFT, float = -1, int px = 16) const; };
class FontVariation : public Font { public: Ref<Font> base; void set_base_font(const Ref<Font>& f) { base = f; } void set_variation_embolden(float v) { embolden = v; } };
class CanvasItem : public Node { public: CanvasItem() { kind = CANVAS; } Ref<Material> mat; bool vis = true; void set_material(const Ref<Material>& m) { mat = m; } void set_visible(bool v) { vis = v; } };
class Control : public CanvasItem {
 public:
  enum LayoutPreset { PRESET_FULL_RECT = 15 };
  enum MouseFilter { MOUSE_FILTER_STOP, MOUSE_FILTER_PASS, MOUSE_FILTER_IGNORE };
  Vector2 pos, size;
  void set_position(const Vector2& p) { pos = p; }
  void set_size(const Vector2& s) { size = s; }
  void set_anchors_preset(LayoutPreset) {}
  void set_mouse_filter(MouseFilter) {}
  void add_theme_font_override(const StringName&, const Ref<Font>& f) { font = f; }
  void add_theme_font_size_override(const StringName&, int px) { fontPx = px; }
  void add_theme_color_override(const StringName&, const Color& c) { fontCol = c; }
  Ref<Font> get_theme_font(const StringName&) const { Ref<Font> f; f.instantiate(); return f; }
  Ref<Font> font; int fontPx = 16; Color fontCol{1, 1, 1, 1};
};
class Label : public Control { public: String text; HorizontalAlignment ha = HORIZONTAL_ALIGNMENT_LEFT; VerticalAlignment va = VERTICAL_ALIGNMENT_TOP; void set_text(const String& t) { text = t; } void set_horizontal_alignment(HorizontalAlignment h) { ha = h; } void set_vertical_alignment(VerticalAlignment v) { va = v; } };
class ColorRect : public Control {};
class CanvasLayer : public Node { public: int layer = 1; void set_layer(int l) { layer = l; } };

class Viewport : public Node {
 public:
  enum MSAA { MSAA_DISABLED, MSAA_2X, MSAA_4X, MSAA_8X };
  enum ScreenSpaceAA { SCREEN_SPACE_AA_DISABLED, SCREEN_SPACE_AA_FXAA };
  Vector2i size{640, 400}; MSAA msaa = MSAA_DISABLED; float scale3d = 1, lodPx = 1; ScreenSpaceAA ssaa = SCREEN_SPACE_AA_DISABLED; Camera3D* cam = nullptr; Ref<World3D> world; Ref<Texture2D> page;
  Viewport() { world.instantiate(); }
  Camera3D* get_camera_3d() const { return cam; }
  void set_msaa_3d(MSAA m) { msaa = m; }
  void set_screen_space_aa(ScreenSpaceAA a) { ssaa = a; }
  void set_scaling_3d_scale(float s) { scale3d = s; }
  void set_mesh_lod_threshold(float px) { lodPx = px; }
  void set_size(const Vector2i& s) { size = s; }
  void set_transparent_background(bool) {}
  void set_disable_3d(bool) {}
  Rect2 get_visible_rect() const { return Rect2(0, 0, (float)size.x, (float)size.y); }
  Ref<Texture2D> get_texture() const { return page; }
};
class SubViewport : public Viewport { public: enum UpdateMode { UPDATE_DISABLED, UPDATE_ONCE, UPDATE_ALWAYS }; SubViewport(); void set_update_mode(UpdateMode m); };
class Window : public Viewport { public: Vector2i get_size() const { return size; } };
class SceneTree : public Object {
 public:
  Window* root; std::vector<Node*> dead; bool quitting = false; int exitCode = 0; std::map<std::string, std::vector<Node*>> groups;
  SceneTree();
  static SceneTree* get();
  Window* get_root() const { return root; }
  void quit(int code = 0) { quitting = true; exitCode = code; }
  void call_group(const StringName& g, const StringName& method, const Variant& a);
  void process(double dt);   // _ready for the new, _process for all, then the freed go
  void flush();
};

// ---- glTF (gltf.cpp, cgltf) ----------------------------------------------------------------------------------------------------
class GLTFState : public Resource { public: void* data = nullptr; PackedByteArray bytes; ~GLTFState() override; };
class GLTFDocumentExtension : public Resource { public: virtual PackedStringArray _get_supported_extensions() { return {}; } };
class GLTFDocument : public Resource {
 public:
  Error append_from_buffer(const PackedByteArray& b, const String& base, const Ref<GLTFState>& st, uint32_t flags = 0);
  Node* generate_scene(const Ref<GLTFState>& st, float = 30, bool = false, bool = true);
  static void register_gltf_document_extension(const Ref<GLTFDocumentExtension>&, bool = false) {}
  static void unregister_gltf_document_extension(const Ref<GLTFDocumentExtension>&) {}
};

// ---- singletons ----------------------------------------------------------------------------------------------------------------
class ResourceLoader : public Object { public: static ResourceLoader* get_singleton(); Ref<Resource> load(const String& p); };
class ProjectSettings : public Object { public: static ProjectSettings* get_singleton(); String globalize_path(const String& p) const; };
class Engine : public Object { public: static Engine* get_singleton(); Object* get_main_loop() const; int64_t get_frames_drawn() const; double get_frames_per_second() const; };
class OS : public Object {
 public:
  static OS* get_singleton(); PackedStringArray args;
  String get_environment(const String& k) const { const char* v = std::getenv(k.s.c_str()); return v ? v : ""; }
  String get_name() const; bool has_feature(const String& f) const;
  PackedStringArray get_cmdline_user_args() const { return args; }
  PackedStringArray get_cmdline_args() const { return {}; }
};
class Time : public Object { public: static Time* get_singleton(); uint64_t get_ticks_msec() const; uint64_t get_ticks_usec() const; };
class Performance : public Object { public: enum Monitor { MEMORY_STATIC, OBJECT_COUNT, OBJECT_RESOURCE_COUNT, OBJECT_NODE_COUNT, RENDER_TEXTURE_MEM_USED, RENDER_BUFFER_MEM_USED, RENDER_VIDEO_MEM_USED }; static Performance* get_singleton(); double get_monitor(Monitor m) const; };
class WorkerThreadPool : public Object { public: static WorkerThreadPool* get_singleton(); int64_t add_task(const Callable& c, bool high = false, const String& desc = String()); Error wait_for_task_completion(int64_t id); bool is_task_completed(int64_t id) const; };
class RenderingServer : public Object {
 public:
  static RenderingServer* get_singleton();
  void directional_shadow_atlas_set_size(int, bool) {}
  RID skeleton_create(); void skeleton_allocate_data(RID s, int bones, bool = false); void skeleton_bone_set_transform(RID s, int i, const Transform3D& t);
  void instance_attach_skeleton(RID inst, RID s); void free_rid(RID r);
};
struct Skeleton { std::vector<float> m; int bones = 0; uint32_t version = 1; };   // 12 floats a bone, rows
Skeleton* skeletonOf(RID r);
}  // namespace godot
