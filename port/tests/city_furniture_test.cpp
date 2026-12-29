// J5 furniture test: city_furniture.hpp (S10+S11 prefix, S13 signals) against golden/furniture-trace.mjs (per tile, configs all + only-furniture).
//   node port/golden/furniture-trace.mjs city=cite-mini [prepare=1]      (recorder server :5291 running)
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/city_furniture_test.cpp -o port/build/city_furniture_test
//   port/build/city_furniture_test cite-mini      (repo root; PREPARE=1 when the golden was made with prepare=1)
#include "city_roads.hpp"
#include "city_furniture.hpp"
#include "compare.hpp"
#include "prepare.hpp"
#include "tile_golden.hpp"

using namespace geo;

static std::string hx(uint32_t v) { char b[16]; std::snprintf(b, sizeof b, "%08x", v); return b; }
static uint32_t hashF32r(const std::vector<double>& v, size_t from, size_t to) { std::vector<double> s(v.begin() + from, v.begin() + to); return hashF32(s); }
static MeshHash hashRange(const MeshBuilder& b, size_t v0, size_t v1, size_t i0, size_t i1) {
  MeshHash h; h.nv = v1 - v0; h.ni = i1 - i0;
  h.hP = hashF32r(b.positions, v0 * 3, v1 * 3); h.hN = hashF32r(b.normals, v0 * 3, v1 * 3); h.hU = hashF32r(b.uvs, v0 * 2, v1 * 2); h.hC = hashF32r(b.colors, v0 * 4, v1 * 4);
  std::vector<uint32_t> ix; for (size_t i = i0; i < i1; i++) ix.push_back(b.indices[i] - (uint32_t)v0);
  h.hI = hashU32(ix);
  return h;
}
static std::string cmp(const Json& w, const MeshHash& h) {
  std::string why;
  if (h.nv != (size_t)w["nv"].n) why += " nv(" + std::to_string(h.nv) + " vs " + std::to_string((size_t)w["nv"].n) + ")";
  if (h.ni != (size_t)w["ni"].n) why += " ni(" + std::to_string(h.ni) + " vs " + std::to_string((size_t)w["ni"].n) + ")";
  const char* k[5] = {"hP", "hN", "hU", "hC", "hI"}; const uint32_t v[5] = {h.hP, h.hN, h.hU, h.hC, h.hI};
  for (int i = 0; i < 5; i++) if (hx(v[i]) != w[k[i]].s) why += std::string(" ") + k[i];
  return why;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, profile, dir);
  if (std::getenv("PREPARE")) { std::fprintf(stderr, "PREPARE not wired in this test\n"); return 2; }
  loadSquareBenches(Json::parse(readFile("port/data/cities/paris-centre/places/square-benches.json")));
  for (const Json& t : index["tiles"].a) {
    std::ifstream f(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json");
    if (!f) continue;
    TileData td = adaptTile(Json::parse(readFile(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json")), idx);
    c.ingest(td);
  }
  std::ifstream g("port/golden/out/furniture-trace-" + city + ".jsonl");
  std::string line;
  std::map<std::string, std::vector<SignalHeadOut>> heads;
  int tiles = 0, okA = 0, okB = 0, nB = 0, okH = 0, bPlaced = 0, shown = 0;
  while (std::getline(g, line)) {
    const Json w = Json::parse(line);
    const std::string tile = w["tile"].s, cfg = w["cfg"].s;
    c.off = tg::offFor(cfg);
    TileBuild T = buildTile(c, tile);
    FurnitureOut F;
    furnitureS10S11(c, T, F);
    furnitureS13(c, T, F);
    tiles++;
    const std::string a = cmp(w["A"], hashRange(F.furniture, 0, F.lanternsNv, 0, F.lanternsNi));
    const std::string b = cmp(w["B"], hashRange(F.furniture, F.padsNv, F.endNv, F.padsNi, F.endNi));
    if (a.empty()) okA++; else if (shown++ < 12) std::printf("  MISMATCH %s %s S10-11:%s\n", tile.c_str(), cfg.c_str(), a.c_str());
    if (w["B"]["nv"].n > 0) nB++;
    if (b.empty()) { okB++; if (w["B"]["nv"].n > 0) bPlaced++; } else if (shown++ < 12) std::printf("  MISMATCH %s %s S13:%s\n", tile.c_str(), cfg.c_str(), b.c_str());
    auto& cum = heads[tile];  // the TS list is never cleared between configs of one tile
    cum.insert(cum.end(), F.heads.begin(), F.heads.end());
    std::string hd;
    {
      const Json& wh = w["heads"];
      if (wh.a.size() != cum.size()) hd = "count(" + std::to_string(cum.size()) + " vs " + std::to_string(wh.a.size()) + ")";
      else for (size_t i = 0; i < wh.a.size() && hd.empty(); i++) {
        const Json& h = wh.a[i]; const SignalHeadOut& m = cum[i];
        if (!numEq(h["nodeId"].n, m.nodeId, 1e-12) || !numEq(h["edgeId"].n, m.edgeId, 1e-12) || !numEq(h["facing"].n, m.facing, 1e-12) || !numEq(h["scale"].n, m.scale, 1e-12) || h["at"].a.size() != m.at.size()) hd = "head" + std::to_string(i);
        else for (size_t q = 0; q < m.at.size(); q++) for (int k = 0; k < 3; k++) if (!numEq(h["at"].a[q].a[k].n, m.at[q][k], 1e-9)) hd = "at" + std::to_string(i);
      }
    }
    if (hd.empty()) okH++; else if (shown++ < 12) std::printf("  MISMATCH %s %s heads:%s\n", tile.c_str(), cfg.c_str(), hd.c_str());
  }
  std::printf("S10-11 prefix  %d/%d  S13 signals %d/%d (%d tiles place signals)  heads %d/%d\n", okA, tiles, okB, tiles, bPlaced, okH, tiles);
  return okA == tiles && okB == tiles && okH == tiles ? 0 : 1;
}
