// treekit/species.hpp — tools/treekit/genkit.py (species loading, --set overrides, library jitter fold-in, build of one tree into LODs)
// plus tools/sftrees/gen.py load_species (tt:/ttc: prefixes, compact, set). Pure JSON manipulation; no Blender.
#pragma once
#include "datafs.hpp"
#include <fstream>
#include <map>
#include <sstream>

#include "lod.hpp"

namespace geo {
namespace treekit {

// Where species files live. `own` is the generator's species/ folder; tt/ttc are assetkit's deciduousgen/conifergen
// species folders (only the SF generator uses the prefixes). streetSet switches on sftrees' extras (prefixes, compact, set).
struct SpeciesRoots {
  std::string own, tt, ttc;
  bool streetSet = false;
};

inline std::string readFile(const std::string& path) {
  std::string s;
  if (!geo::datafs::read(path, s)) throw std::runtime_error("cannot open " + path);  // (pack or loose file)
  return s;
}

inline void _deep_update(Json& dst, const Json& src) {  // genkit.py:168
  for (auto& kv : src.o) {
    Json* d = mget(dst, kv.first.c_str());
    if (kv.second.type == Json::Obj && d && d->type == Json::Obj) _deep_update(*d, kv.second);
    else dst.set(kv.first, kv.second);
  }
}

inline Json apply_overrides(const Json& specIn, const std::vector<std::string>& sets) {  // genkit.py:112
  Json spec = specIn;
  for (auto& item : sets) {
    size_t eq = item.find('=');
    std::string key = eq == std::string::npos ? item : item.substr(0, eq);
    std::string raw = eq == std::string::npos ? "" : item.substr(eq + 1);
    Json value;
    try { value = Json::parse(raw); } catch (...) { value = Json(raw); }
    Json* d = &spec;
    std::vector<std::string> parts;
    { std::stringstream ss(key); std::string p; while (std::getline(ss, p, '.')) parts.push_back(p); }
    auto isDigit = [](const std::string& s) { return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; }); };
    for (size_t i = 0; i + 1 < parts.size(); i++) {
      if (!isDigit(parts[i])) {
        Json* nx = mget(*d, parts[i].c_str());
        if (!nx) nx = &d->set(parts[i], Json::object());
        d = nx;
      } else {
        d = &d->a[(size_t)std::stoul(parts[i])];
      }
    }
    const std::string& last = parts.back();
    if (isDigit(last)) d->a[(size_t)std::stoul(last)] = value;
    else d->set(last, value);
  }
  return spec;
}


inline void resolve_relative(Json& spec) {  // genkit.py:56
  Json* env = mget(spec, "envelope");
  if (env && env->type == Json::Obj) {
    Json* w = mget(*env, "width");
    if (w && w->type == Json::Num && env->has("width_scale")) { double k = (*env)["width_scale"].n; w->n = w->n * k; jerase(*env, "width_scale"); }
  }
  Json* leaves = mget(spec, "leaves");
  if (leaves && leaves->type == Json::Obj) {
    if (leaves->has("size_scale")) {
      double k = (*leaves)["size_scale"].n;
      jerase(*leaves, "size_scale");
      Json size = getj(*leaves, "size", "[0.07, 0.015]");
      if (size.type == Json::Arr) { Json ns = Json::array(); ns.push(size.a[0].n * k); ns.push(size.a[1].n * k); leaves->set("size", ns); }
      else leaves->set("size", size.n * k);
    }
  }
  Json* trunk = mget(spec, "trunk");
  Json* splits = trunk ? mget(*trunk, "splits") : nullptr;
  if (splits && truthy(*splits) && splits->has("count_offset")) {
    double k = (*splits)["count_offset"].n;
    jerase(*splits, "count_offset");
    Json c = splits->has("count") ? (*splits)["count"] : Json(0);
    if (c.type == Json::Arr) { Json nc = Json::array(); nc.push(c.a[0].n + k); nc.push(c.a[1]); splits->set("count", nc); }
    else splits->set("count", c.n + k);
  }
  if (leaves && leaves->type == Json::Obj && leaves->has("density_scale")) {
    double k = (*leaves)["density_scale"].n;
    jerase(*leaves, "density_scale");
    leaves->set("spacing", getnum(*leaves, "spacing", 0.25) / k);
  }
  Json* levels = mget(spec, "levels");
  if (levels && levels->type == Json::Arr) {
    for (Json& level : levels->a) {
      if (level.has("per_whorl_offset")) {
        double k = level["per_whorl_offset"].n;
        jerase(level, "per_whorl_offset");
        Json c = getj(level, "per_whorl", "[5, 1]");
        if (c.type == Json::Arr) { Json nc = Json::array(); nc.push(c.a[0].n + k); nc.push(c.a[1]); level.set("per_whorl", nc); }
        else level.set("per_whorl", c.n + k);
      }
      if (level.has("length_scale")) {
        double k = level["length_scale"].n;
        jerase(level, "length_scale");
        for (const char* key : {"length", "length_abs"}) {
          if (!level.has(key)) continue;
          Json v = level[key];
          if (v.type == Json::Obj) {
            Json* cv = mget(v, "curve");
            Json nc = Json::array();
            for (auto& pt : cv->a) {
              if (pt.type == Json::Arr) { Json np = Json::array(); np.push(pt.a[0]); np.push(pt.a[1].n * k); nc.push(np); }
              else nc.push(pt.n * k);
            }
            v.set("curve", nc);
            level.set(key, v);
          } else if (v.type == Json::Arr) {
            Json nv = Json::array(); nv.push(v.a[0].n * k); nv.push(v.a[1]); level.set(key, nv);
          } else level.set(key, v.n * k);
        }
      }
      if (level.has("angle_offset")) {
        double k = level["angle_offset"].n;
        jerase(level, "angle_offset");
        Json a = getj(level, "angle", "[55, 12]");
        if (a.type == Json::Obj) {
          Json* cv = mget(a, "curve");
          Json nc = Json::array();
          for (auto& pt : cv->a) {
            if (pt.type == Json::Arr) { Json np = Json::array(); np.push(pt.a[0]); np.push(pt.a[1].n + k); nc.push(np); }
            else nc.push(pt.n + k);
          }
          a.set("curve", nc);
          level.set("angle", a);
        } else if (a.type == Json::Arr) {
          Json na = Json::array(); na.push(a.a[0].n + k); na.push(a.a[1]); level.set("angle", na);
        } else level.set("angle", a.n + k);
      }
    }
  }
}

