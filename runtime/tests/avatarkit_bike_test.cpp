// avatarkit_bike_test — geo/avatarkit/bike.hpp vs the TS (golden/avatarkit-bike.ts): the Babylon mesh builders (tube, torus, cylinder, sphere, box), the avatarkit Bike (every mesh in
// getMeshes() order: geometry, array kind, world matrix at rest and posed), the crowd's rigid props, rider.ts's merged parts, the cyclists' whole merged variant mesh, the skateboard and the
// wheelchair. All eps 0: float32 buffers by FNV-1a over the bytes.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Ibase -Igeo -Itests tests/avatarkit_bike_test.cpp -o build/avatarkit_bike_test && build/avatarkit_bike_test
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

#include "avatarkit/bike.hpp"
#include "avatarkit/props.hpp"

using namespace geo;
using namespace geo::avatarkit;
using namespace geo::avatarkit::bmesh;

static long checks = 0, bad = 0;
static void ok(bool c, const std::string& what) { checks++; if (!c) { bad++; if (bad <= 40) std::printf("  MISMATCH %s\n", what.c_str()); } }
static std::string env(const char* k, const char* d) { const char* v = std::getenv(k); return v ? v : d; }
static std::string OUT = env("AVATARKIT_BIKE_OUT", "/Users/dfeldman/cityengine/runtime/golden/out/avatarkit/bike.json");

static std::vector<uint8_t> unb64(const std::string& s) {
  static int8_t T[256]; static bool init = false;
  if (!init) { memset(T, -1, sizeof T); const char* a = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; for (int i = 0; i < 64; i++) T[(uint8_t)a[i]] = (int8_t)i; init = true; }
  std::vector<uint8_t> o; uint32_t acc = 0; int bits = 0;
  for (char c : s) { if (c == '=') break; int v = T[(uint8_t)c]; if (v < 0) continue; acc = (acc << 6) | v; bits += 6; if (bits >= 8) { bits -= 8; o.push_back((acc >> bits) & 0xff); } }
  return o;
}
static std::vector<float> f32(const Json& j) { auto b = unb64(j.s); std::vector<float> v(b.size() / 4); memcpy(v.data(), b.data(), v.size() * 4); return v; }
static uint32_t fnvBytes(const void* p, size_t n) { const uint8_t* b = (const uint8_t*)p; uint32_t h = 0x811c9dc5u; for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 0x01000193u; } return h; }

static std::vector<float> fl(const std::vector<double>& v) { std::vector<float> o(v.size()); for (size_t i = 0; i < v.size(); i++) o[i] = (float)v[i]; return o; }
static void chkH(const Json& h, const std::vector<float>& a, const std::string& id) {
  ok((size_t)h["n"].n == a.size(), id + " n " + std::to_string(a.size()) + " vs " + std::to_string((size_t)h["n"].n));
  bool same = (uint32_t)h["fnv"].n == fnvBytes(a.data(), a.size() * 4);
  ok(same, id + " fnv");
  if (!same && bad <= 40 && h.find("head")) {
    std::printf("    head ts:");
    for (auto& e : h["head"].a) std::printf(" %.9g", e.n);
    std::printf("\n    head c++:");
    for (size_t i = 0; i < a.size() && i < 6; i++) std::printf(" %.9g", (double)a[i]);
    std::printf("\n");
  }
}
static void chkI(const Json& h, const std::vector<uint32_t>& a, const std::string& id) {
  ok((size_t)h["n"].n == a.size(), id + " idx n");
  ok((uint32_t)h["fnv"].n == fnvBytes(a.data(), a.size() * 4), id + " idx fnv");
}
// a record made by geom(): array kinds, positions, normals, indices
static void chkGeom(const Json& g, const MeshData& d, const std::string& id) {
  ok((g["f32"].type == Json::Bool ? g["f32"].b : g["f32"].n != 0) == d.pos.f32, id + " f32 kind");
  chkH(g["pos"], fl(d.pos.v), id + " pos");
  chkH(g["nor"], fl(d.nor.v), id + " nor");
  chkI(g["idx"], d.idx, id + " idx");
}
static bool sameBytes(const Matrix& m, const Json& j) { auto v = f32(j); return v.size() == 16 && !memcmp(v.data(), m.m, 64); }
static std::vector<double> nums(const Json& j) { std::vector<double> v; for (auto& e : j.a) v.push_back(e.n); return v; }
static BikeFit fitOf(const std::vector<double>& a) {
  BikeFit f;
  auto v = [&](int i) { return Vector3(a[i], a[i + 1], a[i + 2]); };
  f.k = a[0]; f.bb = v(1); f.crank = a[4]; f.qFactor = a[5]; f.hip = v(6); f.saddle = v(9); f.grip = v(12); f.wrist = v(15);
  f.lean = a[18]; f.pelvisTilt = a[19]; f.wheelRadius = a[20]; f.rearZ = a[21]; f.frontZ = a[22];
  return f;
}
static AvatarGeometry geomOf(const Json& specJson, Quality q, AvatarSpec& specOut) {
  Json sj = specJson;
  specOut = normalizeSpec(&sj);
  return buildAvatarGeometry(specOut, q);
}

