// street_entertainers test: runtime/geo/street_entertainers.hpp (render/street-entertainers.ts + entertainer-spots.ts) against golden/out/street-entertainers-*.jsonl (golden/street-entertainers.ts).
//   spots <city>: every tile's acts (hotspots + generic squares; x, y, z, yaw, act, at at 1e-9) and the WHY counters; props: propMeshes()/frameMesh() vertex counts and position-weighted sums;
//   layout: update()'s per-act draw (every body and prop push: the float matrix, offset, speed, colours) for synthetic spots at four clocks.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/street_entertainers_test.cpp -o runtime/build/street_entertainers_test   (repo root)
//   runtime/build/street_entertainers_test spots cite-mini | props | layout
#include <cstdio>
#include <cstring>
#include <sstream>
#include <fstream>
#include "compare.hpp"
#include "street_entertainers.hpp"
#include "profile/profile.hpp"
#include "street_entertainers_clips.hpp"

using namespace geo;
namespace se = geo::street_entertainers;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }

static int spotsTest(const std::string& city) {
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  TileMap tiles;
  for (const Json& t : index["tiles"].a) {
    const std::string f = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(f)) continue;
    tiles[tileKeyStr(t["tx"].n, t["ty"].n)] = adaptTile(Json::parse(readFile(f)), idx);
  }
  const std::string region = index["region"].type == Json::Str ? index["region"].s : "paris";
  const Projection proj({index["origin"]["lat"].n, index["origin"]["lon"].n});
  const ProfilePtr home = profile::load(".", region == "san-francisco" ? "san-francisco" : "paris-centre");
  const se::Weights acts = home->people.acts;
  const std::vector<se::Hot> hot = se::hotsFor(home->places<places::Entertainers>(), proj);
  std::ifstream gf(std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/golden/out/street-entertainers-spots-" + city + ".jsonl");
  if (!gf) { std::printf("FAIL no golden\n"); return 1; }
  std::map<std::string, Json> want; Json why; std::string line;
  while (std::getline(gf, line)) { if (line.empty()) continue; Json g = Json::parse(line); if (g.has("why")) why = g; else want[g["tile"].s] = g; }
  long checks = 0, bad = 0, nspots = 0, tilesN = 0;
  auto fail = [&](const std::string& k, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s: %s\n", k.c_str(), d.c_str()); };
  se::WHY().clear();
  std::vector<std::string> keys; for (auto& kv : tiles) keys.push_back(kv.first);
  std::sort(keys.begin(), keys.end());
  for (const std::string& k : keys) {
    Near near;
    if (!nearOf(tiles, k, near, [&](const std::string& kk) { return tiles.count(kk) > 0; })) continue;
    const auto [txd, tzd] = keyTile(k);
    const se::Rect rect = {txd * 200, tzd * 200, (txd + 1) * 200, (tzd + 1) * 200};
    const se::Around ar = se::aroundOf(tiles, near);
    const std::vector<se::Spot> spots = se::layerBuild(near, ar, rect, hot, acts, HEIGHT);
    tilesN++; nspots += (long)spots.size();
    Json sj = Json::array();
    for (const se::Spot& s : spots) {
      Json o = Json::object(); o.set("x", s.x); o.set("y", s.y); o.set("z", s.z); o.set("yaw", s.yaw); o.set("act", std::string(se::actName(s.act)));
      o.set("at", s.hasAt ? Json(s.at) : Json());
      sj.push(o);
    }
    checks++;
    auto it = want.find(k);
    if (it == want.end()) { if (!spots.empty()) fail(k, "spots where the golden has none"); continue; }
    if (std::string d = jsonDiff(it->second["spots"], sj); !d.empty()) fail(k, d);
    want.erase(it);
  }
  for (auto& kv : want) fail(kv.first, "golden tile not produced");
  Json wj = Json::object(); for (auto& kv : se::WHY()) wj.set(kv.first, (double)kv.second);
  checks++;
  if (std::string d = jsonDiff(why["why"], wj); !d.empty()) fail("why", d);
  std::printf("street_entertainers spots %s: %ld tiles, %ld spots, %ld checks, %ld failed\n", city.c_str(), tilesN, nspots, checks, bad);
  return bad || nspots == 0 ? 1 : 0;
}

static int propsTest() {
  std::ifstream f("runtime/golden/out/street-entertainers-props.jsonl");
  if (!f) { std::printf("FAIL no golden\n"); return 1; }
  const se::Props P = se::propMeshes();
  std::string line; long checks = 0, bad = 0, rows = 0; int fr = 0;
  const double saddles[3][2] = {{0.55, 0.03}, {0.62, -0.05}, {0.7, 0.12}};
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    rows++;
    MeshBuilder fm; const MeshBuilder* o = nullptr;
    if (g["name"].s == "frame") { fm = se::frameMesh(saddles[fr][0], saddles[fr][1]); o = &fm; fr++; }
    else { int k = 0; while (k < se::NPROPS && g["name"].s != se::propName(k)) k++; if (k == se::NPROPS) { bad++; continue; } o = &P.m[k]; }
    auto chk = [&](const char* w, double want, double got) { checks++; if (!numEq(want, got, 1e-9)) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: want %.12g got %.12g\n", g["name"].s.c_str(), w, want, got); } };
    chk("nv", g["nv"].n, (double)o->vertexCount()); chk("ni", g["ni"].n, (double)o->indices.size());
    chk("P", g["sums"]["P"].n, wsum(o->positions)); chk("N", g["sums"]["N"].n, wsum(o->normals)); chk("U", g["sums"]["U"].n, wsum(o->uvs)); chk("C", g["sums"]["C"].n, wsum(o->colors)); chk("I", g["sums"]["I"].n, wsumI(o->indices));
  }
  std::printf("street_entertainers props: %ld meshes, %ld checks, %ld failed\n", rows, checks, bad);
  return bad || rows != 12 ? 1 : 0;
}

// the golden's fake stand probe (runtime/golden/street-entertainers.ts Harness.fakeTop/stands): bands of deck, wall, water and no surface on the act's floor
static double fakeTop(double y, double x, double z) {
  const double k = std::fmod(std::fmod(x * 0.31 + z * 0.17, 7) + 7, 7);
  return k < 3 ? y + 0.1 : k < 4 ? y + 1 : k < 5 ? y - 2 : NAN;
}
static int layoutTest() {
  std::ifstream f("runtime/golden/out/street-entertainers-layout.jsonl");
  if (!f) { std::printf("FAIL no golden\n"); return 1; }
  std::string line; long checks = 0, bad = 0, rows = 0, events = 0;
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    rows++;
    std::vector<se::Spot> near;
    for (const Json& s : g["spots"].a) { se::Spot sp; sp.x = s.a[0].n; sp.y = s.a[1].n; sp.z = s.a[2].n; sp.yaw = s.a[3].n; sp.act = se::actOf(s.a[4].s); near.push_back(sp); }
    se::Measure meas[se::NKINDS];
    for (const Json& m : g["meas"].a) {
      se::Kind k = m.a[0].s == "crowd" ? se::K_CROWD : (se::Kind)se::actOf(m.a[0].s);
      se::Measure& d = meas[k]; d.lift = m.a[1].n;
      for (int i = 0; i < 3; i++) { d.head[i] = m.a[2].a[i].n; d.handR[i] = m.a[3].a[i].n; d.handL[i] = m.a[4].a[i].n; d.hub[i] = m.a[5].a[i].n; d.hips[i] = m.a[6].a[i].n; }
      d.fps = m.a[7].n; d.frames = m.a[8].n;
    }
    std::vector<se::Event> out;
    long kept = 0, all = 0;
    const se::StandFn stands = [&](const se::Spot& s, int, double px, double pz) { const bool ok = se::standsOn(s.y, fakeTop(s.y, px, pz), HEIGHT(px, pz)); all++; kept += ok; return ok; };
    se::layout(near, g["t"].n, meas, [](double x, double z, double) { return HEIGHT(x, z); }, stands, out);
    if (!(kept > 0 && kept < all)) { bad++; std::printf("  FAIL row %ld: fake probe kept %ld of %ld onlookers (want some, not all)\n", rows, kept, all); }
    checks++;
    if (out.size() != g["events"].a.size()) { bad++; std::printf("  FAIL row %ld t=%g: %zu events, want %zu\n", rows, g["t"].n, out.size(), g["events"].a.size()); continue; }
    for (size_t i = 0; i < out.size(); i++) {
      const Json& w = g["events"].a[i]; const se::Event& e = out[i];
      events++; checks++;
      Json mj = Json::array(); for (float v : e.m) mj.push(Json((double)v));
      const bool isBody = e.what.rfind("body:", 0) == 0;
      std::string d;
      if (w.a[0].s != e.what) d = "kind " + w.a[0].s + " vs " + e.what;
      else if (!(d = jsonDiff(w.a[1], mj)).empty()) d = "matrix " + d;
      else if (isBody) {
        Json lj = Json::object();
        auto rgb = [](const se::Rgb& c) { Json a = Json::array(); for (double v : c) a.push(Json(v)); return a; };
        lj.set("skin", rgb(e.look.skin)); lj.set("top", rgb(e.look.top)); lj.set("bottom", rgb(e.look.bottom)); lj.set("hair", rgb(e.look.hair));
        if (!(d = jsonDiff(w.a[4], lj)).empty()) d = "look " + d;
        else if (!numEq(w.a[2].n, e.offset, 1e-9) || !numEq(w.a[3].n, e.speed, 1e-9)) d = "offset/speed";
      } else {
        Json cj = Json::array(); for (double v : e.colour) cj.push(Json(v));
        if (!(d = jsonDiff(w.a[2], cj)).empty()) d = "colour " + d;
      }
      if (!d.empty()) { bad++; if (bad <= 8) std::printf("  FAIL row %ld t=%g event %zu %s: %s\n", rows, g["t"].n, i, e.what.c_str(), d.c_str()); }
    }
  }
  std::printf("street_entertainers layout: %ld rows, %ld events, %ld checks, %ld failed\n", rows, events, checks, bad);
  return bad || rows == 0 ? 1 : 0;
}