// genkit.load_species, or sftrees/gen.py load_species when roots.streetSet
inline Json load_species(const SpeciesRoots& roots, const std::string& name) {
  if (roots.streetSet) {
    if (name.compare(0, 4, "ttc:") == 0) return Json::parse(readFile(roots.ttc + "/" + name.substr(4) + ".json"));
    if (name.compare(0, 3, "tt:") == 0) return Json::parse(readFile(roots.tt + "/" + name.substr(3) + ".json"));
  }
  Json spec = Json::parse(readFile(roots.own + "/" + name + ".json"));
  if (spec.has("extends")) {
    Json merged = load_species(roots, spec["extends"].str());
    Json rest = Json::object();
    for (auto& kv : spec.o) if (kv.first != "extends") rest.set(kv.first, kv.second);
    _deep_update(merged, rest);
    spec = merged;
  }
  if (roots.streetSet) {
    if (spec.has("compact")) {
      double k = spec["compact"].n;
      jerase(spec, "compact");
      Json* levels = mget(spec, "levels");
      if (levels && levels->type == Json::Arr) {
        for (Json& level : levels->a) {
          Json d = getj(level, "density", "3.0");
          if (d.type == Json::Arr) { Json nd = Json::array(); nd.push(d.a[0].n * k); nd.push(d.a[1].n * k); level.set("density", nd); }
          else if (d.type == Json::Obj) {
            Json nd = d;
            Json nc = Json::array();
            for (auto& c : d["curve"].a) nc.push(c.n * k);
            nd.set("curve", nc);
            level.set("density", nd);
          } else level.set("density", d.n * k);
        }
      }
      Json* lv = mget(spec, "leaves");
      if (!lv) lv = &spec.set("leaves", Json::object());
      lv->set("spacing", getnum(*lv, "spacing", 0.35) / k);
    }
    if (spec.has("set")) {
      std::vector<std::string> sets;
      for (auto& s : spec["set"].a) sets.push_back(s.str());
      Json rest = Json::object();
      for (auto& kv : spec.o) if (kv.first != "set") rest.set(kv.first, kv.second);
      spec = apply_overrides(rest, sets);
    }
  }
  return spec;
}

// genkit.py run(): spec = resolve_relative(apply_overrides(load_species(gen, species), sets + args.set))
inline Json resolve_job(const SpeciesRoots& roots, const std::string& species, const std::vector<std::string>& sets) {
  Json spec = apply_overrides(load_species(roots, species), sets);
  resolve_relative(spec);
  return spec;
}

// ---------------------------------------------------------------- one tree (genkit.py build_one, minus Blender)

struct LodMesh {
  LodSpec lod;
  MeshData bark, leaves;
};
struct BuiltTree {
  Tree tree;
  std::vector<LodMesh> lods;
  double top = 0, radius = 0, bottom = 0;  // bounds measured from LOD0 with cards, rounded to 2 dp as in index.json
  double crown_radius = 0;
};

inline double round2(double x) { return std::nearbyint(x * 100.0) / 100.0; }

inline void build_one(BuiltTree& out, const Json& spec, int64_t seed, int nlods = 3, const double* budget = nullptr) {
  build_tree(out.tree, spec, seed);
  Tree& tree = out.tree;
  double lo, hi;
  if (budget) { lo = budget[0]; hi = budget[1]; }
  else { Json b = getj(spec, "budget", "[2000, 5000]"); lo = b.a[0].n; hi = b.a[1].n; }
  LodSpec lod0 = fit_budget(tree, lo, hi, tree.leaves.empty() ? 0.0 : getnum(spec, "leaf_share", 0.55));
  int n = std::max(1, std::min(nlods, 4));
  out.lods.resize((size_t)n);
  for (int k = 0; k < n; k++) {
    LodMesh& lm = out.lods[(size_t)k];
    lm.lod = derive_lod(k, lod0);
    apply_lod(tree, lm.lod);
    assemble(tree, lm.bark, lm.leaves, lm.lod.radial_scale, lm.lod.ring_stride);
    if (k == 0) {
      double top = -1e300, bottom = 1e300, rad = 0;
      for (auto* m : {&lm.bark, &lm.leaves})
        for (auto& p : m->positions) { top = std::max(top, p.z); bottom = std::min(bottom, p.z); rad = std::max(rad, std::hypot(p.x, p.y)); }
      out.top = round2(top); out.bottom = round2(bottom); out.radius = round2(rad);
    }
  }
  double cr = 0;
  if (!tree.leaves.empty()) { for (auto& l : tree.leaves) cr = std::max(cr, std::hypot(l.pos.x, l.pos.y)); } else cr = tree.crown_radius;
  out.crown_radius = cr;
}

}  // namespace treekit
}  // namespace geo
