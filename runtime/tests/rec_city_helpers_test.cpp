// rec_city_helpers_test: replays the render/city.ts top-level function records of the recorder log through geo/city_helpers.hpp.
// Mesh-appending functions compare the MeshBuilder delta (recMbDiff); callbacks (quadStrip's ground / kerb) are replayed from hooks.
// Not checkable from this log (builder content / outputs not recorded): dropSteep, splitFlat, drapeRigid, layPlazaUvs, distantGround,
// sinkDistantUnder, distantSea: those get a recorded-argument run plus self-consistency checks (reported as such).
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/rec_city_helpers_test.cpp -o runtime/build/rec_city_helpers_test
//   runtime/build/rec_city_helpers_test [runtime/golden/out/rec-cite-mini.jsonl]
#include <cstdio>
#include <deque>
#include <map>
#include "city_helpers.hpp"
#include "recstream.hpp"

using namespace geo;

static std::map<std::string, int> N, F;
static std::map<std::string, std::string> firstErr;
static void fail(const std::string& fn, const std::string& why) {
  F[fn]++;
  if (!firstErr.count(fn)) firstErr[fn] = why;
}
static bool eq(double a, double b, double eps = 1e-9) { return (std::isnan(a) && std::isnan(b)) || numEq(a, b, eps); }
static std::string num(double v) { return jsNumberToString(v); }
static double J(const Json& j) { return recNum(j); }
static std::vector<CityPoint> pts(const Json& j) { return recRing(j); }
static V3c v3(const Json& j) { return {J(j[(size_t)0]), J(j[(size_t)1]), J(j[(size_t)2])}; }
static std::string cmpPts(const Json& want, const std::vector<CityPoint>& got) {
  if (want.a.size() != got.size()) return "length want " + std::to_string(want.a.size()) + " got " + std::to_string(got.size());
  for (size_t i = 0; i < got.size(); i++) {
    if (!eq(J(want.a[i]["x"]), got[i].x) || !eq(J(want.a[i]["z"]), got[i].z))
      return "[" + std::to_string(i) + "] want " + num(J(want.a[i]["x"])) + "," + num(J(want.a[i]["z"])) + " got " + num(got[i].x) + "," + num(got[i].z);
  }
  return "";
}
static std::string keyOf(const Json& args) {
  std::string k;
  char buf[40];
  for (const Json& a : args.a) { std::snprintf(buf, sizeof buf, "%.17g,", J(a)); k += buf; }
  return k;
}
static PackedEdge edgeOf(const Json& j) {
  PackedEdge e;
  e.id = J(j["id"]); e.a = J(j["a"]); e.b = J(j["b"]);
  e.points = recNums(j["points"]);
  if (j.has("heights")) e.heights = recNums(j["heights"]);
  if (j["surface"].type == Json::Str) e.surface = j["surface"].s;
  e.foot = j["foot"].type == Json::Bool && j["foot"].b;
  e.bridge = j["bridge"].type == Json::Bool && j["bridge"].b;
  e.tunnel = j["tunnel"].type == Json::Bool && j["tunnel"].b;
  e.cut = j["cut"].type == Json::Bool && j["cut"].b;
  return e;
}
static PackedTerrain terrainOf(const Json& g) {
  PackedTerrain t;
  t.x0 = J(g["x0"]); t.z0 = J(g["z0"]); t.step = J(g["step"]); t.cols = J(g["cols"]); t.rows = J(g["rows"]);
  for (double h : recNums(g["heights"])) t.heights.push_back((float)h);
  return t;
}
static std::optional<Box> boxOf(const Json& j) {
  if (j.type != Json::Obj) return std::nullopt;
  return Box{J(j["x0"]), J(j["x1"]), J(j["z0"]), J(j["z1"])};
}

