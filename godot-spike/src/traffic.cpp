#include "traffic.h"
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/box_mesh.hpp>
#include <godot_cpp/classes/cylinder_mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <cmath>
#include <algorithm>

using namespace godot;

// tunables (traffic.ts values where it has them)
static const float CHOOSE = 40, NEAR_CELL = 16, FAR_M = 70, S0 = 2.0f, T_HEAD = 1.2f, A_MAX = 1.6f, B_COMF = 2.5f;
static const double CYCLE = 41, GREEN = 15, AMBER = 3, ALL_RED = 2.5;

float HeightGrid::at(float x, float z) const {
  if (!nx) return 0;
  int i = std::clamp((int)((x - x0) / cell), 0, nx - 1), j = std::clamp((int)((z - z0) / cell), 0, nz - 1);
  return h[j * nx + i];
}

bool Traffic::drives(const Dictionary &e) const {
  String kind = e["kind"];
  if ((bool)e["foot"] || kind == "cycleway") return false;
  if ((double)e["w"] < 4.2 && kind != "motorway_link") return false;
  if ((bool)e["tun"] && !(bool)e["bore"]) return false;
  return true;
}

void Traffic::build(const Dictionary &dump, Node3D *parent, const HeightGrid *ground) {
  ground_ = ground;
  Dictionary t = dump.get("traffic", Dictionary());
  Array es = t.get("edges", Array()), ns = t.get("nodes", Array()), cs = t.get("controls", Array());
  std::unordered_map<int64_t, int> nodeIx;
  for (int i = 0; i < ns.size(); i++) { Dictionary n = ns[i]; nodeIx[(int64_t)n["id"]] = n_.size(); n_.push_back({ (float)(double)n["x"], (float)(double)n["z"], {}, -1 }); }
  for (int i = 0; i < es.size(); i++) {
    Dictionary d = es[i];
    if (!drives(d)) continue;
    auto ia = nodeIx.find((int64_t)d["a"]), ib = nodeIx.find((int64_t)d["b"]);
    if (ia == nodeIx.end() || ib == nodeIx.end()) continue;
    Edge e; e.a = ia->second; e.b = ib->second; e.width = (double)d["w"]; e.lane = std::min(2.6f, e.width * 0.24f);
    e.ow = d["ow"]; e.owb = d["owb"];
    Array p = d["pts"]; float acc = 0;
    Variant hv = d["h"]; Array hs = hv.get_type() == Variant::ARRAY ? (Array)hv : Array();
    for (int k = 0; k + 1 < p.size(); k += 2) {
      float x = (double)p[k], z = (double)p[k + 1];
      if (!e.x.empty()) acc += std::hypot(x - e.x.back(), z - e.z.back());
      e.x.push_back(x); e.z.push_back(z); e.s.push_back(acc); e.y.push_back(k / 2 < hs.size() ? (float)(double)hs[k / 2] : ground ? ground->at(x, z) : 0);
    }
    e.len = acc;
    if (e.len < 12) continue;
    // service/alley factors aside, a street gets length_km * density cars (both directions)
    e.target = e.len / 1000.0 * density_;
    n_[e.a].edges.push_back(e_.size()); n_[e.b].edges.push_back(e_.size());
    e_.push_back(std::move(e));
  }
  for (int i = 0; i < cs.size(); i++) {
    Dictionary d = cs[i]; auto it = nodeIx.find((int64_t)d["node"]); if (it == nodeIx.end()) continue;
    Control c; String k = d["kind"]; c.kind = k == "lights" ? 0 : k == "stop4" ? 1 : 2; c.offset = (double)d["offset"]; c.radius = (double)d["radius"];
    Array g = d["group"];
    for (int j = 0; j < g.size(); j++) { Array pr = g[j]; c.group[(int)(int64_t)pr[0]] = (int)pr[1]; }
    n_[it->second].ctl = c_.size(); c_.push_back(std::move(c));
  }

  // rendering resources: SHAPES car shapes, each body (subdivided box ~2k tris), glass, 4 wheels, lights
  RenderingServer *rs = RenderingServer::get_singleton();
  RID scenario = parent->get_world_3d()->get_scenario();
  for (int s = 0; s < SHAPES; s++) {
    float L = 4.2f + 0.05f * s, Wd = 1.8f, Hh = 1.3f + 0.04f * s;
    Ref<StandardMaterial3D> paint; paint.instantiate(); paint->set_albedo(Color::from_hsv(s / (float)SHAPES, 0.6, 0.8)); paint->set_metallic(0.4); paint->set_roughness(0.4);
    Ref<StandardMaterial3D> glass; glass.instantiate(); glass->set_albedo(Color(0.1, 0.12, 0.15)); glass->set_roughness(0.1);
    Ref<StandardMaterial3D> dark; dark.instantiate(); dark->set_albedo(Color(0.05, 0.05, 0.05));
    Ref<StandardMaterial3D> light; light.instantiate(); light->set_albedo(Color(1, 0.9, 0.7)); light->set_emission(Color(1, 0.9, 0.7)); light->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    Ref<BoxMesh> body; body.instantiate(); body->set_size(Vector3(Wd, Hh * 0.6f, L)); body->set_subdivide_width(10); body->set_subdivide_height(6); body->set_subdivide_depth(20); body->surface_set_material(0, paint);
    Ref<BoxMesh> cab; cab.instantiate(); cab->set_size(Vector3(Wd * 0.9f, Hh * 0.4f, L * 0.5f)); cab->set_subdivide_width(4); cab->set_subdivide_depth(8); cab->surface_set_material(0, glass);
    Ref<CylinderMesh> wh; wh.instantiate(); wh->set_top_radius(0.33); wh->set_bottom_radius(0.33); wh->set_height(0.22); wh->set_radial_segments(18); wh->set_rings(1); wh->surface_set_material(0, dark);
    Ref<BoxMesh> lt; lt.instantiate(); lt->set_size(Vector3(Wd * 0.9f, 0.12f, 0.05f)); lt->surface_set_material(0, light);
    Ref<Mesh> parts[4] = { body, cab, wh, lt };
    for (int p = 0; p < 4; p++) {
      mm_[s][p] = keep(rs->multimesh_create());
      rs->multimesh_set_mesh(mm_[s][p], parts[p]->get_rid());
      inst_[s][p] = keep(rs->instance_create2(mm_[s][p], scenario));
      parent->set_meta(String("keep") + String::num_int64(s * 4 + p), parts[p]);  // keep the meshes alive
    }
  }
  // carkit bodies and wheels, if the dump has them
  {
    Ref<StandardMaterial3D> paint; paint.instantiate(); paint->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true); paint->set_metallic(0.35); paint->set_roughness(0.35);
    // carkit.gdshader: the Babylon carkit material (glass, paint from INSTANCE_COLOR, lamps). Each vertex's face role comes from
    // carkit.roles.bin (records in dump order: u8 namelen, name, u32 vertices, one role byte per vertex) into UV2.x.
    Ref<Material> carMat = paint;
    ResourceLoader *rl = ResourceLoader::get_singleton();
    if (rl->exists("res://shaders/carkit.gdshader")) {
      Ref<Shader> sh = rl->load("res://shaders/carkit.gdshader");
      if (sh.is_valid()) { Ref<ShaderMaterial> sm; sm.instantiate(); sm->set_shader(sh); carMat = sm; }
    }
    PackedByteArray roles; int64_t rpos = 0;
    if (carMat != paint && FileAccess::file_exists("res://shaders/carkit.roles.bin")) { Ref<FileAccess> f = FileAccess::open("res://shaders/carkit.roles.bin", FileAccess::READ); if (f.is_valid()) roles = f->get_buffer(f->get_length()); }
    // the built vertex colour moves to CUSTOM0 and COLOR goes white, so Godot's instance-colour multiply leaves just the paint
    auto carPrep = [&](const Ref<ArrayMesh> &m, Array arr) {
      PackedColorArray c = arr[Mesh::ARRAY_COLOR]; int64_t n = c.size();
      PackedFloat32Array c0; c0.resize(n * 4);
      for (int64_t i = 0; i < n; i++) { Color k = c[i]; c0.set(i * 4, k.r); c0.set(i * 4 + 1, k.g); c0.set(i * 4 + 2, k.b); c0.set(i * 4 + 3, k.a); c.set(i, Color(1, 1, 1, 1)); }
      arr[Mesh::ARRAY_COLOR] = c; arr[Mesh::ARRAY_CUSTOM0] = c0;
      m->clear_surfaces();
      m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), (uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT);
    };
    for (auto &b : bodies_) {
      bool prepped = false;
      if (carMat != paint && rpos < roles.size()) {
        int nl = roles[rpos]; int64_t nv = roles[rpos + 1 + nl] | (roles[rpos + 2 + nl] << 8) | (roles[rpos + 3 + nl] << 16) | ((int64_t)roles[rpos + 4 + nl] << 24);
        int64_t at = rpos + 5 + nl; rpos = at + nv;
        if (b->get_surface_count() == 1) {
          Array arr = b->surface_get_arrays(0); PackedVector3Array pv = arr[Mesh::ARRAY_VERTEX];
          if (pv.size() == nv) {
            PackedVector2Array u2; u2.resize(nv); for (int64_t i = 0; i < nv; i++) u2.set(i, Vector2(roles[at + i], 0));
            arr[Mesh::ARRAY_TEX_UV2] = u2; carPrep(b, arr); prepped = true;
          }
        }
      }
      if (carMat != paint && !prepped && b->get_surface_count() == 1) carPrep(b, b->surface_get_arrays(0));
      for (int i = 0; i < b->get_surface_count(); i++) b->surface_set_material(i, carMat);
      AABB bb = b->get_aabb(); bodyLen_.push_back(bb.size.z);
      RID mm = keep(rs->multimesh_create()); rs->multimesh_set_mesh(mm, b->get_rid()); keep(rs->instance_create2(mm, scenario));
      bodyMM_.push_back(mm); bodyBuf_.emplace_back();
    }
    if (wheels_.is_valid()) {
      if (carMat != paint && wheels_->get_surface_count() == 1) carPrep(wheels_, wheels_->surface_get_arrays(0));
      for (int i = 0; i < wheels_->get_surface_count(); i++) wheels_->surface_set_material(i, carMat);
      wheelMM_ = keep(rs->multimesh_create()); rs->multimesh_set_mesh(wheelMM_, wheels_->get_rid()); keep(rs->instance_create2(wheelMM_, scenario));
    }
    if (!bodies_.empty()) UtilityFunctions::print("traffic: ", (int)bodies_.size(), " carkit car shapes");
    if (bus_.is_valid()) { busMM_ = keep(rs->multimesh_create()); rs->multimesh_set_mesh(busMM_, bus_->get_rid()); keep(rs->instance_create2(busMM_, scenario)); }
  }
  Ref<BoxMesh> standin; standin.instantiate(); standin->set_size(Vector3(1.8, 1.4, 4.3));
  Ref<StandardMaterial3D> sm; sm.instantiate(); sm->set_albedo(Color(0.5, 0.5, 0.55)); standin->surface_set_material(0, sm);
  parent->set_meta("standin", standin);
  far_ = keep(rs->multimesh_create()); rs->multimesh_set_mesh(far_, standin->get_rid()); farInst_ = keep(rs->instance_create2(far_, scenario));
  UtilityFunctions::print("traffic: ", (int)e_.size(), " drivable edges, ", (int)n_.size(), " nodes, ", (int)c_.size(), " controls");
}

