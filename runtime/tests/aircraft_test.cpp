// aircraft test: runtime/geo/aircraft.hpp (render/aircraft-models.ts builders + render/aircraft.ts traffic) against golden/out/aircraft.jsonl (golden/aircraft.ts):
// every model's counts, weighted sums and vertex streams; then three scenarios (region, busy, seed, roofAt) run for thousands of simulated seconds with the rider
// orbiting and the camera turning: at each checkpoint every pool's instances (matrix, colour) and samples() are compared.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/aircraft_test.cpp -o runtime/build/aircraft_test
//   runtime/build/aircraft_test        (from the repo root)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "aircraft.hpp"
#include "profile/profile.hpp"

using namespace geo;
namespace ac = geo::aircraft;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }

static double surfaceAt(double x, double z) { return 3 * jsSin(x * 0.002) + 2 * jsCos(z * 0.003) + 1; }
static double roofAt(double x, double z, double r) { return 30 + 20 * jsSin((x + z) * 0.004) + r * 0.1; }

int main(int argc, char** argv) {
  const std::string gpath = argc > 1 ? argv[1] : "runtime/golden/out/aircraft.jsonl";
  std::ifstream gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, bad = 0, models = 0, frames = 0, insts = 0, scen = 0;
  auto fail = [&](const std::string& where, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", where.c_str(), d.c_str()); };
  struct Sc { std::string name, region; double lat, lon, busy, T, dt, every; uint32_t seed; bool roof; std::vector<std::pair<double, std::string>> spawns; };
  std::vector<Sc> scs; std::vector<std::vector<Json>> frameLines;
  while (std::getline(gf, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    const std::string kind = g["kind"].s;
    if (kind == "model") {
      MeshBuilder m; const std::string nm = g["name"].s;
      if (nm == "airliner") ac::airliner(m); else if (nm == "helicopter") ac::helicopter(m); else if (nm == "rotor") ac::rotor(m); else if (nm == "floatPlane") ac::floatPlane(m);
      else if (nm == "lightPlane") ac::lightPlane(m); else if (nm == "airship") ac::airship(m); else if (nm == "propeller") ac::propeller(m); else if (nm == "hotAirBalloon") ac::hotAirBalloon(m);
      else if (nm == "flyingBird") ac::flyingBird(m); else if (nm == "wingR") ac::flyingWing(m, 1); else if (nm == "wingL") ac::flyingWing(m, -1);
      else { fail(nm, "unknown model"); continue; }
      models++; checks += 3;
      if (g["nv"].n != (double)m.vertexCount() || g["ni"].n != (double)m.indices.size()) { fail(nm, "counts"); continue; }
      Json sm = Json::object(); sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); sm.set("C", wsum(m.colors)); sm.set("I", wsumI(m.indices));
      if (std::string d = jsonDiff(g["sums"], sm, 1e-9); !d.empty()) fail(nm + " sums", d);
      Json mj = Json::object(); mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
      if (std::string d = jsonDiff(g["mesh"], mj); !d.empty()) fail(nm + " mesh", d);
    } else if (kind == "scenario") {
      Sc s; s.name = g["name"].s; s.region = g["region"].s; s.lat = g["origin"].a[0].n; s.lon = g["origin"].a[1].n; s.busy = g["busy"].n; s.T = g["T"].n; s.dt = g["dt"].n; s.every = g["every"].n;
      s.seed = (uint32_t)g["seed"].n; s.roof = g["roof"].b;
      for (const Json& p : g["spawns"].a) s.spawns.push_back({p.a[0].n, p.a[1].s});
      scs.push_back(s); frameLines.emplace_back();
    } else if (kind == "frame") frameLines.back().push_back(g);
  }
  static const char* POOLS[] = {"jet", "heli", "rotor", "sea", "prop", "light", "lprop", "airship", "balloon", "bird", "wingR", "wingL"};
  for (size_t si = 0; si < scs.size(); si++) {
    const Sc& sc = scs[si]; scen++;
    ac::Aircraft a(*profile::load(".", sc.region == "paris" ? "paris-centre" : "san-francisco"), {sc.lat, sc.lon}, surfaceAt, sc.busy, sc.seed, sc.roof ? std::function<double(double, double, double)>(roofAt) : nullptr);
    const long steps = (long)jsRound(sc.T / sc.dt), every = (long)jsRound(sc.every / sc.dt);
    std::vector<std::pair<long, std::string>> spawns;
    for (auto& p : sc.spawns) spawns.push_back({(long)jsRound(p.first / sc.dt), p.second});
    size_t fi = 0;
    for (long i = 1; i <= steps; i++) {
      const double t = (double)i * sc.dt;
      const double x = 800 * jsSin(t * 0.003) + 0.2 * t, z = 800 * jsCos(t * 0.003);
      ac::Cam cam; cam.have = true; cam.x = x; cam.y = 3.2 + 0.5 * jsSin(t); cam.z = z; cam.fx = jsSin(t * 0.002) * 0.9; cam.fy = 0.1; cam.fz = jsCos(t * 0.002) * 0.9;
      for (auto& sp : spawns) if (sp.first == i) {
        const std::string& k = sp.second;
        a.spawn(k == "heli" ? ac::SkyEvent::Heli : k == "heli-close" ? ac::SkyEvent::HeliClose : k == "heliport" ? ac::SkyEvent::Heliport : k == "light" ? ac::SkyEvent::Light
          : k == "balloon" ? ac::SkyEvent::Balloon : k == "airship" ? ac::SkyEvent::Airship : k == "flock" ? ac::SkyEvent::Flock : ac::SkyEvent::Soar, {x, z}, cam);
      }
      a.update(sc.dt, {x, z}, cam);
      bool want = i % every == 0 || i == 1 || i == steps;
      for (auto& sp : spawns) if (sp.first == i + 40) want = true;
      if (!want) continue;
      if (fi >= frameLines[si].size()) { fail(sc.name, "more checkpoints than the golden"); break; }
      const Json& g = frameLines[si][fi++]; frames++;
      const std::string where = sc.name + " step " + std::to_string(i);
      if (g["i"].n != (double)i) { fail(where, "checkpoint index"); break; }
      // samples
      Json sj = Json::array();
      for (const ac::Sample& s : a.samples()) { Json o = Json::object(); o.set("kind", Json(s.kind)); o.set("x", s.x); o.set("y", s.y); o.set("z", s.z); sj.push(o); }
      checks++;
      if (std::string d = jsonDiff(g["samples"], sj); !d.empty()) fail(where + " samples", d);
      for (int p = 0; p < ac::P_COUNT; p++) {
        const Json& w = g["pools"][POOLS[p]];
        checks++;
        const ac::Pool& pl = a.pool(p);
        if (w.type == Json::Null) { if (pl.exists) fail(where + " " + POOLS[p], "pool exists, golden has none"); continue; }
        if ((int)w.a.size() != pl.shown) { fail(where + " " + POOLS[p], "count want " + std::to_string(w.a.size()) + " got " + std::to_string(pl.shown)); continue; }
        for (int k = 0; k < pl.shown; k++) {
          insts++;
          Json mj = Json::array(), cj = Json::array();
          for (int e = 0; e < 16; e++) mj.push(Json((double)pl.buf[(size_t)k].m[e]));
          for (int e = 0; e < 3; e++) cj.push(Json((double)pl.buf[(size_t)k].c[e]));
          if (std::string d = jsonDiff(w.a[(size_t)k]["m"], mj); !d.empty()) { fail(where + " " + POOLS[p] + "[" + std::to_string(k) + "].m", d); break; }
          if (std::string d = jsonDiff(w.a[(size_t)k]["c"], cj); !d.empty()) { fail(where + " " + POOLS[p] + "[" + std::to_string(k) + "].c", d); break; }
        }
      }
    }
    if (fi != frameLines[si].size()) fail(sc.name, "fewer checkpoints than the golden");
  }
  std::printf("aircraft: %ld models, %d scenarios, %ld checkpoints, %ld instances, %ld checks, %ld failed\n", models, (int)scen, frames, insts, checks, bad);
  return bad || checks == 0 ? 1 : 0;
}
