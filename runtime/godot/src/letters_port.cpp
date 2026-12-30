// letters_port.cpp — see letters_port.h
#include "letters_port.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <set>
#include "ground_port.h"
#include "../../geo/city_data.hpp"
#include "../../geo/letter_signs.hpp"
#include "../../geo/letters3d_hook.hpp"
#include "../../geo/trace_grid.hpp"

namespace gp {
namespace l3 = geo::letters3d; namespace ls = geo::letter_signs;
namespace {
TUNE(double, FLAT_MIN, 0.9);     // a landmark's flat name gets depth from this cap height on (metres)
TUNE(double, FLAT_DEPTH, 0.13);   // its depth, share of the cap height
TUNE(double, FLAT_GLOW, 1.0);
bool on() { static const bool v = !std::getenv("GP_NOLETTERS"); return v; }
bool logOn() { static const bool v = std::getenv("GP_LETTERLOG") != nullptr; return v; }
std::set<std::string> g_gone;     // "landmark|TEXT" and "|TEXT" (the show kit's letters, which do not know their landmark)

/** the show kit's line of stroke letters, in the typeface nearest its proportions */
bool strokes(geo::MeshBuilder& o, const std::u32string& text, const l3::Line& q, const l3::Map& map, const std::function<geo::V3(double)>&) {
  std::vector<uint32_t> t(text.begin(), text.end()); std::string key = "|"; for (uint32_t c : t) if (c < 128) key += (char)c;
  if (g_gone.count(key)) return true;
  const l3::Font *best = nullptr; double off = 1e9;
  for (const char* n : {"condensed", "grotesque", "grotesqueB"}) { const l3::Font& f = l3::font(n); if (!l3::has(f, t)) return false; const double r = std::fabs(std::log(std::max(0.05, q.width) / (l3::length(f, t) * q.h))) + (n[9] ? (q.th / q.h > 0.12 ? 0 : 0.2) : 0); if (r < off) off = r, best = &f; }
  l3::Look k; k.face = q.c; k.side = {q.c[0] * 0.6, q.c[1] * 0.6, q.c[2] * 0.6}; k.kFace = q.tag; k.kSide = 0; k.d0 = std::min(0.0, q.d); k.d1 = std::max(q.d, 0.02) + q.h * 0.1; k.back = q.both; if (q.both) k.d0 = q.d;
  double track = 0; const double nat = l3::length(*best, t); if (t.size() > 1 && q.width > nat * q.h * 1.12) track = (q.width / q.h - nat * 1.06) / (t.size() - 1);   // spaced, not stretched
  l3::line(o, *best, t, q.h, track, q.width, k, map); return true;
}
}  // namespace

struct LettersBuilder::Impl {
  struct Row { geo::Json j; std::string name, host; double x = 0, z = 0, face = 0; };
  std::vector<Row> rows; geo::City* city = nullptr; double tile = 200; std::mutex mu; std::map<std::string, std::string> by;   // which tile has placed an ordinary building's sign
  /** the drawn triangles within reach of a row */
  static void take(const Part& p, double x, double z, double r, ls::Host& h) {
    const Vector3* v = p.d.P.ptr(); const int32_t* ix = p.d.I.ptr();
    for (int64_t t = 0, n = p.d.I.size() - 2; t < n; t += 3) { const Vector3 &a = v[ix[t]], &b = v[ix[t + 1]], &c = v[ix[t + 2]];
      if (std::max({a.x, b.x, c.x}) < x - r || std::min({a.x, b.x, c.x}) > x + r || std::max({a.z, b.z, c.z}) < z - r || std::min({a.z, b.z, c.z}) > z + r) continue;
      h.t.push_back({geo::V3{a.x, a.y, a.z}, geo::V3{b.x, b.y, b.z}, geo::V3{c.x, c.y, c.z}}); }
  }
  static void take(const geo::MeshBuilder& b, double x, double z, double r, ls::Host& h) {
    const auto& P = b.positions; const auto at = [&](uint32_t i) { return geo::V3{P[i * 3], P[i * 3 + 1], P[i * 3 + 2]}; };
    for (size_t t = 0; t + 2 < b.indices.size(); t += 3) { const geo::V3 a = at(b.indices[t]), c = at(b.indices[t + 1]), d = at(b.indices[t + 2]);
      if (std::max({a[0], c[0], d[0]}) < x - r || std::min({a[0], c[0], d[0]}) > x + r || std::max({a[2], c[2], d[2]}) < z - r || std::min({a[2], c[2], d[2]}) > z + r) continue;
      h.t.push_back({a, c, d}); }
  }
  bool place(const Row& r, const ls::Host& h, geo::MeshBuilder& mb) {
    bool any = false; int i = 0;
    for (const geo::Json& p : r.j["parts"].a) {
      ls::Report q; const bool ok = ls::part(p, h, r.x, r.z, ls::num(p, "face", r.face), [&](double x, double z) { return city->terrain->heightAt(x, z); }, mb, q); any = any || ok;
      if (logOn()) std::fprintf(stderr, "[letters] %s #%d %s '%s' %s x=%.2f y=%.2f z=%.2f over_street=%.1f gap=%.2f rough=%.2f face=%.0f tris=%zu hold=%.2f over=%.1f\n", r.name.c_str(), i, q.kind.c_str(), q.text.c_str(), ok ? "placed" : "NO-HOST", q.x, q.y, q.z, q.y - city->terrain->heightAt(q.x, q.z), q.gap, q.rough, ls::num(p, "face", r.face), mb.indices.size() / 3, q.hold, q.over);
      i++;
    }
    return any;
  }
};
LettersBuilder::LettersBuilder() {}
LettersBuilder::~LettersBuilder() {}

void LettersBuilder::init(const geo::CityData& cd, geo::City& city, const std::string& root) {
  I.reset(); if (!on()) return;
  I = std::make_unique<Impl>(); I->city = &city; I->tile = cd.TILE; g_gone.clear();
  try {
    const geo::Json j = geo::Json::parse(geo::cityReadFile(root + "/runtime/assets/signs/letters.json"));
    for (const geo::Json& r : j["signs"].a) {
      if (r["city"].s != cd.profile->id || !cd.proj) continue;
      Impl::Row q; q.j = r; q.name = r["name"].s; q.host = ls::str(r, "host"); q.face = ls::num(r, "face", 0); const geo::Point p = cd.proj->toLocal({r["at"].a[0].n, r["at"].a[1].n}); q.x = p.x; q.z = p.z;
      for (const std::string& g : ls::lines(r, "gone")) g_gone.insert(g);
      I->rows.push_back(std::move(q));
    }
  } catch (const std::exception& e) { UtilityFunctions::printerr(String("letters.json: ") + e.what()); }
  l3::layHook = strokes;
  if (logOn()) std::fprintf(stderr, "[letters] %zu signs in %s\n", I->rows.size(), cd.profile->id.c_str());
}

void LettersBuilder::host(const std::string& landmark, TileGround& out) {
  if (!I || out.parts.empty()) return;
  for (const Impl::Row& r : I->rows) if (r.host == landmark) {
    ls::Host h; Impl::take(out.parts.back(), r.x, r.z, 60, h); geo::MeshBuilder mb; if (!I->place(r, h, mb)) continue;
    // (the landmark's own part stays the last one, for the next row and for the caller)
    letters::push(r.name, mb, out); std::swap(out.parts.back(), out.parts[out.parts.size() - 2]);
  }
}

void LettersBuilder::tile(const std::string& key, int tx, int tz, const std::map<std::string, geo::MeshBuilder>& walls, TileGround& out) {
  if (!I) return; const double T = I->tile;
  for (const Impl::Row& r : I->rows) {
    if (!r.host.empty() || r.x < tx * T - 40 || r.x > (tx + 1) * T + 40 || r.z < tz * T - 40 || r.z > (tz + 1) * T + 40) continue;
    { std::lock_guard<std::mutex> g(I->mu); auto it = I->by.find(r.name); if (it != I->by.end() && it->second != key) continue; }
    ls::Host h; for (const auto& w : walls) Impl::take(w.second, r.x, r.z, 30, h);
    if (h.t.empty()) continue;
    geo::MeshBuilder mb; if (!I->place(r, h, mb)) continue;
    { std::lock_guard<std::mutex> g(I->mu); I->by[r.name] = key; }
    letters::push(r.name, mb, out);
  }
}

namespace letters {
bool flat(const std::string& landmark, const geo::PlacedSign& p, double scale, geo::MeshBuilder& o) {
  const geo::SignSpec& s = p.spec; if (!on() || s.type != "flat" || s.text.empty()) return false;
  if (g_gone.count(landmark + "|" + s.text)) return true;
  if (s.h * scale < FLAT_MIN || s.panel || s.hasRing) return false;
  if (s.lit != "self" && s.lit != "front" && (s.face == "roman" || s.face == "engraved" || s.face == "serif")) return false;   // cut into the stone, or painted on it (Panthéon, Porte Saint-Denis): no depth
  std::string face = s.face.empty() ? "grotesque" : s.face; if (s.weight == "bold" && (face == "grotesque" || face == "roman")) face += "B";
  const auto& F = l3::fonts(); auto it = F.find(face); if (it == F.end()) return false; const l3::Font& f = it->second; const auto t = l3::cps(s.text); if (!l3::has(f, t)) return false;
  const double track = s.tracking ? *s.tracking : 0; double h = s.h; const bool vert = s.vertical && *s.vertical; double w = l3::length(f, t, track) * h; if (!vert && s.w && w > *s.w) { h *= *s.w / w; w = *s.w; }
  h *= scale; w *= scale; const bool lit = s.lit == "self" || s.lit == "front";
  ls::Frame g; g.x = p.x; g.z = p.z; g.y = p.y; g.nx = std::sin(p.heading); g.nz = std::cos(p.heading);
  l3::Look k; k.face = s.colour ? *s.colour : geo::Rgb{0.95, 0.94, 0.92}; k.side = {k.face[0] * 0.55, k.face[1] * 0.55, k.face[2] * 0.55}; k.kFace = lit ? ls::code("", FLAT_GLOW) : 0; const double so = (s.standoff ? *s.standoff : 0.06) * scale;
  k.d0 = std::max(0.0, so - 0.06); k.d1 = std::max(so, k.d0) + std::max(0.04, h * FLAT_DEPTH); if (s.italic && *s.italic) k.slant = 0.2; if (s.twoSided && *s.twoSided) k.back = true, k.kSide = k.kFace * 0.8;
  const size_t v0 = o.vertexCount();
  if (vert) l3::column(o, f, t, h, 1.34, k, [&](double u, double v, double d) { return g.at(u, v, d); }); else l3::line(o, f, t, h, track, w, k, [&](double u, double v, double d) { return g.at(u, v - h / 2, d); });
  o.uvs2.resize(o.vertexCount() * 2, 0.0); for (size_t i = v0; i < o.vertexCount(); i++) { o.uvs2[i * 2] = p.x; o.uvs2[i * 2 + 1] = p.z; }
  if (logOn()) std::fprintf(stderr, "[letters] own %s '%s' h=%.2f x=%.1f y=%.1f z=%.1f\n", landmark.c_str(), s.text.c_str(), h, p.x, p.y, p.z);
  return true;
}
void push(const std::string& name, geo::MeshBuilder& o, TileGround& out) {
  if (o.indices.empty()) return;
  Part p; p.name = "letters3d:" + name; p.mat = "letters3d"; p.pri = 0; p.d = pack(o, false); p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3; p.mesh = toMesh(p.d, false); p.d = PackedMesh(); out.parts.push_back(std::move(p));
}
}  // namespace letters
}  // namespace gp