void Traffic::point(const Edge &e, float s, int dir, float &x, float &z, float &y, float &head) const {
  float d = dir > 0 ? s : e.len - s;
  d = std::clamp(d, 0.0f, e.len);
  size_t i = std::upper_bound(e.s.begin(), e.s.end(), d) - e.s.begin(); if (i == 0) i = 1; if (i >= e.s.size()) i = e.s.size() - 1;
  float seg = std::max(1e-3f, e.s[i] - e.s[i - 1]), f = (d - e.s[i - 1]) / seg;
  float dx = e.x[i] - e.x[i - 1], dz = e.z[i] - e.z[i - 1];
  if (dir < 0) { dx = -dx; dz = -dz; }
  float l = std::max(1e-3f, std::hypot(dx, dz));
  // right-hand traffic: offset to the right of travel (heading 0 = +z, right = (+dz, -dx) rotated)
  x = e.x[i - 1] + (e.x[i] - e.x[i - 1]) * f + dz / l * e.lane;
  z = e.z[i - 1] + (e.z[i] - e.z[i - 1]) * f - dx / l * e.lane;
  y = e.y[i - 1] + (e.y[i] - e.y[i - 1]) * f;
  head = std::atan2(dx, dz);
}

void Traffic::populate(float vx, float vz) {
  // retire far cars (traffic.ts: beyond 1.4 * range and unseen)
  for (size_t i = 0; i < v_.size();) {
    if (std::hypot(v_[i].x - vx, v_[i].z - vz) > range_ * 1.4) { e_[v_[i].edge].have--; v_[i] = v_.back(); v_.pop_back(); } else i++;
  }
  if (time_ < refill_) return;
  refill_ = time_ + 1.0;
  for (size_t k = 0; k < e_.size(); k++) {
    Edge &e = e_[k];
    float mx = e.x[e.x.size() / 2], mz = e.z[e.z.size() / 2];
    if (std::hypot(mx - vx, mz - vz) > range_) continue;
    int want = (int)e.target + (rnd() < e.target - (int)e.target ? 1 : 0);
    for (int tries = 0; e.have < want && tries < 4; tries++) {
      Veh v; v.edge = k; v.dir = e.ow ? 1 : e.owb ? -1 : (rnd() < 0.5 ? 1 : -1);
      v.bus = e.width >= 8 && rnd() < 0.11; v.len = v.bus ? 11.2f : 4.3f; v.width = v.bus ? 2.5f : 1.8f;
      v.s = (float)(rnd() * e.len); v.cruise = (float)(v.bus ? 4.5 + rnd() * 2.5 : 5 + rnd() * 2.5); v.speed = v.cruise * 0.5f; v.shape = (int)(rnd() * SHAPES);
      // not on top of another car (traffic.ts: vehicles.some(...) per try, O(N))
      bool clear = true;
      for (auto &o : v_) if (o.edge == v.edge && o.dir == v.dir && std::fabs(o.s - v.s) < 8) { clear = false; break; }
      if (!clear) continue;
      point(e, v.s, v.dir, v.x, v.z, v.y, v.head);
      v_.push_back(v); e.have++;
    }
  }
}

