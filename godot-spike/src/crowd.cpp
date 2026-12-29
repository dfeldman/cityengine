#include "crowd.h"
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <cmath>
#include <algorithm>

using namespace godot;

static const float NEAR = 4, FOOTWAY = 1.6f, PASS = 0.9f;
static const int FRAMES = 32, BONES = 24;

// The baked-animation shader: per vertex, four bones from the bone texture (3 texels each, like the 3x4 skinning
// matrices crowd-baked writes), blended; the bone picked by the vertex's height so legs and arms swing.
static const char *SHADER = R"(
shader_type spatial;
render_mode cull_back;
uniform sampler2D bones : filter_nearest;
varying vec3 tint;
vec3 bone(int b, int f, vec3 p) {
  vec4 r0 = texelFetch(bones, ivec2(b * 3, f), 0), r1 = texelFetch(bones, ivec2(b * 3 + 1, f), 0), r2 = texelFetch(bones, ivec2(b * 3 + 2, f), 0);
  return vec3(dot(r0, vec4(p, 1.0)), dot(r1, vec4(p, 1.0)), dot(r2, vec4(p, 1.0)));
}
void vertex() {
  float phase = INSTANCE_CUSTOM.x, h = clamp(VERTEX.y / 1.8, 0.0, 0.999);
  int f = int(mod(phase, 1.0) * 32.0);
  int b0 = int(h * 23.0), b1 = min(b0 + 1, 23), side = VERTEX.x > 0.0 ? 12 : 0;
  b0 = (b0 % 12) + side; b1 = (b1 % 12) + side;
  float w = fract(h * 23.0);
  vec3 p = bone(b0, f, VERTEX) * (1.0 - w) * 0.5 + bone(b1, f, VERTEX) * w * 0.5 + bone(b0, (f + 1) % 32, VERTEX) * 0.25 + bone(b1, (f + 1) % 32, VERTEX) * 0.25;
  // the bodies are dumped in bind pose (arms out): swing the arms down about the shoulders
  float ax = abs(VERTEX.x);
  if (ax > 0.24 && h > 0.45 && h < 0.86) { float sg = sign(VERTEX.x), a = 1.2 * smoothstep(0.24, 0.34, ax); vec2 q = vec2(ax - 0.2, p.y - 1.42);
    vec2 r = vec2(q.x * cos(a) + q.y * sin(a), -q.x * sin(a) + q.y * cos(a)); p.x = sg * (0.2 + r.x); p.y = 1.42 + r.y; }
  VERTEX = p;
  tint = h > 0.55 ? INSTANCE_CUSTOM.yzw : COLOR.rgb * vec3(0.3, 0.32, 0.4);
  if (h > 0.86) tint = vec3(0.85, 0.66, 0.52);
}
void fragment() { ALBEDO = tint; ROUGHNESS = 0.8; }
)";

