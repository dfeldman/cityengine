// treekit_test — geo/treekit vs the Python treekit geometry path (golden/treekit.py).
//   clang++ -std=c++17 -O2 -ffp-contract=off -Ibase -Igeo -Itests tests/treekit_test.cpp -o build/treekit_test && build/treekit_test [detail|all|both] [mutate]
// detail: 32 trees x 3 LODs x (bark, leaves): resolved species spec, node table, every vertex/normal/uv/colour/index (eps 1e-9; indices exact).
// all:    every library tree (deciduous 500, conifer 180, bush 120, SF 105): node/leaf counts, tris per LOD exact, bounds.
// mutate: builds with seed+1 to prove the comparison bites.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "treekit.hpp"

using namespace geo;
using namespace geo::treekit;

static const double EPS = 1e-9;
static long checks = 0, bad = 0;
static double maxerr = 0;

static std::string env(const char* k, const char* d) { const char* v = std::getenv(k); return v ? v : d; }
static std::string AK = env("TREEKIT_AK", "/Users/dfeldman/assetkit");
static std::string CE = env("TREEKIT_CE", "/Users/dfeldman/cityengine");
static std::string OUT = env("TREEKIT_OUT", "/Users/dfeldman/cityengine/runtime/golden/out/treekit");

static SpeciesRoots rootsFor(const std::string& gen) {
  SpeciesRoots r;
  if (gen == "decid") r.own = AK + "/tools/deciduousgen/species";
  else if (gen == "conifer") r.own = AK + "/tools/conifergen/species";
  else if (gen == "bush") r.own = AK + "/tools/bushgen/species";
  else { r.own = CE + "/tools/sftrees/species"; r.tt = AK + "/tools/deciduousgen/species"; r.ttc = AK + "/tools/conifergen/species"; r.streetSet = true; }
  return r;
}

static void fail(const char* what, const std::string& id, double a, double b, size_t i = 0) {
  bad++;
  if (bad <= 12) std::printf("  MISMATCH %s %s [%zu]: cpp %.17g py %.17g\n", id.c_str(), what, i, a, b);
}
static void cmp(const char* what, const std::string& id, double a, double b, size_t i = 0) {
  checks++;
  double e = std::fabs(a - b);
  if (!(e <= EPS)) fail(what, id, a, b, i); else maxerr = std::max(maxerr, e);
}
static void cmpi(const char* what, const std::string& id, long long a, long long b, size_t i = 0) {
  checks++;
  if (a != b) fail(what, id, (double)a, (double)b, i);
}

static bool jsonEq(const Json& a, const Json& b, std::string path, std::string& why) {
  if (a.type != b.type) { why = path + " type"; return false; }
  switch (a.type) {
    case Json::Num: if (std::fabs(a.n - b.n) > 1e-12 * std::max(1.0, std::fabs(a.n))) { why = path + " num"; return false; } return true;
    case Json::Str: if (a.s != b.s) { why = path + " str"; return false; } return true;
    case Json::Bool: if (a.b != b.b) { why = path + " bool"; return false; } return true;
    case Json::Arr:
      if (a.a.size() != b.a.size()) { why = path + " len"; return false; }
      for (size_t i = 0; i < a.a.size(); i++) if (!jsonEq(a.a[i], b.a[i], path + "[" + std::to_string(i) + "]", why)) return false;
      return true;
    case Json::Obj:
      if (a.o.size() != b.o.size()) { why = path + " keys"; return false; }
      for (auto& kv : a.o) { const Json* p = b.find(kv.first); if (!p) { why = path + "." + kv.first + " missing"; return false; } if (!jsonEq(kv.second, *p, path + "." + kv.first, why)) return false; }
      return true;
    default: return true;
  }
}

static std::vector<std::string> strs(const Json& j) { std::vector<std::string> v; for (auto& s : j.a) v.push_back(s.str()); return v; }

