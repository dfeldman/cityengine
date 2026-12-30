// avatarkit_test — geo/avatarkit vs the TS avatarkit (golden/avatarkit.ts): spec JSON (randomSpec seeds, presets, cityClothes) and geometry buffers (FNV-1a over LE bytes), bit exact.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Ibase -Igeo -Itests tests/avatarkit_test.cpp -o build/avatarkit_test && build/avatarkit_test
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "avatarkit/mhbody.hpp"
#include "avatarkit/bjs.hpp"

using namespace geo;
using namespace geo::avatarkit;

static long checks = 0, bad = 0;
static void ok(bool c, const std::string& what) { checks++; if (!c) { bad++; if (bad <= 25) std::printf("  MISMATCH %s\n", what.c_str()); } }
static std::string env(const char* k, const char* d) { const char* v = std::getenv(k); return v ? v : d; }
static std::string OUT = env("AVATARKIT_OUT", "/Users/dfeldman/cityengine/runtime/golden/out/avatarkit/avatarkit.json");

static uint32_t fnvBytes(const void* p, size_t n) {
  const uint8_t* b = (const uint8_t*)p;
  uint32_t h = 0x811c9dc5u;
  for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 0x01000193u; }
  return h;
}
template <class V> static void chk(const Json& g, const char* key, const V& v, const std::string& id) {
  const Json* e = g.find(key);
  if (!e) { ok(false, id + "." + key + " missing in golden"); return; }
  ok((size_t)(*e)["n"].n == v.size(), id + "." + key + " n " + std::to_string(v.size()) + " vs " + std::to_string((size_t)(*e)["n"].n));
  ok((uint32_t)(*e)["fnv"].n == fnvBytes(v.data(), v.size() * sizeof(typename V::value_type)), id + "." + key + " fnv");
}
static void part(const Json& g, const MeshPart& m, const F32* uvs, const std::string& id) {
  chk(g, "positions", m.positions, id); chk(g, "normals", m.normals, id); chk(g, "indices", m.indices, id);
  chk(g, "boneIndices", m.boneIndices, id); chk(g, "boneWeights", m.boneWeights, id); chk(g, "parts", m.parts, id);
  if (uvs) chk(g, "uvs", *uvs, id);
}
static bool same(double a, double b) { return a == b || (std::isnan(a) && std::isnan(b)); }

int main() {
  std::ifstream f(OUT);
  if (!f) { std::printf("no golden at %s\n", OUT.c_str()); return 2; }
  std::stringstream ss; ss << f.rdbuf();
  Json G = Json::parse(ss.str());
  // specs: replay the generator in the golden's order
  size_t si = 0;
  const auto& specs = G["specs"].a;
  auto cmpSpec = [&](const AvatarSpec& s, const std::string& id) {
    Json want = specs[si]["spec"];
    AvatarSpec w = normalizeSpec(&want);
    ok(specToJson(s).dump() == specToJson(w).dump(), id + " spec\n   cpp " + specToJson(s).dump().substr(0, 400) + "\n   ts  " + specToJson(w).dump().substr(0, 400));
    si++;
  };
  for (int s = 1; s <= 30; s++) cmpSpec(randomSpec(s), "random" + std::to_string(s));
  cmpSpec(randomSpec(123456789), "random123456789");
  cmpSpec(randomSpec(4000000000.0), "random4e9");
  for (auto& p : PRESETS()) cmpSpec(p.spec, "preset " + p.id);
  for (const char* region : {"city", "paris"}) {
    wardrobeFor(region == "paris" ? "layers" : "everyday");
    for (int s = 1; s <= 8; s++) for (int idx : {0, 1, 2, 11, -1}) cmpSpec(cityClothes(randomSpec(s), s, idx), std::string("city ") + region + " " + std::to_string(s) + "/" + std::to_string(idx));
  }
  std::printf("specs: %zu compared, %ld mismatches so far\n", si, bad);
  long specBad = bad;
  // geometry
  auto run = [&](const AvatarSpec& spec, Quality q, const Json& g) {
    std::string id = g["tag"].str() + "/" + g["q"].str();
    AvatarGeometry a = buildAvatarGeometry(spec, q);
    const Json& R = g["rig"];
    ok(same(a.rig.height, R["height"].n) && same(a.rig.headH, R["headH"].n) && same(a.rig.chinY, R["chinY"].n) && same(a.rig.eyeY, R["eyeY"].n) && same(a.rig.crotchY, R["crotchY"].n) &&
       same(a.rig.chestDepth, R["chestDepth"].n) && same(a.rig.hipOuter, R["hipOuter"].n) && same(a.rig.upperArmLen, R["upperArmLen"].n) && same(a.rig.footLen, R["footLen"].n),
       id + " rig scalars");
    for (int i = 0; i < N_BONES; i++) for (int k = 0; k < 3; k++) ok(same(a.rig.joints[i][k], R["joints"][BONES[i]][k].n), id + " rig joint " + BONES[i]);
    part(g["body"], a.body, &a.body.uvs, id + " body");
    chk(g["body"], "src", a.body.src, id + " body"); chk(g["body"], "ao", a.body.ao, id + " body"); chk(g["body"], "tone", a.body.tone, id + " body");
    part(g["eyes"], a.eyes, &a.eyes.uvs, id + " eyes");
    part(g["cornea"], a.cornea, &a.corneaUvs, id + " cornea");
    ok(a.proxies.size() == g["proxies"].a.size(), id + " proxy count " + std::to_string(a.proxies.size()) + " vs " + std::to_string(g["proxies"].a.size()));
    for (size_t k = 0; k < a.proxies.size() && k < g["proxies"].a.size(); k++) {
      const Json& pj = g["proxies"].a[k];
      ok(a.proxies[k].id == pj["id"].str(), id + " proxy id");
      part(pj, a.proxies[k], &a.proxies[k].uvs, id + " " + a.proxies[k].id);
    }
  };
  // geometry cases replay the golden's order: random seeds, then paris variants (wardrobe = paris, women counter continues)
  for (auto& g : G["geo"].a) {
    std::string tag = g["tag"].str();
    Quality q = g["q"].str() == "low" ? Quality::Low : g["q"].str() == "medium" ? Quality::Medium : Quality::High;
    AvatarSpec spec;
    if (tag.rfind("random", 0) == 0) spec = randomSpec(std::atof(tag.c_str() + 6));
    else { wardrobeFor("layers"); int s = std::atoi(tag.c_str() + 5); spec = cityClothes(randomSpec(s), s, s); }
    run(spec, q, g);
    std::printf("  %s done (bad so far %ld)\n", (tag + "/" + g["q"].str()).c_str(), bad);
    std::fflush(stdout);
  }
  std::printf("avatarkit: %ld checks, %ld mismatches (%ld in specs)\n", checks, bad, specBad);
  return bad ? 1 : 0;
}