int Traffic::aspect(int node, int edge) const {
  int ci = n_[node].ctl; if (ci < 0) return 0;
  const Control &c = c_[ci]; if (c.kind != 0) return 0;
  auto it = c.group.find(edge); int g = it == c.group.end() ? 0 : it->second;
  double t = std::fmod(time_ + c.offset + (g ? CYCLE / 2 : 0), CYCLE);
  return t < GREEN ? 0 : t < GREEN + AMBER ? 1 : 2;
}

void Traffic::choose(Veh &v) {
  int node = node_at_end(v);
  const Edge &e = e_[v.edge];
  float hx, hz, hy, head; point(e, e.len, v.dir, hx, hz, hy, head);
  // exits weighted: straight 6, turn 2, no U-turn unless a dead end
  double total = 0; std::vector<std::pair<int, double>> opts;
  for (int k : n_[node].edges) {
    if (k == v.edge && n_[node].edges.size() > 1) continue;
    const Edge &x = e_[k]; int dir = x.a == node ? 1 : -1;
    if ((dir > 0 && x.owb) || (dir < 0 && x.ow)) continue;
    float ox, oz, oy, oh; point(x, 0, dir, ox, oz, oy, oh);
    float d = std::fabs(std::remainder(oh - head, 2 * (float)M_PI));
    double w = d < 0.5f ? 6 : 2; if (v.bus && d >= 0.5f) w = 0.3;
    opts.push_back({ k * 2 + (dir > 0 ? 0 : 1), w }); total += w;
  }
  if (opts.empty()) { v.next = -1; return; }
  double r = rnd() * total;
  for (auto &o : opts) { r -= o.second; if (r <= 0) { v.next = o.first >> 1; v.nextDir = (o.first & 1) ? -1 : 1; return; } }
  v.next = opts.back().first >> 1; v.nextDir = (opts.back().first & 1) ? -1 : 1;
}

