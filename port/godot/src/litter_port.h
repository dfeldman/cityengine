#pragma once
// litter_port.h — render/litter-glsl.ts setLitterPlace / bindLitter and leaf-map.ts: where a city is dirty (its districts), the sheet of graffiti for the walls, and the map of fallen leaves
// round the rider, splatted from the trees that stand there. The numbers and the sheet come from the TS (port/tools/litter-bake.mjs -> assets/litter).
#include <cmath>
#include <ctime>
#include <map>
#include <string>
#include <vector>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include "../../geo/json.hpp"
#include "../../geo/projection.hpp"
#include "../../geo/veg/trees.hpp"
namespace gp {
/** one tree's fall: where its leaves lie thickest, how far they reach, how many */
struct LeafFall { float x, z, r, fall; };
class Litter {
  static constexpr int ZONES = 12;   // LT_ZONES
  godot::PackedVector4Array zone, amt; godot::Vector4 base; godot::Ref<godot::ImageTexture> tags, leaves; std::map<std::string, double> fallOf; std::map<std::pair<int, int>, std::vector<LeafFall>> trees;
  int cells = 128; double size = 112, move = 14, reach = 1.35, core = 0.45, wx = 0.22, wz = 0.12, full = 2, ax = 1e18, az = 1e18; bool dirty = true; std::vector<float> acc;
  static double num(const geo::Json& j, const char* k, double d) { const geo::Json* v = j.find(k); return v && v->type == geo::Json::Num ? v->n : d; }
 public:
  bool on = false; long splats = 0;
  double leafSeason() const { return on ? base.z : 0.4; }   // the city's share of leaves x the month's
  double fallOfForm(int form) const { const auto it = fallOf.find(geo::veg::formOf(form)); return it == fallOf.end() ? 0.6 : it->second; }
  /** `tagSheet` as painted (row 0 at v 0) */
  void init(const geo::Json& j, const std::string& region, const geo::LatLon& origin, const godot::Ref<godot::Image>& tagSheet, int month = -1) {
    using namespace godot; if (month < 0) { const std::time_t t = std::time(nullptr); month = std::localtime(&t)->tm_mon; }
    const geo::Json* places = j.find("places"); const geo::Json* p = places ? places->find(region.c_str()) : nullptr; if (!p) p = j.find("other"); const geo::Json* se = j.find("season"); if (!p || !se || tagSheet.is_null()) return;
    const double season = (size_t)month < se->a.size() ? se->a[month].n : 0.5, L = num(*p, "litter", 0.5), T = num(*p, "tags", 0.4), F = num(*p, "leaves", 0.6); zone.resize(ZONES); amt.resize(ZONES); int n = 0; const geo::Projection pr(origin);
    for (int i = 0; i < ZONES; i++) { zone.set(i, Vector4()); amt.set(i, Vector4()); }
    if (const geo::Json* zs = p->find("zones")) for (const geo::Json& z : zs->a) {
      if (n >= ZONES) break; const geo::Point q = pr.toLocal({num(z, "lat", 0), num(z, "lon", 0)}); const double r = num(z, "r", 0);
      zone.set(n, Vector4((float)q.x, (float)q.z, (float)r, (float)std::min(r * 0.4, 150.0))); amt.set(n++, Vector4((float)num(z, "litter", L), (float)num(z, "tags", T), (float)(num(z, "leaves", F) * season), 0));
    }
    base = Vector4((float)L, (float)T, (float)(F * season), (float)n);
    if (const geo::Json* f = j.find("fall")) for (const auto& kv : f->o) fallOf[kv.first] = kv.second.n;
    if (const geo::Json* m = j.find("map")) { cells = (int)num(*m, "cells", cells); size = num(*m, "size", size); move = num(*m, "move", move); reach = num(*m, "reach", reach); core = num(*m, "core", core); full = num(*m, "full", full); if (const geo::Json* w = m->find("wind"); w && w->a.size() == 2) { wx = w->a[0].n; wz = w->a[1].n; } }
    acc.assign((size_t)cells * cells, 0); PackedByteArray b; b.resize((int64_t)cells * cells); b.fill(0); leaves = ImageTexture::create_from_image(Image::create_from_data(cells, cells, false, Image::FORMAT_R8, b)); tags = ImageTexture::create_from_image(tagSheet); on = true;
  }
  /** litterDefines: `site` is SITE.*, or -1 for the areas mesh; walls take tags */
  std::string defines(int site, bool walls) const { const bool y = on && (site != 0 || walls); return "#define LITTER " + std::string(y ? "1" : "0") + "\n#define LITTER_SITE " + std::to_string(y ? site : 0) + "\n#define LITTER_WALLS " + (y && walls ? "1" : "0") + "\n"; }
  void bind(const godot::Ref<godot::ShaderMaterial>& m, int site, bool walls) const { if (!on || (site == 0 && !walls)) return; m->set_shader_parameter("ltZone", zone); m->set_shader_parameter("ltAmt", amt); m->set_shader_parameter("ltBase", base); if (walls) m->set_shader_parameter("tagTex", tags); if (site != 0) m->set_shader_parameter("leafTex", leaves); }
  /** road-material.ts litterSite */
  static int roadSite(const std::string& surface, const std::string& variant) {
    if (variant == "layer:carriage" || (variant.empty() && (surface == "asphalt" || surface == "concrete"))) return 1; if (variant == "layer:corridor" || variant.rfind("layer:square-", 0) == 0) return 2; if (variant == "layer:trail") return 3;
    return variant.empty() && (surface == "grass" || surface == "dirt" || surface == "gravel") ? 4 : 0;
  }
  /** the fall of a tile's trees (any thread: it reads only what init set); a deck's trees drop on the deck, not the street under it */
  std::vector<LeafFall> fall(const std::vector<geo::veg::Planting>& ps) const {
    std::vector<LeafFall> out; if (!on) return out;
    for (const geo::veg::Planting& p : ps) { if (p.y) continue; const auto it = fallOf.find(geo::veg::formOf(p.form)); const double f = it == fallOf.end() ? 0.6 : it->second, r = geo::veg::crownRadius(p.form, p.height) * reach; if (f > 0 && r > 0) out.push_back({(float)(p.x + wx * r), (float)(p.z + wz * r), (float)r, (float)f}); }
    return out;
  }
  void put(int tx, int tz, std::vector<LeafFall> v) { if (v.empty()) return; trees[{tx, tz}] = std::move(v); dirty = true; }
  void drop(int tx, int tz) { if (trees.erase({tx, tz})) dirty = true; }
  /** updateLeafMap: once a frame; work only when the eye has moved or the trees changed. The map wraps: a texel stands for every square cells apart, and only the window round the eye is written */
  void step(double ex, double ez) {
    if (!on || (!dirty && std::hypot(ex - ax, ez - az) < move)) return; ax = ex; az = ez; dirty = false; splats = 0; const double s = size / cells, half = size / 2; const int n = cells; std::fill(acc.begin(), acc.end(), 0.f);
    for (const auto& kv : trees) for (const LeafFall& t : kv.second) {
      if (std::fabs(t.x - ax) > half + t.r || std::fabs(t.z - az) > half + t.r) continue; splats++;
      for (int gz = (int)std::floor((t.z - t.r) / s); gz <= (int)std::floor((t.z + t.r) / s); gz++) {
        const double wzz = (gz + 0.5) * s; if (std::fabs(wzz - az) >= half) continue;
        for (int gx = (int)std::floor((t.x - t.r) / s); gx <= (int)std::floor((t.x + t.r) / s); gx++) {
          const double wxx = (gx + 0.5) * s; if (std::fabs(wxx - ax) >= half) continue; const double d = std::hypot(wxx - t.x, wzz - t.z) / t.r; if (d >= 1) continue;
          const double k = d <= core ? 1 : 1 - (d - core) / (1 - core); acc[(size_t)(((gz % n) + n) % n) * n + (((gx % n) + n) % n)] += (float)(t.fall * k * k * (3 - 2 * k));
        }
      }
    }
    godot::PackedByteArray b; b.resize((int64_t)n * n); uint8_t* q = b.ptrw(); for (size_t i = 0; i < acc.size(); i++) q[i] = (uint8_t)std::min(255.0, std::round(acc[i] / full * 255));
    leaves->update(godot::Image::create_from_data(n, n, false, godot::Image::FORMAT_R8, b));
  }
};
}  // namespace gp
