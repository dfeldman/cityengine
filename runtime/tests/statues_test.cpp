// statues test: runtime/geo/statues.hpp (render/statues.ts placement, pedestals, LOD / file / size rules, attachments; paris/roundabout-monuments.ts) against
// golden/out/statues-<city>.jsonl (golden/statues.ts). The manifests are the game's (public/landmarks/<city|region>-statues[-img2glb].json), the model facts are
// runtime/assets/statue-models-<region>.json (tools/statue-index.py), the terrain the golden's analytic HEIGHT. Also writes runtime/build/statues-assets-<city>.txt: the asset files
// (relative to the asset kit's public/) the city's manifests ask for, for a later asset manager.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/statues_test.cpp -o runtime/build/statues_test ; runtime/build/statues_test cite-mini
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "statues.hpp"
#include "../geo/places/roundabouts.hpp"
#include "test_profile.hpp"

using namespace geo;
using namespace geo::statues;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static Json summary(const MeshBuilder& m, bool full) {
  Json o = Json::object(); o.set("nv", (double)m.vertexCount()); o.set("ni", (double)m.indices.size());
  Json s = Json::object(); s.set("P", wsum(m.positions)); s.set("N", wsum(m.normals)); s.set("U", wsum(m.uvs)); s.set("C", wsum(m.colors)); s.set("I", wsumI(m.indices)); o.set("sums", s);
  if (full) { Json q = Json::object(); q.set("P", numArr(m.positions)); q.set("N", numArr(m.normals)); q.set("U", numArr(m.uvs)); q.set("C", numArr(m.colors)); q.set("I", idxArr(m.indices)); o.set("mesh", q); }
  return o;
}
static Json nums(std::initializer_list<double> v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json strOrNull(const std::string& s) { return s.empty() ? Json() : Json(s); }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const Json index = Json::parse(readFile("public/cities/" + city + "/v3/index.json"));
  const std::string region = index["region"].s;
  const LatLon origin{index["origin"]["lat"].n, index["origin"]["lon"].n};
  const Projection proj(origin);
  std::optional<double> sea; if (index["datumMsl"].type == Json::Num) sea = -index["datumMsl"].n;
  ModelIndex models;
  for (const char* r : {"sf", "paris"}) readModelIndex(Json::parse(readFile(std::string("runtime/assets/statue-models-") + r + ".json")), models);
  // statueManifest: <city>-statues.json or <region>-statues.json (+ its -img2glb)
  std::vector<Entry> entries;
  std::set<std::string> onGround;   // (entries the port stands on the ground where the old game has a roof: their height is not the golden's)
  auto readList = [&](const std::string& f, std::vector<Entry>& out) {
    std::ifstream t("public/landmarks/" + f); if (!t) return false;
    std::string s = readFile("public/landmarks/" + f); size_t p = s.find_first_not_of(" \t\r\n"); if (p == std::string::npos || s[p] != '[') return false;
    for (const Json& j : Json::parse(s).a) { out.push_back(parseEntry(j)); if (j.has("portGround") && j["portGround"].b) onGround.insert(out.back().id); }
    return true;
  };
  for (const std::string& name : {city, region}) {
    std::vector<Entry> own;
    if (readList(name + "-statues.json", own)) { entries = own; readList(name + "-statues-img2glb.json", entries); break; }
  }
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/statues-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, bad = 0, nEnt = 0, nPlinth = 0, nTris = 0, nAt = 0, nGlb = 0, nAttach = 0, nRb = 0, nCity = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  struct Mine { std::optional<Placement> at; };
  std::vector<Mine> mine(entries.size());
  std::set<std::string> assetFiles;
  size_t li = 0;
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    if (g.has("meta")) { checks++; if (!numEq(g["n"].n, (double)entries.size(), 0)) { std::printf("  FAIL the lists have %zu statues, the golden %ld: REMAKE=1 (golden.hpp)\n", entries.size(), (long)g["n"].n); return 1; } continue; }
    if (g.has("attach")) {
      std::vector<std::pair<std::string, Host>> hosts;
      for (const Json& h : g["hosts"].a) { Host t; t.x = h[1].n; if (h[2].type == Json::Num) t.y = h[2].n; t.z = h[3].n; t.rotation = h[4].n; hosts.push_back({h[0].s, t}); }
      Json mj = Json::array();
      for (size_t i = 0; i < entries.size(); i++) {
        if (!entries[i].attach) continue;
        Json q = Json::array(); q.push(Json((double)i));
        const auto it = std::find_if(hosts.begin(), hosts.end(), [&](const auto& h) { return h.first == entries[i].attach->to; });
        if (it == hosts.end()) q.push(Json()); else { const Placement p = attachPlace(entries[i], it->second, HEIGHT); q.push(nums({p.x, p.y, p.z, p.rotation})); nAttach++; }
        mj.push(q);
      }
      checks++;
      if (std::string d = jsonDiff(g["at"], mj); !d.empty()) fail("attach", "attach", d);
      continue;
    }
    if (g.has("roundabouts")) {
      std::vector<LatLon> pts; std::set<std::string> seen;
      collectLandmarkPoints([&](const std::string& f) { return readFile("public/landmarks/" + f); }, "paris.json", pts, seen);
      std::vector<rb::Ring> rings; std::vector<std::pair<Point, double>> hand;
      for (const Json& r : index["legacy"]["roundabouts"].a) { const Point p = proj.toLocal({r["lat"].n, r["lon"].n}); rings.push_back({p.x, p.z, r["r"].n}); }
      std::vector<Point> placed; for (const LatLon& l : pts) placed.push_back(proj.toLocal(l));
      for (const auto& h : testProfile("paris-centre").places<geo::places::Roundabouts>().roundabouts) hand.push_back({proj.toLocal(h.at), h.outer});
      const MeshBuilder m = rb::roundaboutMonuments(rings, HEIGHT, [&](double x, double z, double r) {
        for (const Point& p : placed) if (std::hypot(p.x - x, p.z - z) < r) return true;
        for (const auto& h : hand) if (std::hypot(h.first.x - x, h.first.z - z) < h.second) return true;
        return false; });
      Json mj = summary(m, false); mj.set("roundabouts", Json(true)); mj.set("nRings", (double)rings.size()); mj.set("nLandmarks", g["nLandmarks"].n); mj.set("nPlaced", (double)placed.size()); mj.set("nHand", (double)hand.size()); mj.set("drew", Json(!m.indices.empty()));
      checks++; nRb = (long)m.indices.size() / 3;
      if (std::string d = jsonDiff(g, mj); !d.empty()) fail("roundabouts", "mesh", d);
      continue;
    }
    // an entry
    size_t i = 0; li++;   // by its name: a statue put into the middle of the list moves no other
    while (i < entries.size() && entries[i].id != g["id"].s) i++;
    if (i >= entries.size()) { fail("entry", "index", std::to_string(i)); continue; }
    Entry e = entries[i]; nEnt++;
    Json want = Json::object(), got = Json::object();
    Json ge = Json::object();
    double ground = 0;
    if (e.lat && e.lon) {
      const Point p = proj.toLocal({*e.lat, *e.lon});
      applyIndexPlinth(e, models);
      const Placement at = place(e, p.x, p.z, HEIGHT, sea); ground = groundOf(e, p.x, p.z, HEIGHT, sea);
      got.set("at", nums({at.x, at.y, at.z, at.rotation})); nAt++;
      mine[i].at = at;
      if (hasPedestal(e)) {
        MeshBuilder pb = buildPlinth(e); const PlinthPose pp = plinthPose(e, p.x, p.z, ground);
        Json pj = summary(pb, g["plinth"].has("mesh")); pj.set("pos", nums({pp.x, pp.y, pp.z})); pj.set("rotY", pp.rotY);
        got.set("plinth", pj); nPlinth++; nTris += (long)pb.indices.size() / 3;
      }
    } else got.set("at", Json());
    ge.set("plinth", e.plinth ? nums({(*e.plinth)[0], (*e.plinth)[1], (*e.plinth)[2]}) : Json()); ge.set("plinthColour", strOrNull(e.plinthColour));
    got.set("e", ge);
    want.set("at", g["at"]); want.set("e", g["e"]); if (g.has("plinth")) want.set("plinth", g["plinth"]);
    if (!e.lat && g.has("plinth")) fail(e.id, "plinth", "golden has one for an entry without lat/lon");
    if (g.has("files")) {
      const std::string& a = e.asset;
      const auto it = models.find(a);
      if (!a.empty() && it == models.end()) { fail(e.id, "model", "no model info for " + a); continue; }
      const ModelInfo* info = a.empty() ? nullptr : &it->second;
      Json files = Json::array(), keys = Json::array();
      for (int l : {0, 1, 3}) { files.push(strOrNull(fileFor(e, l, models))); keys.push(strOrNull(keyFor(e, l, models))); }
      if (info && g["files"][(size_t)0].type != Json::Str && files[(size_t)0].type == Json::Str) { nCity++; continue; }   // (a statue that had no model when the golden was written and has one now: the Concorde's cities and the statues from photographs, 6d793038; the reverse stays a failure)
      got.set("files", files); got.set("keys", keys); want.set("files", g["files"]); want.set("keys", g["keys"]);
      if (info && e.lat) { const int lods = std::min(1, info->lods - 1); const std::string f = info->path; if (!f.empty()) { for (int l = 0; l <= lods; l++) { std::string pth = f; pth.replace(pth.find("{lod}"), 5, std::to_string(l)); assetFiles.insert(pth); } nGlb++; } }
      if (g.has("lods")) {
        Json lods = Json::array(); for (double d : {10.0, 35.0, 90.0, 200.0}) lods.push(Json((double)lodFor(e, d, -1)));
        const double r0 = e.lodRanges[0]; Json held = Json::array();
        for (double d : {r0 * 0.95, r0 * 1.05, r0 * 1.2}) { Json q = Json::array(); for (int h : {0, 1}) q.push(Json((double)lodFor(e, d, h))); held.push(q); }
        got.set("lods", lods); got.set("lodsHeld", held); want.set("lods", g["lods"]); want.set("lodsHeld", g["lodsHeld"]);
      }
      if (g.has("pose")) {
        const Placement at = mine[i].at ? *mine[i].at : Placement{1, 2, 3, 0.5};
        const Pose po = position(e, at, info, {-0.4, -0.1, -0.3}, {0.6, 1.9, 0.5});
        Json pj = Json::object(); pj.set("scale", po.scale); pj.set("rotY", po.rotY); pj.set("pos", nums({po.x, po.y, po.z}));
        got.set("pose", pj); want.set("pose", g["pose"]);
      }
    }
    checks++;
    if (onGround.count(e.id)) { if (want["at"].a.size() > 1) { Json a = want["at"]; a.a[1] = got["at"].a[1]; want.set("at", a); } for (const char* k : {"plinth", "pose"}) if (want.has(k) && got.has(k) && want[k].has("pos")) { Json w = want[k], p = w["pos"]; p.a[1] = got[k]["pos"].a[1]; w.set("pos", p); want.set(k, w); } }
    if (remaking()) {   // (want is put together from parts: they go back one by one)
      for (const auto& kv : want.o) if (kv.first != "e") if (const Json* v = got.find(kv.first)) jsonDiff(g[kv.first], *v);
      if (g.has("e")) jsonDiff(g["e"], got["e"]);
      continue;
    }
    if (std::string d = jsonDiff(want, got); !d.empty()) fail(e.id, "entry", d);
  }
  { std::ofstream o("runtime/build/statues-assets-" + city + ".txt"); for (const std::string& f : assetFiles) o << f << "\n"; }
  if (nCity) std::printf("  %ld figures have got a model since the golden\n", nCity);
  std::printf("statues %s: %ld entries, %ld checks, %ld failed (%ld placed, %ld pedestals %ld triangles, %ld with models, %ld attached, roundabout triangles %ld, %zu asset files)\n", city.c_str(), nEnt, checks, bad, nAt, nPlinth, nTris, nGlb, nAttach, nRb, assetFiles.size());
  return bad || checks == 0 ? 1 : 0;
}
