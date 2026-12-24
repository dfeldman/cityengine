// render/grass-mask.ts (grass_mask.hpp) + the placement side of render/grass-near.ts (grass_near.hpp) against golden/out/grass-<city>.jsonl:
// per-tile raster (with garden-flat extras; and with a synthetic dry zone), the rider window near() (type bytes, height window, origin, redraw flag), typeAt,
// the shell/card geometry and instance buffers per quality, the uniform vectors, the blade drawing list.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/geo -Iport/tests port/tests/grass_test.cpp -o port/build/grass_test && port/build/grass_test cite-mini
#include "grass_near.hpp"
#include "compare.hpp"
#include "layers_test.hpp"

using namespace geo;
using namespace geo::grassmask;

static uint32_t fnvBytesAll(const unsigned char* p, size_t n) { return fnvBytes(FNV_BASIS, p, n); }
static uint32_t hexv(const std::string& s) { return (uint32_t)std::strtoul(s.c_str(), nullptr, 16); }
static uint32_t hashF(const std::vector<float>& v) { std::vector<double> d(v.begin(), v.end()); return hashF32(d); }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  lt::Bake B(city);
  std::ifstream f("port/golden/out/grass-" + city + ".jsonl");
  if (!f) { std::printf("no golden\n"); return 2; }
  std::vector<Json> tileRecs, nearRecs; Json typeAtRec, geomRec;
  std::string line;
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    Json j = Json::parse(line);
    const std::string& s = j["sec"].s;
    if (s == "tile") tileRecs.push_back(std::move(j)); else if (s == "near") nearRecs.push_back(std::move(j)); else if (s == "typeAt") typeAtRec = std::move(j); else if (s == "geom") geomRec = std::move(j);
  }
  City& c = *B.c;
  auto extra = [&c, &B](const Rect& rect) {
    std::vector<Extra> out;
    if (GardenTiles* g = c.gardenTiles())
      for (const GardenFlat& fl : g->flatsIn(std::floor(rect.x0 / 200 + 0.5), std::floor(rect.z0 / 200 + 0.5))) {
        Extra e; for (const auto& p : fl.ring) { e.ring.push_back(p.x); e.ring.push_back(p.z); }
        e.type = fl.kind == "lawn" ? 1 : 0; out.push_back(std::move(e));
      }
    return out;
  };
  Options base;
  base.heightAt = [&c](double x, double z) { return c.terrain->grassHeightAt(x, z); };
  base.extra = extra;
  auto inRing = [](const std::vector<double>& r, double x, double z) {
    bool cc = false;
    for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) if ((r[i + 1] > z) != (r[j + 1] > z) && x < (r[j] - r[i]) * (z - r[i + 1]) / (r[j + 1] - r[i + 1]) + r[i]) cc = !cc;
    return cc;
  };
  int bad = 0, tileOk = 0, dryOk = 0, nearOk = 0;
  GrassMask mask(base);
  for (const Json& t : tileRecs) {
    const std::string key = t["key"].s;
    const auto [tx, tz] = keyTile(key);
    const Rect rect{tx * B.TILE, tz * B.TILE, (tx + 1) * B.TILE, (tz + 1) * B.TILE};
    const TileData& td = B.tiles.at(key);
    const auto cells = rasterTile(td.areas, &td.edges, rect, base, td.courts);
    auto count = [](const std::vector<uint8_t>& v) { std::array<int, 6> n{}; for (uint8_t x : v) n[x]++; return n; };
    auto cnt = count(cells);
    bool ok = fnvBytesAll(cells.data(), cells.size()) == hexv(t["h"].s);
    for (int k = 0; k < 5; k++) ok = ok && cnt[k] == (int)t["cnt"][k].n;
    if (ok) tileOk++; else { bad++; if (bad < 10) std::printf("  TILE %s raster mismatch\n", key.c_str()); }
    const double mx = (rect.x0 + rect.x1) / 2, mz = (rect.z0 + rect.z1) / 2, r = (rect.x1 - rect.x0) * 0.4;
    const std::vector<double> ring{mx - r, mz, mx, mz - r, mx + r, mz, mx, mz + r};
    Options od = base; od.dry = [&](double x, double z) { return inRing(ring, x, z); };
    auto dcells = rasterTile(td.areas, &td.edges, rect, od, td.courts); for (uint8_t& x : dcells) if (x == 5) x = 0;   // (5: dry grass of the port; the old game left it bare)
    for (auto& x : dcells) if (x == 5) x = GRASS_MEADOW;   // (dry grass has its own kind, 5, since 5b371fec; the old game drew it as meadow)
    auto dcnt = count(dcells);
    bool dok = fnvBytesAll(dcells.data(), dcells.size()) == hexv(t["hd"].s);
    for (int k = 0; k < 5; k++) dok = dok && dcnt[k] == (int)t["cntd"][k].n;
    if (dok) dryOk++; else { bad++; if (bad < 10) std::printf("  TILE %s dry raster mismatch\n", key.c_str()); }
    mask.build(key, td, rect);
  }
  for (const Json& n : nearRecs) {
    const bool re = mask.near(n["x"].n, n["z"].n);
    bool ok = re == n["redrawn"].b && mask.origin.x == n["ox"].n && mask.origin.z == n["oz"].n && fnvBytesAll(mask.bytes.data(), mask.bytes.size()) == hexv(n["hB"].s)
      && fnvBytesAll((const unsigned char*)mask.heights.data(), mask.heights.size() * 4) == hexv(n["hH"].s);
    if (ok) nearOk++; else { bad++; if (bad < 10) std::printf("  NEAR %d mismatch (redrawn %d want %d)\n", (int)n["i"].n, (int)re, (int)n["redrawn"].b); }
  }
  int typeOk = 0, typeN = 0;
  for (size_t i = 0; i < typeAtRec["pts"].a.size(); i++) { typeN++; if (mask.typeAt(typeAtRec["pts"][i][0].n, typeAtRec["pts"][i][1].n) == (int)typeAtRec["v"][i].n) typeOk++; }
  if (typeOk != typeN) bad++;
  // geometry / placement
  int geomOk = 0, geomN = 0;
  auto G = [&](const std::string& what, bool ok) { geomN++; if (ok) geomOk++; else { bad++; std::printf("  GEOM mismatch %s\n", what.c_str()); } };
  const std::pair<const char*, grassnear::Quality> qs[2] = {{"high", grassnear::GN::high}, {"medium", grassnear::GN::medium}};
  for (const auto& qq : qs) {
    const Json& g = geomRec["geom"][qq.first];
    const grassnear::Plan P = grassnear::plan(qq.second);
    auto vecEq = [](const Json& j, const grassnear::V4& v) { for (int i = 0; i < 4; i++) if (j[i].n != v[i]) return false; return true; };
    auto meshEq = [&](const Json& w, const grassnear::Mesh& m, const std::string& tag) {
      std::vector<uint32_t> idx = m.indices;
      G(tag + " P", hashF32(m.positions) == hexv(w["P"].s));
      G(tag + " U", m.uvs.empty() ? w["U"].type != Json::Str : hashF32(m.uvs) == hexv(w["U"].s));
      G(tag + " I", hashU32(idx) == hexv(w["I"].s));
      G(tag + " counts", m.positions.size() / 3 == (size_t)w["nv"].n && m.indices.size() == (size_t)w["ni"].n && m.instances.size() == (size_t)w["nbuf"].n);
      G(tag + " buf", hashF(m.instances) == hexv(w["buf"].s));
    };
    meshEq(g["meshes"][0], P.shells, std::string(qq.first) + " shells");
    const Json& sv = g["meshes"][0]["vec"];
    G(std::string(qq.first) + " shell vecs", vecEq(sv["uShell"], P.uShell) && vecEq(sv["uShH"], P.uShH) && vecEq(sv["uShCell"], P.uShCell) && vecEq(sv["uStraw"], P.uStraw));
    for (size_t k = 0; k < P.cards.size(); k++) {
      const auto& cl = P.cards[k];
      const Json& w = g["meshes"][k + 1];
      const std::string tag = std::string(qq.first) + " card" + (k ? "B" : "A");
      meshEq(w, cl.mesh, tag);
      const Json& v = w["vec"];
      G(tag + " vecs", vecEq(v["uCH"], cl.uCH) && vecEq(v["uCW"], cl.uCW) && vecEq(v["uCWind"], cl.uCWind) && vecEq(v["uCStraw"], cl.uCStraw) && vecEq(v["uK0"], cl.uK0) && vecEq(v["uK1"], cl.uK1) && vecEq(v["uK2"], cl.uK2));
      const Json& L = g["layers"][k];
      bool lo = true; for (int i = 0; i < 4; i++) lo = lo && L["layer"][i].n == cl.layer[i]; for (int i = 0; i < 2; i++) lo = lo && L["inOut"][i].n == cl.inOut[i];
      G(tag + " layer/inOut", lo);
    }
    G(std::string(qq.first) + " tris/instances", P.tris == g["tris"].n && P.instances == g["instances"].n);
    const auto ops = grassnear::bladeOps();
    bool oe = ops.size() == g["ops"].a.size();
    for (size_t i = 0; oe && i < ops.size(); i++) if (ops[i] != g["ops"][i].s) { oe = false; std::printf("  op %zu: got %s want %s\n", i, ops[i].c_str(), g["ops"][i].s.c_str()); }
    G(std::string(qq.first) + " blade ops (" + std::to_string(ops.size()) + ")", oe);
  }
  std::printf("grass %-12s tiles %d/%zu  dry %d/%zu  near %d/%zu  typeAt %d/%d  geometry %d/%d  %s\n", city.c_str(), tileOk, tileRecs.size(), dryOk, tileRecs.size(), nearOk, nearRecs.size(), typeOk, typeN, geomOk, geomN, bad ? "FAIL" : "ok");
  return bad ? 1 : 0;
}
