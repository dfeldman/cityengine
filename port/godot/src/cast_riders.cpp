// cast_riders.cpp: see cast_riders.h.
#include "cast_riders.h"
#include <atomic>
#include <chrono>
#include <cstring>
#include <map>
#include <thread>
#include <unordered_map>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include "quality.h"
#include "moto.hpp"
using namespace godot; using namespace geo::cast;
namespace cityport {
namespace {
TUNE(double, FOOT_DOWN_S, .55); TUNE(double, FOOT_DOWN_V, .15); TUNE(double, FOOT_UP_V, .45);      // s to put a foot down or up; m/s under which it goes down, over which it comes up
TUNE(double, STOP_LEAN, .10); TUNE(double, TURN_LEAN, .75); TUNE(double, TURN_LEAN_MOST, .30);      // rad: the bike on one foot; into a bend, as a share of what balance asks, and at most
TUNE(double, METRES_A_TURN, 5.1); TUNE(double, COAST_SHARE, .22); TUNE(double, SIGNAL_SHARE, .05); TUNE(double, STAND_SLOPE, .045);      // m the bike goes in a turn of the cranks; how often they roll without pedalling; how often an arm is out; the slope above which some stand up
TUNE(double, HELMETS_SF, .72); TUNE(double, HELMETS_PARIS, .34);      // cyclists with a helmet
TUNE(double, ABREAST, .85); TUNE(double, ABREAST_LONG, 2.0);      // m: cyclists the simulation has in one place ride this far apart, once they are this close behind each other
TUNE(double, BIKE_FAR, 60);      // m from the eye: farther bikes keep their cranks and wheels, but no pedals
constexpr int STRIDE = 16;
double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
// (the shader of the scooters and motorcycles, ride_port.cpp VEHICLE_SHADER)
constexpr double CARRY_NEAR = 16, CARRY_STRAPS = 18, CARRY_SMALL = 27, CARRY_SEEN = 70;      // m from the eye: the full bag; its straps; cups and umbrellas; any
const char* MACHINE_SHADER = R"(shader_type spatial;
render_mode cull_disabled;
varying vec3 tint;
void vertex() { tint = INSTANCE_CUSTOM.rgb; }
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void fragment() { ALBEDO = lin(mix(COLOR.rgb, tint, COLOR.a)); ROUGHNESS = 0.55; METALLIC = 0.1; })";
constexpr float FRAMES_[10][3] = {{.10f, .11f, .12f}, {.13f, .22f, .36f}, {.62f, .12f, .10f}, {.86f, .85f, .80f}, {.16f, .33f, .24f}, {.45f, .47f, .50f}, {.22f, .52f, .60f}, {.80f, .55f, .12f}, {.36f, .20f, .12f}, {.10f, .11f, .12f}};
constexpr float PRAMS[8][3] = {{.1f, .12f, .22f}, {.07f, .07f, .08f}, {.2f, .2f, .22f}, {.45f, .46f, .48f}, {.3f, .33f, .24f}, {.62f, .5f, .35f}, {.4f, .1f, .14f}, {.45f, .58f, .72f}};      // crowd_port.cpp PRAM_COLOURS, CHAIR_FRAMES, DECK_COLOURS
constexpr float CHAIRS[8][3] = {{.08f, .08f, .09f}, {.08f, .08f, .09f}, {.7f, .71f, .73f}, {.7f, .71f, .73f}, {.3f, .31f, .33f}, {.1f, .25f, .6f}, {.6f, .08f, .1f}, {.35f, .15f, .5f}};
constexpr float DECKS[6][3] = {{.78f, .62f, .42f}, {.08f, .08f, .08f}, {.7f, .12f, .1f}, {.12f, .35f, .6f}, {.9f, .75f, .15f}, {.2f, .5f, .3f}};
constexpr float SHELLS[7][3] = {{.92f, .92f, .90f}, {.08f, .08f, .09f}, {.08f, .08f, .09f}, {.55f, .57f, .60f}, {.70f, .12f, .12f}, {.16f, .30f, .52f}, {.78f, .80f, .30f}};
BikePart helmet(bool motor) {      // a helmet round a head of half size 1: a cap lower behind than in front, with dark slots from front to back; motor: smooth, down over the ears
  BikePart m; const int N = 72, R = 24; auto at = [motor](float a, float b) { const float brim = (motor ? .22f - .95f * smooth(.10f, .50f, .5f - .5f * std::cos(a)) : .10f - .16f * (.5f - .5f * std::cos(a))), y = brim + (1 - brim) * b, r = std::sqrt(std::max(0.f, 1 - (y < 0 ? .25f : 1.f) * y * y)) * (1 + .05f * (1 - b)); return Vec{std::sin(a) * r, y * 1.02f, std::cos(a) * r * 1.08f - .05f}; };
  auto quad = [&](Vec a, Vec b, Vec c, Vec d, bool dark) { const Vec n = norm(cross(b - a, d - a)), mid = (a + c) * .5f; const Vec k = dot(n, mid) < 0 ? n * -1 : n; const uint32_t o = (uint32_t)(m.positions.size() / 3); for (const Vec& p : {a, b, c, d}) { const Vec q = dark ? p * .965f : p; for (float v : {q.x, q.y, q.z}) m.positions.push_back(v); const Vec nn = norm(k + norm(p) * 1.5f); for (float v : {nn.x, nn.y, nn.z}) m.normals.push_back(v); for (float v : {.05f, .05f, .055f, dark ? 0.f : 1.f}) m.colours.push_back(v); } for (uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u}) m.indices.push_back(o + i); };
  for (int j = 0; j < R; j++) for (int i = 0; i < N; i++) { const float a0 = 6.2831853f * i / N, a1 = 6.2831853f * (i + 1) / N, b0 = (float)j / R, b1 = (float)(j + 1) / R; const Vec c = at((a0 + a1) / 2, (b0 + b1) / 2); const float lane = std::fabs(c.x) * 6.2f; const bool slot = !motor && b0 > .30f && std::fabs(lane - std::round(lane)) < .24f && ((int)std::lround(lane) & 1) && std::fabs(c.z) < .82f && std::fabs(c.z) > .06f; quad(at(a0, b0), at(a1, b0), at(a1, b1), at(a0, b1), slot); }
  for (int i = 0; i < N; i++) { const float a0 = 6.2831853f * i / N, a1 = 6.2831853f * (i + 1) / N; const Vec p = at(a0, 0), q = at(a1, 0), d{0, -.05f, 0}; quad(p, q, q * .93f + d, p * .93f + d, true); }
  return m;
}
}  // namespace
static CastRiders* g_riders = nullptr;
struct CastRiders::Impl {
  struct Pool { Ref<MultiMesh> mm; MultiMeshInstance3D* node = nullptr; PackedFloat32Array buf; int n = 0, cap = 0, shown = 0; Vector3 lo, hi; };
  struct Man { int person = -1; Dress dress; Ride r; double v = 0, yaw = 0, w = 0, slope = 0, wheel = 0, rolled = 0, lx = 0, lz = 0, ox = 0, oz = 0, down = 0, pedal = 1, side = 0; long seen = 0; bool helmet = false; float shell[3] = {}, paint[3] = {}; };
  Node3D* parent; bool paris; int pick; std::thread worker; std::atomic<int> stage{0}; bool up = false; BikeModel bike; CastMachines mc; BikePart cap, lid; std::map<std::string, Pool> pools; Ref<ShaderMaterial> mat; std::unordered_map<long, Man> men; std::vector<int> riders, close, drivers, chairs, any, statues; double dt = 0, clock = 0; long frame = 0; Stats st; double spent = 0;
  struct Spot { int kind; double x, z, h; long id = 0; }; std::vector<Spot> spots, spotsWas;
  std::map<std::string, int> names; std::vector<Track> tracks; std::unordered_map<uint32_t, int> actors; int player = -1; bool chairTest = false; Man me; Person reach; double eyeAt[3] = {}; bool haveEye = false;
  static CastBikeFit points() { const Bicycle& b = bicycle(); return {b.bb.y, b.crank, b.pedalX, b.saddle.y, b.saddle.z, b.grip.x, b.grip.y, b.grip.z, b.wheel, b.rear, b.front}; }
  void pool(const char* name, const BikePart& p) {
    const int64_t n = (int64_t)p.positions.size() / 3; PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n); I.resize((int64_t)p.indices.size()); for (int64_t i = 0; i < n; i++) { P.set(i, Vector3(p.positions[i * 3], p.positions[i * 3 + 1], p.positions[i * 3 + 2])); N.set(i, Vector3(p.normals[i * 3], p.normals[i * 3 + 1], p.normals[i * 3 + 2])); C.set(i, Color(p.colours[i * 4], p.colours[i * 4 + 1], p.colours[i * 4 + 2], p.colours[i * 4 + 3])); }
    int32_t* ix = I.ptrw(); for (size_t t = 0; t < p.indices.size(); t++) ix[t] = (int32_t)p.indices[t]; Array a; a.resize(godot::Mesh::ARRAY_MAX); a[godot::Mesh::ARRAY_VERTEX] = P; a[godot::Mesh::ARRAY_NORMAL] = N; a[godot::Mesh::ARRAY_COLOR] = C; a[godot::Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(godot::Mesh::PRIMITIVE_TRIANGLES, a); m->surface_set_material(0, mat);
    Pool& q = pools[name]; q.mm.instantiate(); q.mm->set_transform_format(MultiMesh::TRANSFORM_3D); q.mm->set_use_custom_data(true); q.mm->set_mesh(m); q.cap = 16; q.mm->set_instance_count(q.cap); q.mm->set_visible_instance_count(0); q.buf.resize((int64_t)q.cap * STRIDE); q.node = memnew(MultiMeshInstance3D); q.node->set_name(String("riders.") + name); q.node->set_multimesh(q.mm); q.node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_ON); q.node->set_visible(false); parent->add_child(q.node);
  }
  void put(const char* name, const Transform3D& t, const float* c) {
    auto it = pools.find(name); if (it == pools.end()) return; Pool& q = it->second; if (q.n >= q.cap) { q.cap *= 2; q.mm->set_instance_count(q.cap); q.buf.resize((int64_t)q.cap * STRIDE); } float* d = q.buf.ptrw() + (int64_t)q.n * STRIDE; for (int r = 0; r < 3; r++) { for (int k = 0; k < 3; k++) d[r * 4 + k] = (float)t.basis.rows[r][k]; d[r * 4 + 3] = (float)t.origin[r]; } d[12] = c[0]; d[13] = c[1]; d[14] = c[2]; d[15] = 0;
    const Vector3 e(1.3f, 1.3f, 1.3f), lo = t.origin - e, hi = t.origin + e; q.lo = q.n ? q.lo.min(lo) : lo; q.hi = q.n ? q.hi.max(hi) : hi; q.n++;
  }
  void adopt() {
    Ref<Shader> sh; sh.instantiate(); sh->set_code(MACHINE_SHADER); mat.instantiate(); mat->set_shader(sh); static const char* PART[7] = {"frame", "bars", "wheelR", "wheelF", "crank", "pedalL", "pedalR"}; for (auto& p : bike.parts) if (p.node != 3) pool(PART[p.node], p);
    pool("pram", mc.pram); pool("chair", mc.chair); pool("chairWheels", mc.chairWheels); pool("board", mc.board); pool("helmet", cap); pool("lid", lid); for (int c = 1; c < CARRIES; c++) for (int far = 0; far < 2; far++) pool(carryName(c, far).c_str(), partOf(carryMesh(c, far))); mc = {}; for (auto& p : bike.parts) p = {}; const Cast& C = *CastFleet::now()->cast();
    for (size_t k = 0; k < (size_t)C.town; k++) { const Person& P = C.people[k]; if (canRide(P)) riders.push_back((int)k); if (canRide(P) && closeSleeves(P)) close.push_back((int)k); { bool hat = hooded(P); for (auto& w : P.wear) hat = hat || w.type == W_HAT; if (canDrive(P) && !hat) drivers.push_back((int)k); } if (canPush(P)) chairs.push_back((int)k); any.push_back((int)k); } up = true;
  }
  const Person& P(int k) const { return CastFleet::now()->cast()->people[(size_t)k]; }
  /** somebody out of a list, not like those riding near */
  int choose(const std::vector<int>& from, uint32_t id) { int best = from[0]; float bs = 1e9f; for (int k : from) { float c = unit(id, 100u + (uint32_t)k); if (P(k).age > .65f) c += .35f; if (P(k).is('F')) c += .25f; for (auto& kv : men) if (kv.second.person == k && kv.second.seen > frame - 60) c += .6f; if (c < bs) bs = c, best = k; } return best; }
  Man& man(long key, const std::vector<int>& from, double x, double z, double yaw) {
    Man& m = men[key]; if (m.person >= 0 && m.seen >= frame - 120) return m; m = Man(); const uint32_t id = (uint32_t)key * 2654435761u ^ 0x51f15e5u; m.person = choose(from, id); m.dress = geo::cast::dress(P(m.person), id); m.lx = x; m.lz = z; m.yaw = yaw; m.r.crank = unit(id, 74) * 6.28f; m.helmet = unit(id, 73) < (paris ? HELMETS_PARIS : HELMETS_SF) && !hooded(P(m.person)); for (auto& s : P(m.person).wear) if (s.type == W_HAT) m.helmet = false; std::memcpy(m.shell, SHELLS[(int)(unit(id, 72) * 6.99f)], 12); std::memcpy(m.paint, FRAMES_[(int)(unit(id, 71) * 9.99f)], 12); m.seen = 0; return m;
  }
  // the head's own turn on top of a pose: a helmet on it
  static std::string carryName(int c, bool far) { return "carry" + std::to_string(c) + (far ? "far" : ""); }
  static BikePart partOf(CarryMesh m) { BikePart b; b.positions = std::move(m.p); b.normals = std::move(m.n); b.colours = std::move(m.c); b.indices = std::move(m.i); return b; }
  std::unordered_map<int, CarryFit> fits; long carried = 0;
  /** T: the body's place; what hangs on the person as posed */
  void carry(int person, int what, uint32_t id, const Pose& p, const Placed& j, const Transform3D& T, double away) {
    static const bool off = [] { const char* e = std::getenv("GP_NOCARRY"); return e && *e == '1'; }(); if (off || !up || what <= NOTHING || what >= CARRIES || away > CARRY_SEEN || (away > CARRY_SMALL && (what == CUP || what == UMBRELLA))) return; const Person& B = P(person); auto it = fits.find(person); if (it == fits.end()) it = fits.emplace(person, carryFit(B)).first; const CarryFit& f = it->second; if (what == PACK && f.longHair) what = TOTE;
    const Vec c = carryColour(id, what); const float col[3] = {c.x, c.y, c.z}; auto at = [&](const CarryAt& a) { return T * Transform3D(Basis(Vector3(a.x.x, a.x.y, a.x.z), Vector3(a.y.x, a.y.y, a.y.z), Vector3(a.z.x, a.z.y, a.z.z)), Vector3(a.at.x, a.at.y, a.at.z)); };
    put(carryName(what, away > CARRY_NEAR).c_str(), at(carryAt(B, f, p, j, what)), col); carried++;
    if (what <= HANDBAG && away < CARRY_STRAPS) { const std::string n = "strap" + std::to_string(what) + "." + std::to_string(person); if (!pools.count(n)) pool(n.c_str(), partOf(carryStraps(B, f, what))); put(n.c_str(), at(onChest(B, p, j, {0, 0, 0})), col); }
  }
  void wearHelmet(const Man& m, const Figure& f, const Transform3D& T, bool motor = false) {
    const auto& h = CastFleet::now()->head(m.person); const Person& p = P(m.person); const Vec c = f.j.p[HEAD] + turn(f.p.q[HEAD], h.mid + Vec{0, h.half.y * .12f, 0} - p.joint[HEAD]); const Q& q = f.p.q[HEAD]; const Basis b(Quaternion(q.x, q.y, q.z, q.w)); put(motor ? "lid" : "helmet", T * Transform3D(b.scaled_local(Vector3(h.half.x + .024f, h.half.y * .88f + .020f, h.half.z + .022f)), Vector3(c.x, c.y, c.z)), m.shell); st.helmets++;
  }
  float brim(const Man& m) const { const auto& h = CastFleet::now()->head(m.person); return h.mid.y + h.half.y * .26f; }
  void figure(const Man& m, const Figure& f, const Transform3D& T, float seed, float cut, float head = 1) { const double at[3] = {T.origin.x, T.origin.y, T.origin.z}; float B[9]; for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) B[r * 3 + k] = (float)T.basis.rows[r][k]; CastFleet::now()->figure(m.person, f, m.dress, at, B, seed, head, cut); }
  static float ease(double from, double to, double by) { return (float)(from + std::clamp(to - from, -by, by)); }
  void glance(Man& m, uint32_t id, bool stopped) { const double b = clock / 2.9 + unit(id, 91) * 9; const uint32_t n = (uint32_t)(long)std::floor(b); const float u = unit(id, 1000u + n); const float want = stopped ? (u < .6f ? (unit(id, 1500u + n) - .5f) * 1.8f : 0) : u < .22f ? (unit(id, 1500u + n) - .5f) * 1.3f : (float)std::clamp(m.w * .5, -.5, .5); m.r.look += (want - m.r.look) * (float)std::min(1., dt * 5); m.r.nod += ((u > .85f ? .16f : 0) - m.r.nod) * (float)std::min(1., dt * 4); }
  void bikeParts(const Transform3D& T, const Man& m, float k, bool pedals) {
    const Vector3 X(1, 0, 0), pv(bike.steerPivot[0], bike.steerPivot[1], bike.steerPivot[2]), ax = Vector3(bike.steerAxis[0], bike.steerAxis[1], bike.steerAxis[2]).normalized(); const Transform3D S = T * Transform3D(Basis().scaled(Vector3(k, k, k)), Vector3()); auto node = [&](int i) { return Vector3(bike.pos[i][0], bike.pos[i][1], bike.pos[i][2]); };
    put("frame", S, m.paint); const Basis sb(ax, m.r.steer); const Transform3D st(sb, pv - sb.xform(pv)); put("bars", S * st, m.paint); const Basis wb(X, (float)m.wheel); put("wheelR", S * Transform3D(wb, node(2)), m.paint); put("wheelR", S * st * Transform3D(wb, node(3)), m.paint); const Transform3D cr(Basis(X, m.r.crank), node(4)); put("crank", S * cr, m.paint);
    if (pedals) for (int i : {5, 6}) put(i == 5 ? "pedalL" : "pedalR", S * cr * Transform3D(Basis(X, -m.r.crank), node(i)), m.paint);
  }
};
CastRiders::CastRiders(Node3D* parent, bool paris, int pick) : I(new Impl) { Impl* m = I.get(); m->parent = parent; m->paris = paris; m->pick = pick; g_riders = this; m->worker = std::thread([m] { m->bike = castBike(Impl::points(), 1, false); m->mc = castMachines(PRAM_Y, PRAM_Z, Chair().plateZ); m->cap = helmet(false); m->lid = helmet(true); m->stage = 1; }); }
CastRiders::~CastRiders() { if (g_riders == this) g_riders = nullptr; if (I->worker.joinable()) I->worker.join(); }
bool CastRiders::ready() const { return I->up; }
CastRiders* CastRiders::now() { return g_riders && g_riders->I->up && CastFleet::now() ? g_riders : nullptr; }
void CastRiders::note(int kind, double x, double z, double h) { I->spots.push_back({kind, x, z, h}); }
bool CastRiders::nearest(int kind, double& x, double& z, double& h) const { double b = 1e9; double ox = x, oz = z; for (const auto& s : I->spotsWas) if (s.kind == kind) if (const double d = std::hypot(s.x - ox, s.z - oz); d < b) { b = d; x = s.x; z = s.z; h = s.h; } return b < 1e8; }
void CastRiders::carry(int person, int what, uint32_t id, const Pose& p, const Placed& j, double x, double y, double z, float yaw, float size, double away) { I->carry(person, what, id, p, j, Transform3D(Basis(Vector3(0, 1, 0), yaw) * size, Vector3((float)x, (float)y, (float)z)), away); }
CastRiders::Stats CastRiders::stats() const { return I->st; }
void CastRiders::begin(double dt) { Impl& m = *I; if (!m.up) { if (m.stage == 1 && CastFleet::now()) m.adopt(); else return; } m.dt = std::clamp(dt, 0., .1); m.clock += m.dt; m.frame++; m.spent = 0; { const char* ct = std::getenv("GP_CHAIRTEST"); m.chairTest = ct && *ct == '1'; } m.spotsWas.swap(m.spots); m.spots.clear(); const double most = m.st.msMost; m.st = {}; m.st.msMost = most; for (auto& kv : m.pools) kv.second.n = 0; }