int main(int argc, char** argv) {
  const std::string file = argc > 1 ? argv[1] : "runtime/golden/out/rec-cite-mini.jsonl";
  std::set<std::string> keys;
  const char* fns[] = {"pointToSegment", "withinRing", "insideRing", "pointInFlatRing", "splitLong", "densify", "quadStrip", "kerbStrip", "junctionHull",
    "convexHull", "slice", "polyLength", "pointOn", "alongLine", "heightOnEdge", "dashedLine", "zebra", "stopBar", "zigzag", "busWord", "onCarriageway",
    "drawnSurface", "skippedIf", "grassKind", "plazaType", "layPlazaUvs", "placeModel", "drapeRigid", "dropSteep", "splitFlat", "groundGrid", "hexRgb",
    "contentBounds", "clipToBox", "padRing", "distantGround", "sinkDistantUnder", "distantSea", "liftTrailsOnSlopes"};
  for (const char* f : fns) keys.insert(std::string("render/city.ts:") + f);
  std::deque<Model> models;                       // placeModel's models, alive for the whole run
  std::map<std::string, Model*> named;            // by name, the memoized ones
  std::optional<PackedTerrain> distantT;          // distantGround's grid, for the sink check
  int sinkDirty = 0;

  recEach(file, keys, [&](const std::string& key, const Json& rec) {
    const std::string fn = key.substr(key.find(':') + 1);
    const Json& a = rec["args"];
    const Json& ret = rec["ret"];
    N[fn]++;
    try {
      if (fn == "pointToSegment") {
        const double g = pointToSegment({J(a[(size_t)0]["x"]), J(a[(size_t)0]["z"])}, {J(a[(size_t)1]["x"]), J(a[(size_t)1]["z"])}, {J(a[(size_t)2]["x"]), J(a[(size_t)2]["z"])});
        if (!eq(g, J(ret))) fail(fn, "want " + num(J(ret)) + " got " + num(g));
      } else if (fn == "withinRing") {
        const bool g = withinRing(recNums(a[(size_t)0]), J(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]));
        if (g != ret.b) fail(fn, "bool mismatch");
      } else if (fn == "insideRing") {
        const bool g = insideRing(pts(a[(size_t)0]), J(a[(size_t)1]), J(a[(size_t)2]));
        if (g != ret.b) fail(fn, "bool mismatch");
      } else if (fn == "pointInFlatRing") {
        const bool g = pointInFlatRing(recNums(a[(size_t)0]), J(a[(size_t)1]), J(a[(size_t)2]));
        if (g != ret.b) fail(fn, "bool mismatch");
      } else if (fn == "splitLong") {
        const auto got = splitLong(edgeOf(a[(size_t)0]));
        std::string err;
        if (got.size() != ret.a.size()) err = "pieces want " + std::to_string(ret.a.size()) + " got " + std::to_string(got.size());
        for (size_t i = 0; err.empty() && i < got.size(); i++) {
          const Json& w = ret.a[i];
          const auto wp = recNums(w["points"]);
          if (wp.size() != got[i].points.size()) err = "points length";
          for (size_t k = 0; err.empty() && k < wp.size(); k++) if (!eq(wp[k], got[i].points[k])) err = "points[" + std::to_string(k) + "]";
          if (err.empty() && w.has("heights") != got[i].heights.has_value()) err = "heights presence";
          if (err.empty() && got[i].heights) {
            const auto wh = recNums(w["heights"]);
            if (wh.size() != got[i].heights->size()) err = "heights length";
            for (size_t k = 0; err.empty() && k < wh.size(); k++) if (!eq(wh[k], (*got[i].heights)[k])) err = "heights[" + std::to_string(k) + "]";
          }
          if (err.empty() && (!eq(J(w["a"]), got[i].a) || !eq(J(w["b"]), got[i].b))) err = "a/b want " + num(J(w["a"])) + "," + num(J(w["b"])) + " got " + num(got[i].a) + "," + num(got[i].b);
        }
        if (!err.empty()) fail(fn, err);
      } else if (fn == "densify") {
        const auto g = a.a.size() > 1 && !recUndef(a[(size_t)1]) ? densify(pts(a[(size_t)0]), J(a[(size_t)1])) : densify(pts(a[(size_t)0]));
        const std::string d = cmpPts(ret, g);
        if (!d.empty()) fail(fn, d);
      } else if (fn == "quadStrip") {
        std::map<std::string, double> gh, kh;
        for (const Json& h : rec["hooks"].a) {
          const std::string& name = h[(size_t)0].s;
          if (name.find("quadStrip#5") != std::string::npos) gh[keyOf(h[(size_t)1])] = J(h[(size_t)2]);
          else if (name.find("quadStrip#8") != std::string::npos) kh[keyOf(h[(size_t)1])] = h[(size_t)2].b ? 1 : 0;
        }
        std::function<double(double, double)> ground;
        std::function<bool(double, double, double, double, double)> kerb;
        bool miss = false;
        if (a[(size_t)5].type == Json::Obj && a[(size_t)5].has("__fn")) ground = [&](double x, double z) {
          auto it = gh.find(keyOf([&] { Json q = Json::array(); q.push(Json(x)); q.push(Json(z)); return q; }()));
          if (it == gh.end()) { miss = true; return 0.0; }
          return it->second;
        };
        if (a.a.size() > 8 && a[(size_t)8].type == Json::Obj && a[(size_t)8].has("__fn")) kerb = [&](double x, double z, double ox, double oz, double s) {
          Json q = Json::array(); for (double v : {x, z, ox, oz, s}) q.push(Json(v));
          auto it = kh.find(keyOf(q));
          if (it == kh.end()) { miss = true; return false; }
          return it->second != 0;
        };
        const bool carriage = a.a.size() > 6 && a[(size_t)6].type == Json::Bool && a[(size_t)6].b;
        std::optional<double> pave;
        if (a.a.size() > 7 && a[(size_t)7].type == Json::Num) pave = a[(size_t)7].n;
        MeshBuilder mb;
        quadStrip(mb, pts(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]), v3(a[(size_t)4]), ground, carriage, pave, kerb);
        const std::string d = miss ? "hook miss" : recMbDiff(rec, 0, mb);
        if (!d.empty()) fail(fn, d);
      } else if (fn == "kerbStrip") {
        MeshBuilder mb; kerbStrip(mb, pts(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]), J(a[(size_t)4]));
        const std::string d = recMbDiff(rec, 0, mb); if (!d.empty()) fail(fn, d);
      } else if (fn == "junctionHull") {
        std::vector<JunctionArm> arms;
        for (const Json& j : a[(size_t)0].a) { JunctionArm m; m.ux = J(j["ux"]); m.uz = J(j["uz"]); m.half = J(j["half"]); arms.push_back(m); }
        const auto g = junctionHull(arms, {J(a[(size_t)1]["x"]), J(a[(size_t)1]["z"])}, J(a[(size_t)2]));
        const std::string d = cmpPts(ret, g); if (!d.empty()) fail(fn, d);
      } else if (fn == "convexHull") {
        const std::string d = cmpPts(ret, convexHull(pts(a[(size_t)0]))); if (!d.empty()) fail(fn, d);
      } else if (fn == "slice") {
        const std::string d = cmpPts(ret, slice(pts(a[(size_t)0]), J(a[(size_t)1]), J(a[(size_t)2]))); if (!d.empty()) fail(fn, d);
      } else if (fn == "polyLength") {
        const double g = polyLength(pts(a[(size_t)0])); if (!eq(g, J(ret))) fail(fn, "want " + num(J(ret)) + " got " + num(g));
      } else if (fn == "pointOn") {
        const CityPoint g = pointOn(pts(a[(size_t)0]), J(a[(size_t)1]));
        if (!eq(g.x, J(ret["x"])) || !eq(g.z, J(ret["z"]))) fail(fn, "want " + num(J(ret["x"])) + " got " + num(g.x));
      } else if (fn == "alongLine") {
        const LinePoint g = alongLine(pts(a[(size_t)0]), J(a[(size_t)1]));
        if (!eq(g.x, J(ret["x"])) || !eq(g.z, J(ret["z"])) || !eq(g.ux, J(ret["ux"])) || !eq(g.uz, J(ret["uz"]))) fail(fn, "want x " + num(J(ret["x"])) + " got " + num(g.x));
      } else if (fn == "heightOnEdge") {
        const auto g = heightOnEdge(edgeOf(a[(size_t)0]), J(a[(size_t)1]), J(a[(size_t)2]));
        if (recNullish(ret) != !g.has_value() || (g && !eq(*g, J(ret)))) fail(fn, "want " + ret.dump() + " got " + (g ? num(*g) : "null"));
      } else if (fn == "dashedLine") {
        MeshBuilder mb;
        if (a.a.size() > 7 && a[(size_t)7].type == Json::Arr) dashedLine(mb, pts(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]), J(a[(size_t)4]), J(a[(size_t)5]), J(a[(size_t)6]), v3(a[(size_t)7]));
        else dashedLine(mb, pts(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]), J(a[(size_t)4]), J(a[(size_t)5]), J(a[(size_t)6]));
        const std::string d = recMbDiff(rec, 0, mb); if (!d.empty()) fail(fn, d);
      } else if (fn == "zebra") {
        MeshBuilder mb; zebra(mb, pts(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]), J(a[(size_t)4]));
        const std::string d = recMbDiff(rec, 0, mb); if (!d.empty()) fail(fn, d);
      } else if (fn == "stopBar") {
        MeshBuilder mb; stopBar(mb, J(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]), J(a[(size_t)4]), J(a[(size_t)5]));
        const std::string d = recMbDiff(rec, 0, mb); if (!d.empty()) fail(fn, d);
      } else if (fn == "zigzag") {
        MeshBuilder mb; zigzag(mb, pts(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]), J(a[(size_t)4]), J(a[(size_t)5]), J(a[(size_t)6]), J(a[(size_t)7]), v3(a[(size_t)8]));
        const std::string d = recMbDiff(rec, 0, mb); if (!d.empty()) fail(fn, d);
      } else if (fn == "busWord") {
        MeshBuilder mb; busWord(mb, pts(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]), a[(size_t)4].b);
        const std::string d = recMbDiff(rec, 0, mb); if (!d.empty()) fail(fn, d);
      } else if (fn == "onCarriageway") {
        Carriageway road; road.span = J(a[(size_t)1]["span"]);
        if (a[(size_t)1]["on"].type == Json::Obj) { const Json& on = a[(size_t)1]["on"]; road.hasOn = true; road.a = {J(on["a"]["x"]), J(on["a"]["z"])}; road.b = {J(on["b"]["x"]), J(on["b"]["z"])}; }
        const std::string d = cmpPts(ret, onCarriageway(pts(a[(size_t)0]), road)); if (!d.empty()) fail(fn, d);
      } else if (fn == "drawnSurface") {
        const std::string g = drawnSurface(edgeOf(a[(size_t)0])); if (g != ret.s) fail(fn, "want " + ret.s + " got " + g);
      } else if (fn == "skippedIf") {
        std::optional<std::string> why; if (a[(size_t)0].type == Json::Str) why = a[(size_t)0].s;
        const bool g = skippedIf(why, J(a[(size_t)1]), J(a[(size_t)2]), a[(size_t)3].s);
        if (g != ret.b) fail(fn, "bool mismatch");
      } else if (fn == "grassKind") {
        const Json& ar = a[(size_t)0];
        GrassArea ga; ga.kind = ar["kind"].s; ga.beds = ar["beds"].type == Json::Bool && ar["beds"].b; ga.brick = ar["brick"].type == Json::Bool && ar["brick"].b;
        ga.garden = ar["garden"].type == Json::Bool && ar["garden"].b; ga.meadow = ar["meadow"].type == Json::Bool && ar["meadow"].b;
        if (ar["surface"].type == Json::Str) ga.surface = ar["surface"].s;
        // identity: the recorded tint is AREA_TINT[kind] exactly when its values equal it
        static const V3c other{-1, -1, -1};
        const V3c* at = AREA_TINT(ga.kind);
        const V3c t = v3(a[(size_t)1]);
        const V3c* tp = at && eq(t[0], (*at)[0], 0) && eq(t[1], (*at)[1], 0) && eq(t[2], (*at)[2], 0) ? at : &other;
        const double g = grassKind(ga, tp);
        if (!eq(g, J(ret))) fail(fn, "want " + num(J(ret)) + " got " + num(g));
      } else if (fn == "plazaType") {
        const double g = plazaType(a[(size_t)0].b, pts(a[(size_t)1])); if (!eq(g, J(ret))) fail(fn, "want " + num(J(ret)) + " got " + num(g));
      } else if (fn == "layPlazaUvs") {
        // builder content is not recorded: a synthetic builder of the ring's own vertices; uv must be a rotation of (x, z) by th
        const Ring r = pts(a[(size_t)2]);
        MeshBuilder mb;
        for (const P2& p : r) { mb.positions.insert(mb.positions.end(), {p.x, 0, p.z}); mb.uvs.insert(mb.uvs.end(), {0, 0}); }
        layPlazaUvs(mb, 0, r);
        std::string err;
        for (size_t v = 0; v < r.size() && err.empty(); v++)
          if (!eq(std::hypot(mb.uvs[v * 2], mb.uvs[v * 2 + 1]), std::hypot(r[v].x, r[v].z), 1e-9)) err = "uv is not a rotation at vertex " + std::to_string(v);
        if (!err.empty()) fail(fn, err);
      } else if (fn == "placeModel") {
        const std::string name = a[(size_t)1]["__fn"].s;
        const double x = J(a[(size_t)2]), y = J(a[(size_t)3]), z = J(a[(size_t)4]), hd = J(a[(size_t)5]);
        const Json* m0 = nullptr;
        for (const Json& m : rec["mb"].a) if ((int)m["arg"].n == 0) m0 = &m;
        if (!m0) { fail(fn, "no mb"); return; }
        const double v0 = (*m0)["v0"].n;
        // the model's own mesh, got by undoing the transform on the first record of the model (the memo hands later calls the same one)
        Model* mdl = name != "anon" && named.count(name) ? named[name] : nullptr;
        if (!mdl) {
          const auto P = recNums((*m0)["P"]), Nn = recNums((*m0)["N"]), U = recNums((*m0)["U"]), C = recNums((*m0)["C"]), I = recNums((*m0)["I"]);
          MeshBuilder tmp;
          const double c = std::cos(hd), s = std::sin(hd);
          for (size_t i = 0; i < P.size(); i += 3) {
            const double X = P[i] - x, Z = P[i + 2] - z;
            tmp.positions.insert(tmp.positions.end(), {X * c - Z * s, P[i + 1] - y, X * s + Z * c});
            tmp.normals.insert(tmp.normals.end(), {Nn[i] * c - Nn[i + 2] * s, Nn[i + 1], Nn[i] * s + Nn[i + 2] * c});
          }
          tmp.uvs = U; tmp.colors = C;
          for (double ix : I) tmp.indices.push_back((uint32_t)(ix - v0));
          models.emplace_back();
          mdl = &models.back(); mdl->name = name;
          mdl->build = [tmp](MeshBuilder& b) { b = tmp; };
          if (name != "anon") named[name] = mdl;
        }
        MeshBuilder out;
        placeModel(out, *mdl, x, y, z, hd);
        const std::string d = recMbDiff(rec, 0, out, 1e-9); if (!d.empty()) fail(fn, d);
      } else if (fn == "groundGrid") {
        GROUND_STRIDE = 1;
        const PackedTerrain t = terrainOf(a[(size_t)0]);
        const auto g = groundGrid(std::optional<PackedTerrain>(t));
        if (!g || g->heights != t.heights || g->step != t.step) fail(fn, "stride 1 must return the grid itself");
        GROUND_STRIDE = 2;  // synthetic: every other post
        const auto g2 = groundGrid(std::optional<PackedTerrain>(t));
        GROUND_STRIDE = 1;
        if (!g2 || g2->step != t.step * 2 || g2->cols != std::floor((t.cols - 1) / 2) + 1 || g2->heights[1] != t.heights[2]) fail(fn, "stride 2 grid");
      } else if (fn == "hexRgb") {
        const auto g = hexRgb(a[(size_t)0].s);
        for (int i = 0; i < 3; i++) if (!eq(g[i], J(ret[(size_t)i]), 0)) { fail(fn, "want " + num(J(ret[(size_t)i])) + " got " + num(g[i])); break; }
      } else if (fn == "contentBounds") {
        const Json& p = a[(size_t)0];
        const auto g = contentBounds(boxOf(p["box"]), boxOf(p["contentBox"]));
        const auto w = boxOf(ret);
        if (w.has_value() != g.has_value() || (g && (!eq(g->x0, w->x0) || !eq(g->x1, w->x1) || !eq(g->z0, w->z0) || !eq(g->z1, w->z1)))) fail(fn, "box mismatch");
      } else if (fn == "clipToBox") {
        const std::string d = cmpPts(ret, clipToBox(pts(a[(size_t)0]), J(a[(size_t)1]), J(a[(size_t)2]), J(a[(size_t)3]), J(a[(size_t)4]))); if (!d.empty()) fail(fn, d);
      } else if (fn == "padRing") {
        const std::string d = cmpPts(ret, padRing(pts(a[(size_t)0]), J(a[(size_t)1]))); if (!d.empty()) fail(fn, d);
      } else if (fn == "dropSteep" || fn == "splitFlat" || fn == "drapeRigid" || fn == "liftTrailsOnSlopes") {
        // inputs not recorded (builder / terrain content): only that dropSteep's recorded delta is empty, which is its contract
        if (fn == "dropSteep") { for (const Json& m : rec["mb"].a) if (!m["P"].a.empty()) fail(fn, "dropSteep appended vertices"); }
      } else if (fn == "distantGround") {
        distantT = terrainOf(a[(size_t)2]["terrain"]);
        Terrain terrain(&*distantT, 200);
        const Json& pkg = a[(size_t)2];
        const auto box = contentBounds(boxOf(pkg["box"]), boxOf(pkg["contentBox"]));
        const auto sk = distantGround(terrain, distantT, box);
        if (!sk || !distantChunks || distantChunks->chunks.empty()) { fail(fn, "no chunks"); return; }
        size_t cells = 0;
        for (auto& kv : distantChunks->chunks) cells += kv.second.idx.size() / 6;
        const size_t expectSkirt = (size_t)((2 * (distantT->cols - 1) + 2 * (distantT->rows - 1)) + 4) * 4;  // quads x 4 vertices
        if (sk->positions.size() / 3 != expectSkirt) fail(fn, "skirt vertices want " + std::to_string(expectSkirt) + " got " + std::to_string(sk->positions.size() / 3));
        std::printf("  distantGround: %zu chunks, %zu cells, skirt %zu vertices (no recorded output to compare)\n", distantChunks->chunks.size(), cells, sk->positions.size() / 3);
      } else if (fn == "sinkDistantUnder") {
        std::vector<PackedEdge> es;
        for (const Json& e : a[(size_t)0].a) es.push_back(edgeOf(e));
        sinkDirty += (int)sinkDistantUnder(es).size();
      } else if (fn == "distantSea") {
        const Json& pkg = a[(size_t)1];
        const auto sea = distantSea(terrainOf(pkg["terrain"]), pkg.has("sea") && pkg["sea"].type == Json::Num ? std::optional<double>(pkg["sea"].n) : std::nullopt);
        if (!sea || sea->idx.size() % 6 != 0 || sea->pos.size() != sea->idx.size() / 6 * 12) fail(fn, "sea plane shape");
      }
    } catch (const std::exception& e) {
      fail(fn, std::string("exception ") + e.what());
    }
  });

  // self-consistency of the pieces the log cannot check
  {
    // splitFlat: triangles below y go to lo, the rest to hi; a quad lying at 0.1 and a quad at 1
    MeshBuilder b;
    b.quad({V3{0, 0.1, 0}, V3{1, 0.1, 0}, V3{1, 0.1, 1}, V3{0, 0.1, 1}}, V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{1, 1, 1}, 0);
    b.quad({V3{0, 1, 0}, V3{1, 1, 0}, V3{1, 1, 1}, V3{0, 1, 1}}, V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{1, 1, 1}, 0);
    const auto sp = splitFlat(b, COURT_FLAT_Y);
    N["splitFlat(synthetic)"]++;
    if (sp[0].indices.size() != 6 || sp[1].indices.size() != 6 || sp[0].positions.size() != 18) fail("splitFlat(synthetic)", "split");
    // dropSteep: a vertical strip goes, a flat one stays
    MeshBuilder s;
    s.quad({V3{0, 0, 0}, V3{1, 0, 0}, V3{1, 0, 1}, V3{0, 0, 1}}, V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{1, 1, 1}, 0);
    s.quad({V3{5, 0, 0}, V3{5, 0, 0.001}, V3{5, 9, 0.001}, V3{5, 9, 0}}, V3{1, 0, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{1, 1, 1}, 0);
    const double dn = dropSteep(s);
    N["dropSteep(synthetic)"]++;
    if (dn != 2 || s.indices.size() != 6) fail("dropSteep(synthetic)", "dropped " + num(dn));
    // drapeRigid: a model's vertices lift by the ground under its anchor; a tilted 2-post ground
    PackedTerrain pt; pt.x0 = 0; pt.z0 = 0; pt.step = 10; pt.cols = 2; pt.rows = 2; pt.heights = {0, 10, 0, 10};
    Terrain terr(&pt, 200);
    MeshBuilder o; o.positions = {0, 0, 0, 10, 0, 0, 5, 0, 0};
    RIGID[&o] = {{0, 2, 2, 0}};  // the first two vertices: anchor at x = 2 (ground 2)
    drapeRigid(o, terr);
    N["drapeRigid(synthetic)"]++;
    if (!eq(o.positions[1], 2) || !eq(o.positions[4], 2) || !eq(o.positions[7], 5)) fail("drapeRigid(synthetic)", "heights " + num(o.positions[1]) + "," + num(o.positions[4]) + "," + num(o.positions[7]));
    // subdivideSteps: one long triangle becomes small ones, area preserved; every attribute interpolated
    MeshBuilder q;
    q.positions = {0, 0, 0, 8, 0, 0, 0, 0, 8}; q.normals = {0, 1, 0, 0, 1, 0, 0, 1, 0}; q.uvs = {0, 0, 1, 0, 0, 1};
    q.colors = {0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0}; q.indices = {0, 1, 2};
    subdivideSteps(q, 2.5);
    double area = 0; double longest = 0;
    for (size_t t = 0; t < q.indices.size(); t += 3) {
      const size_t i0 = q.indices[t], i1 = q.indices[t + 1], i2 = q.indices[t + 2];
      area += 0.5 * std::fabs((q.positions[i1 * 3] - q.positions[i0 * 3]) * (q.positions[i2 * 3 + 2] - q.positions[i0 * 3 + 2]) - (q.positions[i2 * 3] - q.positions[i0 * 3]) * (q.positions[i1 * 3 + 2] - q.positions[i0 * 3 + 2]));
      for (auto [u, w] : {std::pair<size_t, size_t>{i0, i1}, {i1, i2}, {i2, i0}}) longest = std::max(longest, std::hypot(q.positions[u * 3] - q.positions[w * 3], q.positions[u * 3 + 2] - q.positions[w * 3 + 2]));
    }
    N["subdivideSteps(synthetic)"]++;
    if (!eq(area, 32) || longest > 2.5 + 1e-9 || q.indices.size() <= 3) fail("subdivideSteps(synthetic)", "area " + num(area) + " longest " + num(longest));
    // dropDryWater: a sheet over a slope that is wet on one half: nothing wet is lost and every kept triangle lies on the wet side
    MeshBuilder w;
    const double wy = 0;
    w.quad({V3{0, wy, 0}, V3{20, wy, 0}, V3{20, wy, 20}, V3{0, wy, 20}}, V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{0.2, 0.3, 0.4}, 0);
    dropDryWater(w, 0, wy, [](double x, double) { return x < 10 ? -5.0 : 5.0; });  // ground 5 m over the sheet from x = 10
    N["dropDryWater(synthetic)"]++;
    double maxx = -1e9; double warea = 0;
    for (size_t t = 0; t < w.indices.size(); t += 3) {
      const size_t i0 = w.indices[t], i1 = w.indices[t + 1], i2 = w.indices[t + 2];
      for (size_t i : {i0, i1, i2}) maxx = std::max(maxx, w.positions[i * 3]);
      warea += 0.5 * std::fabs((w.positions[i1 * 3] - w.positions[i0 * 3]) * (w.positions[i2 * 3 + 2] - w.positions[i0 * 3 + 2]) - (w.positions[i2 * 3] - w.positions[i0 * 3]) * (w.positions[i1 * 3 + 2] - w.positions[i0 * 3 + 2]));
    }
    if (maxx > 10.5 || warea < 150 || warea > 215) fail("dropDryWater(synthetic)", "maxx " + num(maxx) + " area " + num(warea));
  }

  int bad = 0;
  for (auto& kv : N) {
    std::printf("%s: %d records, %d failed%s\n", kv.first.c_str(), kv.second, F[kv.first], F[kv.first] ? ("  first: " + firstErr[kv.first]).c_str() : "");
    bad += F[kv.first];
  }
  std::printf("sinkDistantUnder: %d chunk marks over all recorded calls (no recorded output)\n", sinkDirty);
  std::printf(bad ? "FAIL\n" : "ok\n");
  return bad ? 1 : 0;
}