// The real thing: a port of Babylon's baked vertex animation (bakedVertexAnimation.fx: four bone matrices read from the bake, 4 texels per
// bone, one row per frame, blended by the vertex's weights, applied to the bind-pose vertex) and of crowd-baked.ts's CrowdTint (the part id
// picks skin / top / bottom / hair / frame colour from the walker's look; the hair part is cut out by the hair texture). The dump's z is
// mirrored for Godot, so the matrix is applied in Babylon's frame (z flipped in and out).
static const char *REAL_SHADER = R"(
shader_type spatial;
render_mode cull_disabled;
uniform sampler2D anim : filter_nearest, repeat_disable;
uniform sampler2D palette : filter_nearest, repeat_disable;
uniform sampler2D hairTex : source_color, filter_linear_mipmap, repeat_enable;
uniform int nframes = 32;
uniform bool hasHair = false;
uniform float hairCut = 0.4;
varying vec3 vcol;
varying vec2 vuv;
varying flat float vpart;
mat4 bone(int b, int f) {
  return mat4(texelFetch(anim, ivec2(b * 4, f), 0), texelFetch(anim, ivec2(b * 4 + 1, f), 0), texelFetch(anim, ivec2(b * 4 + 2, f), 0), texelFetch(anim, ivec2(b * 4 + 3, f), 0));
}
void vertex() {
  int f = 1 + int(floor(fract(INSTANCE_CUSTOM.x) * float(nframes))) % nframes;  // row 0 is skipped after the first loop (Babylon's frameCorrection)
  int look = int(INSTANCE_CUSTOM.y + 0.5);
  mat4 M = mat4(0.0);
  for (int i = 0; i < 4; i++) { float w = CUSTOM1[i]; if (w > 0.0) M += bone(int(CUSTOM0[i] + 0.5), f) * w; }
  vec3 pb = (M * vec4(VERTEX.x, VERTEX.y, -VERTEX.z, 1.0)).xyz;
  vec3 nb = mat3(M[0].xyz, M[1].xyz, M[2].xyz) * vec3(NORMAL.x, NORMAL.y, -NORMAL.z);
  VERTEX = vec3(pb.x, pb.y, -pb.z);
  NORMAL = normalize(vec3(nb.x, nb.y, -nb.z));
  float part = UV2.x;
  vec3 c = vec3(1.0);
  if (part < 0.5) c = texelFetch(palette, ivec2(0, look), 0).rgb;
  else if (part < 1.5) c = texelFetch(palette, ivec2(1, look), 0).rgb;
  else if (part < 2.5) c = texelFetch(palette, ivec2(2, look), 0).rgb;
  else if (part < 3.5) c = texelFetch(palette, ivec2(3, look), 0).rgb;
  else if (part > 4.5) c = texelFetch(palette, ivec2(1, look), 0).rgb * 0.5 + 0.1;
  vcol = COLOR.rgb * c;
  vuv = UV;
  vpart = part;
}
void fragment() {
  vec3 a = vcol;
  if (hasHair && abs(vpart - 3.0) < 0.5) {
    vec4 h = texture(hairTex, vuv);
    if (h.a < hairCut) discard;
    a *= h.rgb;
  }
  ALBEDO = pow(a, vec3(2.2)); ROUGHNESS = 0.85; SPECULAR = 0.15;   // the colours are sRGB like Babylon's; Godot lights in linear
  EMISSION = vec3(0.08, 0.075, 0.07);
}
)";