bool CastRiders::walker(const geo::sim::Walker& w, double groundY, bool onOwn, const Ground& ground, double out[3]) {
  Impl& m = *I; CastFleet* F = CastFleet::now(); if (!m.up || !F || !takes(w)) return false; out[0] = w.at.x; out[1] = w.at.z; out[2] = w.heading; const double d = F->away(w.at.x, w.at.z), RANGE = gq::cfg().crowdRange, t0 = nowMs(); if (d > RANGE) return true; m.spots.push_back({w.pram ? 15 : w.chair ? 13 : w.skate ? 14 : 11, w.at.x, w.at.z, w.heading, (long)w.id}); const float grow = (float)std::clamp((RANGE - d) / gq::cfg().crowdGrow, .02, 1.); const Cast& C = *F->cast(); const uint32_t id = (uint32_t)w.id;
  if (w.pram) {      // a walker with his feet and pace, and a pram before him
    const auto* s = F->walk(w, groundY, ground); if (!s) return true; Figure f; f.p = s->pose; f.j = s->joints; pushPram(C.people[(size_t)s->person], f.p, f.j, s->size, f.curl); const Basis b(Vector3(0, 1, 0), s->yaw); Impl::Man q; q.person = s->person; q.dress = s->dress; const Vector3 at((float)s->x, (float)s->y, (float)s->z); m.figure(q, f, Transform3D(b * (s->size * grow), at), unit(id, 5), 0); m.put("pram", Transform3D(b * grow, at), PRAMS[hash(id) % 8]); out[0] = s->x; out[1] = s->z; out[2] = s->yaw; m.st.rolling++; m.spent += nowMs() - t0; return true; }
  const bool chair = w.chair || (m.chairTest && !w.pram);      // (test: wheelchair users are rare)
  const bool bike = w.kind == geo::sim::WalkerKind::Cycle && !chair && !w.skate; Impl::Man& q = m.man(w.id, bike ? m.riders : chair ? m.chairs : m.close, w.at.x, w.at.z, w.heading); const double dt = std::max(1e-4, m.dt); const bool born = q.seen < m.frame - 2; q.seen = m.frame;
  const double mx = w.at.x - q.lx, mz = w.at.z - q.lz, mv = std::hypot(mx, mz); q.lx = w.at.x; q.lz = w.at.z; if (born) { q.v = w.speed; q.yaw = w.heading; q.ox = q.oz = 0; } else if (mv < .9) q.v += (mv / dt - q.v) * std::min(1., dt * 6);
  if (!born && mv > .25 + q.v * dt * 2 && mv < 3) { q.ox -= mx; q.oz -= mz; } const double fade = std::exp(-dt / .3); q.ox *= fade; q.oz *= fade; double aside = 0; if (bike) for (const auto& o : m.spotsWas) if (o.kind == 11 && o.id != (long)w.id) { const double ex = o.x - w.at.x, ez = o.z - w.at.z, sh = std::sin(w.heading), ch = std::cos(w.heading), along = ex * sh + ez * ch, over = ex * ch - ez * sh; if (std::fabs(along) < ABREAST_LONG && std::fabs(over) < ABREAST && std::cos(o.h - w.heading) > .5) { const bool right = std::fabs(over) > .05 ? over < 0 : w.id > o.id; aside += (right ? 1 : -1) * (ABREAST - std::fabs(over)) * .5; } }
  q.side += (std::clamp(aside, -.6, .6) - q.side) * (born ? 1 : std::min(1., dt * 1.6)); const double x = w.at.x + q.ox + q.side * std::cos(w.heading), z = w.at.z + q.oz - q.side * std::sin(w.heading);      // a step aside of the simulation is ridden, not jumped
  const double err = std::remainder(w.heading - q.yaw, 2 * M_PI), turn = std::clamp(err * 5, -2.6, 2.6); q.w += (turn - q.w) * std::min(1., dt * 9); q.yaw += q.w * dt; const double fx = std::sin(q.yaw), fz = std::cos(q.yaw), rolled = q.v * dt; q.rolled += rolled;
  double y = groundY, rise = 0; if (!onOwn) { const double a = ground(x + fx * .5, z + fz * .5), b = ground(x - fx * .5, z - fz * .5); if (std::fabs(a - b) < .5) { rise = a - b; y = (a + b) * .5; } } q.slope += (std::clamp(rise, -.35, .35) - q.slope) * std::min(1., dt * 8); const float pitch = (float)std::atan(q.slope);
  m.glance(q, id, q.v < .3); Transform3D T(Basis(Vector3(0, 1, 0), (float)q.yaw) * Basis(Vector3(1, 0, 0), -pitch), Vector3((float)x, (float)y, (float)z)); T.basis = T.basis * grow; out[0] = x; out[1] = z; out[2] = q.yaw;
  if (chair) { q.wheel = std::fmod(q.wheel + rolled / Chair().wheel, 2 * M_PI); const Figure f = wheelchair(C, C.people[(size_t)q.person], q.r, q.rolled, id, m.clock); m.figure(q, f, T, unit(id, 5), 0); const float* c = CHAIRS[hash(id) % 8]; m.put("chair", T, c); m.put("chairWheels", T * Transform3D(Basis(Vector3(1, 0, 0), (float)q.wheel), Vector3(0, Chair().wheel, Chair().axleZ)), c); m.st.rolling++; m.spent += nowMs() - t0; return true; }
  if (w.skate) { const float lean = (float)std::clamp(-q.v * q.w / 9.8, -.25, .25); q.r.roll += (lean - q.r.roll) * (float)std::min(1., dt * 4); const Transform3D L = T * Transform3D(Basis(Vector3(0, 0, 1), q.r.roll), Vector3()); const Figure f = skate(C, C.people[(size_t)q.person], q.r, id, m.clock); if (q.helmet) m.wearHelmet(q, f, L * Transform3D(Basis(Vector3(0, 1, 0), 1.5707963f), Vector3())); m.figure(q, f, L * Transform3D(Basis(Vector3(0, 1, 0), 1.5707963f), Vector3()), unit(id, 5), q.helmet ? m.brim(q) : 0); m.put("board", L * Transform3D(Basis(Vector3(0, 1, 0), 1.5707963f), Vector3()), DECKS[hash(id) % 6]); m.st.rolling++; m.spent += nowMs() - t0; return true; }
  // ---- a cyclist
  const Person& P = C.people[(size_t)q.person]; const float k = bikeSize(P); const double beat = m.clock / 4.5 + unit(id, 92) * 9; const uint32_t bn = (uint32_t)(long)std::floor(beat); if (q.v < FOOT_DOWN_V) q.down = 1; else if (q.v > FOOT_UP_V) q.down = 0; q.r.down = Impl::ease(q.r.down, q.down, dt / FOOT_DOWN_S);
  const bool coast = q.slope < -.03 || (q.slope < .02 && q.v > 2 && unit(id, 5000u + bn) < COAST_SHARE); q.pedal += ((coast || q.down > 0 ? 0 : 1) - q.pedal) * std::min(1., dt * 4); q.r.crank = (float)std::fmod(q.r.crank + rolled / k / METRES_A_TURN * 2 * M_PI * q.pedal, 2 * M_PI); q.wheel = std::fmod(q.wheel + rolled / (bicycle().wheel * k), 2 * M_PI);
  q.r.effort += ((float)std::clamp(.25 + q.slope * 8, 0., 1.) - q.r.effort) * (float)std::min(1., dt * 2); const bool stands = !q.down && q.v > .8 && q.v < 7 && unit(id, 93) < .45f && (q.slope > STAND_SLOPE || (unit(id, 6000u + bn / 2) < .05f && q.pedal > .9)); q.r.up = Impl::ease(q.r.up, stands ? 1 : 0, dt / .7); const float sg = unit(id, 7000u + bn), arm = q.v > 1.5 && !stands && sg < SIGNAL_SHARE && beat - std::floor(beat) < .55 ? (sg < SIGNAL_SHARE * .5f ? -1.f : 1.f) : 0; q.r.signal = Impl::ease(q.r.signal, arm, dt / .45);
  const double bend = q.v > .3 ? -std::atan(q.v * q.w / 9.8) * TURN_LEAN : 0; const float sway = .045f * q.r.up * std::sin(q.r.crank) + .012f * (float)(q.v > .3) * std::sin(q.r.crank) * q.r.effort; q.r.roll += ((float)(std::clamp(bend, -TURN_LEAN_MOST, TURN_LEAN_MOST) * (1 - q.r.down) + STOP_LEAN * smooth(0, 1, q.r.down)) - q.r.roll) * (float)std::min(1., dt * 6); q.r.steer += ((float)std::clamp(q.w * 1.0 / std::max(1.2, q.v), -.55, .55) + .02f * (float)std::sin(m.clock * 2.1 + id) - .12f * q.r.down - q.r.steer) * (float)std::min(1., dt * 8);
  const float roll = q.r.roll; q.r.roll = roll + sway; const Transform3D B = T * Transform3D(Basis(Vector3(0, 0, 1), q.r.roll), Vector3()); const Figure f = cycle(C, P, q.r, id, m.clock); q.r.roll = roll; m.figure(q, f, B, unit(id, 5), q.helmet ? m.brim(q) : 0); if (q.helmet) m.wearHelmet(q, f, B); if (unit(id, 403) < BIKE_PACKS) m.carry(q.person, PACK, id, f.p, f.j, B, d); m.bikeParts(B, q, k, d < BIKE_FAR); m.st.cyclists++; m.spent += nowMs() - t0; return true;
}

