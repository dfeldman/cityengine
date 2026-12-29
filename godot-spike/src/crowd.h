#pragma once
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <vector>
#include <string>
#include <unordered_map>
#include <cstdint>

namespace godot {

// Per-frame cost shape of src/sim/crowd.ts + render/crowd-baked.ts: walkers on the pavements of the street graph, in groups,
// sidestepping oncoming groups and keeping apart (spatial hash), drawn as one multimesh per body variant whose vertex shader
// reads a baked bone texture (as the baked vertex animation does) with per-instance phase, pace and colours.
class Crowd {
 public:
  ~Crowd() { auto *rs = RenderingServer::get_singleton(); if (rs) for (auto it = rids_.rbegin(); it != rids_.rend(); ++it) rs->free_rid(*it); }
  RID keep(RID r) { rids_.push_back(r); return r; }
  std::vector<RID> rids_;
  Crowd(double density, double range) : density_(density), range_(range) {}
  // a body variant dumped with its real skinning data (bone indices/weights in CUSTOM0/1, part id in UV2.x, crowdUV in UV) and its baked
  // vertex-animation texture; `frames` rows, `hz` stride cycles per second at the mean walking speed; hair = the cut texture (may be null)
  struct Real { Ref<ImageTexture> anim, hair; int frames = 32; float hz = 0.9f; };
  void add_variant(const Ref<ArrayMesh> &m, const std::string &name = "", const Real *real = nullptr) {
    variants_.push_back(m); names_.push_back(name); real_.push_back(real ? *real : Real{}); isReal_.push_back(real != nullptr);
  }
  // the dumped wardrobes (four packed rgb floats per walker: skin, top, bottom, hair), reused as the first looks of the palette
  void add_looks(const float *packed4, int n) { for (int i = 0; i < n * 4; i++) pool_.push_back(packed4[i]); }
  void build(const Dictionary &dump, Node3D *parent);
  void update(double dt, float vx, float vz);
  int count() const { return (int)w_.size(); }
  // every walker: position (Babylon frame), heading, scale (the shadow blobs)
  template <class F> void each_walker(F f) const { for (const Walker &w : w_) f(w.x, w.y, w.z, w.head, w.scale); }

 private:
  struct Edge { int a, b; std::vector<float> x, z, s, y; float len, side; double target = 0; int have = 0; };
  struct Walker { int edge, dir, side, group, lead, variant; float s, speed, lat = 0, latWant = 0, x = 0, y = 0, z = 0, head = 0, phase, pace, scale; uint32_t look; int pal = 0; };
  void point(const Edge &e, float s, int dir, float lat, float &x, float &z, float &y, float &head) const;
  void populate(float vx, float vz);
  double range_, density_, time_ = 0, refill_ = 0;
  uint64_t rng_ = 0x2545F4914F6CDD1Dull;
  double rnd() { rng_ ^= rng_ << 13; rng_ ^= rng_ >> 7; rng_ ^= rng_ << 17; return (rng_ >> 11) * (1.0 / 9007199254740992.0); }
  std::vector<Edge> e_;
  std::vector<std::vector<int>> nodeEdges_;
  std::vector<Walker> w_;
  std::unordered_map<int64_t, std::vector<int>> side_, near_;
  std::vector<Ref<ArrayMesh>> variants_;
  std::vector<std::string> names_; std::vector<Real> real_; std::vector<bool> isReal_; std::vector<float> pool_; std::vector<int> walkers_;
  Ref<ImageTexture> palette_; int palN_ = 0; bool anyReal_ = false; float meanSpeed_ = 1.4f;
  std::vector<RID> mm_, inst_;
  std::vector<std::vector<float>> buf_;
  Ref<ShaderMaterial> mat_;
  Ref<ImageTexture> bones_;
};
}  // namespace godot
