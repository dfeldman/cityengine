// beach_surf test: runtime/geo/beach_surf.hpp (render/beach-surf.ts beachRuns, shoreRamp) against golden/out/beach_surf-<city>.jsonl (golden/beach_surf.ts).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/beach_surf_test.cpp -o runtime/build/beach_surf_test
//   runtime/build/beach_surf_test san-francisco        (from the repo root; sf-mini = no sea, no runs)
#include <cstdio>
#include <fstream>
#include "beach_surf.hpp"
#include "golden.hpp"
#include "compare.hpp"

using namespace geo;
using namespace geo::beachsurf;

static std::vector<P> pts(const Json& flat) { std::vector<P> o; for (size_t i = 0; i + 1 < flat.a.size(); i += 2) o.push_back({flat.a[i].n, flat.a[i + 1].n}); return o; }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "san-francisco";
  const Json index = Json::parse(readFile("public/cities/" + city + "/v3/index.json"));
  golden::Lines gf(std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/beach_surf-" + city + ".jsonl");
  if (!gf) { std::printf("FAIL no golden\n"); return 1; }
  std::vector<SeaRing> seaRings;
  for (const Json& a : index["legacy"]["water"].a) {
    if (!(a["sea"].type == Json::Bool && a["sea"].b)) continue;
    SeaRing s; s.ring = pts(a["ring"]); for (const Json& h : a["holes"].a) s.holes.push_back(pts(h)); seaRings.push_back(std::move(s));
  }
  std::vector<Zone> zones;
  for (const Json& zn : index["zones"].a) {
    Zone z; z.water = zn["props"]["water"].type == Json::Str ? zn["props"]["water"].s : "";
    for (const Json& v : zn["ring"].a) z.ring.push_back(v.n / 100);
    double x0 = 1e30, z0 = 1e30, x1 = -1e30, z1 = -1e30;
    for (size_t i = 0; i + 1 < z.ring.size(); i += 2) { x0 = std::min(x0, z.ring[i]); x1 = std::max(x1, z.ring[i]); z0 = std::min(z0, z.ring[i + 1]); z1 = std::max(z1, z.ring[i + 1]); }
    z.bbox[0] = x0; z.bbox[1] = z0; z.bbox[2] = x1; z.bbox[3] = z1;
    zones.push_back(std::move(z));
  }
  const Json& bj = index["box"]; const bool hasBox = bj.type == Json::Obj;
  Box box{}; if (hasBox) box = {bj["x0"].n, bj["x1"].n, bj["z0"].n, bj["z1"].n};
  auto runsOf = [&](const char* kind) { return seaRings.empty() ? std::vector<Run>{} : beachRuns(zones, seaRings, hasBox ? &box : nullptr, kind); };
  const std::vector<Run> beach = runsOf("beach");
  const Ramp ramp = index["datumMsl"].type == Json::Num ? shoreRamp(beach, -index["datumMsl"].n) : nullptr;
  long checks = 0, bad = 0, ramps = 0, nruns = 0, surfs = 0, shores = 0;
  const Ramp shoreFn = shoreFromIndex(index);  // game.ts:662 the terrain's shore: the beach face then the seabed (beach-surf.ts seaShore)
  // beach_surf.ts golden SURF_H and the surf runs (game.ts:992), via the same index reader the port uses (beach_surf.hpp indexShore)
  const IndexShore shore = indexShore(index);
  const std::vector<Run> surfRuns = surfRunsFromIndex(shore);
  const auto SURF_H = [&](double x, double z) { return shore.sea + 1.5 + 2 * std::sin(x * 0.013) * std::cos(z * 0.021) - 0.01 * std::fmod(x, 37.0); };
  auto fail = [&](const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s: %s\n", what, d.c_str()); };
  std::string line;
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    checks++;
    if (g.has("runs")) {
      const Json& r = g["runs"]; const std::string kind = r["kind"].s;
      const std::vector<Run> runs = runsOf(kind.c_str());
      nruns += (long)runs.size();
      Json arr = Json::array();
      for (const Run& u : runs) {
        double sx = 0, sz = 0, snx = 0, snz = 0;
        for (size_t i = 0; i < u.pts.size(); i++) { sx += u.pts[i].x; sz += u.pts[i].z; snx += u.nx[i]; snz += u.nz[i]; }
        Json e = Json::array(); for (double v : {(double)u.pts.size(), sx, sz, snx, snz, u.u0, u.rock ? 1.0 : 0.0}) e.push(Json(v));
        arr.push(e);
      }
      Json m = Json::object(); m.set("kind", Json(kind)); m.set("n", Json((double)runs.size())); m.set("pts", arr);
      if (auto d = jsonDiff(r, m, 1e-9); !d.empty()) fail("runs", kind + " " + d);
    } else if (g.has("surf")) {
      surfs++;
      const Json& q = g["surf"];
      const double x0 = q["rect"].a[0].n, z0 = q["rect"].a[1].n;
      const SurfTile t = surfTile(surfRuns, x0, z0, x0 + 200, z0 + 200, SURF_H, shore.sea);
      const std::string name = q["name"].s;
      const SurfMesh* m = name == "beachSurf" ? &t.surf : name == "rockSpray" ? &t.spray : nullptr;
      const std::string at = name + " " + jsNumberToString(x0) + "," + jsNumberToString(z0);
      if (!m) { if (!t.surf.idx.empty()) fail("surf", at + " port has a strip, TS none"); continue; }
      const double nv = (double)m->pos.size() / 3, ni = (double)m->idx.size();
      if (nv != q["nv"].n || ni != q["ni"].n) { fail("surf", at + " nv/ni want " + jsNumberToString(q["nv"].n) + "/" + jsNumberToString(q["ni"].n) + " got " + jsNumberToString(nv) + "/" + jsNumberToString(ni)); continue; }
      auto sum = [](const auto& a) { double s = 0; for (auto v : a) s += (double)v; return s; };
      const double sums[4] = {sum(m->pos), sum(m->uvs), sum(m->cols), sum(m->idx)};
      for (int k = 0; k < 4; k++) { const double w = q["sum"].a[k].n; if (std::fabs(sums[k] - w) > 1e-6 * std::max(1.0, std::fabs(w))) fail("surf", at + " sum[" + std::to_string(k) + "] want " + jsNumberToString(w) + " got " + jsNumberToString(sums[k])); }
      const auto& h = q["head"].a;
      for (size_t v = 0; v * 9 < h.size(); v++) {
        const double got[9] = {m->pos[v * 3], m->pos[v * 3 + 1], m->pos[v * 3 + 2], m->uvs[v * 2], m->uvs[v * 2 + 1], m->cols[v * 4], m->cols[v * 4 + 1], m->cols[v * 4 + 2], m->cols[v * 4 + 3]};
        for (int k = 0; k < 9; k++) if (std::fabs(got[k] - h[v * 9 + k].n) > 1e-9) { fail("surf", at + " head v" + std::to_string(v) + "[" + std::to_string(k) + "] want " + jsNumberToString(h[v * 9 + k].n) + " got " + jsNumberToString(got[k])); break; }
      }
    } else if (g.has("shore")) {
      shores++;
      const Json& q = g["shore"];
      if (!shoreFn) { fail("shore", "port has no shore"); continue; }
      const double o = shoreFn(q.a[0].n, q.a[1].n, q.a[2].n);
      if (std::fabs(o - q.a[3].n) > 1e-9) fail("shore", "at " + jsNumberToString(q.a[0].n) + "," + jsNumberToString(q.a[1].n) + " h " + jsNumberToString(q.a[2].n) + " want " + jsNumberToString(q.a[3].n) + " got " + jsNumberToString(o));
    } else if (g.has("ramp")) {
      ramps++;
      const Json& q = g["ramp"];
      if (!ramp) { fail("ramp", "port has no ramp"); continue; }
      const double o = ramp(q.a[0].n, q.a[1].n, q.a[2].n);
      if (std::fabs(o - q.a[3].n) > 1e-9) fail("ramp", "want " + jsNumberToString(q.a[3].n) + " got " + jsNumberToString(o));
    }
  }
  // the index helpers the City / CityData terrains use (shoreFromIndex) give the same ramp as the runs read here
  if (const Ramp r2 = shoreFromIndex(index); (bool)r2 != (bool)ramp) fail("shoreFromIndex", "ramp presence differs");
  std::printf("beach_surf %s: %ld checks, %ld runs, %ld ramp samples, %ld shore samples, %ld surf meshes, %ld mismatch\n", city.c_str(), checks, nruns, ramps, shores, surfs, bad);
  return bad ? 1 : 0;
}
