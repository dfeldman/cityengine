// flags.hpp — port of src/render/flags.ts (FLAGS: OSM's flagpoles, public/flags/<city>.json): a pole, a ball on top, and the flag flying
// from it on the west wind with a little wave in the cloth (and Pier 39's streamers). Line-by-line, `// flags.ts:<line>`; the TS names are kept.
// The builder returns the posts and the cloth (MeshBuilder); the Godot side makes the parts (flags_port.cpp). The canvas-drawn atlas (flags.ts
// draw / drawWorld / drawFlagAtlas) is rendered once by tools/flags-atlas.mjs into assets/flags/atlas.png; only its layout (cellOf) lives here.
// Extras for the shader (not in the TS): `sway` is one value per cloth vertex, the metres a gust may move that vertex along the cloth's
// (horizontal) normal; flags_port.cpp writes it into the colour's r and flags.gdshaderinc moves the vertex. N / M are flags.ts's cloth
// segments (8 / 12), a tunable so a phone can draw fewer.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "json.hpp"
#include "landmarks/models.hpp"
#include "mesh_builder.hpp"
#include "projection.hpp"

namespace geo {
namespace flags {

// flags.ts:21 FlagPole
struct FlagPole {
  double lat = 0, lon = 0; std::string flag; double pole = 0; double roof = 0; bool hasRoof = false; double osm = 0;
  std::vector<std::string> more, streamers; bool black = false;
};
struct Placed : FlagPole { double x = 0, z = 0; int i = 0; };

// flags.ts:31 KINDS, :35-:46 the atlas cells
inline const std::vector<std::string>& KINDS() {
  static const std::vector<std::string> k = {"us", "california", "sanfrancisco", "pride", "taiwan", "china", "france", "germany", "italy", "ireland",
    "japan", "korea", "uk", "ukraine", "un", "india", "uae", "philippines", "mexico", "canada", "banner", "banner2", "banner3", "banner4",
    "pier39", "streamer_orange", "streamer_yellow", "streamer_green", "streamer_red", "streamer_sky"};
  return k;
}
constexpr int COLS = 6, ROWS = 5, W = 240, H = 150, WCW = 128, WCH = 80, WCOLS = 16;
constexpr int ATLAS_W = std::max(COLS * W, WCOLS * WCW);

// flags.ts:422 WORLD_FLAGS: the keys of DESIGNS, sorted (the UNESCO member states, lowercase ISO codes)
inline const std::vector<std::string>& WORLD_FLAGS() {
  static const std::vector<std::string> k = {"ad","ae","af","ag","al","am","ao","ar","at","au","az","ba","bb","bd","be","bf","bg","bh","bi","bj","bn","bo","br","bs","bt","bw","by","bz","ca","cd","cf","cg","ch","ci","ck","cl","cm","cn","co","cr","cu","cv","cy","cz","de","dj","dk","dm","do","dz","ec","ee","eg","er","es","et","fi","fj","fm","fr","ga","gb","gd","ge","gh","gm","gn","gq","gr","gt","gw","gy","hn","hr","ht","hu","id","ie","il","in","iq","ir","is","it","jm","jo","jp","ke","kg","kh","ki","km","kn","kp","kr","kw","kz","la","lb","lc","li","lk","lr","ls","lt","lu","lv","ly","ma","mc","md","me","mg","mh","mk","ml","mm","mn","mr","mt","mu","mv","mw","mx","my","mz","na","ne","ng","ni","nl","no","np","nr","nu","nz","om","pa","pe","pg","ph","pk","pl","ps","pt","pw","py","qa","ro","rs","ru","rw","sa","sb","sc","sd","se","sg","si","sk","sl","sm","sn","so","sr","ss","st","sv","sy","sz","td","tg","th","tj","tl","tm","tn","to","tr","tt","tv","tz","ua","ug","us","uy","uz","vc","ve","vn","vu","ws","ye","za","zm","zw"};
  return k;
}
inline const std::map<std::string, int>& WORLD_INDEX() {
  static const std::map<std::string, int> m = [] { std::map<std::string, int> r; const auto& w = WORLD_FLAGS(); for (size_t i = 0; i < w.size(); i++) r[w[i]] = (int)i; return r; }();
  return m;
}
// flags.ts:562 WROWS / ATLAS_H: the atlas's pixel size at scale 1
inline int WROWS() { return (int)std::ceil((double)WORLD_FLAGS().size() / WCOLS); }
inline int ATLAS_H() { return ROWS * H + WROWS() * WCH; }

// flags.ts:599 cellOf: [u0, v0, u1, v1] of a flag in the atlas (v up, as a Babylon DynamicTexture's)
inline std::array<double, 4> cellOf(const std::string& kind) {
  const bool forced = kind.rfind("world:", 0) == 0;
  int li = -1;
  if (!forced) { const auto& K = KINDS(); for (size_t i = 0; i < K.size(); i++) if (K[i] == kind) { li = (int)i; break; } }
  int wi = -1;
  if (li < 0) { const auto& m = WORLD_INDEX(); const auto it = m.find(forced ? kind.substr(6) : kind); if (it != m.end()) wi = it->second; }
  double px, py, pw, ph;
  if (wi >= 0) {
    const double e = 0.5;  // (inset half a texel so the mip chain doesn't bleed the neighbour's colour in)
    px = (wi % WCOLS) * WCW + e; py = ROWS * H + (wi / WCOLS) * WCH + e; pw = WCW - 2 * e; ph = WCH - 2 * e;
  } else {
    const int i = li >= 0 ? li : 0;
    px = (i % COLS) * W; py = (i / COLS) * H; pw = W; ph = H;
  }
  const double aw = ATLAS_W, ah = ATLAS_H();
  return {px / aw, 1 - (py + ph) / ah, (px + pw) / aw, 1 - py / ah};
}

// flags.ts:703 flagPoles: one file's poles (a JSON array)
inline std::vector<FlagPole> parsePoles(const Json& j) {
  std::vector<FlagPole> r;
  if (j.type != Json::Arr) return r;
  for (const Json& e : j.a) {
    FlagPole p;
    p.lat = e["lat"].n; p.lon = e["lon"].n; p.flag = e["flag"].s; p.pole = e["pole"].n;
    if (e.has("roof")) { p.roof = e["roof"].n; p.hasRoof = true; }
    if (e.has("osm")) p.osm = e["osm"].n;
    if (e.has("more")) for (const Json& m : e["more"].a) p.more.push_back(m.s);
    if (e.has("streamers")) for (const Json& m : e["streamers"].a) p.streamers.push_back(m.s);
    if (e.has("black")) p.black = e["black"].b;
    r.push_back(std::move(p));
  }
  return r;
}

// flags.ts:620 `placed`: each pole at its local position, numbered across the whole list (the wave's phase and the flag's heading come from the number)
inline std::vector<Placed> place(const std::vector<FlagPole>& poles, const Projection& pr) {
  std::vector<Placed> r;
  for (size_t i = 0; i < poles.size(); i++) { Placed q; static_cast<FlagPole&>(q) = poles[i]; const Point p = pr.toLocal({poles[i].lat, poles[i].lon}); q.x = p.x; q.z = p.z; q.i = (int)i; r.push_back(std::move(q)); }
  return r;
}

struct Rect4 { double x0, z0, x1, z1; };
struct Result {
  MeshBuilder posts, cloth;
  std::vector<float> sway;  // per cloth vertex: metres of gust sway along the vertex normal (0 at the hoist)
  int nPoles = 0, nFlags = 0, nStreamers = 0;
};

using HeightAt = std::function<double(double, double)>;

// flags.ts:624 build(): one tile's poles and cloth. N, M: flags.ts's 8 and 12 cloth segments of a flag / a streamer
inline Result buildFlags(const std::vector<Placed>& placed, const Rect4& rect, const HeightAt& heightAt, int N = 8, int M = 12) {
  Result R;
  for (const Placed& p : placed) {
    if (!(p.x >= rect.x0 && p.x < rect.x1 && p.z >= rect.z0 && p.z < rect.z1)) continue;  // flags.ts:625
    R.nPoles++;
    const double y0 = heightAt(p.x, p.z) + (p.hasRoof ? p.roof : 0);  // flags.ts:630
    const double top = y0 + p.pole;
    const Rgb poleC = p.black ? Rgb{0.12, 0.12, 0.13} : Rgb{0.86, 0.86, 0.84};
    prism(R.posts, p.x, p.z, y0, top, p.black ? 0.09 : 0.07, 6, poleC);  // flags.ts:633
    prism(R.posts, p.x, p.z, top, top + 0.22, 0.13, 6, p.black ? Rgb{0.15, 0.15, 0.16} : Rgb{0.82, 0.68, 0.3});
    // flags.ts:636 the flag, flying east on the west wind, give or take
    const double a = (double)(((p.i * 37) % 41) - 20) * (M_PI / 180);
    const double dx = std::cos(a), dz = std::sin(a);
    const double L = std::max(1.4, std::min(3.2, p.pole * 0.2));
    const double Hf = L * 0.62;
    const double phase = p.i * 1.7;
    std::vector<std::string> kinds; kinds.push_back(p.flag); for (const auto& m : p.more) kinds.push_back(m);
    const double gap = !p.streamers.empty() ? 1.3 : 0.35;  // flags.ts:644
    const auto flagTop = [&](double k) { return top - (!p.streamers.empty() ? 1.1 : 0) - k * (Hf + gap); };
    for (size_t f = 0; f < kinds.size(); f++) {
      const auto c = cellOf(kinds[f]);
      const double u0 = c[0], v0 = c[1], u1 = c[2], v1 = c[3];
      const double ft = flagTop((double)f);
      const double ph = phase + (double)f * 2.1;
      const auto at = [&](double s, double y) -> V3 {  // flags.ts:650
        const double w = std::sin(s * M_PI * 1.6 + ph) * 0.14 * L * s;
        return {p.x + dx * L * s - dz * w, y, p.z + dz * L * s + dx * w};
      };
      R.nFlags++;
      for (int k = 0; k < N; k++) {
        const double s0 = (double)k / N, s1 = (double)(k + 1) / N;
        R.cloth.quad({at(s0, ft - Hf), at(s1, ft - Hf), at(s1, ft), at(s0, ft)}, {-dz, 0, dx},
                     {V2{u0 + (u1 - u0) * s0, v0}, V2{u0 + (u1 - u0) * s1, v0}, V2{u0 + (u1 - u0) * s1, v1}, V2{u0 + (u1 - u0) * s0, v1}}, {1, 1, 1}, 0);
        const float g0 = (float)(0.05 * L * s0), g1 = (float)(0.05 * L * s1);
        R.sway.insert(R.sway.end(), {g0, g1, g1, g0});
      }
    }
    // flags.ts:664 the streamers: long tapering ribbons, one over the top flag and one between each pair
    for (size_t k = 0; k < p.streamers.size(); k++) {
      const auto c = cellOf("streamer_" + p.streamers[k]);
      const double u0 = c[0], v0 = c[1], u1 = c[2], v1 = c[3];
      const double yA = k == 0 ? top - 0.1 : flagTop((double)k) + gap * 0.75;
      const double SL = L * 1.6, sw = 0.32;
      const double turn = (k % 2 ? 0.35 : -0.3);
      const double ex = std::cos(a + turn), ez = std::sin(a + turn);
      const double ph = phase + (double)k * 1.3;
      const auto at = [&](double s, double off) -> V3 {  // flags.ts:672
        const double w = std::sin(s * M_PI * 2.6 + ph) * 0.35 * s;
        return {p.x + ex * SL * s - ez * w, yA - s * s * 0.9 + off, p.z + ez * SL * s + ex * w};
      };
      R.nStreamers++;
      for (int m = 0; m < M; m++) {
        const double s0 = (double)m / M, s1 = (double)(m + 1) / M;
        const double w0 = sw * (1 - s0 * 0.85), w1 = sw * (1 - s1 * 0.85);
        R.cloth.quad({at(s0, -w0), at(s1, -w1), at(s1, 0), at(s0, 0)}, {-ez, 0, ex},
                     {V2{u0 + 0.1 * (u1 - u0), v0 + 0.1 * (v1 - v0)}, V2{u0 + 0.9 * (u1 - u0), v0 + 0.1 * (v1 - v0)}, V2{u0 + 0.9 * (u1 - u0), v0 + 0.9 * (v1 - v0)}, V2{u0 + 0.1 * (u1 - u0), v0 + 0.9 * (v1 - v0)}}, {1, 1, 1}, 0);
        const float g0 = (float)(0.12 * s0), g1 = (float)(0.12 * s1);
        R.sway.insert(R.sway.end(), {g0, g1, g1, g0});
      }
    }
  }
  return R;
}

}  // namespace flags
}  // namespace geo