void Crowd::build(const Dictionary &dump, Node3D *parent) {
  Dictionary t = dump.get("traffic", Dictionary());
  Array es = t.get("edges", Array()), ns = t.get("nodes", Array());
  std::unordered_map<int64_t, int> nodeIx;
  for (int i = 0; i < ns.size(); i++) { Dictionary n = ns[i]; nodeIx[(int64_t)n["id"]] = i; }
  nodeEdges_.resize(ns.size());
  for (int i = 0; i < es.size(); i++) {
    Dictionary d = es[i];
    if ((bool)d["tun"]) continue;
    auto ia = nodeIx.find((int64_t)d["a"]), ib = nodeIx.find((int64_t)d["b"]);
    if (ia == nodeIx.end() || ib == nodeIx.end()) continue;
    Edge e; e.a = ia->second; e.b = ib->second;
    // pavements: half the carriageway plus half the footway either side; footways walk their middle
    e.side = (bool)d["foot"] ? 0.6f : (float)(double)d["w"] / 2 + FOOTWAY / 2;
    Array p = d["pts"]; Variant hv = d["h"]; Array hs = hv.get_type() == Variant::ARRAY ? (Array)hv : Array(); float acc = 0;
    for (int k = 0; k + 1 < p.size(); k += 2) {
      float x = (double)p[k], z = (double)p[k + 1];
      if (!e.x.empty()) acc += std::hypot(x - e.x.back(), z - e.z.back());
      e.x.push_back(x); e.z.push_back(z); e.s.push_back(acc); e.y.push_back(k / 2 < hs.size() ? (float)(double)hs[k / 2] : 0);
    }
    e.len = acc; if (e.len < 8) continue;
    e.target = e.len / 1000.0 * density_;
    nodeEdges_[e.a].push_back(e_.size()); nodeEdges_[e.b].push_back(e_.size());
    e_.push_back(std::move(e));
  }
  // bone texture: FRAMES rows of BONES 3x4 matrices, a stride's swing per bone (legs low, arms mid)
  Ref<Image> img = Image::create_empty(BONES * 3, FRAMES, false, Image::FORMAT_RGBAF);
  for (int f = 0; f < FRAMES; f++) for (int b = 0; b < BONES; b++) {
    int band = b % 12; float side = b < 12 ? 1 : -1, ph = f / (float)FRAMES * 2 * (float)M_PI;
    float amp = band < 5 ? 0.45f * (1 - band / 5.0f) : (band >= 7 && band <= 9 ? 0.3f : 0.02f);
    float a = std::sin(ph) * amp * side * (band < 5 ? 1 : -1), pivot = band < 5 ? 0.95f : 1.4f;
    float c = std::cos(a), s = std::sin(a);
    // rotation about x through (0, pivot, 0), plus the body's bob
    float bob = std::fabs(std::sin(ph)) * 0.04f;
    float rows[3][4] = { { 1, 0, 0, 0 }, { 0, c, -s, pivot - c * pivot + bob }, { 0, s, c, -s * pivot } };
    for (int r = 0; r < 3; r++) img->set_pixel(b * 3 + r, f, Color(rows[r][0], rows[r][1], rows[r][2], rows[r][3]));
  }
  bones_ = ImageTexture::create_from_image(img);
  Ref<Shader> sh; sh.instantiate(); sh->set_code(SHADER);
  mat_.instantiate(); mat_->set_shader(sh); mat_->set_shader_parameter("bones", bones_);
  Ref<Shader> rsh; rsh.instantiate(); rsh->set_code(REAL_SHADER);
  // the palette: the dumped wardrobes first, then plausible ones (skin tones, hairs, tops, trousers) for the rest
  anyReal_ = false; for (bool r : isReal_) anyReal_ = anyReal_ || r;
  if (anyReal_) {
    palN_ = 768;
    Ref<Image> pal = Image::create_empty(4, palN_, false, Image::FORMAT_RGBAF);
    auto unpack = [](float p) { uint32_t v = (uint32_t)p; return Color((v & 255) / 255.f, ((v >> 8) & 255) / 255.f, ((v >> 16) & 255) / 255.f); };
    static const float skins[][3] = { { 0.96, 0.80, 0.69 }, { 0.90, 0.72, 0.58 }, { 0.80, 0.60, 0.45 }, { 0.62, 0.43, 0.30 }, { 0.45, 0.30, 0.20 }, { 0.32, 0.21, 0.15 } };
    static const float hairs[][3] = { { 0.08, 0.06, 0.05 }, { 0.20, 0.13, 0.08 }, { 0.38, 0.25, 0.14 }, { 0.62, 0.45, 0.22 }, { 0.82, 0.70, 0.45 }, { 0.55, 0.55, 0.55 }, { 0.12, 0.08, 0.06 }, { 0.5, 0.18, 0.1 } };
    static const float legs[][3] = { { 0.15, 0.20, 0.35 }, { 0.10, 0.10, 0.12 }, { 0.45, 0.40, 0.30 }, { 0.30, 0.30, 0.32 }, { 0.22, 0.28, 0.42 }, { 0.35, 0.22, 0.15 }, { 0.60, 0.58, 0.52 } };
    auto hsv = [](float h, float s, float v) { Color c; c.set_hsv(h, s, v); return c; };
    for (int i = 0; i < palN_; i++) {
      Color sk, top, bot, hr;
      if ((size_t)i * 4 + 3 < pool_.size()) { sk = unpack(pool_[i * 4]); top = unpack(pool_[i * 4 + 1]); bot = unpack(pool_[i * 4 + 2]); hr = unpack(pool_[i * 4 + 3]); }
      else {
        const float *a = skins[(int)(rnd() * 6)], *h = hairs[(int)(rnd() * 8)], *l = legs[(int)(rnd() * 7)];
        float j = 0.94f + rnd() * 0.12f;
        sk = Color(a[0] * j, a[1] * j, a[2] * j); hr = Color(h[0], h[1], h[2]); bot = Color(l[0], l[1], l[2]);
        top = rnd() < 0.3 ? hsv(0, 0, 0.12f + rnd() * 0.8f) : hsv(rnd(), 0.25f + rnd() * 0.6f, 0.35f + rnd() * 0.55f);
      }
      pal->set_pixel(0, i, sk); pal->set_pixel(1, i, top); pal->set_pixel(2, i, bot); pal->set_pixel(3, i, hr);
    }
    palette_ = ImageTexture::create_from_image(pal);
  }
  RenderingServer *rs = RenderingServer::get_singleton();
  RID scenario = parent->get_world_3d()->get_scenario();
  for (size_t vi = 0; vi < variants_.size(); vi++) {
    auto &v = variants_[vi];
    Ref<ShaderMaterial> vm = mat_;
    if (isReal_[vi]) {
      vm.instantiate(); vm->set_shader(rsh); const Real &r = real_[vi];
      vm->set_shader_parameter("anim", r.anim); vm->set_shader_parameter("palette", palette_); vm->set_shader_parameter("nframes", r.frames);
      vm->set_shader_parameter("hasHair", r.hair.is_valid()); if (r.hair.is_valid()) vm->set_shader_parameter("hairTex", r.hair);
      const std::string &n = names_[vi]; if (n.size() > 5 && isdigit((unsigned char)n[5])) walkers_.push_back((int)vi);
    }
    for (int s = 0; s < v->get_surface_count(); s++) v->surface_set_material(s, vm);
    RID mm = keep(rs->multimesh_create());
    rs->multimesh_set_mesh(mm, v->get_rid());
    mm_.push_back(mm); inst_.push_back(keep(rs->instance_create2(mm, scenario))); buf_.emplace_back();
  }
  if (anyReal_ && walkers_.empty()) for (size_t vi = 0; vi < variants_.size(); vi++) if (isReal_[vi]) walkers_.push_back((int)vi);
  UtilityFunctions::print("crowd: ", (int)e_.size(), " walkable edges, ", (int)variants_.size(), " body variants, ", anyReal_ ? "real skinning, " : "fake skinning, ", (int)walkers_.size(), " walk bodies, ", (int)(pool_.size() / 4), " dumped looks");
}