geo::twowheel::Fit CastRiders::fit(int kind) {      // measured on the kit's first body of each pose (two-wheeler.ts measureRideFit): the machines keep their shapes
  const int p = geo::twowheel::poseOf((geo::twowheel::Kind)kind); return p == 0 ? geo::twowheel::Fit{-.0271, {.005, .8312, -.0904}, {.1649, 1.0619, .3561}, {.1095, .0444, -.1026}} : p == 1 ? geo::twowheel::Fit{-.0349, {.0029, .5492, -.3255}, {.1645, .8441, .0111}, {.1892, .062, .0723}} : geo::twowheel::Fit{-.0324, {.0024, .4716, -.2824}, {.1486, .6462, .0519}, {.1863, .0341, -.1307}};
}
static Saddle saddleOf(int kind) {
  using namespace geo::twowheel; const Fit f = CastRiders::fit(kind); const Mount m = mountFor((geo::twowheel::Kind)kind, &f); Saddle s; s.kind = kind; s.grip = {(float)m.grip.x, (float)m.grip.y, (float)m.grip.z}; const VespaC v; const MotoC mo; const CruiserC c; const float fz = (float)m.foot.z, fy = (float)std::max(.22, m.foot.y - .04);
  if (kind == 0) s.foot = {0, (float)KickC().deck, 0}; else if (kind == 1) { s.seat = (float)v.seat; s.seatZ = (float)v.seatZ; const double b0 = v.seatZ + .25, b1 = m.grip.z + v.shieldAhead - .12; s.foot = {.095f, (float)v.floor, (float)((b0 + b1) / 2 + .02)}; } else if (kind == 2) { s.seat = (float)mo.seat; s.seatZ = (float)mo.seatZ; s.foot = {.18f, fy + .015f, fz}; } else { s.seat = (float)c.seat; s.seatZ = (float)c.seatZ; s.foot = {.24f, fy + .015f, fz + .08f}; }
  if (kind > 1) s.grip.x = (float)geo::moto::gripX(kind);      // (moto.hpp: real, wider bars)
  return s;
}
double CastRiders::leanOf(int kind, long id, double speed, double roll, double dt) { Impl& m = *I; if (!m.up) return roll; Impl::Man& q = m.man(id + 4000000000l, m.drivers, 0, 0, 0); q.v = speed; if (speed < FOOT_DOWN_V) q.down = 1; else if (speed > FOOT_UP_V) q.down = 0; q.r.down = Impl::ease(q.r.down, q.down, dt / FOOT_DOWN_S); q.r.roll = (float)(roll * (1 - q.r.down) + (kind == 0 ? 0 : .07) * smooth(0, 1, q.r.down)); q.seen = m.frame; return q.r.roll; }
void CastRiders::drive(int kind, long id, double x, double y, double z, double heading, double pitch, double roll) {
  Impl& m = *I; CastFleet* F = CastFleet::now(); if (!m.up || !F) return; const double t0 = nowMs(); Impl::Man& q = m.man(id + 4000000000l, m.drivers, x, z, heading); q.seen = m.frame; m.spots.push_back({12, x, z, heading}); q.w = std::remainder(heading - q.yaw, 2 * M_PI) / std::max(.004, m.dt); q.yaw = heading; m.glance(q, (uint32_t)id, q.v < .3); static const Saddle S[4] = {saddleOf(0), saddleOf(1), saddleOf(2), saddleOf(3)};
  const Transform3D T(Basis(Vector3(0, 1, 0), (float)heading) * Basis(Vector3(1, 0, 0), (float)-pitch) * Basis(Vector3(0, 0, 1), (float)roll), Vector3((float)x, (float)y, (float)z)); const Figure f = geo::cast::drive(*F->cast(), m.P(q.person), S[kind], q.r, (uint32_t)id, m.clock); const bool cap = kind ? true : q.helmet; m.figure(q, f, T, unit((uint32_t)id, 5), cap ? m.brim(q) : 0); if (cap) m.wearHelmet(q, f, T, kind != 0); m.st.drivers++; m.spent += nowMs() - t0;
}

