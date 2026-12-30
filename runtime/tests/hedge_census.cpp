// hedge_census.cpp — what of the garden planting stands on a path, cycleway, road or paved area, over every tile of a city (geo/hedge_clear.hpp).
// Judged at the way's own half width (no margin), so it does not grade the cure by its own rule. NOHEDGECUT=1: without the cure.
//   hedge_census paris-centre   (repo root)   DUMP=file: every drawn hedge piece "x z x2 z2 w"
#include "tile_full.hpp"
#include "compare.hpp"
#include <fstream>
#include "veg/trees.hpp"
#include <algorithm>
using namespace geo;

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini", dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, profile, dir);
  loadSquareBenches(Json::parse(readFile("runtime/data/cities/paris-centre/places/square-benches.json")));
  std::vector<std::string> keys; std::map<std::string, TileData> data;
  for (const Json& t : index["tiles"].a) {
    const std::string fn = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(fn)) continue;
    TileData td = adaptTile(Json::parse(readFile(fn)), idx);
    c.ingest(td); keys.push_back(td.key); data[td.key] = td;
  }
  const double S = 0.1;
  struct Tot { double drawn = 0, on = 0; };
  std::map<std::string, Tot> tot;                                    // "where|what|by"
  std::map<std::string, std::pair<double, std::string>> cells;        // 40 m cells
  const char* KIND[4] = {"path", "cycleway", "road", "paved area"};
  const char* dumpf = std::getenv("DUMP");
  FILE* dump = dumpf ? std::fopen(dumpf, "w") : nullptr;
  for (const std::string& k : keys) {
    std::vector<hz::Seen> seen; hz::ctx().seen = &seen; hz::ctx().ways.clear(); hz::ctx().paved.clear(); hz::ctx().grid.clear();
    FurnitureOut F; std::string err;
    TileBuild T; groundPrologue(c, T, k); for (const PackedEdge* e : T.aroundEdges) if (!c.raisedIds.has(e->id)) F.kerbEdges.push_back(*e); gardenSection(c, T, F);   // the garden section alone: minutes less
    auto onWhat = [&](double x, double z) -> int {
      double cx, cz;
      for (const hz::Way& w : hz::ctx().at(x, z)) if (hz::wayDist(w, x, z, cx, cz) < w.half - 0.02) return w.kind;
      return hz::inPaved(x, z) ? 3 : -1;
    };
    auto note = [&](double x, double z, const std::string& what, const std::string& by, double amount) {
      std::string where = city == "san-francisco" ? "SF" : "Paris";
      const LatLon ll = c.proj->toLatLon({x, z});
      if (city == "paris-centre" && ll.lat > 48.845 && ll.lat < 48.881 && ll.lon > 2.205 && ll.lon < 2.272) where = "Bois";
      if (hz::inFormal(x, z)) where += " formal";
      const int kind = onWhat(x, z);
      tot[where + "|" + what + "|" + by].drawn += amount;
      if (kind < 0) return;
      tot[where + "|" + what + "|" + by].on += amount;
      tot[where + "|" + what + "|on " + KIND[kind]].on += amount;
      auto& cell = cells[std::to_string((int)std::floor(x / 40)) + "," + std::to_string((int)std::floor(z / 40))];
      cell.first += amount;
      if (cell.second.empty()) { char b[160]; double wb = 0, cx, cz; for (const hz::Way& w : hz::ctx().at(x, z)) if (hz::wayDist(w, x, z, cx, cz) < w.half) { wb = std::fmod(std::atan2(w.bx - w.ax, w.bz - w.az) * 180 / M_PI + 360, 360); break; } std::snprintf(b, sizeof b, "%s ll=%.6f,%.6f wb=%.0f x=%.0f z=%.0f %s %s on %s", where.c_str(), ll.lat, ll.lon, wb, x, z, by.c_str(), what.c_str(), KIND[kind]); cell.second = b; }
    };
    for (const hz::Seen& s : seen) {
      if (s.what == 0) {
        if (dump) std::fprintf(dump, "%.2f %.2f %.2f %.2f %.2f %s\n", s.x, s.z, s.x + s.ux * s.len, s.z + s.uz * s.len, s.w, s.src);
        for (double a = S / 2; a < s.len; a += S) {
          const double x = s.x + s.ux * a, z = s.z + s.uz * a, side = s.w / 2 - 0.05;
          double px = x, pz = z;
          for (double q : {0.0, side, -side}) { px = x - s.uz * q; pz = z + s.ux * q; if (onWhat(px, pz) >= 0) break; }
          if (onWhat(px, pz) < 0) { px = x; pz = z; }
          note(px, pz, "hedge m", s.src, S);
        }
      } else note(s.x, s.z, s.what == 1 ? "bushes" : "bed m2", s.src, s.what == 1 ? 1 : 0.16);
    }
    const TileData& td = data[k];
    for (const auto& p : veg::unpackPlantings(td.plantings, td.plantingY ? &*td.plantingY : nullptr)) note(p.x, p.z, "trees", "planted", 1);
    for (size_t i = 0; i + 1 < td.trees.size(); i += 2) note(td.trees[i], td.trees[i + 1], "trees", "osm", 1);
  }
  if (dump) std::fclose(dump);
  for (const auto& kv : tot) std::printf("%-48s drawn %9.0f  on %8.1f\n", kv.first.c_str(), kv.second.drawn, kv.second.on);
  std::vector<std::pair<double, std::string>> worst;
  for (const auto& kv : cells) if (kv.second.second.find("trees") == std::string::npos) worst.push_back(kv.second);
  std::sort(worst.rbegin(), worst.rend());
  int b = 0, o = 0;
  for (const auto& w : worst) { const bool bois = w.second.rfind("Bois", 0) == 0; if ((bois ? b : o) >= 10) continue; (bois ? b : o)++; std::printf("worst %.0f  %s\n", w.first, w.second.c_str()); }
}
