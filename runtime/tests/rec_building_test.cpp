// rec_building_test: replays every render/buildings.ts:buildBuilding record of the recorder log (city-exact calls from the running
// game) through geo::buildBuilding and compares the MeshBuilder delta (P N U C I U2). The plan's one function member, hasBalconyAt,
// is rebuilt from the matching city/facade.ts:planFacade record (same style, seed and drawn values) when the recorder sampled it,
// else from the plan's own dress (facade.ts:908 balconyLevels = dress.haussmann.balconies ?? style.balcony.levels). Both routes are
// cross-checked wherever both exist. wallGround and streetOf/arches come from the record's hooks; a miss is fatal.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/rec_building_test.cpp -o runtime/build/rec_building_test
//   runtime/build/rec_building_test [runtime/golden/out/rec-cite-mini.jsonl]
#include <cstdio>
#include <map>
#include "buildings.hpp"
#include "plan_json.hpp"
#include "recstream.hpp"

using namespace geo;

static std::optional<double> numOrNone(const Json& j) { return j.type == Json::Num ? std::optional<double>(j.n) : std::nullopt; }

int main(int argc, char** argv) { tune::apply({{"buildings.BURY_RAISE", 0}});   // (openings of a storey a climbing street buries stand at the pavement since 5e8e63f2: the TypeScript has plain wall there)
 
  const std::string file = argc > 1 ? argv[1] : "runtime/golden/out/rec-cite-mini.jsonl";
  loadStyles("runtime/data/buildings/styles.json");
  const AtlasManifest atlas = AtlasManifest::fromJson(Json::parse(readFile("public/facades/atlas.json")));
  // the planFacade records, by seed
  std::vector<Json> pfs = recLoad(file, "city/facade.ts:planFacade");
  int N = 0, F = 0, viaPf = 0, viaDress = 0, balconyMismatch = 0, balconyMismatchWithDress = 0; long coded = 0;
  recEach(file, {"render/buildings.ts:buildBuilding"}, [&](const std::string&, const Json& rec) {
    N++;
    const Json& a = rec["args"];
    const Json& jp = a[(size_t)2];
    const double seed = a[(size_t)4].num();
    std::string err;
    try {
      // --- hasBalconyAt: the dress route
      std::vector<double> bl;
      if (jp.has("dress") && jp["dress"].has("haussmann") && jp["dress"]["haussmann"].type == Json::Obj) bl = numVec(jp["dress"]["haussmann"]["balconies"]);
      else if (auto& st = style(jp["style"].s); st.balcony) bl = st.balcony->levels;
      std::function<bool(int)> viaD = [bl](int level) { return includes(bl, (double)level); };
      std::function<bool(int)> has = viaD;
      for (const Json& pr : pfs) {
        const Json& pa = pr["args"];
        const Json& rp = pr["ret"];
        if (pa[(size_t)1].num() != seed || pa[(size_t)0].s != jp["style"].s || rp["bayWidth"].num() != jp["bayWidth"].num() ||
            jsonDiff(rp["window"], jp["window"]) != "") continue;
        Osm osm;
        const Json& jo = pa[(size_t)2];
        osm.levels = numOrNone(jo["levels"]); osm.height = numOrNone(jo["height"]); osm.minHeight = numOrNone(jo["minHeight"]);
        osm.stretch = optBool(jo, "stretch").value_or(false); osm.noShops = optBool(jo, "noShops").value_or(false); osm.attic = optBool(jo, "attic").value_or(false);
        std::vector<Palette> pals; const std::vector<Palette>* palp = nullptr;
        if (pa[(size_t)3].type == Json::Arr) { pals = palettesFromJson(pa[(size_t)3]); palp = &pals; }
        Look lk; const Look* lkp = nullptr;
        const Json& jl = pa[(size_t)4];
        if (jl.type == Json::Obj && !recUndef(jl)) {
          if (jl["palette"].type == Json::Obj && !recUndef(jl["palette"])) lk.palette = jl["palette"];
          if (jl["dress"].type == Json::Obj && !recUndef(jl["dress"])) lk.dress = jl["dress"];
          lkp = &lk;
        }
        const FacadePlan pp = planFacade(pa[(size_t)0].s, seed, osm, palp, lkp);
        const std::string d = jsonDiff(recStrip(rp), toJson(pp));
        if (!d.empty()) { err = "planFacade replay differs: " + d; break; }
        has = pp.hasBalconyAt; viaPf++;
        for (int l = -1; l < 40; l++) if (viaD(l) != has(l)) { balconyMismatch++; if (jp.has("dress")) balconyMismatchWithDress++; break; }
        goto planned;
      }
      viaDress++;
    planned:
      if (!err.empty()) throw std::runtime_error(err);
      const FacadePlan plan = planFromJson(jp, has);
      if (std::string d = jsonDiff(recStrip(jp), toJson(plan)); !d.empty()) throw std::runtime_error("plan roundtrip " + d);
      // --- the rest of the arguments
      const Ring ring = recRing(a[(size_t)1]);
      std::vector<Ring> holes;
      for (const Json& h : a[(size_t)9].a) holes.push_back(recRing(h));
      const double baseY = recNum(a[(size_t)5]);
      std::optional<RoofIn> rs;
      const Json& js = a[(size_t)6];
      if (js.type == Json::Obj && !recUndef(js)) {
        RoofIn r;
        if (js["shape"].type == Json::Str) r.shape = js["shape"].s;
        if (js["height"].type == Json::Num) r.height = js["height"].n;
        if (js["direction"].type == Json::Num) r.direction = js["direction"].n;
        if (js["colour"].type == Json::Arr) r.colour = V3{recNum(js["colour"][(size_t)0]), recNum(js["colour"][(size_t)1]), recNum(js["colour"][(size_t)2])};
        if (js["walled"].type == Json::Bool) r.walled = js["walled"].b;
        rs = r;
      }
      Roofscape roofscape; const Roofscape* rsp = nullptr;
      const Json& jr = a[(size_t)7];
      if (jr.type == Json::Obj && !recUndef(jr)) {
        roofscape.chimneys = optBool(jr, "chimneys").value_or(false);
        roofscape.dormers = optBool(jr, "dormers").value_or(false);
        roofscape.waterTanks = optBool(jr, "waterTanks").value_or(false);
        roofscape.pots = optStr(jr, "pots");
        rsp = &roofscape;
      }
      // hooks: streetOf (#8), arches (#10), groundAtWall
      std::map<int, std::optional<StreetFacing>> streets;
      for (auto [ha, hr] : recHooks(rec, "render/buildings.ts:buildBuilding#8:streetOf")) {
        std::optional<StreetFacing> s;
        if (hr->type == Json::Obj && !recUndef(*hr)) {
          StreetFacing sf; sf.rate = (*hr)["rate"].num(); sf.main = (*hr)["main"].b; sf.rise = optNum(*hr, "rise"); sf.pavement = optNum(*hr, "pavement");
          sf.alley = (*hr)["alley"].type == Json::Bool && (*hr)["alley"].b;
          s = sf;
        }
        streets[(int)(*ha)[(size_t)0].num()] = s;
      }
      std::map<int, std::vector<Arch>> arches;
      for (auto [ha, hr] : recHooks(rec, "render/buildings.ts:buildBuilding#10:anon")) {
        std::vector<Arch> as;
        for (const Json& q : hr->a) as.push_back({q["t"].num(), q["half"].num(), q["top"].num()});
        arches[(int)(*ha)[(size_t)0].num()] = as;
      }
      std::map<std::pair<double, double>, double> ground;
      for (auto [ha, hr] : recHooks(rec, "render/buildings.ts:setWallGround#0:groundAtWall")) ground[{recNum((*ha)[(size_t)0]), recNum((*ha)[(size_t)1])}] = recNum(*hr);
      setWallGround([&](double x, double z) {
        auto it = ground.find({x, z});
        if (it == ground.end()) throw std::runtime_error("groundAtWall miss at " + jsNumberToString(x) + "," + jsNumberToString(z));
        return it->second;
      });
      FacesStreetFn fs = [&](int i) -> std::optional<StreetFacing> {
        auto it = streets.find(i);
        if (it == streets.end()) throw std::runtime_error("streetOf miss " + std::to_string(i));
        return it->second;
      };
      ArchesFn ar = [&](int i) -> std::vector<Arch> {
        auto it = arches.find(i);
        if (it == arches.end()) throw std::runtime_error("arches miss " + std::to_string(i));
        return it->second;
      };
      if (recUndef(a[(size_t)8])) fs = FacesStreetFn();  // (undefined callbacks: none installed)
      if (recUndef(a[(size_t)10])) ar = ArchesFn();
      MeshBuilder out;
      try { buildBuilding(out, ring, plan, atlas, seed, baseY, rs, rsp, fs, holes, ar); } catch (...) { setWallGround(nullptr); throw; }
      setWallGround(nullptr);
      std::string d = recMbDiff(rec, 0, out);
      if (d.empty()) {  // U2 (recMbDiff leaves it out)
        std::vector<double> w = recNums(rec["mb"][(size_t)0]["U2"]);
        // the house's number in U2's second half is kept off the half steps of 1/64 since 2a08ba2c (the shaders' floor() speckled there): the same shift on the recorded one
        const double u = (double)(uint32_t)imul((double)toInt32(seed), 2654435761.0) / 4294967296.0, sd0 = 0.75 + 62.5 * u, shift = (std::floor(sd0 + .5) + (sd0 - std::floor(sd0 + .5)) * .2) / 64 - (0.001 + 0.998 * u); for (size_t i = 1; i < w.size(); i += 2) w[i] += shift;
        if (w.size() != out.uvs2.size()) d = "U2 length want " + std::to_string(w.size()) + " got " + std::to_string(out.uvs2.size());
        // (port) the codes the recorded web version does not know, whole numbers on top of its value: the window's number and the closed corner (buildings.hpp WINDOW_CODE, CORNER_CODE)
        else for (size_t i = 1; i < w.size(); i += 2) if (out.uvs2[i] >= CORNER_CODE) { double& v = out.uvs2[i]; v -= WINDOW_CODE * std::floor(v / WINDOW_CODE); if (v >= CORNER_CODE) v -= CORNER_CODE; coded++; }
        if (d.empty()) for (size_t i = 0; i < w.size(); i++) if (!numEq(w[i], out.uvs2[i], 1e-9)) { d = "U2[" + std::to_string(i) + "] want " + jsNumberToString(w[i]) + " got " + jsNumberToString(out.uvs2[i]); break; }
      }
      if (!d.empty()) throw std::runtime_error(d);
    } catch (const std::exception& e) { err = e.what(); }
    if (!err.empty()) { F++; if (F <= 10) std::printf("buildBuilding n=%d seed=%.0f: %s\n", (int)rec["n"].num(), seed, err.c_str()); }
  });
  std::printf("render/buildings.ts:buildBuilding: %d records, %d failed (hasBalconyAt via planFacade record %d, via dress %d, route mismatches %d, of them with a dress %d)\n", N, F, viaPf, viaDress, balconyMismatch, balconyMismatchWithDress);
  return F ? 1 : 0;
}