double CastRiders::playerBike() const { const Impl& m = *I; return m.player < 0 ? 1 : bikeSize(m.P(m.player)); }
bool CastRiders::eye(double out[3]) const { if (!I->haveEye) return false; std::memcpy(out, I->eyeAt, sizeof I->eyeAt); return true; }
bool CastRiders::sleeves(float skin[3], float cloth[3]) const {
  const Impl& m = *I; if (m.player < 0) return false; const Person& P = m.P(m.player); const Dress& d = m.me.dress; const float pale[3] = {.60f, .335f, .235f}, dark[3] = {.20f, .098f, .060f}; for (int e = 0; e < 3; e++) { skin[e] = (P.african > .5f ? dark : pale)[e] * std::clamp(d.skin[e], .5f, 1.3f); cloth[e] = .08f; }
  for (int k = 0; k < SLOTS; k++) { const int w = (int)P.wear[k].type; if (w == W_NONE || w == W_SHOES || w == W_HAT || w == W_DENIM || w == W_SKIRT) continue; for (int e = 0; e < 3; e++) cloth[e] = std::clamp(d.dye[k][e], .012f, .55f); break; } return true;
}
void CastRiders::player(const Player& p) {
  Impl& m = *I; CastFleet* F = CastFleet::now(); if (!m.up || !F) return; const double t0 = nowMs(); const Cast& C = *F->cast(); Impl::Man& q = m.me; if (m.player < 0) { const uint32_t id = 77u + (uint32_t)m.pick * 13u; std::vector<int> slim; for (int k : m.close) if (m.P(k).name.rfind("black_jacket", 0) && m.P(k).name.rfind("black_loose", 0) && m.P(k).name.rfind("khaki", 0) && m.P(k).name.rfind("black_simple", 0) && m.P(k).name.rfind("distressed", 0) && wholeArms(m.P(k))) slim.push_back(k); const auto& L = slim.empty() ? m.close : slim; m.player = q.person = L[(size_t)(unit(id, 1) * L.size() * .9999f)]; if (!m.pick) for (int k : L) if (m.P(k).name == "jacket and jeans") m.player = q.person = k; /* nobody in a padded jacket: in first person the sleeves would fill the picture */ q.dress = geo::cast::dress(m.P(q.person), id); if (m.pick) geo::cast::sporty(q.dress, m.P(q.person), id); /* (the player: never one brown from hat to shoes) */ q.dress.gloves = false; /* always bare hands: gloves read as sleeves drawn over them (the owner, twice) */ for (int s = 0; s < 2; s++) q.r.hole[s] = holeOf(m.P(q.person), s); q.helmet = m.pick % 2 != 0; std::memcpy(q.shell, SHELLS[m.pick % 7], 12); for (auto& s : m.P(q.person).wear) if (s.type == W_HAT) q.helmet = false; }
  const Person& P = m.P(q.person); if (p.speed < FOOT_DOWN_V) q.down = 1; else if (p.speed > FOOT_UP_V) q.down = 0; q.v = p.speed; q.r.down = Impl::ease(q.r.down, q.down, m.dt / FOOT_DOWN_S); q.r.crank = (float)p.crank; q.r.city = true; q.r.steer = (float)p.steer; q.r.up = Impl::ease(q.r.up, p.slope > STAND_SLOPE * 1.3 && p.speed > .8 && p.speed < 6 ? 1 : 0, m.dt / .8); q.r.effort += ((float)std::clamp(.3 + p.slope * 8, 0., 1.) - q.r.effort) * (float)std::min(1., m.dt * 2); m.glance(q, 77, p.speed < .3); q.r.roll = 0;
  Transform3D T(Basis(Vector3(p.T[0], p.T[4], p.T[8]), Vector3(p.T[1], p.T[5], p.T[9]), Vector3(p.T[2], p.T[6], p.T[10])), Vector3(p.T[3], p.T[7], p.T[11])); Figure f; q.r.arms = false;
  if (p.standing) { static const std::string base = "standa"; const int c = std::max(0, C.clip(base)); f.p = C.stand(P, c, (float)std::fmod(m.clock / C.clips[(size_t)c].secs, 1.)); f.j = Cast::place(P, f.p); }
  else { f = cycle(C, P, q.r, 77, m.clock); const auto& h = F->head(q.person); const Vec e = f.j.p[HEAD] + turn(f.p.q[HEAD], Vec{0, h.mid.y + h.half.y * .1f, h.mid.z + h.half.z * .8f} - P.joint[HEAD]); m.eyeAt[0] = 0; m.eyeAt[1] = e.y; m.eyeAt[2] = e.z; m.haveEye = true; if (p.first) { q.r.arms = true; if (m.reach.name.empty()) m.reach = longArms(P); q.r.aimed = p.aimed; if (p.aimed) { q.r.eye = {0, (float)m.eyeAt[1], (float)m.eyeAt[2]}; for (int c = 0; c < 3; c++) { const Vector3 v = T.basis.transposed().xform(Vector3(p.look[c], p.look[3 + c], p.look[6 + c])); q.r.view[c] = {v.x, v.y, v.z}; } }      // (the shoulders keep to the camera: cycle())
    f = cycle(C, p.aimed ? P : m.reach, q.r, 77, m.clock); } }
  m.spots.push_back({28, p.T[3], p.T[11], std::atan2(p.T[2], p.T[10])}); if (!p.hidden && !(p.first && !p.standing)) { /* (first person: crowd_port.cpp riderArms) */ m.figure(q, f, T, .4f, p.first && !p.standing ? -1 : q.helmet && !p.standing ? m.brim(q) : 0); if (q.helmet && !p.first && !p.standing) m.wearHelmet(q, f, T); } m.spent += nowMs() - t0;
}