bool Traffic::obb(float ax, float az, float ah, float al, float aw, float bx, float bz, float bh, float bl, float bw) {
  // separating axis test of two oriented boxes (sim/collide.ts overlap)
  float ac = std::cos(ah), as = std::sin(ah), bc = std::cos(bh), bs = std::sin(bh);
  float axes[4][2] = { { as, ac }, { ac, -as }, { bs, bc }, { bc, -bs } };
  float dx = bx - ax, dz = bz - az;
  for (auto &a : axes) {
    float ra = al / 2 * std::fabs(a[0] * as + a[1] * ac) + aw / 2 * std::fabs(a[0] * ac - a[1] * as);
    float rb = bl / 2 * std::fabs(a[0] * bs + a[1] * bc) + bw / 2 * std::fabs(a[0] * bc - a[1] * bs);
    if (std::fabs(dx * a[0] + dz * a[1]) > ra + rb) return false;
  }
  return true;
}

bool Traffic::may_enter(const Veh &v, int node) {
  if (v.next < 0) return false;
  int asp = aspect(node, v.edge); if (asp == 2 || (asp == 1 && v.speed > 4)) return false;
  int ci = n_[node].ctl;
  if (ci >= 0 && c_[ci].kind != 0 && v.stopped < 0.8f) return false;  // stop sign: halt first
  // the box: anyone in it on a conflicting course blocks; room beyond: the next lane's tail
  auto b = boxes_.find(node);
  if (b != boxes_.end()) for (int o : b->second) { const Veh &w = v_[o]; if (w.edge != v.edge || w.dir != v.dir) return false; }
  auto L = lanes_.find((int64_t)v.next * 2 + (v.nextDir > 0 ? 0 : 1));
  if (L != lanes_.end() && !L->second.empty()) { const Veh &tail = v_[L->second.back()]; if (tail.s < tail.len + 3) return false; }
  // left turns yield to oncoming cars bound for this node (toward index)
  auto T = toward_.find(node);
  if (T != toward_.end()) for (int o : T->second) { const Veh &w = v_[o]; if (&w == &v) continue; float toGo = e_[w.edge].len - w.s;
    if (toGo < 15 && w.speed > 2 && std::fabs(std::remainder(w.head - v.head, 2 * (float)M_PI)) > 2.6f && rnd() < 0.5) return false; }
  return true;
}