void Crowd::point(const Edge &e, float s, int dir, float lat, float &x, float &z, float &y, float &head) const {
  float d = std::clamp(dir > 0 ? s : e.len - s, 0.0f, e.len);
  size_t i = std::upper_bound(e.s.begin(), e.s.end(), d) - e.s.begin(); if (i == 0) i = 1; if (i >= e.s.size()) i = e.s.size() - 1;
  float f = (d - e.s[i - 1]) / std::max(1e-3f, e.s[i] - e.s[i - 1]);
  float dx = e.x[i] - e.x[i - 1], dz = e.z[i] - e.z[i - 1]; if (dir < 0) { dx = -dx; dz = -dz; }
  float l = std::max(1e-3f, std::hypot(dx, dz));
  x = e.x[i - 1] + (e.x[i] - e.x[i - 1]) * f + dz / l * lat; z = e.z[i - 1] + (e.z[i] - e.z[i - 1]) * f - dx / l * lat;
  y = e.y[i - 1] + (e.y[i] - e.y[i - 1]) * f + 0.15f; head = std::atan2(dx, dz);
}

void Crowd::populate(float vx, float vz) {
  for (size_t i = 0; i < w_.size();) {
    if (std::hypot(w_[i].x - vx, w_[i].z - vz) > range_ * 1.3) { e_[w_[i].edge].have--; w_[i] = w_.back(); w_.pop_back(); } else i++;
  }
  // members point at their leader by index: rebuild leads after the swap-removes
  std::unordered_map<int, int> leadOf;
  for (int i = 0; i < (int)w_.size(); i++) if (w_[i].lead < 0 || w_[i].lead == i) leadOf[w_[i].group] = i;
  for (int i = 0; i < (int)w_.size(); i++) { auto it = leadOf.find(w_[i].group); w_[i].lead = it == leadOf.end() ? -1 : (it->second == i ? -1 : it->second); }
  if (time_ < refill_ || variants_.empty()) return;
  refill_ = time_ + 1.0;
  static int groups = 0;
  for (int k = 0; k < (int)e_.size(); k++) {
    Edge &e = e_[k];
    if (std::hypot(e.x[e.x.size() / 2] - vx, e.z[e.z.size() / 2] - vz) > range_) continue;
    while (e.have < (int)e.target) {
      int n = rnd() < 0.45 ? 1 : rnd() < 0.7 ? 2 : 3 + (int)(rnd() * 2), g = groups++, leader = w_.size();
      int dir = rnd() < 0.5 ? 1 : -1, side = rnd() < 0.5 ? 1 : -1; float s = rnd() * e.len, speed = 1.1f + rnd() * 0.6f;
      for (int m = 0; m < n; m++) {
        Walker w{ k, dir, side, g, m == 0 ? -1 : leader, anyReal_ ? walkers_[(int)(rnd() * walkers_.size())] : (int)(rnd() * variants_.size()), s - (m >= 2 ? 1.2f : 0), speed };
        w.lat = w.latWant = (m == 1 ? 0.6f : 0); w.phase = rnd(); w.pace = speed / 1.4f; w.scale = 0.92f + rnd() * 0.16f;
        w.look = (uint32_t)(rnd() * 0xffffff); w.pal = (int)(rnd() * std::max(1, palN_));
        w_.push_back(w);
      }
      e.have += n;
    }
  }
}

