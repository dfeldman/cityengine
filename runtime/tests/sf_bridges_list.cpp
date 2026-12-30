// sf_bridges_list: the bridges of San Francisco as BRIDGES (touching bridge edges joined), one line each, for data/bridges-sf.txt
//   built and run on builder.internal: see build/live/notes/bridges.md, "San Francisco bridges, survey"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "bridge_structures.hpp"
#include "ground_conform.hpp"
#include "ride/ridebin.hpp"
using namespace geo;
static bool inFlat(const Flat& r, double x, double z) { bool o = false; for (size_t i = 0, n = r.size() / 2, j = n - 1; i < n; j = i++) if ((r[2*i+1] > z) != (r[2*j+1] > z) && x < (r[2*j] - r[2*i]) * (z - r[2*i+1]) / (r[2*j+1] - r[2*i+1]) + r[2*i]) o = !o; return o; }
struct Piece { PackedEdge e; std::vector<XZ> p; bool outline = false, dirt = true; double len = 0, clear = -1e9, low = 1e9, gmid = 0; double off[2] = {0, 0}; bool open[2] = {false, false}; double wet = 0, wetOver = 0; int n = 0; std::map<std::string, std::pair<double, double>> under; };
static int find(std::vector<int>& f, int i) { while (f[i] != i) i = f[i] = f[f[i]]; return i; }
int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine";
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); std::set<std::pair<int, int>> avail, in; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  const auto read = [&](int tx, int tz, int R) { std::vector<std::pair<int, int>> need; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  std::vector<Piece> P; std::set<double> seen;
  for (auto& w : avail) {
    in.clear(); read(w.first, w.second, 1);
    const auto* es = city.edgesIn.find(tileKeyStr(w.first, w.second)); if (!es) continue;
    bool some = false; for (const PackedEdge& e : *es) some = some || (e.bridge && e.heights && !seen.count(e.id)); if (!some) continue;
    std::vector<const PackedEdge*> all; std::vector<std::vector<XZ>> allP; std::set<double> have; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) if (const auto* l = city.edgesIn.find(tileKeyStr(w.first + a, w.second + b))) for (const PackedEdge& o : *l) if (have.insert(o.id).second) { all.push_back(&o); const auto q = unpackPoints(o.points); allP.push_back(std::vector<XZ>(q.begin(), q.end())); }
    std::vector<PackedRail> rails; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) if (const auto* l = city.railsIn.find(tileKeyStr(w.first + a, w.second + b))) for (const PackedRail& r : *l) rails.push_back(r);
    for (const PackedEdge& e : *es) { if (!e.bridge || !e.heights || !seen.insert(e.id).second) continue;
      Piece c; c.e = e; c.p = [&] { const auto q = unpackPoints(e.points); return std::vector<XZ>(q.begin(), q.end()); }(); const auto& p = c.p; const auto& H = *e.heights; c.outline = city.structured(e);
      double x0 = 1e30, x1 = -1e30, z0 = 1e30, z1 = -1e30; for (auto& v : p) { x0 = std::min(x0, v.x); x1 = std::max(x1, v.x); z0 = std::min(z0, v.z); z1 = std::max(z1, v.z); }
      std::vector<size_t> near; for (size_t k = 0; k < all.size(); k++) { double a0 = 1e30, a1 = -1e30, b0 = 1e30, b1 = -1e30; for (auto& v : allP[k]) { a0 = std::min(a0, v.x); a1 = std::max(a1, v.x); b0 = std::min(b0, v.z); b1 = std::max(b1, v.z); } if (a0 < x1 + 20 && a1 > x0 - 20 && b0 < z1 + 20 && b1 > z0 - 20) near.push_back(k); }
      for (size_t i = 1; i < p.size(); i++) { const double sl = std::hypot(p[i].x - p[i-1].x, p[i].z - p[i-1].z); c.len += sl; const int N = std::max(4, (int)std::ceil(sl / 1.5));
        for (int k = 0; k <= N; k++) { const double t = (double)k / N, x = p[i-1].x + (p[i].x - p[i-1].x) * t, z = p[i-1].z + (p[i].z - p[i-1].z) * t, y = H[i-1] + (H[i] - H[i-1]) * t, g = y - city.terrain->heightAt(x, z); c.clear = std::max(c.clear, g); c.low = std::min(c.low, g); c.n++;
          bool wet = false; double lv = 0; bool haveLv = false; for (const auto& b : city.water) if (!wet && inFlat(b.ring, x, z)) { bool h = false; for (const auto& r : b.holes) h = h || inFlat(r, x, z); wet = !h; if (wet && b.level) { lv = *b.level; haveLv = true; } }
          if (wet) { c.wet++; c.wetOver = std::max(c.wetOver, haveLv ? y - lv : g); }
          for (size_t m : near) { const PackedEdge* o = all[m]; if (o->id == e.id || o->tunnel || o->a == e.a || o->a == e.b || o->b == e.a || o->b == e.b) continue; const auto& q = allP[m]; for (size_t j = 1; j < q.size(); j++) { const double dx = q[j].x - q[j-1].x, dz = q[j].z - q[j-1].z, u = std::clamp(((x - q[j-1].x) * dx + (z - q[j-1].z) * dz) / std::max(1e-6, dx * dx + dz * dz), 0., 1.); if (std::hypot(q[j-1].x + dx * u - x, q[j-1].z + dz * u - z) > 1.2) continue;
              const double oy = o->heights ? (*o->heights)[j-1] + ((*o->heights)[j] - (*o->heights)[j-1]) * u : city.terrain->heightAt(x, z); if (oy > y - 0.3) continue; auto& U = c.under[(o->foot ? "path/" : "road/") + o->kind]; if (!U.first || y - oy < U.first) U.first = y - oy; U.second = std::max(U.second, o->width); } }
          for (const PackedRail& r : rails) { if (r.disused) continue; const auto q = unpackPoints(r.points); for (size_t j = 1; j < q.size(); j++) { const double dx = q[j].x - q[j-1].x, dz = q[j].z - q[j-1].z, u = std::clamp(((x - q[j-1].x) * dx + (z - q[j-1].z) * dz) / std::max(1e-6, dx * dx + dz * dz), 0., 1.); if (std::hypot(q[j-1].x + dx * u - x, q[j-1].z + dz * u - z) > 1.2) continue; const double oy = r.heights ? (*r.heights)[j-1] : city.terrain->heightAt(x, z); if (oy > y - 1.5) continue; auto& U = c.under["rail/" + r.kind]; if (!U.first || y - oy < U.first) U.first = y - oy; } } } }
      const size_t mi = p.size() / 2; c.gmid = H[mi] - city.terrain->heightAt(p[mi].x, p[mi].z);
      for (int k = 0; k < 2; k++) { const XZ v = k ? p.back() : p[0]; const double y = k ? H.back() : H[0], nd = k ? e.b : e.a; double best = 1e9; bool any = false; for (const PackedEdge* o : all) { if (o->id == e.id || (o->a != nd && o->b != nd)) continue; any = true; for (int m = 0; m < 2; m++) if ((m ? o->b : o->a) == nd) { const double h = o->heights ? (m ? o->heights->back() : o->heights->front()) : city.terrain->heightAt(v.x, v.z); if (std::fabs(y - h) < std::fabs(best)) best = y - h; } } if (best > 1e8) best = y - city.terrain->heightAt(v.x, v.z); c.off[k] = best; c.open[k] = !any; }
      P.push_back(std::move(c)); }
  }
  // join: feet at any shared node, roads of one kind and name that go straight on
  std::vector<int> f(P.size()); for (size_t i = 0; i < f.size(); i++) f[i] = (int)i; std::map<double, std::vector<int>> at; for (size_t i = 0; i < P.size(); i++) { at[P[i].e.a].push_back((int)i); at[P[i].e.b].push_back((int)i); }
  const auto dir = [&](int i, double nd) { const auto& p = P[i].p; XZ a = p[0], b = p[1]; if (P[i].e.b == nd) { a = p.back(); b = p[p.size() - 2]; } const double l = std::max(1e-6, std::hypot(b.x - a.x, b.z - a.z)); return XZ{(b.x - a.x) / l, (b.z - a.z) / l}; };
  for (auto& kv : at) for (int i : kv.second) for (int j : kv.second) { if (i >= j || P[i].e.foot != P[j].e.foot) continue; const XZ a = dir(i, kv.first), b = dir(j, kv.first); if (P[i].e.foot || (P[i].e.kind == P[j].e.kind && P[i].e.name == P[j].e.name && a.x * b.x + a.z * b.z < -0.8)) f[find(f, i)] = find(f, j); }
  std::map<int, std::vector<int>> G; for (size_t i = 0; i < P.size(); i++) G[find(f, (int)i)].push_back((int)i);
  int nf = 0, nr = 0; std::printf("cls\tlat\tlon\tlen\twidth\tkind\tname\tsurface\tpark\toutline\tpieces\tclear\tlow\twet%%\toverwater\tunder\tworstEnd\tdeadEnds\tlayer\tids\tline\n");
  for (auto& g : G) { Piece s; double wsum = 0, wet = 0, n = 0, bestL = -1, worst = 0; int dead = 0, outl = 0; std::set<int> mem(g.second.begin(), g.second.end()); std::string ids, line; int big = 0; std::set<std::string> kinds; std::string nm;
    for (int i : g.second) { const Piece& c = P[i]; s.len += c.len; wsum += c.e.width * c.len; wet += c.wet; n += c.n; s.clear = std::max(s.clear, c.clear); s.low = std::min(s.low, c.low); s.wetOver = std::max(s.wetOver, c.wetOver); outl += c.outline; if (c.len > bestL) { bestL = c.len; big = i; } kinds.insert(c.e.kind); if (nm.empty() && c.e.name) nm = *c.e.name; for (auto& u : c.under) { auto& U = s.under[u.first]; if (!U.first || u.second.first < U.first) U.first = u.second.first; U.second = std::max(U.second, u.second.second); } for (int k = 0; k < 2; k++) { if (std::fabs(c.off[k]) > std::fabs(worst)) worst = c.off[k]; dead += c.open[k]; } if (ids.size() < 60) ids += (ids.empty() ? "" : ",") + std::to_string((long)c.e.id); }
    // the middle: of the longest piece, half its length along
    const auto& p = P[big].p; double run = 0; XZ m = p[0]; for (size_t i = 1; i < p.size(); i++) { const double sl = std::hypot(p[i].x - p[i-1].x, p[i].z - p[i-1].z); if (run + sl >= bestL / 2) { const double t = (bestL / 2 - run) / std::max(1e-6, sl); m = {p[i-1].x + (p[i].x - p[i-1].x) * t, p[i-1].z + (p[i].z - p[i-1].z) * t}; break; } run += sl; }
    for (int i : g.second) { char b[80]; for (int k = 0; k < 2; k++) { const XZ v = k ? P[i].p.back() : P[i].p[0]; std::snprintf(b, sizeof b, "%.6f,%.6f;", lat0 + v.z / KZ, lon0 + v.x / KX); if (line.size() < 400) line += b; } }
    std::string un, ks; for (auto& u : s.under) { char b[90]; std::snprintf(b, sizeof b, "%s:%.1f:%.0f ", u.first.c_str(), u.second.first, u.second.second); un += b; } for (auto& k : kinds) ks += (ks.empty() ? "" : "+") + k; const PackedEdge& e = P[big].e; (e.foot ? nf : nr)++;
    std::printf("%s\t%.6f\t%.6f\t%.1f\t%.1f\t%s\t%s\t%s\t%d\t%d\t%zu\t%.2f\t%.2f\t%.0f\t%.2f\t%s\t%.2f\t%d\t%.0f\t%s\t%s\n", e.foot ? "foot" : "road", lat0 + m.z / KZ, lon0 + m.x / KX, s.len, wsum / std::max(1e-6, s.len), ks.c_str(), nm.c_str(), e.surface.c_str(), e.park, outl, g.second.size(), s.clear, s.low, 100 * wet / std::max(1., n), s.wetOver, un.empty() ? "-" : un.c_str(), worst, dead, e.layer ? *e.layer : 0., ids.c_str(), line.c_str()); }
  std::fprintf(stderr, "foot bridges %d, road bridges %d, pieces %zu\n", nf, nr, P.size());
}
