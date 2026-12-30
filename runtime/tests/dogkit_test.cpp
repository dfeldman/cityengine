// dogkit test (dog stage B, the mesh): runtime/geo/dogkit/*.hpp (assetkit/dogkit sdf, shape, ears, surfacenets, geometry, color, eyes, mouth) against golden/out/dogkit.jsonl (golden/dogkit.ts).
// A ladder: noise, nets, rig, ears, prims, field (each at 1e-9), then every dog's whole mesh (positions, normals, colours, indices, skin, fur; eyes; mouth; bones) as raw float32/uint32 bytes.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/dogkit_test.cpp -o runtime/build/dogkit_test
//   runtime/build/dogkit_test        (from the repo root)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "dogkit/geometry.hpp"

using namespace geo;
namespace dg = geo::dogs;

static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static std::vector<uint8_t> unb64(const std::string& s) {
  static int T[256]; static bool init = false;
  if (!init) { for (int i = 0; i < 256; i++) T[i] = -1; const char* c = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; for (int i = 0; i < 64; i++) T[(unsigned char)c[i]] = i; init = true; }
  std::vector<uint8_t> out; int v = 0, bits = -8;
  for (unsigned char ch : s) { if (T[ch] < 0) break; v = (v << 6) + T[ch]; bits += 6; if (bits >= 0) { out.push_back((uint8_t)((v >> bits) & 0xff)); bits -= 8; } }
  return out;
}
static dg::DogSpec specOf(const Json& g) {
  dg::DogSpec s; s.seed = g["spec"].a[0].n; size_t k = 1;
  for (const dg::ParamInfo& q : dg::PARAMS()) s.*(q.m) = g["spec"].a[k++].n;
  s.coatPattern = g["coat"].a[0].s; s.baseColor = g["coat"].a[1].s; s.markColor = g["coat"].a[2].s; s.whiteColor = g["coat"].a[3].s; s.noseColor = g["coat"].a[4].s; s.eyeColor = g["coat"].a[5].s;
  return s;
}
static Json v3j(const dg::V3& v) { return numArr({v[0], v[1], v[2]}); }