void Crowd::update(double dt, float vx, float vz) {
  dt = std::min(dt, 0.1); time_ += dt;
  populate(vx, vz);
  // per-frame indexes: walkers by pavement (edge, side) and a 4 m spatial hash
  side_.clear(); near_.clear();
  for (int i = 0; i < (int)w_.size(); i++) {
    const Walker &w = w_[i];
    side_[(int64_t)w.edge * 2 + (w.side * w.dir > 0 ? 0 : 1)].push_back(i);
    near_[((int64_t)(int)std::floor(w.x / NEAR) << 32) ^ (uint32_t)(int)std::floor(w.z / NEAR)].push_back(i);
  }
  for (int i = 0; i < (int)w_.size(); i++) {
    Walker &w = w_[i];
    if (w.lead >= 0) continue;
    // a group meeting another coming the other way on the same pavement sidesteps to its right; a slower group ahead is passed
    w.latWant = 0;
    auto &L = side_[(int64_t)w.edge * 2 + (w.side * w.dir > 0 ? 0 : 1)];
    for (int o : L) {
      if (o == i) continue; const Walker &q = w_[o];
      float along = (q.dir == w.dir ? q.s - w.s : (e_[w.edge].len - q.s) - w.s);
      if (along > 0 && along < 6) { if (q.dir != w.dir) w.latWant = std::max(w.latWant, PASS); else if (q.speed < w.speed) w.latWant = std::max(w.latWant, PASS * 1.4f); }
    }
  }
  for (int i = 0; i < (int)w_.size(); i++) {
    Walker &w = w_[i];
    if (w.lead >= 0 && w.lead < (int)w_.size()) {  // members keep station beside or behind their leader
      const Walker &l = w_[w.lead]; w.edge = l.edge; w.dir = l.dir; w.side = l.side; w.speed = l.speed; w.s = l.s - (w.lat > 0.3f ? 0 : 1.2f); w.latWant = l.latWant + (w.lat > 0.3f ? 0.6f : 0);
    } else {
      w.s += w.speed * dt;
      Edge &e = e_[w.edge];
      if (w.s > e.len) {  // pick a next street at the node, any but back (unless a dead end)
        int node = w.dir > 0 ? e.b : e.a; auto &opts = nodeEdges_[node];
        int pick = opts.size() > 1 ? opts[(int)(rnd() * opts.size())] : w.edge;
        if (pick == w.edge && opts.size() > 1) pick = opts[(std::find(opts.begin(), opts.end(), pick) - opts.begin() + 1) % opts.size()];
        e.have--; w.s -= e.len; w.dir = e_[pick].a == node ? 1 : -1; if (pick == w.edge) w.dir = -w.dir; w.edge = pick; e_[pick].have++;
      }
    }
    w.lat += (w.latWant - w.lat) * std::min(1.0, dt * 2);
    const Edge &e = e_[w.edge];
    point(e, std::clamp(w.s, 0.0f, e.len), w.dir, (e.side + w.lat) * w.side * w.dir, w.x, w.z, w.y, w.head);
    { float hz = isReal_[w.variant] ? real_[w.variant].hz : 0.9f; w.phase += (float)dt * hz * w.speed / meanSpeed_; w.phase -= std::floor(w.phase); }
  }
  // nobody walks through anybody: push apart pairs closer than 0.6 m (3x3 cells)
  for (int i = 0; i < (int)w_.size(); i++) {
    Walker &w = w_[i]; int cx = (int)std::floor(w.x / NEAR), cz = (int)std::floor(w.z / NEAR);
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
      auto it = near_.find(((int64_t)(cx + a) << 32) ^ (uint32_t)(cz + b)); if (it == near_.end()) continue;
      for (int o : it->second) { if (o == i) continue; Walker &q = w_[o]; float dx = w.x - q.x, dz = w.z - q.z, d = dx * dx + dz * dz;
        if (d < 0.36f && d > 1e-6f) { float k = (0.6f - std::sqrt(d)) * 0.5f / std::sqrt(d); w.x += dx * k; w.z += dz * k; } }
    }
  }
  // instance buffers: 12 floats transform + 4 custom (phase, top colour rgb)
  for (auto &b : buf_) b.clear();
  for (auto &w : w_) {
    if (std::hypot(w.x - vx, w.z - vz) > range_) continue;
    Basis B = Basis(Vector3(0, 1, 0), -w.head + (float)M_PI).scaled_local(Vector3(w.scale, w.scale, w.scale));
    auto &b = buf_[w.variant];
    b.insert(b.end(), { B[0][0], B[0][1], B[0][2], w.x, B[1][0], B[1][1], B[1][2], w.y, B[2][0], B[2][1], B[2][2], -w.z,
      w.phase, isReal_[w.variant] ? (float)w.pal : (w.look & 255) / 255.f, isReal_[w.variant] ? 0.f : ((w.look >> 8) & 255) / 255.f, isReal_[w.variant] ? 0.f : ((w.look >> 16) & 255) / 255.f });
  }
  RenderingServer *rs = RenderingServer::get_singleton();
  for (size_t v = 0; v < mm_.size(); v++) {
    auto &b = buf_[v]; int n = b.size() / 16;
    if (rs->multimesh_get_instance_count(mm_[v]) < n || rs->multimesh_get_instance_count(mm_[v]) == 0)
      rs->multimesh_allocate_data(mm_[v], std::max(64, n * 2), RenderingServer::MULTIMESH_TRANSFORM_3D, false, true);
    b.resize(rs->multimesh_get_instance_count(mm_[v]) * 16, 0.0f);
    PackedFloat32Array a; a.resize(b.size()); memcpy(a.ptrw(), b.data(), b.size() * 4);
    rs->multimesh_set_buffer(mm_[v], a); rs->multimesh_set_visible_instances(mm_[v], n);
  }
}
