// critters test: runtime/geo/critters.hpp (assetkit/critterkit + render/critters.ts) against golden/out/critters.jsonl (golden/critters.ts): every preset's meshes and dims, writePose for fixed poses,
// eight Groups on an analytic world over 160 simulated seconds, and the whole Critters (sites, colonies, drawer bookkeeping) on a synthetic city for four scenarios.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/critters_test.cpp -o runtime/build/critters_test
//   runtime/build/critters_test        (from the repo root)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "profile/profile.hpp"
#include "critters_presets.hpp"

using namespace geo;
namespace cr = geo::critters;

template <class T> static double wsum(const std::vector<T>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json arr3(const std::array<double, 3>& a) { Json j = Json::array(); for (double d : a) j.push(Json(d)); return j; }
static double terrH(double x, double z) { return 2 + jsSin(x * 0.01) + jsCos(z * 0.013); }
static const char* stateName(cr::State s) {
  static const char* n[] = {"wander", "dash", "graze", "sniff", "sitUp", "eat", "dig", "sit", "lie", "groom", "look", "pounce", "climb", "flee", "freeze", "watch", "toTree", "mount", "up", "perch", "turn", "down", "dismount"};
  return n[(int)s];
}
static const char* gaitName(cr::GaitName g) { static const char* n[] = {"walk", "trot", "hop", "bound", "gallop"}; return n[(int)g]; }
static cr::GaitName gaitOf(const std::string& s) { for (int i = 0; i < 5; i++) if (s == gaitName((cr::GaitName)i)) return (cr::GaitName)i; return cr::GaitName::walk; }
static std::vector<double> poseNums(const cr::Pose& p) {
  return {p.x, p.y, p.z, p.heading, p.surface, p.spin, p.phase, p.stride, p.move, p.lift, p.pitch, p.crouch, p.sit, p.up, p.lie, p.sniff, p.look, p.lookUp, p.chew, p.groom, p.dig, p.ears, p.earTurn, p.tailUp, p.tailWave, p.air, p.clock, p.size};
}
static void poseFrom(const Json& j, cr::Pose& p) {
  double* f[] = {&p.x, &p.y, &p.z, &p.heading, &p.surface, &p.spin, &p.phase, &p.stride, &p.move, &p.lift, &p.pitch, &p.crouch, &p.sit, &p.up, &p.lie, &p.sniff, &p.look, &p.lookUp, &p.chew, &p.groom, &p.dig, &p.ears, &p.earTurn, &p.tailUp, &p.tailWave, &p.air, &p.clock, &p.size};
  for (size_t i = 0; i < 28; i++) *f[i] = j.a[i].n;
}
static const char* POSE_KEYS[] = {"x", "y", "z", "heading", "surface", "spin", "phase", "stride", "move", "lift", "pitch", "crouch", "sit", "up", "lie", "sniff", "look", "lookUp", "chew", "groom", "dig", "ears", "earTurn", "tailUp", "tailWave", "air", "clock", "size"};

struct GCity { std::vector<birds::Edge> edges; std::vector<birds::Tree> trees; std::vector<birds::Building> blds; };
static birds::City cityOf(const GCity& g) {
  birds::City c;
  c.edgeObjectsNear = [&g](double x, double z) {
    std::vector<const birds::Edge*> out;
    for (const birds::Edge& e : g.edges) { bool any = false; for (size_t i = 0; i + 1 < e.points.size(); i += 2) if (jsHypot({e.points[i] - x, e.points[i + 1] - z}) < 400) { any = true; break; } if (any) out.push_back(&e); }
    return out;
  };
  c.treesNear = [&g](double x, double z, double r) { std::vector<birds::Tree> out; for (const birds::Tree& t : g.trees) if (jsHypot({t.x - x, t.z - z}) < r) out.push_back(t); return out; };
  c.buildingsNear = [&g](double x, double z) { std::vector<const birds::Building*> out; for (const birds::Building& b : g.blds) if (jsHypot({b.ring[0] - x, b.ring[1] - z}) < 300) out.push_back(&b); return out; };
  c.dryAt = [](double x, double z) { return !(jsHypot({x - 300, z + 200}) < 120); };
  c.areaKindsAt = [](double x, double z) { return (x < 0 && z < 0) ? std::vector<std::string>{"wood"} : x > 250 ? std::vector<std::string>{"sand"} : std::vector<std::string>{}; };
  c.heightAt = terrH;
  return c;
}
static std::vector<double> nums(const Json& j) { std::vector<double> v; for (const Json& x : j.a) v.push_back(x.n); return v; }

int main(int argc, char** argv) {
  const std::string gpath = argc > 1 ? argv[1] : "runtime/golden/out/critters.jsonl";
  std::ifstream gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, bad = 0, presets = 0, poses = 0, groups = 0, frames = 0;
  auto fail = [&](const std::string& where, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", where.c_str(), d.c_str()); };
  auto cmp = [&](const std::string& where, const Json& want, const Json& got) { checks++; const std::string d = jsonDiff(want, got); if (!d.empty()) fail(where, d); };
  GCity gc; birds::City city; std::unique_ptr<cr::Critters> bd; std::string scName, scRegion; LatLon scOrigin; bool scDense = false;
  std::map<std::string, std::unique_ptr<cr::Group>> G; std::map<std::string, int> done;
  const std::vector<cr::CTree> TREES = {{12, 0, 1.2, 12, 0.3}, {-6, -8, 1.1, 6, 0.2}, {20, -20, 1.3, 3, 0.15}};
  const std::vector<std::string> GROUPS = {"greySquirrel", "redSquirrel", "rabbit", "brushRabbit", "redFox", "coyote", "catTabby", "jackrabbit"};
  while (std::getline(gf, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    const std::string kind = g["kind"].s;
    if (kind == "preset") {
      const cr::CritterSpec* sp = cr::preset(g["name"].s);
      if (!sp) { fail(g["name"].s, "no preset"); continue; }
      presets++;
      const cr::CritterGeometry bg = cr::buildCritter(*sp);
      Json parts = Json::array();
      for (int p = 0; p < cr::P_COUNT; p++) {
        Json o = Json::object();
        o.set("nv", Json((double)(bg[(size_t)p].positions.size() / 3))); o.set("ni", Json((double)bg[(size_t)p].indices.size()));
        o.set("sp", Json(wsum(bg[(size_t)p].positions))); o.set("sn", Json(wsum(bg[(size_t)p].normals))); o.set("sc", Json(wsum(bg[(size_t)p].colors))); o.set("si", Json(wsum(bg[(size_t)p].indices)));
        parts.push(o);
      }
      cmp(g["name"].s + ".parts", g["parts"], parts);
      const cr::Dims d = cr::dims(*sp);
      Json dj = Json::object();
      dj.set("L", Json(d.L)); dj.set("chest", arr3(d.chest)); dj.set("chestZ", Json(d.chestZ)); dj.set("hips", arr3(d.hips)); dj.set("hipsZ", Json(d.hipsZ)); dj.set("neckAt", arr3(d.neckAt));
      dj.set("neckLen", Json(d.neckLen)); dj.set("neckR", Json(d.neckR)); dj.set("headR", Json(d.headR)); dj.set("earAt", arr3(d.earAt)); dj.set("shoulder", arr3(d.shoulder)); dj.set("hip", arr3(d.hip));
      dj.set("armU", Json(d.armU)); dj.set("armL", Json(d.armL)); dj.set("thigh", Json(d.thigh)); dj.set("shin", Json(d.shin)); dj.set("foot", Json(d.foot)); dj.set("tailAt", arr3(d.tailAt));
      dj.set("tailSeg", Json(d.tailSeg)); dj.set("standY", Json(d.standY)); dj.set("standPitch", Json(d.standPitch)); dj.set("shoulderY", Json(d.shoulderY)); dj.set("hipY", Json(d.hipY));
      cmp(g["name"].s + ".dims", g["dims"], dj);
    } else if (kind == "pose") {
      const cr::CritterSpec* sp = cr::preset(g["name"].s);
      const cr::Dims d = cr::dims(*sp);
      cr::Pose p; poseFrom(Json([&] { Json a = Json::array(); for (const char* k : POSE_KEYS) a.push(g["p"][k]); return a; }()), p);
      p.gait = gaitOf(g["gait"].s);
      std::vector<float> buf[cr::P_COUNT]; float* out[cr::P_COUNT];
      for (int q = 0; q < cr::P_COUNT; q++) { buf[q].assign(32, 0.f); out[q] = buf[q].data(); }
      cr::writePose(*sp, d, p, out, 1);
      Json mats = Json::array();
      for (int q = 0; q < cr::P_COUNT; q++) { Json m = Json::array(); for (int k = 16; k < 32; k++) m.push(Json((double)buf[q][(size_t)k])); mats.push(m); }
      cmp(g["name"].s + ".pose" + std::to_string((int)g["i"].n), g["mats"], mats); poses++;
    } else if (kind == "group") {
      const std::string name = g["name"].s; const int s = (int)g["i"].n;
      const size_t gi = (size_t)(std::find(GROUPS.begin(), GROUPS.end(), name) - GROUPS.begin());
      if (s == 0) {
        cr::CritterWorld w;
        w.ground = [](double x, double z) -> std::optional<double> { return (jsHypot({x - 4, z + 3}) > 60 || ((long)std::floor(x / 3) + (long)std::floor(z / 3)) % 11 == 0) ? std::nullopt : std::optional<double>(1 + 0.3 * jsSin(x * 0.2)); };
        if (gi != 3 && gi != 4) w.tree = [&TREES](double x, double z, double r) -> std::optional<cr::CTree> {
          const cr::CTree* best = nullptr; double bd2 = r;
          for (const cr::CTree& t : TREES) { const double d = jsHypot({t.x - x, t.z - z}); if (d < bd2) { bd2 = d; best = &t; } }
          return best ? std::optional<cr::CTree>(*best) : std::nullopt;
        };
        std::vector<std::pair<const cr::CritterSpec*, double>> v;
        if (name == "catTabby") v = {{cr::preset("catTabby"), 3}, {cr::preset("catBlack"), 2.5}, {cr::preset("catCalico"), 0.8}, {cr::preset("catTuxedo"), 1.5}};
        else if (name == "greySquirrel") v = {{cr::preset("greySquirrel"), 0.65}, {cr::preset("foxSquirrel"), 0.35}};
        G[name].reset(new cr::Group(cr::preset(name), 4, -3, 100 + (double)gi * 17, w, gi == 7 ? 5 : -1, v)); done[name] = 0;
      }
      cr::Group& f = *G[name];
      const double dt = 0.05;
      for (; done[name] < s; done[name]++) {
        const double t = (done[name] + 1) * dt;
        std::vector<birds::Threat> th;
        if (t > 10 && (long)std::floor(t / 20) % 2 == 0) th.push_back({4 + jsCos(t * 0.5) * 14, -3 + jsSin(t * 0.5) * 14, gi % 2 ? 9.0 : 4.0});
        f.update(dt, th);
      }
      Json cs = Json::array();
      for (const cr::Critter& b : f.critters) {
        Json o = Json::object();
        o.set("spec", Json(b.spec->name)); o.set("state", Json(stateName(b.state))); o.set("tint", arr3(b.tint)); o.set("gait", Json(gaitName(b.pose.gait)));
        Json pa = Json::array(); for (double v : poseNums(b.pose)) pa.push(Json(v)); o.set("p", pa);
        o.set("t", Json(b.t)); o.set("v", Json(b.v)); o.set("tree", Json(b.tree ? 1.0 : 0.0)); cs.push(o);
      }
      Json w = Json::object(); w.set("n", Json((double)f.critters.size())); w.set("critters", cs);
      Json gw = Json::object(); gw.set("n", g["n"]); gw.set("critters", g["critters"]);
      cmp(name + "@" + std::to_string(s), gw, w); groups++;
    } else if (kind == "city") {
      for (const Json& e : g["edges"].a) {
        birds::Edge o; o.id = e["id"].n; o.points = nums(e["points"]); o.width = e["width"].n; o.walk = e["walk"].n; o.foot = e["foot"].b; o.park = e["park"].b; o.onModel = e["onModel"].b;
        if (e.has("heights")) { o.hasHeights = true; o.heights = nums(e["heights"]); }
        gc.edges.push_back(o);
      }
      for (const Json& t : g["trees"].a) gc.trees.push_back({t["x"].n, t["z"].n, t["height"].n});
      for (const Json& b : g["buildings"].a) {
        birds::Building o; o.ring = nums(b["ring"]); if (b.has("height")) { o.hasHeight = true; o.height = b["height"].n; } if (b.has("minHeight")) { o.hasMin = true; o.minHeight = b["minHeight"].n; }
        gc.blds.push_back(o);
      }
      city = cityOf(gc);
    } else if (kind == "scenario") {
      scName = g["name"].s; scRegion = g["region"].s; scOrigin = {g["lat"].n, g["lon"].n}; scDense = g["dense"].b;
      bd.reset(new cr::Critters(city, scRegion == "paris" ? "river-town" : "bay-town", profile::load(".", scRegion == "paris" ? "paris-centre" : "san-francisco")->places<places::Wildlife>(), scOrigin, scDense));
      frames = 0;
    } else if (kind == "frame") {
      static int doneF = 0; static std::string lastSc;
      if (lastSc != scName) { doneF = 0; lastSc = scName; }
      const int s = (int)g["i"].n; const double dt = 0.05;
      for (; doneF <= s; doneF++) { const double t = doneF * dt; bd->update(dt, jsCos(t * 0.05) * 150 + t * 0.9 - 100, jsSin(t * 0.05) * 150); }
      const std::string at = scName + "@" + std::to_string(s);
      cmp(at + ".drawn", g["drawn"], Json((double)bd->drawnCount()));
      const std::vector<cr::Group*> gs = bd->groupsList();
      cmp(at + ".ngroups", g["ngroups"], Json((double)gs.size()));
      Json fj = Json::array();
      for (const cr::Group* f : gs) {
        Json o = Json::object(); o.set("spec", Json(f->spec->name)); o.set("x", Json(f->x)); o.set("z", Json(f->z));
        Json bs = Json::array();
        for (const cr::Critter& b : f->critters) { Json r = Json::array(); r.push(Json(b.spec->name)); r.push(Json(stateName(b.state))); for (double v : {b.pose.x, b.pose.y, b.pose.z, b.pose.heading, b.pose.surface, b.pose.sit}) r.push(Json(v)); bs.push(r); }
        o.set("critters", bs); fj.push(o);
      }
      cmp(at + ".groups", g["groups"], fj);
      const auto& kinds = bd->drawer().kinds();
      for (const auto& kv : g["kinds"].o) {
        auto it = kinds.find(kv.first); checks++;
        if (it == kinds.end()) { if (kv.second["n"].n != 0) fail(at + "." + kv.first, "kind missing"); continue; }
        const cr::Kind& k = it->second;
        if ((double)k.n != kv.second["n"].n) { fail(at + "." + kv.first, "n want " + std::to_string(kv.second["n"].n) + " got " + std::to_string(k.n)); continue; }
        if (k.n == 0) continue;
        std::vector<double> ps; for (int p = 0; p < cr::P_COUNT; p++) { double sum = 0; for (int i = 0; i < k.n * 16; i++) sum += (double)k.mats[(size_t)p][(size_t)i] * (double)((i % 97) + 1); ps.push_back(sum); }
        double cs = 0; for (int i = 0; i < k.n * 4; i++) cs += (double)k.colors[(size_t)i] * (double)((i % 97) + 1);
        Json o = Json::object(); o.set("n", Json((double)k.n)); o.set("mats", Json(wsum(ps))); o.set("cs", Json(cs));
        cmp(at + "." + kv.first, kv.second, o);
      }
      frames++;
    }
  }
  std::printf("%s critters: %ld presets, %ld poses, %ld group checkpoints, %ld checks, %ld failed\n", bad ? "FAIL" : "ok", presets, poses, groups, checks, bad);
  return bad ? 1 : 0;
}
