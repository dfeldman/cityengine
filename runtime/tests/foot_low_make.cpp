// foot_low_make: the low footbridges. Reads a whole city, weighs every raised foot way that OSM's `layer` lifted (what is under it, its banks, the water) and writes the
// table that ride/foot_low.hpp applies as the tiles and the ride graph load.   bin/foot_low_make CITY OUT.tsv [bridges-sf.txt]   (rows; the list goes to stdout). Run by tools/foot-low.sh
#include <cstdio>
#include <cstdlib>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "bridge_structures.hpp"
#include "ground_conform.hpp"
using namespace geo;
constexpr double OVER_WATER = 0.65, WATER_LEAST = 0.5, OVER_BANK = 0.3, CLEAR_WAY = 2.4, CLEAR_ROAD = 4.5, DEPTH = 0.45, SLOPE = 0.075, ARCH_FROM = 12, ARCH = 0.012, STEP = 2.0, BIG_WATER = 150000, LESS = 0.25, RISE = 0.3, LONG = 60, MATCH = 12, TEA = 0.05, TEA_SHORT = 0.1, TEA_MOST = 1.2;   // TEA: a garden bridge's bow, share of its length (under 10 m: TEA_SHORT)
#define IS_TEA(h) ((h) && (h)->kind == "tea-arch")
static bool inR(const Flat& r, double x, double z) { bool o = false; for (size_t i = 0, n = r.size() / 2, j = n - 1; i < n; j = i++) if ((r[2*i+1] > z) != (r[2*j+1] > z) && x < (r[2*j] - r[2*i]) * (z - r[2*i+1]) / (r[2*j+1] - r[2*i+1]) + r[2*i]) o = !o; return o; }
static double smin(double a, double b) { const double k = 0.25, h = std::max(0., k - std::fabs(a - b)) / k; return std::min(a, b) - h * h * k / 4; }   // the crest rounded
struct S { double s, x, z, old, g, req = -1e9, und = -1e9, y = 0, water = -1e9; };
struct W { const PackedEdge* e; std::vector<S> p; double len = 0; };
struct Hand { std::string id, kind, rail; double x, z, h = -1, w = 0; double edge = 0; };
int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = std::getenv("ENGINE_REPO");
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); std::vector<std::pair<int, int>> want; for (const Json& t : cd.index["tiles"].a) want.push_back({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  std::map<double, PackedEdge> E; std::vector<PackedRail> rails;
  for (size_t i = 0; i < want.size(); i += 64) { std::vector<std::pair<int, int>> need(want.begin() + i, want.begin() + std::min(want.size(), i + 64)); for (auto& lt : cd.readSome(need)) if (lt.present) { for (auto& e : lt.t.edges) if (onSurface(e)) E.emplace(e.id, e); for (auto& r : lt.t.rails) rails.push_back(r); for (auto& e : lt.t.edges) if (e.foot && e.ramp && !e.bridge && e.heights && !e.authored && !e.onModel) { e.heights.reset(); e.ramp = false; }   // the ground without the banks that carry these ramps
    city.ingest(lt.t); } }
  std::vector<Hand> hand; if (argc > 3) { std::ifstream f(argv[3]); std::string l; while (std::getline(f, l)) { if (l.empty() || l[0] == '#') continue; std::vector<std::string> q{""}; for (char ch : l) if (ch == '|') q.push_back(""); else q.back() += ch; for (auto& s : q) { while (!s.empty() && std::isspace((unsigned char)s.back())) s.pop_back(); while (!s.empty() && std::isspace((unsigned char)s[0])) s.erase(0, 1); } double la, lo; if (q.size() < 6 || std::sscanf(q[1].c_str(), "%lf,%lf", &la, &lo) != 2) { std::printf("WARNING line not understood: %s\n", l.c_str()); continue; }
    Hand h; h.id = q[0]; h.kind = q[2]; h.rail = q[5]; h.x = (lo - lon0) * KX; h.z = (la - lat0) * KZ; if (q[3] != "-") h.h = std::atof(q[3].c_str()); if (q[4] != "-") h.w = std::atof(q[4].c_str()); 
    double best = MATCH; const PackedEdge* got = nullptr; for (auto& kv : E) { const PackedEdge& e = kv.second; if (!e.bridge) continue; double L = 0; const Flat& p = e.points; for (size_t i = 2; i < p.size(); i += 2) L += std::hypot(p[i] - p[i-2], p[i+1] - p[i-1]); double s = 0; for (size_t i = 2; i < p.size(); i += 2) { const double k = std::hypot(p[i] - p[i-2], p[i+1] - p[i-1]); if (s + k >= L / 2) { const double t = (L / 2 - s) / std::max(1e-6, k), d = std::hypot(p[i-2] + (p[i] - p[i-2]) * t - h.x, p[i-1] + (p[i+1] - p[i-1]) * t - h.z); if (d < best) { best = d; got = &e; } break; } s += k; } }
    if (!got) std::printf("WARNING %s: no bridge within %.0f m of %s\n", h.id.c_str(), MATCH, q[1].c_str()); else { h.edge = got->id; std::printf("HAND\t%s\tedge %.0f\toff %.1f m\t%s\n", h.id.c_str(), got->id, best, got->foot ? "foot" : "road (not used)"); if (got->foot) hand.push_back(h); } } }
  const auto handOf = [&](double id) -> const Hand* { for (auto& h : hand) if (h.edge == id) return &h; return nullptr; };
  const auto G = [&](double x, double z) { return city.terrain->heightAt(x, z); };
  const auto lv = waterLevels(city.water, G, city.profile->water.riverDrop);
  std::map<std::pair<int, int>, std::vector<int>> wg; const double C = 50; for (size_t k = 0; k < city.water.size(); k++) { double a = 1e9, b = -1e9, c = 1e9, d = -1e9; const Flat& r = city.water[k].ring; for (size_t i = 0; i < r.size(); i += 2) { a = std::min(a, r[i]); b = std::max(b, r[i]); c = std::min(c, r[i+1]); d = std::max(d, r[i+1]); } for (int x = std::floor(a / C); x <= std::floor(b / C); x++) for (int z = std::floor(c / C); z <= std::floor(d / C); z++) wg[{x, z}].push_back((int)k); }
  const auto wet = [&](double x, double z) { auto it = wg.find({(int)std::floor(x / C), (int)std::floor(z / C)}); if (it != wg.end()) for (int k : it->second) if (inR(city.water[k].ring, x, z)) { bool h = false; for (auto& q : city.water[k].holes) h = h || inR(q, x, z); if (!h) return k; } return -1; };
  struct Seg { const PackedEdge* e; const PackedRail* r; size_t j; }; std::map<std::pair<int, int>, std::vector<Seg>> sg;
  const auto file = [&](const Flat& p, Seg s) { for (size_t j = 1; j < p.size() / 2; j++) { s.j = j; const double x0 = std::min(p[2*j-2], p[2*j]) - 15, x1 = std::max(p[2*j-2], p[2*j]) + 15, z0 = std::min(p[2*j-1], p[2*j+1]) - 15, z1 = std::max(p[2*j-1], p[2*j+1]) + 15; for (int x = std::floor(x0 / C); x <= std::floor(x1 / C); x++) for (int z = std::floor(z0 / C); z <= std::floor(z1 / C); z++) sg[{x, z}].push_back(s); } };
  for (auto& kv : E) file(kv.second.points, {&kv.second, nullptr, 0}); for (auto& r : rails) file(r.points, {nullptr, &r, 0});
  std::map<double, W> F; std::map<double, std::vector<std::pair<const PackedEdge*, bool>>> at;
  for (auto& kv : E) { const PackedEdge& e = kv.second; at[e.a].push_back({&e, false}); at[e.b].push_back({&e, true}); const Hand* hd = handOf(e.id);
    if (!e.foot || !isRaised(e) || !e.heights || e.authored || e.onModel || !e.walkStyle.empty() || (hd && hd->kind == "none") || (!hd && e.bridge && e.name && !e.name->empty())) continue;
    W w; w.e = &e; const auto& H = *e.heights; double s = 0; const size_t n = e.points.size() / 2; if (n < 2 || H.size() != n) continue;
    for (size_t j = 0; j < n; j++) { if (j) { const double dx = e.points[2*j] - e.points[2*j-2], dz = e.points[2*j+1] - e.points[2*j-1], l = std::hypot(dx, dz); const int m = std::max(1, (int)std::ceil(l / STEP)); for (int k = 1; k <= m; k++) { const double t = (double)k / m; w.p.push_back({s + l * t, e.points[2*j-2] + dx * t, e.points[2*j-1] + dz * t, H[j-1] + (H[j] - H[j-1]) * t, 0}); } s += l; } else w.p.push_back({0, e.points[0], e.points[1], H[0], 0}); }
    w.len = s; F[e.id] = std::move(w); }
  // components over shared nodes
  std::map<double, int> comp; int nc = 0; std::vector<std::vector<double>> cs;
  for (auto& kv : F) { if (comp.count(kv.first)) continue; std::vector<double> st{kv.first}; comp[kv.first] = nc; cs.push_back({}); while (!st.empty()) { const double id = st.back(); st.pop_back(); cs[nc].push_back(id); for (double nd : {F[id].e->a, F[id].e->b}) for (auto& q : at[nd]) if (F.count(q.first->id) && !comp.count(q.first->id)) { comp[q.first->id] = nc; st.push_back(q.first->id); } } nc++; }
  FILE* out = std::fopen(argc > 2 ? argv[2] : "foot_low.tsv", "w"); std::map<std::string, int> why;
  for (int c = 0; c < nc; c++) {
    std::string no; bool road = false, way = false, water = false, bridge = false; std::map<double, double> fix; std::set<double> nodes; double most = 0; bool byHand = false;
    for (double id : cs[c]) { W& w = F[id]; bridge = bridge || w.e->bridge; { const Hand* hd = handOf(id); byHand = byHand || (hd && hd->h > 0); } nodes.insert(w.e->a); nodes.insert(w.e->b);
      for (S& p : w.p) { p.g = G(p.x, p.z); const int k = wet(p.x, p.z); if (k >= 0) { water = true; p.water = lv[k]; if (city.water[k].river || city.water[k].sea || ringArea(city.water[k].ring) > BIG_WATER) no = "bigwater"; }
        if (!w.e->bridge) continue;
        for (const Seg& s : sg[{(int)std::floor(p.x / C), (int)std::floor(p.z / C)}]) { if (s.e && (s.e == w.e || (F.count(s.e->id) && !s.e->bridge && (s.e->a == w.e->a || s.e->a == w.e->b || s.e->b == w.e->a || s.e->b == w.e->b)))) continue;
          const Flat& q = s.e ? s.e->points : s.r->points; const size_t j = s.j; const double ax = q[2*j-2], az = q[2*j-1], dx = q[2*j] - ax, dz = q[2*j+1] - az, u = std::clamp(((p.x - ax) * dx + (p.z - az) * dz) / std::max(1e-6, dx * dx + dz * dz), 0., 1.), half = s.e ? s.e->width / 2 : 2; if (std::hypot(ax + dx * u - p.x, az + dz * u - p.z) > half + w.e->width / 2) continue;
          const auto& h = s.e ? s.e->heights : s.r->heights; const double y = h ? (*h)[j-1] + ((*h)[j] - (*h)[j-1]) * u : G(ax + dx * u, az + dz * u); if (y > p.old - 1.5) continue;
          if (s.r) { no = "rail"; continue; } if (!s.e->foot) road = true; else way = true; p.und = std::max(p.und, y); if (const Hand* hd = handOf(id); !hd || hd->h <= 0) p.req = std::max(p.req, y + (s.e->foot ? CLEAR_WAY : CLEAR_ROAD) + DEPTH); } } }
    if (!bridge) continue; if (cs[c].size() > 60) no = "network";
    for (double nd : nodes) { bool ground = false, deck = false, ramp = false; double h = 0; int others = 0; for (auto& q : at[nd]) { if (F.count(q.first->id)) { if (!q.first->bridge) ramp = true; others++; continue; } others++; if (isRaised(*q.first) && q.first->heights) { deck = true; h = q.second ? q.first->heights->back() : q.first->heights->front(); } else ground = true; }
      const W* w = nullptr; bool rev = false; for (double id : cs[c]) { if (F[id].e->a == nd) { w = &F[id]; rev = false; } else if (F[id].e->b == nd) { w = &F[id]; rev = true; } } const S& p = rev ? w->p.back() : w->p.front();
      if (deck) fix[nd] = h; else if (ground || ramp) { if (ground && p.old - p.g > 4) no = "high end"; fix[nd] = p.g; } else if (others == 1) { if (std::fabs(p.old - p.g) > 2.5 && !byHand) no = "dangling"; fix[nd] = p.g; } }
    if (fix.empty() && no.empty()) no = "no ground";
    std::map<double, double> Y = fix; if (no.empty()) { for (double nd : nodes) if (!Y.count(nd)) Y[nd] = fix.begin()->second; for (int it = 0; it < 2000; it++) for (double nd : nodes) if (!fix.count(nd)) { double a = 0, b = 0; for (auto& q : at[nd]) if (F.count(q.first->id)) { const double l = std::max(0.5, F[q.first->id].len); a += Y[q.second ? q.first->a : q.first->b] / l; b += 1 / l; } Y[nd] = a / b; }
      // the needed height, falling off at SLOPE along the ways
      std::map<double, double> N = Y;
      for (int it = 0; it < 60; it++) for (double id : cs[c]) { W& w = F[id]; double &a = N[w.e->a], &b = N[w.e->b]; for (const S& p : w.p) { a = std::max(a, p.req - SLOPE * p.s); b = std::max(b, p.req - SLOPE * (w.len - p.s)); } a = std::max(a, b - std::max(SLOPE * w.len, std::fabs(Y[w.e->a] - Y[w.e->b]))); b = std::max(b, a - std::max(SLOPE * w.len, std::fabs(Y[w.e->a] - Y[w.e->b]))); }
      double off = 0; for (auto& f : fix) { bool held = at[f.first].size() == 1; for (auto& q : at[f.first]) if (!F.count(q.first->id)) held = true; if (held) off = std::max(off, N[f.first] - f.second); }
      if (off > 0.05) no = "no room for ramps";
      for (double id : cs[c]) { W& w = F[id]; const double ya = N[w.e->a], yb = N[w.e->b]; const Hand* hd = handOf(id); const bool tea = IS_TEA(hd); const double arch = !w.e->bridge ? 0 : tea ? std::min(TEA_MOST, w.len * (w.len < 10 ? TEA_SHORT : TEA)) : hd && hd->h > 0 ? 0 : w.len > ARCH_FROM ? std::min(OVER_BANK, w.len * ARCH) : 0; double top = -1e9;
        for (S& p : w.p) { const double t = p.s / std::max(1e-6, w.len); double base = ya + (yb - ya) * t + arch * 4 * t * (1 - t); if (!w.e->bridge) base = w.e->kind == "steps" ? std::max(p.g, ya + (yb - ya) * t) : p.g + std::max(0., std::max(ya - w.p.front().g - SLOPE * p.s, yb - w.p.back().g - SLOPE * (w.len - p.s)));
          if (!hd || hd->h <= 0) for (const S& q : w.p) if (q.req > -1e8) base = std::max(base, q.req - SLOPE * std::fabs(q.s - p.s)); p.y = base; if (p.water > -1e8 && w.e->bridge) top = std::max(top, std::min(p.water + OVER_WATER, std::max(ya, yb) + OVER_BANK)); }
        if (tea) top = -1e9; else if (hd && hd->h > 0) { const S& m = w.p[w.p.size() / 2]; double under = m.und; for (const S& q : w.p) if (std::fabs(q.s - m.s) < 3) under = std::max(under, q.und); top = (under > -1e8 ? under : m.water > -1e8 ? m.water : m.g) + hd->h; }
        if (w.e->bridge && top > -1e8) for (S& p : w.p) p.y = std::max(p.y, smin(smin(ya + SLOPE * p.s, yb + SLOPE * (w.len - p.s)), top));   // up at a walkable slope, level over the water, down again
      } }
    double before = 0, after = 0, rise = 0; const std::vector<double>& ids = cs[c]; for (double id : ids) for (const S& p : F[id].p) { if (F[id].e->bridge) { before = std::max(before, p.old - (p.water > -1e8 ? p.water : p.g)); after = std::max(after, p.y - (p.water > -1e8 ? p.water : p.g)); } most = std::max(most, p.old - p.y); rise = std::max(rise, p.y - p.old); }
    const char* cls = road ? "road" : way ? "way" : water ? "water" : "land"; if (!byHand) { if (no.empty() && most < LESS && rise < LESS) no = "right already"; if (no.empty() && (most < rise || rise > RISE)) no = "would rise"; double L = 0; for (double id : ids) if (F[id].e->bridge) L += F[id].len; if (no.empty() && L > LONG && !water && !way && !road) no = "long"; }
    double steep = 0; if (no.empty()) for (double id : ids) { const W& w = F[id]; if (w.e->kind != "steps" && w.e->bridge) for (size_t i = 1; i < w.p.size(); i++) if (w.p[i].s - w.p[i-1].s > 0.3) { steep = std::max(steep, std::fabs(w.p[i].y - w.p[i-1].y) / (w.p[i].s - w.p[i-1].s)); } }
    if (no.empty() && !byHand && steep > 0.082) no = "steep";
    const S& m = F[ids[0]].p[F[ids[0]].p.size() / 2]; double L = 0; std::string il; for (double id : ids) { if (F[id].e->bridge) L += F[id].len; if (il.size() < 60) il += std::to_string((long)id) + (F[id].e->bridge ? "," : "r,"); }
    why[std::string(cls) + "\t" + (no.empty() ? "CHANGED" : no)]++;
    std::printf("C\t%s\t%s\tn%zu\tL%.0f\tbefore %.2f\tafter %.2f\tdown %.2f\tup %.2f\tslope %.3f\t%.6f,%.6f\t%s\n", cls, no.empty() ? "CHANGED" : no.c_str(), ids.size(), L, before, after, most, rise, steep, lat0 + m.z / KZ, lon0 + m.x / KX, il.c_str());
    { bool gone = false; for (double id : ids) if (const Hand* h = handOf(id)) gone = gone || h->kind == "gone";   // neither drawn nor ridden: the deck and all that leads up to it
      if (gone) { for (double id : ids) { const W& w = F[id]; std::fprintf(out, "%.0f 0 %.2f %.2f %.2f %.2f %.2f %.2f %.2f gone 0.00 - 0.00:%.3f %.2f:%.3f\n", id, w.len, w.p.front().old, w.p.back().old, w.p.front().x, w.p.front().z, w.p.back().x, w.p.back().z, w.p.front().old, w.len, w.p.back().old); std::printf("HAND\tgone\t%.0f\n", id); } continue; } }
    if (const char* d = std::getenv("SHOW")) for (double id : ids) if (("," + std::string(d) + ",").find("," + std::to_string((long)id) + ",") != std::string::npos) for (double i2 : ids) { std::printf("  %.0f %s %s w%.1f %s:", i2, F[i2].e->kind.c_str(), F[i2].e->bridge ? "bridge" : "ramp", F[i2].e->width, F[i2].e->surface.c_str()); for (const S& p : F[i2].p) std::printf(" [%.1f old%.2f g%.2f w%.2f r%.2f y%.2f]", p.s, p.old, p.g, std::max(-99., p.water), std::max(-99., p.req), p.y); std::printf(" mid %.1f,%.1f from %.1f,%.1f to %.1f,%.1f nodes %.0f %.0f\n", F[i2].p[F[i2].p.size()/2].x, F[i2].p[F[i2].p.size()/2].z, F[i2].p.front().x, F[i2].p.front().z, F[i2].p.back().x, F[i2].p.back().z, F[i2].e->a, F[i2].e->b); }
    if (!no.empty()) { for (double id : ids) if (const Hand* h = handOf(id)) std::printf("WARNING %s: heights left (%s), kind only\n", h->id.c_str(), no.c_str()); }
    for (double id : ids) { const W& w = F[id]; const Hand* h = handOf(id); if (!no.empty() && !h) continue; bool flat = !w.e->bridge && no.empty(); for (const S& p : w.p) flat = flat && std::fabs(p.y - p.g) < 0.12;
      std::fprintf(out, "%.0f %d %.2f %.2f %.2f %.2f %.2f %.2f %.2f %s %.2f %s", id, flat ? 1 : 0, w.len, w.p.front().old, w.p.back().old, w.p.front().x, w.p.front().z, w.p.back().x, w.p.back().z, h ? h->kind.c_str() : "-", h ? h->w : 0., h && !h->rail.empty() ? h->rail.c_str() : "-");
      for (size_t i = 0; i < w.p.size(); i++) { const double y = flat ? w.p[i].g : no.empty() ? w.p[i].y : w.p[i].old; if (!flat && i && i + 1 < w.p.size()) { const S &a = w.p[i-1], &b = w.p[i+1]; const double ya = no.empty() ? a.y : a.old, yb = no.empty() ? b.y : b.old; if (w.p.size() > 40 && std::fabs(ya + (yb - ya) * (w.p[i].s - a.s) / std::max(1e-6, b.s - a.s) - y) < 0.0005) continue; } std::fprintf(out, " %.2f:%.3f", w.p[i].s, y); } std::fprintf(out, "\n"); }
  }
  for (auto& kv : why) std::printf("SUM\t%s\t%d\n", kv.first.c_str(), kv.second);
}
