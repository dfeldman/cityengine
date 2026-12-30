// shadows_port.cpp — see shadows_port.h. The geometry is runtime/geo/shadows.hpp (exact against shadows.ts); this file is the call site and the Godot materials.
#include "shadows_port.h"
#include "look_port.h"
#include "quality.h"
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/time.hpp>

namespace sp {

TileShadows::TileShadows() {
  on = enabled();
  // city.ts:6818 sunOff = shadowOffset(DAYLIGHT.sun): the sun of the day look at build time (look_port.h, set by SkyPort before any tile is built)
  const auto& s = lk::state().d.sun;
  off = geo::shadows::shadowOffset(s.x, s.y, s.z);
}

void TileShadows::add(geo::BuildingsEnv& env, const geo::BuildingCall& c) {
  if (!on) return;
  // city.ts:6869-6877 `pad`: the ground at the footprint's centre (the vertex mean of the ring when the bake gives baseY)
  double pad;
  const auto hAt = [&env](double x, double z) { return env.heightAt(x, z); };
  if (!c.b.baseY) pad = geo::buildingFooting(c.ring, hAt).pad;
  else {
    double cx = 0, cz = 0;
    for (const geo::P2& q : c.ring) { cx += q.x; cz += q.z; }
    pad = env.heightAt(cx / (double)c.ring.size(), cz / (double)c.ring.size());
  }
  // city.ts:7020
  geo::shadows::addShadow(hard, c.ring, c.plan.height + c.b.roofHeight * 0.6 + (pad - c.foot), off, geo::shadows::SHADOW_Y, &soft);
  n++;
}

void TileShadows::finish(geo::CityData& city, const std::string& key, gp::TileGround& out) {
  struct One { geo::MeshBuilder* b; const char* name; const char* mat; int pri; };
  for (const One& o : {One{&hard, "shadow:", "shadow", PRI_SHADOW}, One{&soft, "shadow:soft:", "shadowSoft", PRI_SHADOW_SOFT}}) {
    if (o.b->indices.empty()) continue;
    { auto d = city.terrain->drapeSteps(o.b->positions); while (d.step()) {} }  // city.ts:7026 yield* this.terrain.drapeSteps(shadows.positions)
    gp::Part p; p.name = std::string(o.name) + key; p.mat = o.mat; p.pri = o.pri;
    p.d = gp::pack(*o.b, true);  // COLOR carries (darkness, edge) to the shader
    p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3;
    p.mesh = gp::toMesh(p.d, false); p.d = gp::PackedMesh();
    if (std::getenv("GP_DEBUG")) UtilityFunctions::print(String("SHADOW ") + String(key.c_str()) + " " + String(o.mat) + " tris=" + String::num_int64(p.nt) + " buildings=" + String::num_int64(n));
    out.parts.push_back(std::move(p));
  }
}

Ref<ShaderMaterial> material(const std::string& mat) {
  static auto& cache = *new std::map<std::string, Ref<ShaderMaterial>>();  // (leaked on purpose: no Ref destructor after the engine is gone)
  if (mat != "shadow" && mat != "shadowSoft" && mat != "shadowLeaf") return Ref<ShaderMaterial>();
  auto it = cache.find(mat);
  if (it != cache.end()) return it->second;
  const bool soft = mat == "shadowSoft", leaf = mat == "shadowLeaf";
  Ref<ShaderMaterial> m; m.instantiate();
  m->set_shader(ResourceLoader::get_singleton()->load(soft ? "res://shaders/port/shadows-soft.gdshader" : leaf ? "res://shaders/port/shadows-leaf.gdshader" : "res://shaders/port/shadows.gdshader"));
  m->set_render_priority(soft ? PRI_SHADOW_SOFT : PRI_SHADOW);
  m->set_shader_parameter("fogDensity", FOG_DENSITY);
  if (leaf) {
    // shadows.ts:346 leafMaterial: the dapple's tuning (LEAF_TUNE; the quality profile moves near / far), `time` set by tick()
    const geo::shadows::LeafTune t;
    m->set_shader_parameter("leafA", Vector4((float)t.clump, (float)t.gap, (float)t.cover, (float)t.coreEdge));
    m->set_shader_parameter("leafB", Vector4((float)gq::cfg().leafNear, (float)gq::cfg().leafFar, (float)t.farDim, (float)t.sway));
    m->set_shader_parameter("time", 0.0f);
  }
  // shadows.ts:165 softened(HARD_SHADE): under cloud the shade is lifted most of the way to white
  const double oc = lk::state().OVERCAST, k = oc < 0.01 ? 0.0 : OVERCAST_LIFT * oc;
  const double* SH = leaf ? LEAF_SHADE : HARD_SHADE;  // shadows.ts:376 under leaves the light is a little greener than under a wall
  m->set_shader_parameter("shade", Vector3((float)(SH[0] + (1 - SH[0]) * k), (float)(SH[1] + (1 - SH[1]) * k), (float)(SH[2] + (1 - SH[2]) * k)));
  cache[mat] = m;
  return m;
}

void tick(double seconds) {
  const Ref<ShaderMaterial> m = material("shadowLeaf");
  if (m.is_valid()) m->set_shader_parameter("time", (float)seconds);  // (seconds: the caller passes Time ticks, shadows.ts:369 performance.now() / 1000)
}

}  // namespace sp
