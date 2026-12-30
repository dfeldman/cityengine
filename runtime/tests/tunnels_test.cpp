// render/tunnels.ts (tunnels.hpp) against golden/out/tunnels-<city>.jsonl: geometry hashes of every tunnel mesh (tube, mass, portal + entry per mouth) and the
// visibility state (inside, tube/entry/portal enabled, portal.first, cameraInside, occludersOff, hides, headroom) along the scripted camera path.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/tunnels_test.cpp -o runtime/build/tunnels_test && runtime/build/tunnels_test cite-mini
#include "tunnels.hpp"
#include "golden.hpp"
#include "tunnel_portals.hpp"
#include "compare.hpp"
#include "layers_test.hpp"
#include "ts_ground.hpp"

using namespace geo;

int main(int argc, char** argv) { tsGround();
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  lt::Bake B(city);
  const std::string gpath = "runtime/tests/golden/tunnels-" + city + (argc > 2 && std::string(argv[2]) == "sf" ? "-sf" : "") + ".jsonl";
  golden::Lines f(gpath);
  if (!f) { std::printf("no golden %s\n", gpath.c_str()); return 2; }
  const bool sf = argc > 2 && std::string(argv[2]) == "sf";   // golden made with sf=1: San Francisco's list (tunnel_portals.hpp)
  tunnels::Tunnels T(B.c->terrain.get(), sf ? portals::stylesOf(profile::load(".", "san-francisco")->places<places::TunnelStyles>()) : std::map<std::string, tunnels::TunnelStyle>());
  for (const std::string& k : B.order) T.add(B.tiles[k].edges);
  std::vector<Json> meshes, tuns, vis;
  std::string line;
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line);
    const std::string& s = j["sec"].s;
    if (s == "mesh") meshes.push_back(std::move(j)); else if (s == "tun") tuns.push_back(std::move(j)); else if (s == "vis") vis.push_back(std::move(j));
  }
  T.update({1e6, 1e4, 1e6});
  int bad = 0, meshOk = 0, meshN = 0, tunOk = 0;
  auto hex = [](const std::string& s) { return (uint32_t)std::strtoul(s.c_str(), nullptr, 16); };
  size_t mi = 0;
  auto chk = [&](const MeshBuilder& b, const char* what) {
    meshN++;
    if (mi >= meshes.size()) { std::printf("  extra mesh %s\n", what); bad++; return; }
    const Json& w = meshes[mi++];
    const MeshHash h = hashMesh(b);
    std::string why;
    if (h.nv != (size_t)w["nv"].n) why += " nv(" + std::to_string(h.nv) + " vs " + jsNumberToString(w["nv"].n) + ")";
    if (h.ni != (size_t)w["ni"].n) why += " ni";
    if (h.hP != hex(w["hP"].s)) why += " hP";
    if (h.hN != hex(w["hN"].s)) why += " hN";
    if (h.hU != hex(w["hU"].s)) why += " hU";
    if (h.hC != hex(w["hC"].s)) why += " hC";
    if (h.hI != hex(w["hI"].s)) why += " hI";
    if (why.empty()) meshOk++; else { bad++; if (bad < 12) std::printf("  MISMATCH %s (%s):%s\n", w["name"].s.c_str(), what, why.c_str()); }
  };
  if (T.tunnels.size() != tuns.size()) { std::printf("  tunnel count %zu vs %zu\n", T.tunnels.size(), tuns.size()); bad++; }
  for (size_t ti = 0; ti < T.tunnels.size() && ti < tuns.size(); ti++) {
    const tunnels::Tunnel& t = T.tunnels[ti];
    const Json& w = tuns[ti];
    bool ok = t.name == w["name"].s && t.line.size() == (size_t)w["n"].n && t.cum.back() == w["L"].n && t.section.half == w["half"].n && t.section.crown == w["crown"].n && t.edges.size() == w["edges"].a.size();
    for (size_t m = 0; m < t.mouths.size() && ok; m++) { const Json& q = w["mouths"][m]; ok = t.mouths[m].p.x == q[0].n && t.mouths[m].p.z == q[1].n && t.mouths[m].y == q[2].n && t.mouths[m].fx == q[3].n && t.mouths[m].fz == q[4].n; }
    if (ok) tunOk++; else { bad++; std::printf("  tunnel %zu header mismatch (%s)\n", ti, t.name.c_str()); }
    chk(t.tube, "tube");
    if (t.mass) chk(*t.mass, "mass");
    for (const auto& m : t.mouths) { chk(m.portal, "portal"); chk(m.entry, "entry"); }
  }
  // visibility along the camera path
  int visOk = 0, visFirstBad = 0;
  for (const Json& v : vis) {
    T.update({v["cam"][0].n, v["cam"][1].n, v["cam"][2].n});
    std::string why;
    auto b = [](const Json& j) { return j.type == Json::Num ? j.n != 0 : j.b; };
    for (size_t ti = 0; ti < T.tunnels.size(); ti++) {
      const tunnels::Tunnel& t = T.tunnels[ti];
      if (t.inside != b(v["inside"][ti]) || t.tubeEnabled != b(v["tube"][ti])) why += " inside/tube";
      for (size_t m = 0; m < t.mouths.size(); m++) {
        const auto& mo = t.mouths[m];
        if (mo.shown != b(v["shown"][ti][m]) || mo.entryEnabled != b(v["entry"][ti][m])) why += " shown/entry";
        if (mo.portalEnabled != b(v["portal"][ti][m])) why += " portal";
        if (mo.portalFirst != b(v["first"][ti][m])) why += " first";
      }
    }
    if (T.cameraInside() != v["cameraInside"].b) why += " cameraInside";
    if (T.occludersOff != v["occludersOff"].b) why += " occludersOff";
    std::vector<double> hid;
    for (auto& kv : T.edgeTunnel) if (T.hides(kv.first)) hid.push_back(kv.first);
    std::sort(hid.begin(), hid.end());
    if (hid.size() != v["hid"].a.size()) why += " hid"; else for (size_t q = 0; q < hid.size(); q++) if (hid[q] != v["hid"][q].n) { why += " hid"; break; }
    const double cx = v["cam"][0].n, cz = v["cam"][2].n;
    const double behinds[2] = {8, 0};
    for (int q = 0; q < 2; q++) {
      const auto h = T.headroom(cx, cz, behinds[q]);
      const Json& w = v["head"][q];
      if (h.has_value() != (w.type == Json::Num) || (h && *h != w.n)) why += " headroom";
    }
    if (why.empty()) visOk++; else { bad++; if (bad < 12) std::printf("  VIS cam %d:%s\n", (int)v["ci"].n, why.c_str()); }
  }
  std::printf("tunnels %-14s tunnels %d/%zu  meshes %d/%d  vis states %d/%zu  %s\n", city.c_str(), tunOk, tuns.size(), meshOk, meshN, visOk, vis.size(), bad ? "FAIL" : "ok");
  return bad ? 1 : 0;
}