static std::vector<double> unb64(const std::string& s) {
  static int T[256]; static bool init = false;
  if (!init) { for (int i = 0; i < 256; i++) T[i] = -1; const char* c = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; for (int i = 0; i < 64; i++) T[(unsigned char)c[i]] = i; init = true; }
  std::vector<unsigned char> b; int v = 0, bits = 0;
  for (unsigned char ch : s) { if (T[ch] < 0) continue; v = (v << 6) | T[ch]; bits += 6; if (bits >= 8) { bits -= 8; b.push_back((unsigned char)((v >> bits) & 255)); } }
  std::vector<double> d(b.size() / 8); std::memcpy(d.data(), b.data(), d.size() * 8); return d;
}
// clips: addActClips on the raw library vs the golden's five Act_* clips, by bytes
static int clipsTest() {
  std::ifstream f("runtime/golden/out/street-entertainers-clips.json");
  if (!f) { std::printf("FAIL no clips golden\n"); return 1; }
  std::stringstream ss; ss << f.rdbuf();
  const Json g = Json::parse(ss.str());
  geo::avatarkit::ClipSet set = geo::avatarkit::loadClipSet("/Users/dfeldman/avatarkit/public/mh/anim/ual.json");
  se::addActClips(set);
  long checks = 0, bad = 0;
  auto chk = [&](bool ok, const std::string& w) { checks++; if (!ok) { bad++; if (bad <= 8) std::printf("  FAIL %s\n", w.c_str()); } };
  for (auto& kv : g.o) {
    const geo::avatarkit::Clip* c = set.find(kv.first);
    chk(c != nullptr, kv.first + " present");
    if (!c || kv.second.type == Json::Null) continue;
    const std::vector<double> rot = unb64(kv.second["rot"].s), hips = unb64(kv.second["hips"].s);
    chk(c->frames == (int)kv.second["frames"].n && c->loop == kv.second["loop"].b, kv.first + " frames/loop");
    chk(rot.size() == c->rot.size() && std::memcmp(rot.data(), c->rot.data(), rot.size() * 8) == 0, kv.first + " rot");
    chk(hips.size() == c->hips.size() && std::memcmp(hips.data(), c->hips.data(), hips.size() * 8) == 0, kv.first + " hips");
  }
  std::printf("clips: %ld checks, %ld failed\n", checks, bad);
  return bad || checks < 15 ? 1 : 0;
}