float Traffic::drive(Veh &v, int self) {
  const Edge &e = e_[v.edge];
  float toGo = e.len - v.s;
  float gap = 1e9f, lead = 0;
  auto obstacle = [&](float g, float sp) { if (g < gap) { gap = g; lead = sp; } };
  // lane leader (the lanes index is sorted far end first, so the previous car is the leader)
  int64_t key = (int64_t)v.edge * 2 + (v.dir > 0 ? 0 : 1);
  auto &lane = lanes_[key]; int pos = lanePos_[self];
  if (pos > 0) { const Veh &l = v_[lane[pos - 1]]; obstacle(l.s - v.s - l.len / 2 - v.len / 2, l.speed); }
  int node = node_at_end(v);
  if (toGo < CHOOSE && v.next < 0) choose(v);
  if (toGo < CHOOSE) {
    if (pos == 0 && v.next >= 0) {
      auto L = lanes_.find((int64_t)v.next * 2 + (v.nextDir > 0 ? 0 : 1));
      if (L != lanes_.end() && !L->second.empty()) { const Veh &t = v_[L->second.back()]; obstacle(toGo + t.s - t.len / 2 - v.len / 2, t.speed); }
    }
    if (v.box != node && !may_enter(v, node)) obstacle(toGo - 1.5f, 0);
  }
  // junction look-ahead: neighbours in the 3x3 near cells, swept boxes along the next 6 m
  if (toGo < 8 || v.box >= 0) {
    int cx = (int)std::floor(v.x / NEAR_CELL), cz = (int)std::floor(v.z / NEAR_CELL);
    float c = std::cos(v.head), s = std::sin(v.head);
    for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) {
      auto it = near_.find(((int64_t)(cx + i) << 32) ^ (uint32_t)(cz + j)); if (it == near_.end()) continue;
      for (int o : it->second) {
        if (o == self) continue; const Veh &w = v_[o];
        if (w.edge == v.edge && w.dir == v.dir) continue;
        for (float d = 0.75f; d <= 6; d += 0.75f)
          if (obb(v.x + s * d, v.z + c * d, v.head, v.len, v.width, w.x, w.z, w.head, w.len, w.width)) { if (self < o || w.speed < 0.5f) obstacle(d - 0.5f, w.speed); break; }
      }
    }
  }
  // IDM
  float v0 = v.cruise, sp = v.speed;
  float acc = A_MAX * (1 - std::pow(sp / v0, 4));
  if (gap < 1e8f) { float ss = S0 + std::max(0.0f, sp * T_HEAD + sp * (sp - lead) / (2 * std::sqrt(A_MAX * B_COMF))); acc -= A_MAX * (ss / std::max(0.1f, gap)) * (ss / std::max(0.1f, gap)); }
  return std::max(-8.0f, acc);
}

