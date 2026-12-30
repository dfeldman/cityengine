// traffic test: runtime/geo/river_traffic.hpp + ships.hpp (render/river-traffic.ts, ships.ts, paris/boats.ts, sf/boats.ts, sf/big-ships.ts) against golden/out/traffic.jsonl (golden/river-traffic.ts):
//   {b}    every ship / fleet kind's mesh over sizes and seeds (counts, weighted sums, the first mesh in full)
//   {sim}  RiverTraffic over the Seine's river line and each Bay route: each boat's body and wake sums and its state at checkpoints over two simulated hours (dt 0.05),
//          the rider hopping along the line, the water an analytic function of (x, z) that is null in places
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/traffic_test.cpp -o runtime/build/traffic_test
//   runtime/build/traffic_test        (from the repo root)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "river_traffic.hpp"
#include "projection.hpp"
#include "profile/profile.hpp"
#include "places/boat_routes.hpp"

using namespace geo;
using namespace geo::rivertraffic;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static Json sumsOf(const MeshBuilder& m) {
  Json sm = Json::object();
  sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); sm.set("C", wsum(m.colors)); sm.set("I", wsumI(m.indices));
  return sm;
}
static Json meshOf(const MeshBuilder& m) {
  Json mj = Json::object();
  mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("U", numArr(m.uvs)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
  return mj;
}
static long checks = 0, bad = 0;
static void fail(const std::string& what, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", what.c_str(), d.c_str()); }

static std::optional<double> waterAt(double x, double z) {
  if (std::fmod(std::floor(x / 50) + std::floor(z / 50), 9.0) == 0) return std::nullopt;
  return 1.5 + 0.001 * x;
}

int main() {
  golden::Lines gf("runtime/tests/golden/traffic.jsonl");
  if (!gf) { std::printf("FAIL no golden runtime/tests/golden/traffic.jsonl\n"); return 1; }
  std::map<std::string, BoatKind> kinds;
  const std::vector<BoatKind> pf = riverFleet();
  for (const BoatKind& k : pf) kinds[k.name] = k;
  const auto sf = profile::load(".", "san-francisco"); const auto& routes = sf->places<places::BoatRoutes>().routes;
  for (const auto& r : routes) for (const BoatKind& k : routeFleet(r.fleet)) kinds[k.name] = k;
  const Json sfIndex = Json::parse(readFile("public/cities/san-francisco/v3/index.json"));
  const Projection proj({sfIndex["origin"]["lat"].n, sfIndex["origin"]["lon"].n});
  const Json riverJ = Json::parse(readFile("public/cities/paris-centre/v3/river.json"));
  std::vector<double> river; for (const Json& v : riverJ["points"].a) river.push_back(v.n);

  std::string line; long builds = 0, sims = 0, boatsN = 0, enabledSeen = 0, turned = 0;
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    if (g.has("b")) {
      const Json& b = g["b"]; const std::string name = b["name"].s;
      MeshBuilder m; double L = b["L"].n, B = b["B"].n;
      if (name == "container") ships::containerShip(m, L, B, b["seed"].n);
      else if (name.rfind("cruise:", 0) == 0) { const std::string lk = name.substr(7); ships::cruiseShip(m, L, B, b["seed"].n, lk == "modern" ? ships::Look::modern : lk == "classic" ? ships::Look::classic : lk == "expedition" ? ships::Look::expedition : ships::Look::any); }
      else {
        const auto it = kinds.find(name.substr(5));
        if (it == kinds.end()) { fail(name, "unknown kind"); continue; }
        const LB lb = it->second.build(m, b["seed"].n);
        checks += 2;
        if (!numEq(L, lb.L, 1e-9) || !numEq(B, lb.B, 1e-9)) fail(name, "size want " + jsNumberToString(L) + "x" + jsNumberToString(B) + " got " + jsNumberToString(lb.L) + "x" + jsNumberToString(lb.B));
      }
      builds++; checks += 2;
      const std::string tag = name + " seed=" + jsNumberToString(b["seed"].n);
      if (b["nv"].n != (double)m.vertexCount() || b["ni"].n != (double)m.indices.size()) { fail(tag, "counts want nv " + jsNumberToString(b["nv"].n) + " got " + std::to_string(m.vertexCount())); continue; }
      if (std::string d = jsonDiff(b["sums"], sumsOf(m), 1e-9); !d.empty()) fail(tag, "sums " + d);
      if (b.has("mesh")) { checks++; if (std::string d = jsonDiff(b["mesh"], meshOf(m)); !d.empty()) fail(tag, "mesh " + d); }
      continue;
    }
    const Json& s = g["sim"]; const std::string name = s["name"].s;
    std::vector<double> pts; std::vector<BoatKind> fleet;
    if (name == "paris") { pts = river; fleet = pf; }
    else {
      decltype(&routes[0]) r = nullptr; for (const auto& x : routes) if (x.name == name) r = &x;
      if (!r) { fail(name, "unknown route"); continue; }
      for (const auto& ll : r->line) { const Point q = proj.toLocal(ll); pts.push_back(q.x); pts.push_back(q.z); }
      fleet = routeFleet(r->fleet);
    }
    sims++;
    Traffic rt(pts, fleet, true);
    checks += 2;
    if (!numEq(s["length"].n, rt.length(), 1e-9) || s["boats"].a.size() != rt.boats.size()) { fail(name, "length / count"); continue; }
    for (size_t i = 0; i < rt.boats.size(); i++) {
      const Json& w = s["boats"].a[i]; Boat& b = rt.boats[i];
      checks += 4; boatsN++;
      const std::string tag = name + "#" + std::to_string(i) + " " + b.kind;
      if (w["kind"].s != b.kind || !numEq(w["half"].n, b.half, 1e-9) || !numEq(w["s"].n, b.s, 1e-9) || w["dir"].n != b.dir || !numEq(w["speed"].n, b.speed, 1e-9) || !numEq(w["lane"].n, b.lane, 1e-9)
          || !numEq(w["phase"].n, b.phase, 1e-9) || !numEq(w["hideEnds"].n, b.hideEnds, 1e-9)) fail(tag, "initial state");
      if (w["nv"].n != (double)b.body.vertexCount() || w["ni"].n != (double)b.body.indices.size() || w["wnv"].n != (double)b.wake.vertexCount()) { fail(tag, "body counts"); continue; }
      if (std::string d = jsonDiff(w["sums"], sumsOf(b.body), 1e-9); !d.empty()) fail(tag, "body sums " + d);
      if (std::string d = jsonDiff(w["wsums"], sumsOf(b.wake), 1e-9); !d.empty()) fail(tag, "wake sums " + d);
    }
    // the run: the last pose the boat was drawn at is kept (the TS mesh keeps its position while disabled)
    const double DT = s["dt"].n; const size_t n = pts.size() / 2; const size_t nb = rt.boats.size();
    std::vector<std::array<double, 6>> last(nb, std::array<double, 6>{0, 0, 0, 0, 0, 0});
    std::vector<int> en(nb, 0);
    std::vector<Pose> poses; std::vector<int> dir0(nb); for (size_t i = 0; i < nb; i++) dir0[i] = rt.boats[i].dir;
    size_t ci = 0; long step = 0;
    std::vector<char> flipped(nb, 0);
    for (const Json& c : s["checks"].a) {
      const long target = (long)c["step"].n;
      while (step < target) {
        step++;
        const long k = (step - 1) / 6000; const size_t idx = (size_t)((k * 37) % (long)n);
        rt.update(DT, pts[idx * 2], pts[idx * 2 + 1], waterAt, poses);
        for (size_t i = 0; i < nb; i++) {
          en[i] = poses[i].enabled ? 1 : 0;
          if (poses[i].enabled) { last[i] = {poses[i].x, poses[i].y, poses[i].z, poses[i].rx, poses[i].ry, poses[i].rz}; enabledSeen++; }
          if (rt.boats[i].dir != dir0[i]) flipped[i] = 1;
        }
      }
      checks += 2;
      if (!numEq(c["t"].n, rt.t, 1e-9)) fail(name, "t at step " + std::to_string(step));
      for (size_t i = 0; i < nb; i++) {
        const Json& row = c["rows"].a[i]; const Boat& b = rt.boats[i];
        const double got[12] = {b.x, b.z, b.heading, b.s, (double)b.dir, (double)en[i], last[i][0], last[i][1], last[i][2], last[i][3], last[i][4], last[i][5]};
        checks++;
        for (int j = 0; j < 12; j++) if (!numEq(row.a[(size_t)j].n, got[j], 1e-9)) { fail(name + "#" + std::to_string(i) + " " + b.kind + " step " + std::to_string(step), "field " + std::to_string(j) + " want " + jsNumberToString(row.a[(size_t)j].n) + " got " + jsNumberToString(got[j])); break; }
      }
      ci++;
    }
    for (size_t i = 0; i < nb; i++) turned += flipped[i];
  }
  std::printf("traffic: %ld builds, %ld sims, %ld boats, %ld checks, %ld failed (%ld boat-frames drawn, %ld boats turned at an end)\n", builds, sims, boatsN, checks, bad, enabledSeen, turned);
  if (enabledSeen == 0 || turned == 0) { std::printf("FAIL nothing drawn or no turns exercised\n"); return 1; }
  return bad || checks == 0 ? 1 : 0;
}