// clear: the clear-ground check's verdict on hand-made scenes (the TS rays the scene's meshes: no node golden). street-entertainers.ts:861
static int clearTest() {
  long checks = 0, bad = 0;
  auto chk = [&](bool ok, const char* w) { checks++; if (!ok) { bad++; std::printf("  FAIL %s\n", w); } };
  const se::HeightFn flat = [](double, double) { return 0.4; };
  // a deck at y 1.0 for |x| < 2.5, a lock fence 1.2 m over it for 2.5 < |x| < 4.2, nothing else; the ground at 0.4 (the water level beside it)
  const se::TopFn bridge = [](double x, double, double lo, double hi) {
    double y = std::fabs(x) <= 2.5 ? 1.0 : NAN;
    if (std::fabs(x) > 2.5 && std::fabs(x) < 4.2) y = 2.2;
    return (!std::isnan(y) && y > lo && y <= hi) ? y : NAN;
  };
  const se::PrepareFn none;
  auto spot = [](double x, se::Act a) { se::Spot s; s.x = x; s.z = 7; s.y = 0.43; s.act = a; return s; };
  { se::Spot s = spot(0, se::juggler); const se::ClearResult r = se::clear(s, flat, none, bridge);   // mid-deck: the rail is 2.5 m off, reach 1.4
    chk(r.ok && std::fabs(r.floor - 1.0) < 1e-12 && std::fabs(s.y - 1.0) < 1e-12 && std::fabs(s.y0 - 0.43) < 1e-12, "juggler mid-deck stands on the deck"); }
  { se::Spot s = spot(1.5, se::painter); const se::ClearResult r = se::clear(s, flat, none, bridge);   // 1.0 m from the rail, inside the reach: blocked, y untouched
    chk(!r.ok && s.y == 0.43, "painter by the fence is dropped"); }
  { se::Spot s = spot(0, se::unicycle); const se::ClearResult r = se::clear(s, flat, none, bridge);   // reach 3.8 m: the fences are in the circle
    chk(!r.ok, "unicycle on a 5 m deck is dropped"); }
  { se::Spot s = spot(40, se::mime); const se::ClearResult r = se::clear(s, flat, none, [](double, double, double, double) { return (double)NAN; });   // no mesh met: stays where it was placed
    chk(r.ok && s.y == 0.43 && std::isnan(r.tops[0]), "nothing met keeps the placed height"); }
  { se::Spot s = spot(0, se::statue); const se::ClearResult r = se::clear(s, flat, none, [](double, double, double lo, double) { return 12.93; });   // a lid 12.5 m over the placed height: refused (floor - y0 >= 12)
    chk(!r.ok, "a floor 12 m over the placed height is refused"); }
  { se::Spot s = spot(0, se::statue); s.y = 0.43; se::clear(s, flat, none, [](double x, double, double, double) { return std::fabs(x) < 0.5 ? 0.9 : 0.43; }); se::clear(s, flat, none, [](double, double, double, double) { return 0.5; });
    chk(s.y0 == 0.43, "y0 is the first height, kept (:916)"); }
  { se::Spot s = spot(0, se::juggler); int pre = 0; double hi = 0;
    se::clear(s, flat, [&](double, double, double reach) { pre++; hi = reach; }, bridge);
    chk(pre == 1 && hi == 1.4, "prepare once, with the act's reach"); }
  { se::Spot s = spot(0, se::juggler); const se::ClearResult r = se::clear(s, flat, none, [](double, double, double, double hi) { return hi - 60 + 2; });   // a hit 28 m under the ray start = 2 m over the ground - 30... above cut? (ground 0.4: y = 0.4 - 28 < ground - 3)
    chk(r.ok && std::isnan(r.tops[0]), "a hit under ground - 3 counts as nothing met"); }
  std::printf("clear: %ld checks, %ld failed\n", checks, bad);
  return bad || checks < 8 ? 1 : 0;
}

int main(int argc, char** argv) {
  const std::string what = argc > 1 ? argv[1] : "spots";
  if (what == "props") return propsTest();
  if (what == "layout") return layoutTest();
  if (what == "clips") return clipsTest();
  if (what == "clear") return clearTest();
  return spotsTest(argc > 2 ? argv[2] : "cite-mini");
}
