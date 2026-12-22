// map_data.cpp — the v3 bake read for the map. Only the parts it needs are parsed (the index is 10 MB, most of it quay walls).
#include <zlib.h>
#undef FAR
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include "datafs.hpp"
#include "earcut.hpp"
#include "json.hpp"
#include "map_data.hpp"
namespace app::map {
using geo::Json;

// ---- finding a value in a JSON text without building the whole tree ----
struct Span { const char* a = nullptr; const char* b = nullptr; explicit operator bool() const { return a; } };
static const char* ws(const char* p, const char* e) { while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; return p; }
static const char* skipStr(const char* p, const char* e) { for (p++; p < e && *p != '"'; p++) if (*p == '\\') p++; return p < e ? p + 1 : e; }
static const char* skipValue(const char* p, const char* e) {
  p = ws(p, e); if (p >= e) return e; if (*p == '"') return skipStr(p, e);
  if (*p != '{' && *p != '[') { while (p < e && *p != ',' && *p != '}' && *p != ']') p++; return p; }
  int d = 0; while (p < e) { const char c = *p; if (c == '"') { p = skipStr(p, e); continue; } if (c == '{' || c == '[') d++; else if (c == '}' || c == ']') { if (!--d) return p + 1; } p++; }
  return e;
}
static Span member(Span obj, const char* key) {
  if (!obj) return {}; const char* p = ws(obj.a, obj.b); if (p >= obj.b || *p != '{') return {}; p++; const size_t n = std::strlen(key);
  while (true) {
    p = ws(p, obj.b); if (p >= obj.b || *p != '"') return {};
    const char* ke = skipStr(p, obj.b); const bool hit = (size_t)(ke - p) == n + 2 && !std::memcmp(p + 1, key, n);
    p = ws(ke, obj.b); if (p < obj.b && *p == ':') p++; p = ws(p, obj.b);
    const char* v = skipValue(p, obj.b); if (hit) return {p, v};
    p = ws(v, obj.b); if (p < obj.b && *p == ',') p++;
  }
}
static Json parse(Span s) { return s ? Json::parse(std::string(s.a, s.b)) : Json(); }
/** each element of an array parsed on its own, so a big array never stands as one tree */
template <class F> static void each(Span arr, F f) {
  if (!arr || *arr.a != '[') return; const char* p = arr.a + 1;
  while (true) { p = ws(p, arr.b); if (p >= arr.b || *p == ']') return; const char* v = skipValue(p, arr.b); f(Span{p, v}); p = ws(v, arr.b); if (p < arr.b && *p == ',') p++; }
}
/** numbers of a flat JSON array, without a tree */
static void numbers(Span s, std::vector<float>& out, double scale = 1) {
  if (!s) return; for (const char* p = s.a; p < s.b;) { if (*p == '-' || (*p >= '0' && *p <= '9')) { char* end; out.push_back((float)(std::strtod(p, &end) * scale)); p = end; } else p++; }
}

void Grid::add(uint32_t i, float x0, float z0, float x1, float z1) {
  for (int cz = (int)std::floor(z0 / CELL); cz <= (int)std::floor(z1 / CELL); cz++) for (int cx = (int)std::floor(x0 / CELL); cx <= (int)std::floor(x1 / CELL); cx++) cells[key(cx, cz)].push_back(i);
}
void Grid::find(float x0, float z0, float x1, float z1, std::vector<uint32_t>& out) const {
  out.clear(); const int a = (int)std::floor(x0 / CELL), b = (int)std::floor(x1 / CELL), c = (int)std::floor(z0 / CELL), d = (int)std::floor(z1 / CELL);
  auto put = [&](const std::vector<uint32_t>& v) { out.insert(out.end(), v.begin(), v.end()); };
  if ((double)(b - a + 1) * (d - c + 1) > (double)cells.size()) { for (auto& kv : cells) put(kv.second); }
  else for (int z = c; z <= d; z++) for (int x = a; x <= b; x++) { auto it = cells.find(key(x, z)); if (it != cells.end()) put(it->second); }
  std::sort(out.begin(), out.end()); out.erase(std::unique(out.begin(), out.end()), out.end());
}

void triangulate(Area& a) {
  a.x0 = a.z0 = 1e9f; a.x1 = a.z1 = -1e9f; std::vector<double> d(a.ring.begin(), a.ring.end()); std::vector<uint32_t> h(a.holeAt.begin(), a.holeAt.end());
  for (size_t i = 0; i + 1 < a.ring.size(); i += 2) { a.x0 = std::min(a.x0, a.ring[i]); a.x1 = std::max(a.x1, a.ring[i]); a.z0 = std::min(a.z0, a.ring[i + 1]); a.z1 = std::max(a.z1, a.ring[i + 1]); }
  if (a.ring.size() >= 6) a.tri = geo::earcut(d, h, 2);
}
// holes are given as vertex indices into the ring (u16: a tile or bay ring never has 65k points)
static void addHole(Area& a, const std::vector<float>& h) { if (h.size() < 6 || a.ring.size() / 2 > 65535) return; a.holeAt.push_back((uint16_t)(a.ring.size() / 2)); a.ring.insert(a.ring.end(), h.begin(), h.end()); }

size_t Base::bytes() const {
  size_t n = pts.capacity() * 4 + lines.capacity() * sizeof(Line);
  for (auto& g : grid) for (auto& c : g.cells) n += c.second.capacity() * 4 + 48;
  for (auto& s : names) n += s.capacity() + sizeof s;
  for (auto& c : chains) n += sizeof c + c.pts.capacity() * 4;
  for (auto* v : {&water, &greens}) for (auto& a : *v) n += sizeof a + a.ring.capacity() * 4 + a.tri.capacity() * 4;
  return n;
}

// ---- hand lists: what the bake has no whole-city form of ----
struct Spot { const char* region; const char* name; double lat, lon; Kind kind; unsigned char rank; };
static const Spot SPOTS[] = {
  {"paris", "Le Marais", 48.8590, 2.3600, DISTRICT, 5}, {"paris", "Montmartre", 48.8872, 2.3388, DISTRICT, 6}, {"paris", "Quartier Latin", 48.8480, 2.3450, DISTRICT, 5}, {"paris", "Saint-Germain-des-Prés", 48.8535, 2.3330, DISTRICT, 4},
  {"paris", "Belleville", 48.8720, 2.3850, DISTRICT, 4}, {"paris", "Bastille", 48.8532, 2.3725, DISTRICT, 3}, {"paris", "Montparnasse", 48.8420, 2.3220, DISTRICT, 4}, {"paris", "La Défense", 48.8918, 2.2410, DISTRICT, 6},
  {"paris", "Batignolles", 48.8865, 2.3160, DISTRICT, 3}, {"paris", "Passy", 48.8575, 2.2780, DISTRICT, 3}, {"paris", "Pigalle", 48.8822, 2.3372, DISTRICT, 2}, {"paris", "Auteuil", 48.8480, 2.2630, DISTRICT, 3},
  {"paris", "Neuilly-sur-Seine", 48.8846, 2.2690, DISTRICT, 6}, {"paris", "Boulogne-Billancourt", 48.8370, 2.2400, DISTRICT, 6}, {"paris", "Saint-Cloud", 48.8450, 2.2100, DISTRICT, 5}, {"paris", "Issy-les-Moulineaux", 48.8230, 2.2700, DISTRICT, 5},
  {"paris", "Versailles", 48.8030, 2.1300, DISTRICT, 6}, {"paris", "Montrouge", 48.8170, 2.3190, DISTRICT, 3}, {"paris", "Ivry-sur-Seine", 48.8150, 2.3870, DISTRICT, 3},
  {"paris", "Bois de Boulogne", 48.8625, 2.2492, PARK, 8}, {"paris", "Jardin des Tuileries", 48.8635, 2.3275, PARK, 6}, {"paris", "Jardin du Luxembourg", 48.8467, 2.3372, PARK, 6}, {"paris", "Champ de Mars", 48.8556, 2.2986, PARK, 6},
  {"paris", "Parc des Buttes-Chaumont", 48.8800, 2.3828, PARK, 6}, {"paris", "Parc Monceau", 48.8797, 2.3090, PARK, 4}, {"paris", "Jardin des Plantes", 48.8438, 2.3597, PARK, 4}, {"paris", "Parc Montsouris", 48.8222, 2.3383, PARK, 4},
  {"paris", "Parc de la Villette", 48.8938, 2.3900, PARK, 4}, {"paris", "Parc de Saint-Cloud", 48.8350, 2.2100, PARK, 7}, {"paris", "Parc de Versailles", 48.8110, 2.1000, PARK, 8}, {"paris", "Parc André Citroën", 48.8413, 2.2748, PARK, 3},
  {"san-francisco", "Downtown", 37.7890, -122.4010, DISTRICT, 6}, {"san-francisco", "Chinatown", 37.7943, -122.4064, DISTRICT, 5}, {"san-francisco", "North Beach", 37.8020, -122.4100, DISTRICT, 5}, {"san-francisco", "SoMa", 37.7800, -122.4020, DISTRICT, 6},
  {"san-francisco", "Mission District", 37.7600, -122.4150, DISTRICT, 6}, {"san-francisco", "Castro", 37.7620, -122.4350, DISTRICT, 4}, {"san-francisco", "Haight-Ashbury", 37.7700, -122.4465, DISTRICT, 4}, {"san-francisco", "Richmond District", 37.7800, -122.4830, DISTRICT, 6},
  {"san-francisco", "Sunset District", 37.7530, -122.4930, DISTRICT, 6}, {"san-francisco", "Marina", 37.8025, -122.4380, DISTRICT, 4}, {"san-francisco", "Pacific Heights", 37.7925, -122.4350, DISTRICT, 4}, {"san-francisco", "Nob Hill", 37.7930, -122.4150, DISTRICT, 3},
  {"san-francisco", "Russian Hill", 37.8010, -122.4190, DISTRICT, 3}, {"san-francisco", "Potrero Hill", 37.7590, -122.4000, DISTRICT, 4}, {"san-francisco", "Noe Valley", 37.7500, -122.4330, DISTRICT, 3}, {"san-francisco", "Bernal Heights", 37.7400, -122.4150, DISTRICT, 3},
  {"san-francisco", "Western Addition", 37.7815, -122.4320, DISTRICT, 3}, {"san-francisco", "Mission Bay", 37.7705, -122.3910, DISTRICT, 3}, {"san-francisco", "Sausalito", 37.8575, -122.4850, DISTRICT, 6}, {"san-francisco", "Twin Peaks", 37.7529, -122.4476, PARK, 4},
  {"san-francisco", "Golden Gate Park", 37.7694, -122.4833, PARK, 8}, {"san-francisco", "Presidio", 37.7983, -122.4662, PARK, 8}, {"san-francisco", "Lincoln Park", 37.7840, -122.5010, PARK, 5}, {"san-francisco", "Dolores Park", 37.7596, -122.4269, PARK, 4},
  {"san-francisco", "Buena Vista Park", 37.7684, -122.4415, PARK, 4}, {"san-francisco", "Angel Island", 37.8610, -122.4300, PARK, 5}, {"san-francisco", "Alcatraz", 37.8267, -122.4233, DISTRICT, 6},
  {"san-francisco", "San Francisco Bay", 37.8160, -122.3850, WATER, 8}, {"san-francisco", "Golden Gate", 37.8130, -122.4850, WATER, 7}, {"san-francisco", "Pacific Ocean", 37.7600, -122.5200, WATER, 8},
};
// coarse outlines of the big parks no whole-city file holds (lat, lon); gone once the tiles' own areas are in
static const double BOULOGNE[] = {48.8780, 2.2560, 48.8760, 2.2780, 48.8660, 2.2745, 48.8560, 2.2640, 48.8460, 2.2575, 48.8455, 2.2420, 48.8540, 2.2280, 48.8700, 2.2310};
static const double PRESIDIO[] = {37.8065, -122.4750, 37.8050, -122.4480, 37.7880, -122.4472, 37.7880, -122.4850, 37.7935, -122.4855};
static const double LINCOLN[] = {37.7875, -122.5060, 37.7875, -122.4935, 37.7802, -122.4935, 37.7800, -122.5120};
struct Outline { const char* region; const double* p; int n; };
static const Outline OUTLINES[] = {{"paris", BOULOGNE, 8}, {"san-francisco", PRESIDIO, 5}, {"san-francisco", LINCOLN, 4}};

static Cls classOf(const std::string& k) {
  auto has = [&](const char* p) { return k.compare(0, std::strlen(p), p) == 0; };
  if (has("motorway") || has("trunk")) return MOTORWAY; if (has("primary")) return PRIMARY; if (has("secondary")) return SECONDARY; if (has("tertiary")) return TERTIARY;
  if (k == "residential" || k == "unclassified" || k == "living_street" || k == "road") return RESIDENTIAL; if (k == "pedestrian") return PEDESTRIAN; if (k == "service") return SERVICE; if (k == "cycleway") return CYCLEWAY;
  return FOOTWAY;
}

static std::string readIndex(const std::string& dir) { std::string s; geo::datafs::read(dir + "/index.json", s); return s; }
bool readOrigin(const std::string& root, const std::string& city, geo::LatLon& o) {
  const std::string s = readIndex(root + "/public/cities/" + city + "/v3"); if (s.empty()) return false;
  const Json j = parse(member({s.data(), s.data() + s.size()}, "origin")); if (!j.has("lat")) return false; o = {j["lat"].n, j["lon"].n}; return true;
}

/** ride-bike.bin's columns straight into float lines (ridebin.hpp's decodeRide builds a string-laden edge per row: several times the memory) */
static void loadStreets(Base& b) {
  std::string bin, side; if (!geo::datafs::read(b.dir + "/ride-bike.bin", bin) || !geo::datafs::read(b.dir + "/ride-bike.side.json", side)) return;
  const Json j = Json::parse(side);
  auto col = [&](const char* name, size_t& len, std::string& kind) -> const unsigned char* {
    for (const Json& c : j["cols"].a) if (c["name"].s == name) { kind = c["kind"].s; len = (size_t)c["len"].n; const size_t off = (size_t)c["off"].n, w = kind == "f64" ? 8 : kind == "u16" ? 2 : kind == "u8" ? 1 : 4; return off + len * w <= bin.size() ? (const unsigned char*)bin.data() + off : nullptr; }
    len = 0; return nullptr; };
  auto at = [](const unsigned char* p, const std::string& k, size_t i) -> double {
    if (k == "f32") { float v; std::memcpy(&v, p + i * 4, 4); return v; } if (k == "u32") { uint32_t v; std::memcpy(&v, p + i * 4, 4); return v; } if (k == "i32") { int32_t v; std::memcpy(&v, p + i * 4, 4); return v; }
    if (k == "f64") { double v; std::memcpy(&v, p + i * 8, 8); return v; } if (k == "u16") { uint16_t v; std::memcpy(&v, p + i * 2, 2); return v; } return p[i]; };
  struct Col { const unsigned char* p; std::string k; size_t n; } px, pz, po, nm, kd, fl;
  auto get = [&](Col& c, const char* n) { c.p = col(n, c.n, c.k); return c.p != nullptr; };
  if (!get(px, "px") || !get(pz, "pz") || !get(po, "pOff") || !get(kd, "d:kind") || !get(nm, "d:name") || !get(fl, "flags")) return;
  std::vector<Cls> kinds; for (const Json& k : j["dicts"]["kind"].a) kinds.push_back(classOf(k.s));
  for (const Json& k : j["dicts"]["name"].a) b.names.push_back(k.s);
  int bridgeBit = -1, tunnelBit = -1; for (size_t i = 0; i < j["flags"].a.size(); i++) { if (j["flags"][i].s == "bridge") bridgeBit = (int)i; if (j["flags"][i].s == "tunnel") tunnelBit = (int)i; }
  b.pts.reserve(px.n * 2); for (size_t i = 0; i < px.n; i++) { b.pts.push_back((float)at(px.p, px.k, i)); b.pts.push_back((float)at(pz.p, pz.k, i)); }
  const size_t E = po.n - 1; b.lines.reserve(E); b.x0 = b.z0 = 1e9f; b.x1 = b.z1 = -1e9f;
  for (size_t e = 0; e < E; e++) {
    const size_t p0 = (size_t)at(po.p, po.k, e), p1 = (size_t)at(po.p, po.k, e + 1); if (p1 < p0 + 2 || p1 > px.n) continue;
    const int kv = (int)at(kd.p, kd.k, e), nv = (int)at(nm.p, nm.k, e); const uint32_t f = (uint32_t)at(fl.p, fl.k, e);
    Line l{(uint32_t)p0, (uint16_t)std::min<size_t>(65535, p1 - p0), kv > 0 && kv <= (int)kinds.size() ? kinds[kv - 1] : FOOTWAY,
           (uint8_t)((bridgeBit >= 0 && (f >> bridgeBit & 1) ? L_BRIDGE : 0) | (tunnelBit >= 0 && (f >> tunnelBit & 1) ? L_TUNNEL : 0)), nv > 0 && nv <= (int)b.names.size() ? nv - 1 : -1, 1e9f, 1e9f, -1e9f, -1e9f};
    for (size_t p = p0; p < p0 + l.n; p++) { l.x0 = std::min(l.x0, b.pts[p * 2]); l.x1 = std::max(l.x1, b.pts[p * 2]); l.z0 = std::min(l.z0, b.pts[p * 2 + 1]); l.z1 = std::max(l.z1, b.pts[p * 2 + 1]); }
    b.x0 = std::min(b.x0, l.x0); b.x1 = std::max(b.x1, l.x1); b.z0 = std::min(b.z0, l.z0); b.z1 = std::max(b.z1, l.z1);
    b.grid[l.cls <= SECONDARY ? 0 : l.cls <= RESIDENTIAL || l.cls == CYCLEWAY ? 1 : 2].add((uint32_t)b.lines.size(), l.x0, l.z0, l.x1, l.z1);
    b.lines.push_back(l);
  }
}

/** same-named edges joined end to end: a label needs a long run, and search one place per street */
static void buildChains(Base& b, std::vector<Place>& places) {
  std::vector<std::vector<uint32_t>> byName(b.names.size());
  for (size_t i = 0; i < b.lines.size(); i++) if (b.lines[i].name >= 0) byName[b.lines[i].name].push_back((uint32_t)i);
  auto node = [&](uint32_t p) { return (uint64_t)(uint32_t)(int32_t)std::lround(b.pts[p * 2] * 4) << 32 | (uint32_t)(int32_t)std::lround(b.pts[p * 2 + 1] * 4); };
  constexpr float SAME_STREET = 900;   // metres: two runs of a name farther apart are two streets
  for (size_t n = 0; n < byName.size(); n++) {
    const auto& ls = byName[n]; if (ls.empty()) continue;
    std::unordered_multimap<uint64_t, uint32_t> ends; std::vector<char> used(ls.size(), 0);
    for (size_t i = 0; i < ls.size(); i++) { const Line& l = b.lines[ls[i]]; ends.emplace(node(l.first), (uint32_t)i); ends.emplace(node(l.first + l.n - 1), (uint32_t)i); }
    const size_t chain0 = b.chains.size();
    for (size_t s = 0; s < ls.size(); s++) {
      if (used[s]) continue; used[s] = 1;
      const Line& l = b.lines[ls[s]]; std::vector<uint32_t> run; for (int k = 0; k < l.n; k++) run.push_back(l.first + k);
      for (int side = 0; side < 2; side++) {
        while (true) {
          const uint32_t tail = run.back(); auto r = ends.equal_range(node(tail)); bool grew = false;
          for (auto it = r.first; it != r.second && !grew; ++it) {
            if (used[it->second]) continue; const Line& m = b.lines[ls[it->second]];
            const bool fwd = node(m.first) == node(tail); const uint32_t a = fwd ? m.first + 1 : m.first + m.n - 2;
            // only a continuation: not a turn back (a dual carriageway's other side)
            const uint32_t prev = run[run.size() - 2]; const float ax = b.pts[tail * 2] - b.pts[prev * 2], az = b.pts[tail * 2 + 1] - b.pts[prev * 2 + 1], cx = b.pts[a * 2] - b.pts[tail * 2], cz = b.pts[a * 2 + 1] - b.pts[tail * 2 + 1];
            if (ax * cx + az * cz < 0) continue;
            used[it->second] = 1; grew = true; for (int k = 1; k < m.n; k++) run.push_back(fwd ? m.first + k : m.first + m.n - 1 - k);
          }
          if (!grew) break;
        }
        std::reverse(run.begin(), run.end());
      }
      Chain c{(int32_t)n, l.cls, {}, 0, 1e9f, 1e9f, -1e9f, -1e9f}; c.pts.reserve(run.size() * 2);
      for (uint32_t p : run) { const float x = b.pts[p * 2], z = b.pts[p * 2 + 1]; if (!c.pts.empty()) c.len += std::hypot(x - c.pts[c.pts.size() - 2], z - c.pts.back()); c.pts.push_back(x); c.pts.push_back(z); c.x0 = std::min(c.x0, x); c.x1 = std::max(c.x1, x); c.z0 = std::min(c.z0, z); c.z1 = std::max(c.z1, z); }
      b.chains.push_back(std::move(c));
    }
    // search: one row per cluster of chains, at the middle of its longest
    std::vector<size_t> order; for (size_t i = chain0; i < b.chains.size(); i++) order.push_back(i);
    std::sort(order.begin(), order.end(), [&](size_t a, size_t c) { return b.chains[a].len > b.chains[c].len; });
    std::vector<const Chain*> heads;
    for (size_t i : order) {
      const Chain& c = b.chains[i]; bool near = false; for (const Chain* h : heads) near |= c.x0 < h->x1 + SAME_STREET && c.x1 > h->x0 - SAME_STREET && c.z0 < h->z1 + SAME_STREET && c.z1 > h->z0 - SAME_STREET;
      if (near) continue; heads.push_back(&c);
      float left = c.len / 2; size_t k = 0; while (k + 3 < c.pts.size()) { const float d = std::hypot(c.pts[k + 2] - c.pts[k], c.pts[k + 3] - c.pts[k + 1]); if (d >= left) break; left -= d; k += 2; }
      Place p; p.name = b.names[n]; p.x = c.pts[k]; p.z = c.pts[k + 1]; p.kind = STREET; p.rank = c.cls <= SECONDARY ? 3 : 2; p.detail = "Street"; prepare(p, ""); places.push_back(std::move(p));
    }
  }
}

std::shared_ptr<Base> loadBase(const std::string& root, const std::string& city, std::vector<Place>& places) {
  auto bp = std::make_shared<Base>(); Base& b = *bp; b.city = city; b.dir = root + "/public/cities/" + city + "/v3";
  geo::LatLon o;
  {
    const std::string idx = readIndex(b.dir); if (idx.empty()) return nullptr; const Span all{idx.data(), idx.data() + idx.size()};
    const Json org = parse(member(all, "origin")); o = b.origin = {org["lat"].n, org["lon"].n};
    b.region = parse(member(all, "region")).s; b.tileSize = parse(member(all, "tile")).num(200); b.zFloor = parse(member(all, "zFloor")).num(0);
    each(member(all, "tiles"), [&](Span s) { b.tiles.insert({(int)parse(member(s, "tx")).n, (int)parse(member(s, "ty")).n}); });
    const Json box = parse(member(all, "box")); if (box.has("x0")) { b.bx0 = (float)box["x0"].n; b.bx1 = (float)box["x1"].n; b.bz0 = (float)box["z0"].n; b.bz1 = (float)box["z1"].n; }
    const Span legacy = member(all, "legacy");
    each(member(legacy, "water"), [&](Span s) {
      Area a{A_WATER, {}, {}, {}, 0, 0, 0, 0}; numbers(member(s, "ring"), a.ring);
      each(member(s, "holes"), [&](Span h) { std::vector<float> r; numbers(h, r); addHole(a, r); });
      triangulate(a); if (!a.tri.empty()) b.water.push_back(std::move(a)); });
    each(member(all, "zones"), [&](Span s) {
      const Json ref = parse(member(s, "ref")); const std::string& r = ref.s;
      const bool garden = r.compare(0, 14, "garden-trails-") == 0;
      if (!garden && r != "ggp" && r != "panhandle") return;   // (the other zones are bake boxes, not park outlines)
      Area a{A_PARK, {}, {}, {}, 0, 0, 0, 0}; numbers(member(s, "ring"), a.ring, 0.01); triangulate(a); if (!a.tri.empty()) b.greens.push_back(std::move(a)); });
    geo::Projection pr(o);
    // the bake's named buildings and the skyline: the landmarks to label from far off
    each(member(legacy, "landmarks"), [&](Span s) { const Json l = parse(s); Place p; p.name = l["name"].s; p.x = (float)l["x"].n; p.z = (float)l["z"].n; p.rank = l["tier"].num(3) <= 1 ? 4 : 2; p.detail = l["kind"].s; if (!p.detail.empty()) p.detail[0] = (char)std::toupper((unsigned char)p.detail[0]); if (p.detail == "Other" || p.detail.empty()) p.detail = "Landmark"; prepare(p, l["kind"].s); if (!p.key.empty()) places.push_back(std::move(p)); });
    each(member(all, "skyline"), [&](Span s) { const Json l = parse(s); Place p; p.name = l["name"].s; p.x = (float)l["x"].n; p.z = (float)l["z"].n; p.rank = 9; p.detail = "Landmark"; prepare(p, l["procedural"].s); if (!p.key.empty()) places.push_back(std::move(p)); });
    for (const Spot& s : SPOTS) if (b.region == s.region) { const geo::Point q = pr.toLocal({s.lat, s.lon}); if (q.x < b.bx0 || q.x > b.bx1 || q.z < b.bz0 || q.z > b.bz1) continue; Place p; p.name = s.name; p.x = (float)q.x; p.z = (float)q.z; p.kind = s.kind; p.rank = s.rank; p.detail = s.kind == PARK ? "Park" : s.kind == WATER ? "Water" : "District"; prepare(p, ""); places.push_back(std::move(p)); }
    for (const Outline& ol : OUTLINES) if (b.region == ol.region) { Area a{A_PARK, {}, {}, {}, 0, 0, 0, 0}; for (int i = 0; i < ol.n; i++) { const geo::Point q = pr.toLocal({ol.p[i * 2], ol.p[i * 2 + 1]}); a.ring.push_back((float)q.x); a.ring.push_back((float)q.z); } triangulate(a); b.greens.push_back(std::move(a)); }
  }
  std::string river; if (geo::datafs::read(b.dir + "/river.json", river)) { const Span all{river.data(), river.data() + river.size()}; numbers(member(all, "points"), b.river); b.riverName = parse(member(all, "name")).s; }
  loadStreets(b);
  buildChains(b, places);
  return bp;
}

void loadLandmarks(const std::string& root, const Base& b, std::vector<Place>& places) {
  const std::string dir = root + "/public/landmarks";
  std::unordered_map<std::string, std::pair<double, double>> where;   // tools/landmark-where.ts: a lat/lon per OSM ref
  for (const std::string& n : {b.city, b.region}) { std::string s; if (!geo::datafs::read(dir + "/" + n + ".where.json", s)) continue; const Json j = Json::parse(s); for (auto& kv : j["at"].o) where[kv.first] = {kv.second[0].n, kv.second[1].n}; break; }
  geo::Projection pr(b.origin); std::set<std::string> seen, have; for (auto& p : places) have.insert(p.key);
  std::vector<std::string> files;
  for (const std::string& n : {b.city, b.region}) { std::string s; if (geo::datafs::exists(dir + "/" + n + ".json")) { files.push_back(n + ".json"); break; } }
  for (size_t f = 0; f < files.size(); f++) {
    std::string s; if (!geo::datafs::read(dir + "/" + files[f], s)) continue;
    const Span all{s.data(), s.data() + s.size()};
    const char* first = ws(all.a, all.b); while (first < all.b && (unsigned char)*first >= 0x80) first++;
    each({ws(first, all.b), all.b}, [&](Span es) {
      Json e; try { e = parse(es); } catch (...) { return; }
      if (e.has("include")) { if (seen.insert(e["include"].s).second) files.push_back(e["include"].s); return; }
      const std::string name = e["name"].s; if (name.empty()) return;
      std::vector<std::string> refs; const Json& osm = e["osm"]; if (osm.type == Json::Str) refs.push_back(osm.s); else for (const Json& r : osm.a) refs.push_back(r.s);
      double lat = 0, lon = 0; bool ok = false;
      if (e.has("lat") && e.has("lon")) { lat = e["lat"].n; lon = e["lon"].n; ok = true; }
      else if (!e["within"].a.empty()) { for (const Json& q : e["within"].a) { lat += q[0].n; lon += q[1].n; } lat /= e["within"].a.size(); lon /= e["within"].a.size(); ok = true; }
      else for (auto& r : refs) { auto it = where.find(r); if (it != where.end()) { lat = it->second.first; lon = it->second.second; ok = true; break; } }
      if (!ok) return;
      const geo::Point q = pr.toLocal({lat, lon}); Place p; p.name = name; p.x = (float)q.x; p.z = (float)q.z; p.detail = "Landmark";
      std::string also = e["procedural"].s + " " + e["kind"].s + " " + e["restyle"].s; for (const Json& a : e["aliases"].a) also += " " + a.s;
      prepare(p, also); p.rank = 1; if (p.key.empty() || !have.insert(p.key + std::to_string((int)(q.x / 150)) + "," + std::to_string((int)(q.z / 150))).second || have.count(p.key)) return;
      places.push_back(std::move(p)); });
  }
}

// ---- tiles ----
static bool readTile(const std::string& p, std::string& out) {
  if (geo::datafs::read(p, out)) return true;
  std::string gz; if (!geo::datafs::read(p + ".gz", gz)) return false;
  z_stream z; std::memset(&z, 0, sizeof z); if (inflateInit2(&z, 15 + 32) != Z_OK) return false;
  z.next_in = (Bytef*)gz.data(); z.avail_in = (uInt)gz.size(); out.clear(); char buf[1 << 15]; int r;
  do { z.next_out = (Bytef*)buf; z.avail_out = sizeof buf; r = inflate(&z, Z_NO_FLUSH); out.append(buf, sizeof buf - z.avail_out); } while (r == Z_OK);
  inflateEnd(&z); return r == Z_STREAM_END;
}
static std::unique_ptr<Tile> loadTile(const Base& b, int tx, int tz) {
  auto t = std::make_unique<Tile>(); std::string s;
  if (!readTile(b.dir + "/" + std::to_string(tx) + "_" + std::to_string(tz) + ".json", s)) return t;
  const Span all{s.data(), s.data() + s.size()};
  std::vector<float> nodes; numbers(member(all, "nodes"), nodes);   // x, y, z triples in cm from the tile's corner
  const double ox = tx * b.tileSize * 100, oz = tz * b.tileSize * 100;
  std::vector<std::vector<uint32_t>> ways; struct W { char role; int flags; }; std::vector<W> info;
  each(member(all, "ways"), [&](Span w) {
    std::vector<float> n; numbers(member(w, "nodes"), n); ways.emplace_back(n.begin(), n.end());
    const Span role = member(w, "role"); const char r = role && role.b - role.a > 3 ? (role.a[1] == 'r' ? 'r' : role.a[1] == 'b' ? 'b' : role.a[1]) : 0;
    const Span fl = member(w, "flags"); info.push_back({r, fl ? std::atoi(fl.a) : 0}); });
  auto flat = [&](size_t way, std::vector<float>& out) { if (way >= ways.size()) return; for (uint32_t n : ways[way]) if ((size_t)n * 3 + 1 < nodes.size()) { out.push_back((float)((nodes[n * 3] + ox) / 100)); out.push_back((float)((nodes[n * 3 + 1] + oz) / 100)); } };
  auto area = [&](AreaKind k, const Json& j) {
    Area a{k, {}, {}, {}, 0, 0, 0, 0}; flat((size_t)j["way"].n, a.ring); for (const Json& h : j["holes"].a) { std::vector<float> r; flat((size_t)h.n, r); addHole(a, r); }
    triangulate(a); if (!a.tri.empty()) t->areas.push_back(std::move(a)); };
  for (size_t i = 0; i < ways.size(); i++) {
    if (info[i].role == 'b') { Area a{A_DECK, {}, {}, {}, 0, 0, 0, 0}; flat(i, a.ring); triangulate(a); if (!a.tri.empty()) t->areas.push_back(std::move(a)); }
    else if (info[i].role == 'r' && !(info[i].flags & 16)) { t->rails.emplace_back(); flat(i, t->rails.back()); }   // (16: disused)
    else if (info[i].role == 's' && (info[i].flags & 16384)) { t->bikeLanes.emplace_back(); flat(i, t->bikeLanes.back()); }   // SF::paintBike
  }
  each(member(all, "areas"), [&](Span as) {
    const Json a = parse(as); const std::string& k = a["kind"].s;
    area(k == "water" ? A_WATER : k == "park" ? A_PARK : k == "grass" ? A_GRASS : k == "wood" ? A_WOOD : k == "sand" ? A_SAND : k == "pitch" ? A_PITCH : k == "lot" ? A_LOT : k == "dirt" ? A_DIRT : A_PAVED, a); });
  each(member(all, "buildings"), [&](Span bs) {
    const Span way = member(bs, "way"), parts = member(bs, "parts"), holes = member(bs, "holes");
    auto one = [&](Span w, Span h) { Area a{A_BUILDING, {}, {}, {}, 0, 0, 0, 0}; flat((size_t)std::atoi(w.a), a.ring); std::vector<float> hs; numbers(h, hs); for (float x : hs) { std::vector<float> r; flat((size_t)x, r); addHole(a, r); } triangulate(a); if (!a.tri.empty()) t->areas.push_back(std::move(a)); };
    if (way) one(way, holes); else each(parts, [&](Span p) { const Span w = member(p, "way"); if (w) one(w, member(p, "holes")); }); });
  std::stable_sort(t->areas.begin(), t->areas.end(), [](const Area& x, const Area& y) { auto o = [](uint8_t k) { return k == A_PARK ? 0 : k == A_WOOD || k == A_GRASS ? 1 : k == A_BUILDING ? 9 : k == A_DECK ? 8 : k == A_WATER ? 5 : 3; }; return o(x.kind) < o(y.kind); });
  t->areas.shrink_to_fit();
  for (auto& a : t->areas) { a.ring.shrink_to_fit(); a.tri.shrink_to_fit(); t->bytes += sizeof a + a.ring.size() * 4 + a.tri.size() * 4; }
  for (auto* v : {&t->rails, &t->bikeLanes}) for (auto& r : *v) t->bytes += r.size() * 4 + sizeof r;
  return t;
}
const Tile* TileCache::get(int x, int z) { auto it = map.find(key(x, z)); if (it == map.end()) return nullptr; lru.splice(lru.begin(), lru, it->second.at); return it->second.t.get(); }
void TileCache::load(const Base& b, int x, int z) {
  const uint64_t k = key(x, z); if (map.count(k)) return;
  std::unique_ptr<Tile> t; try { t = loadTile(b, x, z); } catch (...) { t = std::make_unique<Tile>(); }
  bytes += t->bytes + 64; lru.push_front(k); map[k] = E{std::move(t), lru.begin()};
}
void TileCache::trim() { while (bytes > LIMIT && !lru.empty()) { auto it = map.find(lru.back()); bytes -= it->second.t->bytes + 64; map.erase(it); lru.pop_back(); } }
}