static int detail(bool mutate) {
  Json idx = Json::parse(readFile(OUT + "/index.json"));
  int cases = 0, failedCases = 0;
  for (auto& idj : idx.a) {
    std::string id = idj.str();
    Json m = Json::parse(readFile(OUT + "/" + id + ".json"));
    std::string bin = readFile(OUT + "/" + id + ".bin");
    long badBefore = bad;
    std::string gen = m["gen"].str();
    int64_t seed = (int64_t)m["seed"].n;
    SpeciesRoots roots = rootsFor(gen);
    Json spec = resolve_job(roots, m["species"].str(), strs(m["sets"]));
    std::string why;
    checks++;
    if (!jsonEq(spec, m["spec"], "spec", why)) { bad++; std::printf("  MISMATCH %s resolved %s\n", id.c_str(), why.c_str()); }
    BuiltTree bt;
    build_one(bt, spec, mutate ? seed + 1 : seed);
    const Json& T = m["tree"];
    cmpi("nodes", id, (long long)bt.tree.nodes.size(), (long long)T["nodes"].n);
    cmpi("leaves", id, (long long)bt.tree.leaves.size(), (long long)T["leaves"].n);
    cmp("height", id, bt.tree.height, T["height"].n);
    cmp("crown_radius", id, bt.tree.crown_radius, T["crown_radius"].n);
    const Json& N = m["nodes"];
    for (size_t i = 0; i < N.size() && i < bt.tree.nodes.size(); i++) {
      const Node& n = *bt.tree.nodes[i];
      cmpi("node.level", id, n.level, (long long)N[i][0].n, i);
      cmpi("node.index", id, n.index, (long long)N[i][1].n, i);
      cmp("node.length", id, n.spine.length, N[i][2].n, i);
      cmp("node.radius", id, n.radius, N[i][3].n, i);
      cmp("node.hidden", id, n.hidden, N[i][4].n, i);
      cmpi("node.npoints", id, (long long)n.spine.points.size(), (long long)N[i][5].n, i);
    }
    size_t off = 0;
    const Json& L = m["lods"];
    cmpi("nlods", id, (long long)bt.lods.size(), (long long)L.size());
    auto f64 = [&](size_t n) { const double* p = (const double*)(bin.data() + off); off += n * 8; return p; };
    auto i64 = [&](size_t n) { const int64_t* p = (const int64_t*)(bin.data() + off); off += n * 8; return p; };
    for (size_t k = 0; k < L.size(); k++) {
      const Json& lj = L[k]["lod"];
      const LodSpec& ls = bt.lods[k].lod;
      cmp("lod.branch_keep", id, ls.branch_keep, lj["branch_keep"].n); cmp("lod.leaf_keep", id, ls.leaf_keep, lj["leaf_keep"].n);
      cmp("lod.grow", id, ls.grow, lj["grow"].n); cmp("lod.radial_scale", id, ls.radial_scale, lj["radial_scale"].n);
      cmpi("lod.ring_stride", id, ls.ring_stride, (long long)lj["ring_stride"].n); cmpi("lod.drop_levels", id, ls.drop_levels, (long long)lj["drop_levels"].n);
      for (int part = 0; part < 2; part++) {
        const MeshData& mm = part == 0 ? bt.lods[k].bark : bt.lods[k].leaves;
        size_t nv = (size_t)L[k]["parts"][(size_t)part]["verts"].n, nt = (size_t)L[k]["parts"][(size_t)part]["tris"].n;
        const double* pos = f64(nv * 3); const double* nor = f64(nv * 3); const double* uv = f64(nv * 2); const double* col = f64(nv * 4);
        const int64_t* tri = i64(nt * 3);
        cmpi("verts", id, (long long)mm.count(), (long long)nv); cmpi("tris", id, (long long)mm.triangles(), (long long)nt);
        if (mm.count() != nv || mm.triangles() != nt) continue;
        for (size_t v = 0; v < nv; v++) {
          for (int c = 0; c < 3; c++) { cmp("pos", id, mm.positions[v][c], pos[v * 3 + c], v); cmp("nor", id, mm.normals[v][c], nor[v * 3 + c], v); }
          for (int c = 0; c < 2; c++) cmp("uv", id, mm.uvs[v][c], uv[v * 2 + c], v);
          for (int c = 0; c < 4; c++) cmp("col", id, mm.colors[v][c], col[v * 4 + c], v);
        }
        for (size_t t = 0; t < nt; t++) for (int c = 0; c < 3; c++) cmpi("tri", id, mm.indices[t][c], tri[t * 3 + c], t);
      }
    }
    cmp("top", id, bt.top, m["bounds"]["top"].n); cmp("radius", id, bt.radius, m["bounds"]["radius"].n); cmp("bottom", id, bt.bottom, m["bounds"]["bottom"].n);
    cases++;
    if (bad != badBefore) failedCases++;
    std::printf("%-34s %s  nodes %zu leaves %zu tris LOD0 %zu\n", id.c_str(), bad == badBefore ? "ok  " : "FAIL", bt.tree.nodes.size(), bt.tree.leaves.size(),
                bt.lods[0].bark.triangles() + bt.lods[0].leaves.triangles());
  }
  std::printf("detail: %d trees, %d failed\n", cases, failedCases);
  return failedCases;
}

static int all(bool mutate) {
  Json rows = Json::parse(readFile(OUT + "/all.json"));
  int n = 0, failed = 0, skipped = 0;
  for (auto& r : rows.a) {
    if (r.has("error")) { skipped++; continue; }
    std::string id = r["gen"].str() + "-" + r["name"].str();
    long badBefore = bad;
    Json spec = resolve_job(rootsFor(r["gen"].str()), r["species"].str(), strs(r["sets"]));
    BuiltTree bt;
    build_one(bt, spec, mutate ? (int64_t)r["seed"].n + 1 : (int64_t)r["seed"].n);
    cmpi("nodes", id, (long long)bt.tree.nodes.size(), (long long)r["nodes"].n);
    cmpi("leaves", id, (long long)bt.tree.leaves.size(), (long long)r["leaves"].n);
    cmp("height", id, bt.tree.height, r["height"].n);
    for (size_t k = 0; k < bt.lods.size(); k++) {
      cmpi("bark tris", id, (long long)bt.lods[k].bark.triangles(), (long long)r["tris"][k][0].n);
      cmpi("leaf tris", id, (long long)bt.lods[k].leaves.triangles(), (long long)r["tris"][k][1].n);
    }
    cmp("top", id, bt.top, r["bounds"]["top"].n); cmp("radius", id, bt.radius, r["bounds"]["radius"].n);
    n++;
    if (bad != badBefore) failed++;
  }
  std::printf("all: %d trees (%d skipped on python error), %d failed\n", n, skipped, failed);
  return failed;
}

int main(int argc, char** argv) {
  std::string mode = argc > 1 ? argv[1] : "both";
  bool mutate = argc > 2 && std::string(argv[2]) == "mutate";
  int f = 0;
  if (mode == "detail" || mode == "both") f += detail(mutate);
  if (mode == "all" || mode == "both") f += all(mutate);
  std::printf("treekit_test: %ld checks, %ld mismatches, max abs err %.3g -> %s\n", checks, bad, maxerr, bad == 0 ? "PASS" : "FAIL");
  return bad == 0 ? 0 : 1;
}