void Traffic::move(Veh &v, double dt) {
  v.s += v.speed * dt;
  if (v.speed < 0.3f) { v.stopped += dt; v.wait += dt; } else { v.stopped = 0; v.wait = 0; }
  Edge *e = &e_[v.edge];
  int node = node_at_end(v);
  if (e->len - v.s < 3) v.box = node;
  if (v.s >= e->len) {
    if (v.next < 0) choose(v);
    if (v.next < 0) { v.dir = -v.dir; v.s = 0; v.next = -1; }
    else { v.s -= e->len; e_[v.edge].have--; v.edge = v.next; v.dir = v.nextDir; v.next = -1; e_[v.edge].have++; }
    e = &e_[v.edge];
  }
  if (v.box >= 0 && v.s > v.len && v.box != node_at_end(v)) v.box = -1;
  // release valve: refused for 35 s, re-choose
  if (v.wait > 8 && v.next >= 0) { v.next = -1; v.wait = 0; }
  point(*e, v.s, v.dir, v.x, v.z, v.y, v.head);
  v.wheel += v.speed * dt / 0.33f;
}

void Traffic::update(double dt, float vx, float vz) {
  dt = std::min(dt, 0.1);
  time_ += dt;
  populate(vx, vz);
  // per-frame indexes
  lanes_.clear(); near_.clear(); boxes_.clear(); toward_.clear();
  for (int i = 0; i < (int)v_.size(); i++) {
    const Veh &v = v_[i];
    lanes_[(int64_t)v.edge * 2 + (v.dir > 0 ? 0 : 1)].push_back(i);
    near_[((int64_t)(int)std::floor(v.x / NEAR_CELL) << 32) ^ (uint32_t)(int)std::floor(v.z / NEAR_CELL)].push_back(i);
    if (v.box >= 0) boxes_[v.box].push_back(i);
    toward_[node_at_end(v)].push_back(i);
  }
  lanePos_.assign(v_.size(), 0);
  for (auto &kv : lanes_) {
    auto &L = kv.second;
    std::sort(L.begin(), L.end(), [&](int a, int b) { return v_[a].s > v_[b].s; });
    for (int k = 0; k < (int)L.size(); k++) lanePos_[L[k]] = k;
  }
  std::vector<float> acc(v_.size());
  for (int i = 0; i < (int)v_.size(); i++) acc[i] = drive(v_[i], i);
  for (int i = 0; i < (int)v_.size(); i++) { v_[i].speed = std::max(0.0f, v_[i].speed + acc[i] * (float)dt); move(v_[i], dt); }
  draw(vx, vz);
}

