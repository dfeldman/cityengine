#include "veg_gen.h"

#include <cctype>

#include "treekit.hpp"
#include "tree_foot.hpp"

namespace vg {
static geo::treekit::SpeciesRoots g_roots[3];

// textures/<prefix><8 hex>.<ext>: the shipped files carry a content hash
static std::string findTex(const std::string& dir, const std::string& prefix) {
  std::string best;
  for (const std::string& n : geo::datafs::list(dir)) {
      if (n.size() < prefix.size() + 9 || n.compare(0, prefix.size(), prefix) != 0) continue;
      const size_t dot = n.find('.', prefix.size());
      if (dot != prefix.size() + 8) continue;
      bool hex = true;
      for (size_t i = prefix.size(); i < dot; i++) hex = hex && std::isxdigit((unsigned char)n[i]);
      if (hex) { best = dir + "/" + n; break; }
  }
  return best;
}

void loadLibrary(const std::string& repo, const std::string& kit, const std::map<std::string, std::string>& fileDir, std::map<std::string, GenIn>& out) {
  const std::string ak = kit + "/..";
  g_roots[0].own = ak + "/tools/deciduousgen/species";
  g_roots[1].own = ak + "/tools/conifergen/species";
  g_roots[2].own = repo + "/tools/sftrees/species"; g_roots[2].tt = g_roots[0].own; g_roots[2].ttc = g_roots[1].own; g_roots[2].streetSet = true;
  const std::string libs[4] = {ak + "/tools/deciduousgen/library.json", ak + "/tools/conifergen/library.json", repo + "/tools/sftrees/library.json", repo + "/tools/sftrees/library-monterey.json"};
  const int gens[4] = {0, 1, 2, 2};
  for (int k = 0; k < 4; k++) {
    try {
      const geo::Json j = geo::Json::parse(geo::treekit::readFile(libs[k]));
      for (const geo::Json& t : j["trees"].a) {
        const std::string file = t["name"].s + ".glb";
        auto fd = fileDir.find(file);
        if (fd == fileDir.end()) continue;
        GenIn g; g.gen = gens[k]; g.species = t["species"].s; g.seed = (int64_t)t["seed"].n; g.texDir = fd->second + "/textures";
        for (const geo::Json& v : t["set"].a) g.sets.push_back(v.s);
        out[file] = g;
      }
    } catch (...) {}
  }
}

static void fill(GenMesh& o, const geo::treekit::MeshData& m, bool bark) {
  const size_t nv = m.positions.size();
  o.pos.resize(nv * 3); o.nrm.resize(nv * 3); o.uv.resize(nv * 2); o.col.resize(nv * 3);
  for (size_t i = 0; i < nv; i++) {  // Blender z-up (x, y, z) -> glTF (x, z, -y) -> the TS frame (x, z, y)
    const auto& p = m.positions[i]; const auto& n = m.normals[i]; const auto& u = m.uvs[i]; const auto& c = m.colors[i];
    o.pos[i * 3] = (float)p.x; o.pos[i * 3 + 1] = (float)p.z; o.pos[i * 3 + 2] = (float)p.y;
    o.nrm[i * 3] = (float)n.x; o.nrm[i * 3 + 1] = (float)n.z; o.nrm[i * 3 + 2] = (float)n.y;
    o.uv[i * 2] = (float)u[0]; o.uv[i * 2 + 1] = 1.f - (float)u[1];
    o.col[i * 3] = (float)c[0]; o.col[i * 3 + 1] = (float)c[1]; o.col[i * 3 + 2] = (float)c[2];
  }
  o.idx.resize(m.indices.size() * 3);
  for (size_t i = 0; i < m.indices.size(); i++) for (size_t c = 0; c < 3; c++) o.idx[i * 3 + c] = (int32_t)m.indices[i][bark && c ? 3 - c : c];   // (treekit's tubes are wound the other way: unturned, a trunk showed the inside of its far wall)
}

bool generate(const GenIn& gi, GenTree& out) {
  try {
    const geo::Json spec = geo::treekit::resolve_job(g_roots[gi.gen], gi.species, gi.sets);
    geo::treekit::BuiltTree bt;
    geo::treekit::build_one(bt, spec, gi.seed, 3);
    const bool conifer = gi.gen == 1 || (gi.gen == 2 && spec["needles"].b);
    const std::string key = (spec.has("bark") ? spec["bark"].s : std::string(gi.gen == 1 ? "pine" : "brown")) + (spec.has("snow") && spec["snow"].num(0) > 0 ? "_snow" : "");
    const std::string page = spec.has("leaves_page") ? spec["leaves_page"].s : std::string(gi.gen == 1 ? "fir" : "broad");
    out.barkTex = findTex(gi.texDir, "bark_" + key + "_diff_512_");
    out.leafTex = findTex(gi.texDir, std::string(conifer ? "needle_" : "leaf_") + page + "_atlas_");
    for (size_t k = 0; k < 3 && k < bt.lods.size(); k++) { if (k < 2) geo::treefoot::round(bt.lods[k].bark, (uint64_t)gi.seed, k ? 0.55 : 1.0); fill(out.lod[k][0], bt.lods[k].bark, true); fill(out.lod[k][1], bt.lods[k].leaves, false); }
    return true;
  } catch (...) { return false; }
}
}  // namespace vg
