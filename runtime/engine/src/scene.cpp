// engine/scene.cpp — objects, the node tree, meshes and multimeshes, singletons, worker tasks. No GPU here.
#include <pthread.h>
#include <sys/stat.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <fstream>
#include <shared_mutex>
#include <sstream>
#include <typeinfo>
#include <unordered_set>
#include "datafs.hpp"
#include "engine/gd.hpp"
#include "meshoptimizer.h"
#include "render.hpp"
#include "stage_ms.hpp"

namespace godot {
// ---- names and objects (leaked on purpose: glue statics outlive main) -----------------------------------------------------------
const std::string* StringName::intern(const char* c) {
  static std::shared_mutex& mu = *new std::shared_mutex; static auto& set = *new std::unordered_set<std::string>;
  std::string s(c);
  { std::shared_lock<std::shared_mutex> l(mu); auto it = set.find(s); if (it != set.end()) return &*it; }
  std::unique_lock<std::shared_mutex> l(mu); return &*set.insert(std::move(s)).first;
}
static std::mutex& objMu() { static std::mutex& m = *new std::mutex; return m; }
static std::unordered_map<uint64_t, Object*>& objs() { static auto& m = *new std::unordered_map<uint64_t, Object*>; return m; }
static std::atomic<uint64_t> nextId{1};
Object::Object() : oid(nextId++) { std::lock_guard<std::mutex> g(objMu()); objs()[oid] = this; }
Object::~Object() { std::lock_guard<std::mutex> g(objMu()); objs().erase(oid); }
Object* ObjectDB::get_instance(uint64_t id) { std::lock_guard<std::mutex> g(objMu()); auto it = objs().find(id); return it == objs().end() ? nullptr : it->second; }
size_t ObjectDB::count() { std::lock_guard<std::mutex> g(objMu()); return objs().size(); }
std::map<std::pair<std::string, std::string>, ClassDB::Fn>& ClassDB::table() { static auto& t = *new std::map<std::pair<std::string, std::string>, Fn>; return t; }
std::string& ClassDB::cur() { static std::string& s = *new std::string; return s; }
Ref<Resource> Resource::duplicate(bool) const { std::fprintf(stderr, "engine: duplicate() of an unsupported resource\n"); return Ref<Resource>(); }

String Variant::str() const {
  char b[96];
  switch (type) {
    case NIL: return "<null>";
    case BOOL: return this->b ? "true" : "false";
    case INT: return String::num_int64(i);
    case FLOAT: { String s = String::num(f); if (s.s.find_first_of(".en") == std::string::npos) s.s += ".0"; return s; }
    case STRING: return *(const String*)box.get();
    case VECTOR2: std::snprintf(b, sizeof b, "(%g, %g)", v[0], v[1]); return b;
    case VECTOR3: std::snprintf(b, sizeof b, "(%g, %g, %g)", v[0], v[1], v[2]); return b;
    case VECTOR4: case COLOR: std::snprintf(b, sizeof b, "(%g, %g, %g, %g)", v[0], v[1], v[2], v[3]); return b;
    default: return "<object>";
  }
}

// ---- materials -------------------------------------------------------------------------------------------------------------------
void Shader::set_code(const String& c) { code = c.s; uint64_t h = 1469598103934665603ull; for (unsigned char ch : code) { h ^= ch; h *= 1099511628211ull; } key = h; gpu = nullptr; }
Material::~Material() { eng::freeMaterial(gpu); }
void Material::setParam(const StringName& n, const Variant& v) {
  ParamValue p;
  switch (v.type) {
    case Variant::BOOL: case Variant::INT: case Variant::FLOAT: p.n = 1; p.v[0] = (float)v.num(); break;
    case Variant::VECTOR2: p.n = 2; std::memcpy(p.v, v.v, 16); break;
    case Variant::VECTOR3: p.n = 3; std::memcpy(p.v, v.v, 16); break;
    case Variant::VECTOR4: case Variant::COLOR: p.n = 4; std::memcpy(p.v, v.v, 16); break;
    case Variant::OBJECT: p.n = 0; p.tex = v.ref<Texture2D>(); break;
    case Variant::PACKED_FLOAT32_ARRAY: { auto& a = *(const PackedFloat32Array*)v.box.get(); p.n = 1; p.arr = std::make_shared<std::vector<float>>(a.begin(), a.end()); break; }
#define PACKED(T, N) { auto& a = *(const T*)v.box.get(); p.n = N; p.arr = std::make_shared<std::vector<float>>(); for (auto& e : a) for (int k = 0; k < N; k++) p.arr->push_back(e[k]); break; }
    case Variant::PACKED_VECTOR2_ARRAY: PACKED(PackedVector2Array, 2)
    case Variant::PACKED_VECTOR3_ARRAY: PACKED(PackedVector3Array, 3)
    case Variant::PACKED_VECTOR4_ARRAY: PACKED(PackedVector4Array, 4)
    case Variant::PACKED_COLOR_ARRAY: PACKED(PackedColorArray, 4)
#undef PACKED
    default: break;
  }
  for (auto& e : params) if (e.first == n.p) {
    ParamValue& q = e.second;
    if (q.n == p.n && !q.arr && !p.arr && q.tex == p.tex && std::memcmp(q.v, p.v, 16) == 0) return;   // (unchanged: most per-frame sets)
    q = p; version++; return;
  }
  params.push_back({n.p, p}); version++;
}
/** StandardMaterial3D on engine/shaders/standard.gdshader: one text per variant, so the bundle holds each once */
void BaseMaterial3D::build() {
  std::string code = "shader_type spatial;\nrender_mode " + std::string(cull == CULL_DISABLED ? "cull_disabled" : cull == CULL_FRONT ? "cull_front" : "cull_back") + (shading == SHADING_MODE_UNSHADED ? ", unshaded" : "") + (transp == TRANSPARENCY_ALPHA ? ", blend_mix, depth_draw_never" : "") + ";\n";
  if (vcol) code += srgbVcol ? "#define VCOL 2\n" : "#define VCOL 1\n";
  if (tex[TEXTURE_ALBEDO].is_valid()) code += "#define TEX 1\n";
  if (transp == TRANSPARENCY_ALPHA_SCISSOR) code += "#define SCISSOR 1\n";
  if (transp == TRANSPARENCY_ALPHA) code += "#define BLEND 1\n";
  code += "#include \"res://engine/standard.gdshaderinc\"\n";
  static std::mutex& mu = *new std::mutex; static auto& cache = *new std::map<std::string, Ref<Shader>>;
  { std::lock_guard<std::mutex> g(mu); Ref<Shader>& s = cache[code]; if (s.is_null()) { s.instantiate(); s->set_code(code); } if (!(shader == s)) { shader = s; version++; } }
  const Color l = albedo.srgb_to_linear();
  setParam("albedo", Color(l.r, l.g, l.b, albedo.a)); setParam("rough", rough); setParam("metal", metal); setParam("spec", spec); setParam("scissor", scissor);
  if (tex[TEXTURE_ALBEDO].is_valid()) setParam("tex", tex[TEXTURE_ALBEDO]);
}

#include "mesh.inl"
// ---- nodes -----------------------------------------------------------------------------------------------------------------------
Node::~Node() {
  if (parent) parent->remove_child(this);
  while (!kids.empty()) { Node* k = kids.back(); kids.pop_back(); k->parent = nullptr; delete k; }
  if (!groups.empty()) { SceneTree* t = SceneTree::get(); for (auto& g : groups) { auto& v = t->groups[g]; v.erase(std::remove(v.begin(), v.end(), this), v.end()); } }
  if (dying) { auto& d = SceneTree::get()->dead; d.erase(std::remove(d.begin(), d.end(), this), d.end()); }
}
void Node::enter(bool in) { inTree = in; if (!in) _exit_tree(); if (Camera3D* c = dynamic_cast<Camera3D*>(this)) { Viewport* v = SceneTree::get()->root; if (in && !v->cam) c->make_current(); if (!in && v->cam == c) v->cam = nullptr; } for (size_t i = 0; i < kids.size(); i++) kids[i]->enter(in); }
void Node::add_child(Node* n, bool, int) { n->parent = this; kids.push_back(n); if (Node3D* q = dynamic_cast<Node3D*>(n)) { q->gdirty = false; q->touch(); } if (inTree) n->enter(true); }
void Node::remove_child(Node* n) { auto it = std::find(kids.begin(), kids.end(), n); if (it == kids.end()) return; kids.erase(it); n->parent = nullptr; if (n->inTree) n->enter(false); }
void Node::queue_free() { if (dying) return; dying = true; SceneTree::get()->dead.push_back(this); }
void Node::add_to_group(const StringName& g, bool) { groups.push_back(*g.p); SceneTree::get()->groups[*g.p].push_back(this); }
Viewport* Node::get_viewport() const { return inTree ? SceneTree::get()->root : nullptr; }
Window* Node::get_window() const { return inTree ? SceneTree::get()->root : nullptr; }
SceneTree* Node::get_tree() const { return inTree ? SceneTree::get() : nullptr; }
Node* Node::duplicate(int f) const {
  Node* n; const Node3D* s = dynamic_cast<const Node3D*>(this);
  auto geom = [](GeometryInstance3D* d, const GeometryInstance3D* q) { d->over = q->over; d->customBox = q->customBox; d->hasBox = q->hasBox; d->rangeBegin = q->rangeBegin; d->rangeEnd = q->rangeEnd; d->noShadow = q->noShadow; d->lodBias = q->lodBias; };
  if (auto* m = dynamic_cast<const MeshInstance3D*>(this)) { auto* d = new MeshInstance3D(); d->mesh = m->mesh; d->surfOver = m->surfOver; geom(d, m); n = d; }
  else if (auto* m2 = dynamic_cast<const MultiMeshInstance3D*>(this)) { auto* d = new MultiMeshInstance3D(); d->mm = m2->mm; geom(d, m2); n = d; }
  else n = s ? new Node3D() : new Node();
  if (s) { auto* d = static_cast<Node3D*>(n); d->xf = s->xf; d->vis = s->vis; }
  n->name = name; for (Node* k : kids) n->add_child(k->duplicate(f)); return n;
}
Ref<World3D> Node3D::get_world_3d() const { return inTree ? SceneTree::get()->root->world : Ref<World3D>(); }
void Camera3D::make_current() { Viewport* v = SceneTree::get()->root; if (v->cam) v->cam->cur = false; v->cam = this; cur = true; }
void WorldEnvironment::set_environment(const Ref<Environment>& e) { env = e; SceneTree::get()->root->world->env = e; }
SceneTree::SceneTree() { root = new Window(); root->name = "root"; root->inTree = true; }
SceneTree* SceneTree::get() { static SceneTree* t = new SceneTree(); return t; }
void SceneTree::call_group(const StringName& g, const StringName&, const Variant& a) { for (Node* n : groups[*g.p]) if (Node3D* q = dynamic_cast<Node3D*>(n)) q->set_visible((bool)a); }   // (set_visible is the only call the glue makes)
static void processAll(Node* n, double dt) {
  if (!n->readyDone) { n->readyDone = true; for (size_t i = 0; i < n->kids.size(); i++) processAll(n->kids[i], 0); n->_ready(); if (dt == 0) return; n->_process(dt); return; }
  if (geo::stage::always) { const double t0 = geo::stage::now(); n->_process(dt); const double d = geo::stage::now() - t0; if (d > 5) geo::stage::add(typeid(*n).name(), d); } else n->_process(dt);
  for (size_t i = 0; i < n->kids.size(); i++) processAll(n->kids[i], dt);
}
void SceneTree::process(double dt) { processAll(root, dt); flush(); }
void SceneTree::flush() { while (!dead.empty()) { Node* n = dead.back(); dead.pop_back(); n->dying = false; delete n; } }

// ---- singletons -------------------------------------------------------------------------------------------------------------------
#define SINGLETON(T) T* T::get_singleton() { static T* t = new T(); return t; }
SINGLETON(ResourceLoader) SINGLETON(ProjectSettings) SINGLETON(Engine) SINGLETON(OS) SINGLETON(Time) SINGLETON(Performance) SINGLETON(WorkerThreadPool) SINGLETON(RenderingServer)
Ref<Resource> ResourceLoader::load(const String& p) {   // shaders only: the baker expands the file (tools/bake_shaders.py)
  static std::mutex& mu = *new std::mutex; static auto& cache = *new std::map<std::string, Ref<Shader>>; std::lock_guard<std::mutex> g(mu);
  Ref<Shader>& s = cache[p.s]; if (s.is_null()) { s.instantiate(); s->set_code("#include \"" + p.s + "\"\n"); s->path = p.s; } return s;
}
String ProjectSettings::globalize_path(const String& p) const {
  if (p.begins_with("res://")) return geo::datafs::root() + "/runtime/godot/" + p.s.substr(6);
  if (p.begins_with("user://")) return eng::userDir() + "/" + p.s.substr(7);
  return p;
}
static std::string userPlace() { const char* e = std::getenv("ENGINE_USER_DIR"); if (!e || !*e) return eng::userHome(); mkdir(e, 0755); return e; }
}  // namespace godot
std::string eng::userDir() { static const std::string& d = *new std::string(godot::userPlace()); return d; }
namespace godot {
Object* Engine::get_main_loop() const { return SceneTree::get(); }
int64_t Engine::get_frames_drawn() const { return eng::stats.frames; }
double Engine::get_frames_per_second() const { return eng::stats.fps; }
static const auto T0 = std::chrono::steady_clock::now();
static std::atomic<int64_t> clockBase{-1}, clockAt{0};   // a film's clock (app/film.cpp): the time it was given, and the wall's when it was
static int64_t wallUs() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - T0).count(); }
uint64_t Time::get_ticks_usec() const { const int64_t b = clockBase; return (uint64_t)(b < 0 ? wallUs() : b + std::min<int64_t>(wallUs() - clockAt, 1000)); }
}  // namespace godot
namespace eng { void clockHold() { godot::clockBase = godot::wallUs(); godot::clockAt = godot::wallUs(); } void clockStep(double s) { godot::clockBase = godot::clockBase + (int64_t)std::llround(s * 1e6); godot::clockAt = godot::wallUs(); } double wallS() { return godot::wallUs() / 1e6; } }
namespace godot {
uint64_t Time::get_ticks_msec() const { return get_ticks_usec() / 1000; }
String OS::get_name() const {
#if defined(__EMSCRIPTEN__)
  return "Web";
#elif defined(ENGINE_IOS)
  return "iOS";
#elif defined(__APPLE__)
  return "macOS";
#else
  return "Linux";
#endif
}
bool OS::has_feature(const String& f) const {
  const std::string n = get_name().to_lower().s;
  return f.s == n || (f.s == "mobile" && n == "ios");
}
double Performance::get_monitor(Monitor m) const {
  switch (m) { case OBJECT_COUNT: return (double)ObjectDB::count(); case RENDER_TEXTURE_MEM_USED: return (double)eng::stats.texBytes; case RENDER_BUFFER_MEM_USED: return (double)eng::stats.bufBytes; case RENDER_VIDEO_MEM_USED: return (double)(eng::stats.texBytes + eng::stats.bufBytes); default: return 0; }
}

#include "workers.inl"
static std::map<uint64_t, Skeleton>& skels() { static auto& m = *new std::map<uint64_t, Skeleton>; return m; }
Skeleton* skeletonOf(RID r) { auto it = skels().find(r.id); return it == skels().end() ? nullptr : &it->second; }
RID RenderingServer::skeleton_create() { const uint64_t id = nextId++; skels()[id]; return {id}; }
void RenderingServer::skeleton_allocate_data(RID s, int n, bool) { if (Skeleton* k = skeletonOf(s)) { k->bones = n; k->m.assign((size_t)n * 12, 0.f); for (int i = 0; i < n; i++) k->m[i * 12] = k->m[i * 12 + 5] = k->m[i * 12 + 10] = 1; } }
void RenderingServer::skeleton_bone_set_transform(RID s, int i, const Transform3D& t) { if (Skeleton* k = skeletonOf(s)) { float* d = &k->m[(size_t)i * 12]; for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) d[r * 4 + c] = t.basis.rows[r][c]; d[r * 4 + 3] = t.origin[r]; } k->version++; } }
void RenderingServer::instance_attach_skeleton(RID inst, RID s) { if (auto* g = dynamic_cast<GeometryInstance3D*>(ObjectDB::get_instance(inst.id))) g->skel = s; }
void RenderingServer::free_rid(RID r) { skels().erase(r.id); }
}  // namespace godot