void Traffic::draw(float vx, float vz) {
  // instance buffers: 12 floats per transform (3x4 row-major), Godot frame (z mirrored)
  for (int s = 0; s < SHAPES; s++) for (int p = 0; p < 4; p++) buf_[s][p].clear();
  farBuf_.clear();
  auto put = [](std::vector<float> &b, const Basis &B, const Vector3 &o) {
    b.insert(b.end(), { B[0][0], B[0][1], B[0][2], o.x, B[1][0], B[1][1], B[1][2], o.y, B[2][0], B[2][1], B[2][2], o.z });
  };
  for (auto &b : bodyBuf_) b.clear();
  wheelBuf_.clear(); busBuf_.clear();
  for (auto &v : v_) {
    // carkit samples the ground for pitch and roll: four corners
    float c = std::cos(v.head), s = std::sin(v.head);
    float xx, zz, yf, yb, hh; const Edge &E = e_[v.edge];
    point(E, std::min(E.len, v.s + v.len / 2), v.dir, xx, zz, yf, hh); point(E, std::max(0.0f, v.s - v.len / 2), v.dir, xx, zz, yb, hh);
    (void)c; (void)s;
    float pitch = std::atan2(yf - yb, v.len);
    Basis B = Basis(Vector3(0, 1, 0), -v.head + (float)M_PI) * Basis(Vector3(1, 0, 0), pitch);
    Vector3 o(v.x, (yf + yb) / 2, -v.z);
    if (std::hypot(v.x - vx, v.z - vz) > FAR_M) { put(farBuf_, B, o + Vector3(0, 0.7f, 0)); continue; }
    if (v.bus && busMM_.is_valid()) {
      Basis R = Basis(Vector3(0, 1, 0), -v.head) * Basis(Vector3(1, 0, 0), -pitch);
      put(busBuf_, R, o);
      const Color &c = busPaint_.empty() ? Color(0.55, 0.57, 0.6, 1) : busPaint_[(size_t)(&v - v_.data()) % busPaint_.size()];
      busBuf_.insert(busBuf_.end(), { c.r, c.g, c.b, c.a });
      continue;
    }
    if (!bodies_.empty() && !v.bus) {
      // carkit bodies face +z in Babylon, so -z after the mirror: rotate by -heading
      int bi = v.shape % bodies_.size();
      Basis R = Basis(Vector3(0, 1, 0), -v.head) * Basis(Vector3(1, 0, 0), -pitch);
      put(bodyBuf_[bi], R, o);
      // the car's paint, multiplied into the white body panels (carkit does the same per instance)
      static const float PAINT[10][3] = { {0.92f,0.92f,0.92f}, {0.08f,0.08f,0.09f}, {0.55f,0.56f,0.58f}, {0.12f,0.2f,0.42f}, {0.55f,0.08f,0.08f},
        {0.75f,0.75f,0.73f}, {0.2f,0.3f,0.22f}, {0.3f,0.3f,0.33f}, {0.85f,0.75f,0.2f}, {0.18f,0.35f,0.6f} };
      uint32_t ph = (uint32_t)(&v - v_.data()) * 2654435761u; ph ^= ph >> 15;   // the car's own paint, stable while it lives in this slot
      const float *pc = PAINT[ph % 10];
      bodyBuf_[bi].insert(bodyBuf_[bi].end(), { pc[0], pc[1], pc[2], 1.0f });
      float hl = bodyLen_[bi] / 2;
      for (int w = 0; w < 4; w++) {
        Vector3 at((w & 1) ? 0.86f : -0.86f, 0.33f, (w & 2) ? hl * 0.62f : -hl * 0.62f);
        Basis W = R * Basis(Vector3(1, 0, 0), -v.wheel) * Basis().scaled(Vector3(0.2f, 0.33f, 0.33f));
        put(wheelBuf_, W, o + R.xform(at));
      }
      continue;
    }
    int sh = v.shape;
    Basis scale = B.scaled_local(Vector3(v.bus ? 1.4f : 1, v.bus ? 2.2f : 1, v.len / 4.3f));
    put(buf_[sh][0], scale, o + B.xform(Vector3(0, 0.55f, 0)));
    put(buf_[sh][1], scale, o + B.xform(Vector3(0, v.bus ? 2.2f : 1.15f, 0.2f)));
    put(buf_[sh][3], B, o + B.xform(Vector3(0, 0.6f, -v.len / 2)));
    for (int w = 0; w < 4; w++) {
      Vector3 at((w & 1) ? 0.85f : -0.85f, 0.33f, (w & 2) ? v.len * 0.33f : -v.len * 0.33f);
      put(buf_[sh][2], B * Basis(Vector3(1, 0, 0), v.wheel) * Basis(Vector3(0, 0, 1), (float)M_PI / 2), o + B.xform(at));
    }
  }
  RenderingServer *rs = RenderingServer::get_singleton();
  auto upload = [&](RID mm, std::vector<float> &b) {
    int n = b.size() / 12;
    if (rs->multimesh_get_instance_count(mm) < n || n == 0) rs->multimesh_allocate_data(mm, std::max(64, n * 2), RenderingServer::MULTIMESH_TRANSFORM_3D);
    int cap = rs->multimesh_get_instance_count(mm);
    b.resize(cap * 12, 0.0f);  // unused slots: zero scale
    PackedFloat32Array a; a.resize(b.size()); memcpy(a.ptrw(), b.data(), b.size() * 4);
    rs->multimesh_set_buffer(mm, a);
    rs->multimesh_set_visible_instances(mm, n);
  };
  for (int s = 0; s < SHAPES; s++) for (int p = 0; p < 4; p++) upload(mm_[s][p], buf_[s][p]);
  upload(far_, farBuf_);
  for (size_t i = 0; i < bodyMM_.size(); i++) {  // 16 floats an instance: transform + colour
    auto &b = bodyBuf_[i]; int n = b.size() / 16;
    if (rs->multimesh_get_instance_count(bodyMM_[i]) < n || rs->multimesh_get_instance_count(bodyMM_[i]) == 0)
      rs->multimesh_allocate_data(bodyMM_[i], std::max(16, n * 2), RenderingServer::MULTIMESH_TRANSFORM_3D, false, true);   // paint in INSTANCE_CUSTOM
    b.resize(rs->multimesh_get_instance_count(bodyMM_[i]) * 16, 0.0f);
    PackedFloat32Array a; a.resize(b.size()); memcpy(a.ptrw(), b.data(), b.size() * 4);
    rs->multimesh_set_buffer(bodyMM_[i], a); rs->multimesh_set_visible_instances(bodyMM_[i], n);
  }
  if (wheelMM_.is_valid()) upload(wheelMM_, wheelBuf_);
  if (busMM_.is_valid()) {  // 16 floats a bus: transform + paint (custom data)
    int n = busBuf_.size() / 16;
    if (rs->multimesh_get_instance_count(busMM_) < n || rs->multimesh_get_instance_count(busMM_) == 0)
      rs->multimesh_allocate_data(busMM_, std::max(16, n * 2), RenderingServer::MULTIMESH_TRANSFORM_3D, false, true);
    busBuf_.resize(rs->multimesh_get_instance_count(busMM_) * 16, 0.0f);
    PackedFloat32Array a; a.resize(busBuf_.size()); memcpy(a.ptrw(), busBuf_.data(), busBuf_.size() * 4);
    rs->multimesh_set_buffer(busMM_, a); rs->multimesh_set_visible_instances(busMM_, n);
  }
}
