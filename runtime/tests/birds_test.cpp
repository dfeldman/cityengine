// birds test: runtime/geo/birds.hpp (assetkit/birdkit + render/birds.ts) against golden/out/birds.jsonl (golden/birds.ts): every preset's meshes and dims, writePose for fixed poses, six Flocks on an
// analytic world over 120 simulated seconds, and the whole Birds (sites, colonies, drawer bookkeeping) on a synthetic city for three scenarios.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/birds_test.cpp -o runtime/build/birds_test
//   runtime/build/birds_test        (from the repo root)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "profile/profile.hpp"
#include "birds_presets.hpp"

using namespace geo;
namespace br = geo::birds;

template <class T> static double wsum(const std::vector<T>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json arr3(const std::array<double, 3>& a) { Json j = Json::array(); for (double d : a) j.push(Json(d)); return j; }
static double terrH(double x, double z) { return 2 + jsSin(x * 0.01) + jsCos(z * 0.013); }
static const char* modeName(br::Mode m) { return m == br::Mode::Ground ? "ground" : m == br::Mode::Flutter ? "flutter" : "perch"; }

struct GCity {
  std::vector<br::Edge> edges; std::vector<br::Tree> trees; std::vector<br::Building> blds;
};
static br::City cityOf(const GCity& g) {
  br::City c;
  c.edgeObjectsNear = [&g](double x, double z) {
    std::vector<const br::Edge*> out;
    for (const br::Edge& e : g.edges) { bool any = false; for (size_t i = 0; i + 1 < e.points.size(); i += 2) if (jsHypot({e.points[i] - x, e.points[i + 1] - z}) < 400) { any = true; break; } if (any) out.push_back(&e); }
    return out;
  };
  c.treesNear = [&g](double x, double z, double r) { std::vector<br::Tree> out; for (const br::Tree& t : g.trees) if (jsHypot({t.x - x, t.z - z}) < r) out.push_back(t); return out; };
  c.buildingsNear = [&g](double x, double z) { std::vector<const br::Building*> out; for (const br::Building& b : g.blds) if (jsHypot({b.ring[0] - x, b.ring[1] - z}) < 300) out.push_back(&b); return out; };
  c.dryAt = [](double x, double z) { return !(jsHypot({x - 300, z + 200}) < 120); };
  c.areaKindsAt = [](double x, double z) { return (x < 0 && z < 0) ? std::vector<std::string>{"wood"} : x > 250 ? std::vector<std::string>{"sand"} : std::vector<std::string>{}; };
  c.heightAt = terrH;
  return c;
}
static std::vector<double> nums(const Json& j) { std::vector<double> v; for (const Json& x : j.a) v.push_back(x.n); return v; }

int main(int argc, char** argv) {
  const std::string gpath = argc > 1 ? argv[1] : "runtime/golden/out/birds.jsonl";
  std::ifstream gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, bad = 0, presets = 0, poses = 0, flocks = 0, frames = 0;
  auto fail = [&](const std::string& where, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", where.c_str(), d.c_str()); };
  auto cmp = [&](const std::string& where, const Json& want, const Json& got) { checks++; const std::string d = jsonDiff(want, got); if (!d.empty()) fail(where, d); };
  GCity gc; br::City city; std::unique_ptr<br::Birds> bd; std::string scName, scRegion; LatLon scOrigin; bool scDense = false;
  const int FLOCK_N = 6; (void)FLOCK_N;
  std::map<std::string, std::unique_ptr<br::Flock>> fl; std::map<std::string, double> flockDt;
  while (std::getline(gf, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    const std::string kind = g["kind"].s;
    if (kind == "preset") {
      const br::BirdSpec* sp = br::preset(g["name"].s);
      if (!sp) { fail(g["name"].s, "no preset"); continue; }
      presets++;
      const br::BirdGeometry bg = br::buildBird(*sp);
      Json parts = Json::array();
      for (int p = 0; p < br::P_COUNT; p++) {
        Json o = Json::object();
        o.set("nv", Json((double)(bg[(size_t)p].positions.size() / 3))); o.set("ni", Json((double)bg[(size_t)p].indices.size()));
        o.set("sp", Json(wsum(bg[(size_t)p].positions))); o.set("sn", Json(wsum(bg[(size_t)p].normals))); o.set("sc", Json(wsum(bg[(size_t)p].colors))); o.set("si", Json(wsum(bg[(size_t)p].indices)));
        parts.push(o);
      }
      cmp(g["name"].s + ".parts", g["parts"], parts);
      const br::Dims d = br::dims(*sp);
      Json dj = Json::object();
      dj.set("L", Json(d.L)); dj.set("bodyY", Json(d.bodyY)); dj.set("bodyRx", Json(d.bodyRx)); dj.set("bodyRy", Json(d.bodyRy)); dj.set("bodyRz", Json(d.bodyRz)); dj.set("headR", Json(d.headR));
      dj.set("headAt", arr3(d.headAt)); dj.set("neckAt", arr3(d.neckAt)); dj.set("neckR", Json(d.neckR)); dj.set("shoulder", arr3(d.shoulder)); dj.set("rump", arr3(d.rump)); dj.set("hip", arr3(d.hip));
      dj.set("arm", Json(d.arm)); dj.set("hand", Json(d.hand)); dj.set("chord", Json(d.chord)); dj.set("leg", Json(d.leg)); dj.set("beak", Json(d.beak)); dj.set("foldHand", Json(d.foldHand));
      cmp(g["name"].s + ".dims", g["dims"], dj);
    } else if (kind == "pose") {
      static const br::Pose P[8] = {
        {}, {1.5, 0.2, -2, 1.1, 0, 0, 0, 0, false, 0, 0, 0, 0, 0, 0, 0, 0.7}, {0, 0, 0, 2.5, 0, 0, 0.3, 1, false, 0.03, 1, 0.5, 0, 0, 0, 0, 1},
        {0, 0, 0, -1, -0.2, 0, 0, 0, false, 0, 0, 0, 1, 0.8, 1, 0.4, 1}, {0, 0, 0, 0, 0, 0.05, 0.7, 0.6, true, 0, 0, 0, 0.5, -0.5, 0.4, 0, 1},
        {-3, 0, 4, 0.3, 0, 0, 0, 0, false, 0, 0.4, -0.8, 0, 0, 0, 0, 1}, {0, 8, 0, 3, 0, 0, 0, 0, false, 0, 0, 0, 1, 0.95, 1, 0, 1}, {0, 0, 0, -2.2, 0, 0, 0.9, 1, false, 0.02, 0, 0, 0, 0, 0, 0, 1.2}};
      const br::BirdSpec* sp = br::preset(g["name"].s);
      const br::Dims d = br::dims(*sp);
      std::vector<float> buf[br::P_COUNT]; float* out[br::P_COUNT];
      for (int p = 0; p < br::P_COUNT; p++) { buf[p].assign(32, 0.f); out[p] = buf[p].data(); }
      br::writePose(d, P[(int)g["i"].n], sp->shape.stance, out, 1);
      Json mats = Json::array();
      for (int p = 0; p < br::P_COUNT; p++) { Json m = Json::array(); for (int k = 16; k < 32; k++) m.push(Json((double)buf[p][(size_t)k])); mats.push(m); }
      cmp(g["name"].s + ".pose" + std::to_string((int)g["i"].n), g["mats"], mats); poses++;
    } else if (kind == "flock") {
      const std::string name = g["name"].s; const int s = (int)g["i"].n;
      const int fi = name == "pigeon" ? 0 : name == "sparrow" ? 1 : name == "redMasked" ? 2 : name == "heron" ? 3 : name == "crow" ? 4 : 5;
      static std::map<std::string, std::unique_ptr<br::Flock>> F; static std::map<std::string, int> done;
      if (s == 0) {
        br::BirdWorld w;
        w.ground = [](double x, double z) -> std::optional<double> { return (jsHypot({x - 4, z + 3}) > 25 || ((long)std::floor(x / 3) + (long)std::floor(z / 3)) % 7 == 0) ? std::nullopt : std::optional<double>(1 + 0.3 * jsSin(x * 0.2)); };
        w.perch = [](double x, double, double, int kind2, const std::function<double()>& rnd) -> std::optional<br::Spot> {
          const double a = rnd() * M_PI * 2; if (kind2 == 0) rnd(); if (rnd() < 0.2) return std::nullopt; return br::Spot{x + jsCos(a) * 5, 6, 0 + 0};
        };
        // the TS perch returns z + sin(a) * 5: keep the caller's z
        w.perch = [](double x, double z, double, int kind2, const std::function<double()>& rnd) -> std::optional<br::Spot> {
          const double a = rnd() * M_PI * 2; if (kind2 == 0) rnd(); if (rnd() < 0.2) return std::nullopt; return br::Spot{x + jsCos(a) * 5, 6, z + jsSin(a) * 5};
        };
        std::vector<std::pair<const br::BirdSpec*, double>> v;
        if (fi == 0) v = {{br::preset("pigeon"), 0.55}, {br::preset("pigeonChecker"), 0.25}, {br::preset("pigeonDark"), 0.1}, {br::preset("pigeonPale"), 0.1}};
        F[name].reset(new br::Flock(br::preset(name), 4, -3, 100 + fi * 17, w, fi == 4 ? 6 : -1, v)); done[name] = 0;
      }
      br::Flock& f = *F[name];
      const double dt = 0.05;
      for (; done[name] < s; done[name]++) {
        const double t = (done[name] + 1) * dt;
        std::vector<br::Threat> th;
        if (t > 20 && (long)std::floor(t / 25) % 2 == 0) th.push_back({4 + jsCos(t * 0.4) * 12, -3 + jsSin(t * 0.4) * 12, 5});
        f.update(dt, th);
      }
      Json bs = Json::array();
      for (const br::Bird& b : f.birds) {
        const br::Pose& p = b.pose; Json o = Json::object();
        o.set("spec", Json(b.spec->name)); o.set("mode", Json(modeName(b.mode))); o.set("tint", arr3(b.tint));
        Json pa = Json::array(); for (double v : {p.x, p.y, p.z, p.heading, p.pitch, p.lift, p.step, p.stride, p.hop ? 1.0 : 0.0, p.bob, p.peck, p.look, p.open, p.flap, p.tuck, p.fan, p.size}) pa.push(Json(v));
        o.set("p", pa); bs.push(o);
      }
      Json w = Json::object(); w.set("n", Json((double)f.birds.size())); w.set("birds", bs);
      Json gw = Json::object(); gw.set("n", g["n"]); gw.set("birds", g["birds"]);
      cmp(name + "@" + std::to_string(s), gw, w); flocks++;
    } else if (kind == "city") {
      for (const Json& e : g["edges"].a) {
        br::Edge o; o.id = e["id"].n; o.points = nums(e["points"]); o.width = e["width"].n; o.walk = e["walk"].n; o.foot = e["foot"].b; o.park = e["park"].b; o.onModel = e["onModel"].b;
        if (e.has("heights")) { o.hasHeights = true; o.heights = nums(e["heights"]); }
        gc.edges.push_back(o);
      }
      for (const Json& t : g["trees"].a) gc.trees.push_back({t["x"].n, t["z"].n, t["height"].n});
      for (const Json& b : g["buildings"].a) {
        br::Building o; o.ring = nums(b["ring"]); if (b.has("height")) { o.hasHeight = true; o.height = b["height"].n; } if (b.has("minHeight")) { o.hasMin = true; o.minHeight = b["minHeight"].n; }
        gc.blds.push_back(o);
      }
      city = cityOf(gc);
    } else if (kind == "scenario") {
      scName = g["name"].s; scRegion = g["region"].s; scOrigin = {g["lat"].n, g["lon"].n}; scDense = g["dense"].b;
      bd.reset(new br::Birds(city, scRegion == "paris" ? "river-town" : "bay-town", profile::load(".", scRegion == "paris" ? "paris-centre" : "san-francisco")->places<places::Wildlife>(), scOrigin, scDense));
      frames = 0;
    } else if (kind == "frame") {
      static int done = 0; static std::string lastSc;
      if (lastSc != scName) { done = 0; lastSc = scName; }
      const int s = (int)g["i"].n; const double dt = 0.05;
      for (; done <= s; done++) { const double t = done * dt; bd->update(dt, jsCos(t * 0.05) * 150 + t * 0.9 - 100, jsSin(t * 0.05) * 150); }
      const std::string at = scName + "@" + std::to_string(s);
      cmp(at + ".drawn", g["drawn"], Json((double)bd->drawnCount()));
      const std::vector<br::Flock*> fs = bd->flocksList();
      cmp(at + ".nflocks", g["nflocks"], Json((double)fs.size()));
      Json fj = Json::array();
      for (const br::Flock* f : fs) {
        Json o = Json::object(); o.set("spec", Json(f->spec->name)); o.set("x", Json(f->x)); o.set("z", Json(f->z));
        Json bs = Json::array();
        for (const br::Bird& b : f->birds) { Json r = Json::array(); r.push(Json(b.spec->name)); r.push(Json(modeName(b.mode))); for (double v : {b.pose.x, b.pose.y, b.pose.z, b.pose.heading, b.pose.open, b.pose.peck}) r.push(Json(v)); bs.push(r); }
        o.set("birds", bs); fj.push(o);
      }
      cmp(at + ".flocks", g["flocks"], fj);
      const auto& kinds = bd->drawer().kinds();
      for (const auto& kv : g["kinds"].o) {
        auto it = kinds.find(kv.first); checks++;
        if (it == kinds.end()) { if (kv.second["n"].n != 0) fail(at + "." + kv.first, "kind missing"); continue; }
        const br::Kind& k = it->second;
        if ((double)k.n != kv.second["n"].n) { fail(at + "." + kv.first, "n want " + std::to_string(kv.second["n"].n) + " got " + std::to_string(k.n)); continue; }
        if (k.n == 0) continue;
        std::vector<double> ps; for (int p = 0; p < br::P_COUNT; p++) { double sum = 0; for (int i = 0; i < k.n * 16; i++) sum += (double)k.mats[(size_t)p][(size_t)i] * (double)((i % 97) + 1); ps.push_back(sum); }
        double cs = 0; for (int i = 0; i < k.n * 4; i++) cs += (double)k.colors[(size_t)i] * (double)((i % 97) + 1);
        Json o = Json::object(); o.set("n", Json((double)k.n)); o.set("mats", Json(wsum(ps))); o.set("cs", Json(cs));
        cmp(at + "." + kv.first, kv.second, o);
      }
      frames++;
    }
  }
  std::printf("%s birds: %ld presets, %ld poses, %ld flock checkpoints, %ld checks, %ld failed\n", bad ? "FAIL" : "ok", presets, poses, flocks, checks, bad);
  return bad ? 1 : 0;
}