int main() {
  setvbuf(stdout, nullptr, _IONBF, 0);
  std::ifstream f(OUT);
  if (!f) { std::printf("no golden at %s\n", OUT.c_str()); return 2; }
  std::stringstream ss; ss << f.rdbuf();
  Json G = Json::parse(ss.str());

  // ---- builders alone
  {
    long b0 = bad; int n = 0;
    for (const Json& c : G["prim"].a) {
      std::string k = c["kind"].str(), id = "prim " + k + "#" + std::to_string(n);
      MeshData d;
      if (k == "tube") {
        std::vector<Vector3> path;
        for (auto& p : c["path"].a) path.push_back(Vector3(p.a[0].n, p.a[1].n, p.a[2].n));
        d = createTube(path, c["radius"].n, (int)c["tess"].n, (int)c["cap"].n == 3);
        id += " " + c["id"].str();
      } else if (k == "torus") d = createTorus(c["d"].n, c["th"].n, (int)c["tess"].n);
      else if (k == "cylinder") d = createCylinder(c["d"].n, c["h"].n, (int)c["tess"].n);
      else if (k == "sphere") d = createSphere(c["d"].n, (int)c["seg"].n);
      else if (k == "box") d = createBox(c["w"].n, c["h"].n, c["d"].n);
      chkGeom(c, d, id);
      n++;
    }
    std::printf("builders: %d prims, %ld mismatches\n", n, bad - b0);
  }

  // ---- bikes
  {
    long b0 = bad; int n = 0, meshesN = 0;
    for (const Json& c : G["bikes"].a) {
      BikeFit fit = fitOf(nums(c["fit"]));
      BikeOptions o; o.name = "bk"; o.color = c["color"].str(); o.accent = c["accent"].str();
      std::string id = "bike" + std::to_string(n);
      {
        Bike bike(fit, o);
        const Json& mats = c["mats"];
        ok(mats.a.size() == bike.mats.size(), id + " material count");
        for (size_t i = 0; i < mats.a.size(); i++) {  // the golden lists materials in first-seen mesh order: match by name
          const BikeMaterial* bm = nullptr;
          for (auto& m : bike.mats) if (m.name == mats[i]["name"].str()) bm = &m;
          ok(bm != nullptr, id + " material name " + mats[i]["name"].str());
          if (bm) for (int q = 0; q < 3; q++) ok(mats[i]["diffuse"].a[q].n == bm->diffuse[q], id + " diffuse " + bm->name + "." + std::to_string(q));
        }
        std::vector<int> ms = bike.getMeshes();
        const Json& rest = c["rest"];
        ok(rest.a.size() == ms.size(), id + " mesh count " + std::to_string(ms.size()) + " vs " + std::to_string(rest.a.size()));
        for (size_t i = 0; i < ms.size() && i < rest.a.size(); i++) {
          Node& nd = bike.t.nodes[ms[i]];
          std::string mid = id + " rest " + nd.name;
          ok(rest[i]["name"].str() == nd.name, mid + " name vs " + rest[i]["name"].str());
          ok(rest[i]["parent"].str() == bike.t.nodes[nd.parent].name, mid + " parent");
          ok(rest[i]["mat"].str() == bike.mats[nd.material].name, mid + " material");
          ok(sameBytes(bike.t.computeWorld(ms[i]), rest[i]["world"]), mid + " world");
          chkGeom(rest[i], nd.data, mid);
          meshesN++;
        }
        bike.update(1.234, 0.75); bike.update(2.5, 1.1);
        bike.steer(0.2);
        const Json& posed = c["posed"];
        for (size_t i = 0; i < ms.size() && i < posed.a.size(); i++)
          ok(sameBytes(bike.t.computeWorld(ms[i]), posed[i]["world"]), id + " posed world " + bike.t.nodes[ms[i]].name);
      }
      {  // the crowd's props
        Bike bike(fit, o);
        std::vector<MergeSource> src = crowdBikeProps(bike);
        const Json& cr = c["crowd"];
        ok(src.size() == cr.a.size(), id + " crowd prop count");
        for (size_t i = 0; i < src.size() && i < cr.a.size(); i++) {
          std::string pid = id + " crowd " + cr[i]["name"].str();
          chkH(cr[i]["pos"], src[i].positions, pid + " pos");
          chkH(cr[i]["nor"], src[i].normals, pid + " nor");
          chkI(cr[i]["idx"], src[i].indices, pid);
          ok(src[i].part == (cr[i]["part"].str() == "frame" ? P_FRAME : P_PLAIN), pid + " part");
          for (int q = 0; q < 3; q++) ok(src[i].colour[q] == cr[i]["colour"].a[q].n, pid + " colour");
        }
      }
      {  // rider.ts mergeBike
        Bike bike(fit, o);
        std::vector<RiderPart> parts = riderBikeParts(bike);
        const Json& rp = c["rider"];
        ok(parts.size() == rp.a.size(), id + " rider part count " + std::to_string(parts.size()) + " vs " + std::to_string(rp.a.size()));
        for (size_t i = 0; i < parts.size() && i < rp.a.size(); i++) {
          std::string pid = id + " rider " + rp[i]["node"].str();
          ok(rp[i]["node"].str() == bike.t.nodes[parts[i].node].name, pid + " node");
          ok((rp[i]["merged"].type == Json::Bool ? rp[i]["merged"].b : rp[i]["merged"].n != 0) == parts[i].merged, pid + " merged flag");
          chkGeom(rp[i], parts[i].d, pid);
        }
      }
      n++;
    }
    std::printf("bikes: %d bikes, %d meshes, %ld mismatches\n", n, meshesN, bad - b0);
  }

  // ---- the cyclists' whole merged variant
  {
    long b0 = bad; int n = 0;
    for (const Json& c : G["cyclists"].a) {
      AvatarSpec spec;
      AvatarGeometry geo_ = geomOf(c["spec"], Quality::Low, spec);
      // the avatar's fit comes from the anim golden's measurement; here the bike is rebuilt from the rig the geometry gives
      std::string id = "cyclist" + std::to_string(n);
      const Json* fj = c.find("fit");
      ok(fj != nullptr, id + " fit");
      if (fj) {
        BikeOptions o; o.name = "crowdBike" + std::to_string((int)c["index"].n); o.color = "#ffffff"; o.accent = "#e8e4da";
        Bike bike(fitOf(nums(*fj)), o);
        std::vector<MergeSource> props = crowdBikeProps(bike);
        MergedGeometry mg = mergedVariantGeometry(geo_, spec, (int)c["nb"].n, props);
        const Json& M = c["merged"];
        auto chk = [&](const char* key, const void* p, size_t cnt) {
          ok((size_t)M[key]["n"].n == cnt, id + " merged " + key + " n"); ok((uint32_t)M[key]["fnv"].n == fnvBytes(p, cnt * 4), id + " merged " + key + " fnv");
        };
        chk("positions", mg.positions.data(), mg.positions.size()); chk("normals", mg.normals.data(), mg.normals.size()); chk("colours", mg.colours.data(), mg.colours.size());
        chk("boneIndices", mg.boneIndices.data(), mg.boneIndices.size()); chk("boneWeights", mg.boneWeights.data(), mg.boneWeights.size()); chk("uvs", mg.uvs.data(), mg.uvs.size());
        chk("indices", mg.indices.data(), mg.indices.size());
      }
      n++;
    }
    std::printf("cyclists: %d merged variants, %ld mismatches\n", n, bad - b0);
  }

  // ---- props
  {
    long b0 = bad; int n = 0;
    for (const Json& c : G["props"].a) {
      std::string k = c["kind"].str(), id = "prop " + k + std::to_string(n);
      if (k == "skateboard") {
        SkateboardMeshes s = buildSkateboard();
        chkGeom(c["deck"], s.deck, id + " deck");
        chkGeom(c["gear"], s.gear, id + " gear");
      } else if (k == "wheelchair") {
        double fz = c["feetZ"].type == Json::Null ? 0 : c["feetZ"].n;
        WheelchairMeshes w = buildWheelchair(c["cx"].n, c["cz"].n, c["feetZ"].type != Json::Null, fz);
        chkGeom(c["frame"], w.frame, id + " frame");
        chkGeom(c["dark"], w.dark, id + " dark");
      }
      n++;
    }
    std::printf("props: %d, %ld mismatches\n", n, bad - b0);
  }
  std::printf("avatarkit_bike_test: %ld checks, %ld mismatches\n", checks, bad);
  return bad ? 1 : 0;
}