int main(int argc, char** argv) {
  const std::string gpath = argc > 1 ? argv[1] : "runtime/tests/golden/dogkit.jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, bad = 0, dogs = 0;
  auto fail = [&](const std::string& where, const std::string& d) { bad++; if (bad <= 24) std::printf("  FAIL %s: %s\n", where.c_str(), d.c_str()); };
  auto cmp = [&](const std::string& where, const Json& want, const Json& got, double eps = 1e-14) { checks++; const std::string d = jsonDiff(want, got, eps); if (!d.empty()) fail(where, d); };
  // raw float32 bytes: bit for bit (a vertex off by one ulp is reported with its index)
  auto cmpF = [&](const std::string& where, const Json& want, const std::vector<float>& got) {
    checks++;
    const std::vector<uint8_t> w = unb64(want.s);
    if (w.size() != got.size() * 4) { fail(where, "size " + std::to_string(got.size() * 4) + " want " + std::to_string(w.size())); return; }
    size_t nbad = 0, first = 0; double maxd = 0; long maxUlp = 0; size_t byMod[4] = {0, 0, 0, 0};
    for (size_t i = 0; i < got.size(); i++) { float f; std::memcpy(&f, &w[i * 4], 4); uint32_t a, b; std::memcpy(&a, &f, 4); std::memcpy(&b, &got[i], 4); if (a != b) { if (!nbad) first = i; nbad++; byMod[i % 4]++; maxUlp = std::max(maxUlp, (long)std::labs((long)a - (long)b)); maxd = std::max(maxd, std::fabs((double)f - got[i])); } }
    if (nbad) { float f; std::memcpy(&f, &w[first * 4], 4); char buf[400]; std::snprintf(buf, sizeof buf, "%zu/%zu floats differ (by i%%4: %zu %zu %zu %zu), max %ld ulp, first at %zu want %.9g got %.9g", nbad, got.size(), byMod[0], byMod[1], byMod[2], byMod[3], maxUlp, first, (double)f, (double)got[first]); fail(where, buf); }
  };
  auto cmpU = [&](const std::string& where, const Json& want, const std::vector<uint32_t>& got) {
    checks++;
    const std::vector<uint8_t> w = unb64(want.s);
    if (w.size() != got.size() * 4) { fail(where, "size " + std::to_string(got.size() * 4) + " want " + std::to_string(w.size())); return; }
    size_t nbad = 0, first = 0;
    for (size_t i = 0; i < got.size(); i++) { uint32_t a; std::memcpy(&a, &w[i * 4], 4); if (a != got[i]) { if (!nbad) first = i; nbad++; } }
    if (nbad) fail(where, std::to_string(nbad) + "/" + std::to_string(got.size()) + " indices differ, first at " + std::to_string(first));
  };
  dg::Rig rig; dg::EarLayoutPair lay; std::vector<dg::Prim> prims;
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string kind = g["kind"].s;
    if (std::getenv("DOGKIT_TRACE")) std::fprintf(stderr, "[%s %s]\n", kind.c_str(), g["name"].s.c_str());
    if (kind == "noise") {
      for (const Json& r : g["s"].a) {
        const double x = r.a[0].n, y = r.a[1].n, z = r.a[2].n, sd = r.a[3].n;
        cmp("noise", numArr({r.a[4].n, r.a[5].n, r.a[6].n, r.a[7].n}), numArr({dg::hash3(x, y, z, sd), dg::noise3(x, y, z, sd), dg::fbm(x, y, z, sd, 3), dg::fbm(x, y, z, sd, 2)}));
      }
    } else if (kind == "nets") {
      std::vector<double> v; for (const Json& e : g["v"].a) v.push_back(e.n);
      const dg::RawMesh m = dg::surfaceNets({(int)g["nx"].n, (int)g["ny"].n, (int)g["nz"].n, -1.5, 0.25, 2, 0.37, v.data()});
      cmp("nets.positions", g["positions"], numArr(m.positions));
      std::vector<double> ix(m.indices.begin(), m.indices.end()); cmp("nets.indices", g["indices"], numArr(ix));
    } else if (kind == "rig") {
      const dg::DogSpec spec = dg::normalizeSpec(specOf(g));
      rig = dg::buildRig(spec);
      const std::string n = g["name"].s;
      cmp(n + ".rig.scalars", g["scalars"], numArr({rig.H, rig.L, rig.D, rig.hE, rig.s, rig.zFront, rig.zRear, rig.chestHalfW, rig.hipHalfW, rig.skullLen, rig.muzzleLen, rig.pawLen, rig.tailLen}));
      for (const auto& kv : g["joints"].o) cmp(n + ".rig.joint." + kv.first, kv.second, v3j(rig.joints.at(kv.first)));
      for (const auto& kv : g["tips"].o) cmp(n + ".rig.tip." + kv.first, kv.second, v3j(rig.tips.at(kv.first)));
      const dg::Frame& f = rig.headFrame;
      cmp(n + ".rig.headFrame", g["headFrame"], numArr({f.o[0], f.o[1], f.o[2], f.x[0], f.x[1], f.x[2], f.y[0], f.y[1], f.y[2], f.z[0], f.z[1], f.z[2]}));
      cmp(n + ".rig.earBase", g["earBase"], numArr({rig.earBase[0][0], rig.earBase[0][1], rig.earBase[0][2], rig.earBase[1][0], rig.earBase[1][1], rig.earBase[1][2]}));
      std::vector<double> tl; for (double z : {-0.4, -0.1, 0.05, 0.3, 0.6}) tl.push_back(rig.topline(z * rig.L));
      cmp(n + ".rig.topline", g["topline"], numArr(tl));
    } else if (kind == "ears") {
      const std::string n = g["name"].s;
      lay = dg::layoutEars(rig);
      for (int si = 0; si < 2; si++) {
        const Json& w = g["sides"].a[si]; const dg::EarLayout& L = lay.s[si];
        Json pts = Json::array(); for (const dg::V3& p : L.pts) pts.push(v3j(p));
        cmp(n + ".ears.pts", w["pts"], pts);
        cmp(n + ".ears.inner", w["inner"], v3j(L.inner)); cmp(n + ".ears.innerTop", w["innerTop"], v3j(L.innerTop));
        cmp(n + ".ears.EW", numArr({w["E"].n, w["W"].n, w["folded"].n, w["foldAt"].n}), numArr({L.E, L.W, L.folded ? 1.0 : 0.0, L.foldAt}));
      }
      Json js = Json::array(); for (const char* s : {"L", "R"}) for (int i = 1; i <= 3; i++) js.push(v3j(rig.joints.at(std::string("ear") + std::to_string(i) + "_" + s)));
      cmp(n + ".ears.joints", g["joints"], js);
    } else if (kind == "prims") {
      const std::string n = g["name"].s;
      std::vector<dg::PrimSpec> all = dg::bodyPrims(rig);
      const auto er = dg::earRoots(rig, lay); all.insert(all.end(), er.begin(), er.end());
      prims.clear(); for (const dg::PrimSpec& s : all) prims.push_back(dg::makePrim(s));
      cmp(n + ".prims.n", Json(g["n"].n), Json((double)prims.size()));
      for (size_t i = 0; i < prims.size() && i < g["p"].a.size(); i++) {
        const dg::Prim& q = prims[i]; std::vector<double> v;
        for (double x : q.a) v.push_back(x); for (double x : q.b) v.push_back(x);
        v.push_back(q.ra); v.push_back(q.rb); v.push_back(q.k); v.push_back(q.bone); v.push_back(q.bone2); v.push_back(q.region); v.push_back(q.fur.value_or(1)); v.push_back(q.unit ? 1 : 0); v.push_back(q.sub ? 1 : 0);
        v.push_back(q.kind == dg::Kind::box ? 1 : q.kind == dg::Kind::lens ? 2 : 0);
        v.push_back(q.sx.value_or(1)); v.push_back(q.sy.value_or(1)); v.push_back(q.sz.value_or(1));
        const dg::V3 up = q.up.value_or(dg::V3{0, 1, 0}); for (double x : up) v.push_back(x);
        v.push_back(q.bx0.value_or(0)); v.push_back(q.by0.value_or(0)); v.push_back(q.bx1.value_or(0)); v.push_back(q.by1.value_or(0)); v.push_back(q.round.value_or(0));
        v.push_back(q.lw.value_or(1)); v.push_back(q.lu.value_or(0.5)); v.push_back(q.ll.value_or(0.4));
        for (double x : q.ox) v.push_back(x); for (double x : q.oy) v.push_back(x); for (double x : q.oz) v.push_back(x);
        v.push_back(q.isx); v.push_back(q.isy); v.push_back(q.isz); v.push_back(q.minScale); v.push_back(q.l); v.push_back(q.cu); v.push_back(q.Ru); v.push_back(q.cl); v.push_back(q.Rl);
        for (double x : q.box) v.push_back(x);
        cmp(n + ".prim" + std::to_string(i), g["p"].a[i], numArr(v));
      }
    } else if (kind == "field") {
      const std::string n = g["name"].s;
      std::vector<dg::Prim> ps, ss; for (const dg::Prim& q : prims) (q.sub ? ss : ps).push_back(q);
      const dg::PrimIndex idx(ps);
      size_t k = 0;
      for (const Json& r : g["pts"].a) {
        const double x = r.a[0].n, y = r.a[1].n, z = r.a[2].n;
        cmp(n + ".field" + std::to_string(k++), numArr({r.a[3].n, r.a[4].n, r.a[6].n}), numArr({dg::fieldAt(idx, g["kHead"].n, x, y, z, &ss), dg::fieldAt(idx, g["kBody"].n, x, y, z), dg::primDist(prims[(size_t)r.a[5].n], x, y, z)}));
      }
    } else if (kind == "dog") {
      const std::string n = g["name"].s;
      const dg::Quality q = g["quality"].s == "low" ? dg::Quality::low : g["quality"].s == "medium" ? dg::Quality::medium : dg::Quality::high;
      const dg::DogGeometry G = dg::buildDogGeometry(specOf(g), q, (int)g["cells"].n);
      const Json& b = g["body"];
      cmp(n + ".body.n", Json(b["n"].n), Json((double)(G.body.positions.size() / 3)));
      cmpU(n + ".body.indices", b["indices"], G.body.indices);
      cmpF(n + ".body.positions", b["positions"], G.body.positions); cmpF(n + ".body.normals", b["normals"], G.body.normals); cmpF(n + ".body.colors", b["colors"], G.body.colors);
      cmpF(n + ".body.mI", b["mI"], G.body.matricesIndices); cmpF(n + ".body.mW", b["mW"], G.body.matricesWeights); cmpF(n + ".body.fur", b["fur"], G.body.furData);
      const Json& e = g["eyes"];
      cmpU(n + ".eyes.indices", e["indices"], G.eyes.indices); cmpF(n + ".eyes.positions", e["positions"], G.eyes.positions); cmpF(n + ".eyes.normals", e["normals"], G.eyes.normals); cmpF(n + ".eyes.colors", e["colors"], G.eyes.colors);
      cmpF(n + ".eyes.mI", e["mI"], G.eyes.matricesIndices); cmpF(n + ".eyes.mW", e["mW"], G.eyes.matricesWeights);
      const Json& m = g["mouth"];
      cmpU(n + ".mouth.indices", m["indices"], G.mouth.indices); cmpF(n + ".mouth.positions", m["positions"], G.mouth.positions); cmpF(n + ".mouth.normals", m["normals"], G.mouth.normals); cmpF(n + ".mouth.colors", m["colors"], G.mouth.colors);
      cmpF(n + ".mouth.mI", m["mI"], G.mouth.matricesIndices); cmpF(n + ".mouth.mW", m["mW"], G.mouth.matricesWeights);
      size_t k = 0;
      for (const dg::BoneInfo& bi : G.bones) {
        Json got = Json::array(); got.push(Json(bi.name)); got.push(Json((double)bi.parent)); for (double v : bi.position) got.push(Json(v));
        cmp(n + ".bone." + bi.name, g["bones"].a[k++], got, 1e-12);
      }
      const Json& ms = g["measures"];
      cmp(n + ".measures", numArr({ms["height"].n, ms["length"].n, ms["slide"].n, ms["lift"].n}), numArr({G.measures.height, G.measures.length, G.measures.tongueSlide, G.measures.tongueLift}));
      cmp(n + ".measures.nose", ms["nose"], v3j(G.measures.nose)); cmp(n + ".measures.tail", ms["tail"], v3j(G.measures.tail));
      cmp(n + ".measures.bounds", numArr({ms["min"].a[0].n, ms["min"].a[1].n, ms["min"].a[2].n, ms["max"].a[0].n, ms["max"].a[1].n, ms["max"].a[2].n}), numArr({G.measures.bmin[0], G.measures.bmin[1], G.measures.bmin[2], G.measures.bmax[0], G.measures.bmax[1], G.measures.bmax[2]}));
      dogs++;
    }
  }
  std::printf("%s dogkit: %ld dogs, %ld checks, %ld failed\n", bad ? "FAIL" : "ok", dogs, checks, bad);
  return bad ? 1 : 0;
}