int CastRiders::track(const char* name, const CrowdBody& b) { Impl& m = *I; auto it = m.names.find(name); if (it != m.names.end()) return it->second; m.tracks.push_back(geo::cast::track(b.bake, b.rest, b.fps)); return m.names[name] = (int)m.tracks.size() - 1; }
bool CastRiders::act(const Act& a, const double M[16], double lift, double dist) {
  Impl& m = *I; CastFleet* F = CastFleet::now(); if (!m.up || !F || a.track < 0) return false; if (dist < 0) dist = F->away(M[12], M[14]); const double t0 = nowMs(); const Track& t = m.tracks[(size_t)a.track]; if (!t.ok()) return false; int& who = m.actors.try_emplace(a.who, a.person).first->second; if (a.person >= 0) who = a.person;
  if (who < 0) { const Cast& C = *F->cast(); const std::string s = a.suits; float bs = 1e9f; for (size_t k = 0; k < (size_t)C.town; k++) { const Person& P = C.people[k]; const float sc = trackScale(t, P); float c = unit(a.who, 100u + (uint32_t)k); if (s != "any" && (sc < .9f || sc > 1.13f)) c += 4 * std::fabs(sc - 1.02f) + 2; if (s == "act") { if (!closeSleeves(P)) c += 9; if (sc < .96f) c += 1; }
       if (s == "sit" && (!canSit(P) || longCoat(P))) c += 9;
      if (s[0] == 'b') { if (s != "beach" && P.is('D')) c += 20; bool light = false; for (const char* n : {"short-sleeved sports suit", "black_sleeveless", "shift dress", "t-shirt and jeans", "black_simple", "polka_dot"}) light = light || P.name.rfind(n, 0) == 0; if (!light) c += 9; } if (P.name == "brown_jacket_coat") c += 5; if (c < bs) bs = c, who = (int)k; } }
  Impl::Man q; q.person = who; const Person& P = m.P(who); q.dress = a.dress ? *a.dress : geo::cast::dress(P, a.who); if (a.tint && !a.dress) { bool top = false; for (int k = 0; k < SLOTS; k++) { const int w = (int)P.wear[k].type; if (w == W_NONE || w == W_SHOES || w == W_HAT) continue; const bool below = w == W_DENIM || w == W_SKIRT || (top && w == W_SUIT); if (!below) top = true; for (int e = 0; e < 3; e++) q.dress.dye[k][e] = std::clamp((float)std::pow(a.tint[(below ? 3 : 0) + e], 2.2), .006f, .8f); } }
  if (a.metal) for (int e = 0; e < 3; e++) { const float c = (float)std::pow(a.tint[e], 2.2); q.dress.skin[e] = c * 2.6f; q.dress.hair[e] = c * 6; for (auto& k : q.dress.dye) k[e] = c; }
  Figure f = follow(P, t, a.phase, a.holds, (float)-lift, a.who, m.clock); f.curl[0] = f.curl[1] = a.curl; Transform3D T(Basis(Vector3((float)M[0], (float)M[1], (float)M[2]), Vector3((float)M[4], (float)M[5], (float)M[6]), Vector3((float)M[8], (float)M[9], (float)M[10])), Vector3((float)M[12], (float)M[13], (float)M[14])); m.figure(q, f, T, unit(a.who, 5), 0); m.st.acts++; m.spots.push_back({a.suits[0] == 'b' ? 17 : a.suits[0] == 's' ? 18 : 16, M[12], M[14], std::atan2(M[8], M[10])}); m.spent += nowMs() - t0; return true;
}
void CastRiders::mark(int kind, double x, double z, double yaw) { I->spots.push_back({kind, x, z, yaw}); }
void CastRiders::posed(int kind, int person, const Figure& f, const Dress& d, double x, double y, double z, double yaw, uint32_t id, float size, float head) { Impl& m = *I; if (!m.up || !CastFleet::now()) return; Impl::Man q; q.person = person; q.dress = d; m.figure(q, f, Transform3D(Basis(Vector3(0, 1, 0), (float)yaw).scaled(Vector3(size, size, size)), Vector3((float)x, (float)y, (float)z)), unit(id, 5), 0, head); m.st.acts++; m.spots.push_back({head > 1 ? 21 : kind, x, z, yaw}); }
void CastRiders::end() {
  Impl& m = *I; if (!m.up) return; const double t0 = nowMs(); for (auto& kv : m.pools) { auto& q = kv.second; if (q.n) { q.mm->set_buffer(q.buf); q.mm->set_custom_aabb(AABB(q.lo, q.hi - q.lo)); q.mm->set_visible_instance_count(q.n); } if ((q.n > 0) != (q.shown > 0)) q.node->set_visible(q.n > 0); q.shown = q.n; }
  if (m.frame % 256 == 0) for (auto it = m.men.begin(); it != m.men.end();) it = it->second.seen < m.frame - 200 ? m.men.erase(it) : std::next(it); if (m.actors.size() > 4000) m.actors.clear(); m.spent += nowMs() - t0; m.st.ms = m.spent; if (m.frame > 120) m.st.msMost = std::max(m.st.msMost, m.spent);
  static const bool log = std::getenv("GP_CROWDLOG") != nullptr; if (log) { static double sum = 0; static int n = 0; sum += m.spent; if (++n == 300) { std::string near; for (int kind = 0; kind < 2; kind++) { double e = 1e9; const Impl::Man* q = nullptr; for (auto& kv : m.men) if (kv.second.seen == m.frame && (kv.first < 4000000000l) == !kind) if (const double f = CastFleet::now()->away(kv.second.lx, kv.second.lz); f < e) { e = f; q = &kv.second; } if (q) near += (kind ? ", nearest driver" : ", nearest rider") + std::string(" x=") + std::to_string(q->lx) + " z=" + std::to_string(q->lz); } std::fprintf(stderr, "riders: %d cyclists, %d drivers, %d rolling, %d acts, %d helmets, %.2f ms a frame, most %.2f%s\n", m.st.cyclists, m.st.drivers, m.st.rolling, m.st.acts, m.st.helmets, sum / n, m.st.msMost, near.c_str()); sum = 0; n = 0; } }
}
}  // namespace cityport
