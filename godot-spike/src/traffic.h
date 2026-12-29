#pragma once
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <vector>
#include <unordered_map>
#include <functional>
#include <cstdint>

namespace godot {

// Ground heights from the dumped ground meshes (Babylon frame x,z), for placing cars.
struct HeightGrid {
  float cell = 4, x0 = 0, z0 = 0; int nx = 0, nz = 0; std::vector<float> h;
  std::vector<uint8_t> filled;  // tile streaming: which cells a loaded tile has set (empty = all valid, as for a single dump)
  float at(float x, float z) const;
  bool has(float x, float z) const {
    if (!nx) return false; if (filled.empty()) return true;
    int i = (int)((x - x0) / cell), j = (int)((z - z0) / cell);
    return i >= 0 && j >= 0 && i < nx && j < nz && filled[(size_t)j * nx + i];
  }
};

// Per-frame cost shape of src/sim/traffic.ts (IDM car following on the street graph, per-frame lane/box/toward/near indexes,
// signals, junction sweeps), not a faithful port. Babylon frame (x east, z north) inside; rendering mirrors z.
class Traffic {
 public:
  ~Traffic() { auto *rs = RenderingServer::get_singleton(); if (rs) for (auto it = rids_.rbegin(); it != rids_.rend(); ++it) rs->free_rid(*it); }
  RID keep(RID r) { rids_.push_back(r); return r; }
  std::vector<RID> rids_;
  // density: vehicles per km of street (JS 'dense' = 80); range: populate radius (JS 230 m)
  Traffic(double density, double range) : density_(density), range_(range) {}
  void build(const Dictionary &dump, Node3D *parent, const HeightGrid *ground);
  // the real carkit cars from the dump: one body mesh per car shape, and the shared wheel mesh
  void add_body(const Ref<ArrayMesh> &m) { bodies_.push_back(m); }
  void set_wheels(const Ref<ArrayMesh> &m) { wheels_ = m; }
  // the game's bus model (Babylon 'buses', cartoon shader: paint in INSTANCE_CUSTOM) and its dumped paints
  void set_bus(const Ref<ArrayMesh> &m, const std::vector<Color> &paints) { bus_ = m; busPaint_ = paints; }
  void update(double dt, float vx, float vz);  // viewer position (Babylon frame)
  int count() const { return (int)v_.size(); }
  // every car: position (Babylon frame), heading, bus? (the shadow blobs)
  template <class F> void each_vehicle(F f) const { for (const Veh &v : v_) f(v.x, v.y, v.z, v.head, v.bus); }
  int edges() const { return (int)e_.size(); }
  // car i: position (Babylon frame) and heading, for the chase camera
  bool car(int i, float &x, float &y, float &z, float &head) const { if (v_.empty()) return false; const Veh &v = v_[i % v_.size()]; x = v.x; y = v.y; z = v.z; head = v.head; return true; }

 private:
  struct Edge { int a, b; std::vector<float> x, z, s, y; float len, width, lane; bool ow, owb; double target = 0; int have = 0; };
  struct Node { float x, z; std::vector<int> edges; int ctl = -1; };
  struct Control { int kind; double offset; float radius; std::unordered_map<int, int> group; };  // kind 0 lights, 1 stop4, 2 stop2
  struct Veh {
    int edge, dir, next = -1, nextDir = 1, box = -1, shape; float s, speed, cruise, len, width, wait = 0, stopped = 0;
    float x = 0, y = 0, z = 0, head = 0, wheel = 0; bool bus = false;
  };
  bool drives(const Dictionary &e) const;
  int node_at_end(const Veh &v) const { const Edge &e = e_[v.edge]; return v.dir > 0 ? e.b : e.a; }
  void point(const Edge &e, float s, int dir, float &x, float &z, float &y, float &head) const;
  void populate(float vx, float vz);
  void choose(Veh &v);
  bool may_enter(const Veh &v, int node);
  int aspect(int node, int edge) const;  // 0 green 1 amber 2 red
  float drive(Veh &v, int self);
  void move(Veh &v, double dt);
  void draw(float vx, float vz);
  static bool obb(float ax, float az, float ah, float al, float aw, float bx, float bz, float bh, float bl, float bw);

  double density_, range_, time_ = 0, refill_ = 0;
  uint64_t rng_ = 0x9e3779b97f4a7c15ull;
  double rnd() { rng_ ^= rng_ << 13; rng_ ^= rng_ >> 7; rng_ ^= rng_ << 17; return (rng_ >> 11) * (1.0 / 9007199254740992.0); }
  std::vector<Edge> e_;
  std::vector<Node> n_;
  std::vector<Control> c_;
  std::vector<Veh> v_;
  const HeightGrid *ground_ = nullptr;
  // per-frame indexes (traffic.ts lanes(), occupancy(), boxed, toward, near)
  std::unordered_map<int64_t, std::vector<int>> lanes_, near_;
  std::unordered_map<int, std::vector<int>> boxes_, toward_;
  std::vector<int> lanePos_;
  // rendering: per shape a body/glass/lights multimesh and a wheels multimesh; far cars on one stand-in multimesh
  static const int SHAPES = 8;
  RID mm_[SHAPES][4], far_, inst_[SHAPES][4], farInst_;
  std::vector<float> buf_[SHAPES][4], farBuf_;
  std::vector<Ref<ArrayMesh>> bodies_; Ref<ArrayMesh> wheels_, bus_; std::vector<Color> busPaint_; RID busMM_; std::vector<float> busBuf_;
  std::vector<RID> bodyMM_; std::vector<std::vector<float>> bodyBuf_; std::vector<float> bodyLen_; RID wheelMM_; std::vector<float> wheelBuf_;
};
}  // namespace godot
