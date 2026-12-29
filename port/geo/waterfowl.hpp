// waterfowl.hpp — ducks, geese, swans and divers on every pond, lake and calm canal, by rule (owner's list G10). No engine in it. (port) no TypeScript counterpart.
// Kinds: a table (kinds()) of sizes, outlines and paint; one closed mesh a kind with neck, head, bill, open wings and legs in it, drawn as instances (shader in godot/src/sky_life_port.cpp).
// Places: squares of CELL m, each decided once from its own random number, the same whatever tile came first. Every step on water is probed all round, so none ends in a bank.
// Test: tests/waterfowl_test.cpp (counts, afloat, sheet of the kinds).
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "birds.hpp"
#include "tile.hpp"
#include "tune.hpp"
namespace geo { namespace fowl {
TUNE(double, PER_HA, 20);        // birds a hectare of pond, near the shore
TUNE(double, OPEN_SHARE, .3);    // of that far out on a lake
TUNE(double, SHORE_SHARE, .12);  // of that along the Bay (cormorants, pelicans, bufflehead)
TUNE(double, CELL_CAP, 11);      // birds a square at most
TUNE(double, TOTAL_CAP, 140);    // birds alive at most, nearest squares first
TUNE(double, MIN_AREA, 450);     // m2: smaller water is a basin
TUNE(double, REACH, 190);        // squares nearer than this have their birds
TUNE(double, NEAR_M, 22);        // the fine mesh to here
TUNE(double, SHY, 5.5);          // m: a rider this near sends them off
TUNE(double, GRAZE, .4);         // share of the time grazing kinds spend ashore
TUNE(double, PATH_GAP, 1.4);     // m between a grazing bird and the edge of a path
constexpr double CELL = 48, FLOAT_UP = .03;   // the water is drawn this much over its level
using RGB = birds::RGB; using birds::clamp;
inline double ss(double a, double b, double x) { const double t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
inline RGB mix(const RGB& a, const RGB& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }

enum KindId { MALLARD, MALLARD_HEN, DUCKLING, COOT, MOORHEN, GOOSE, SWAN, GREBE, BUFFLEHEAD, RUDDY, PELICAN, CORMORANT, KINDS };
enum Look { L_PLAIN, L_DRAKE, L_HEN, L_DUCKLING, L_COOT, L_MOORHEN, L_GOOSE, L_SWAN, L_GREBE, L_BUFFLE, L_RUDDY, L_PELICAN, L_CORMORANT };
struct Kind {   // lengths in metres; the waterline is y = 0
  const char* key; double len, wide, up, deep, tailUp;   // body: length, width, back over the water, belly under it, tail tip over the water
  double neck, headFwd, head, bill, billW, billDrop, neckR;   // head's height over the water, its place before the middle, its radius; the bill; neck radius
  const char *back, *flank, *breast, *hd, *nk, *billC, *legC; double leg, speed; bool graze, dabble; Look look;
};
inline const std::vector<Kind>& kinds() { static const std::vector<Kind> K = {
  {"mallard",     .46, .20, .125, .060, .130, .200, .180, .040, .055, .024, .010, .034, "#8d8578", "#b9b6ae", "#5a3122", "#0f4a34", "#0f4a34", "#c9b437", "#d8692a", .055, .32, true, true, L_DRAKE},
  {"mallardHen",  .43, .19, .115, .058, .110, .182, .165, .038, .052, .023, .010, .032, "#6f573c", "#947751", "#8a6b47", "#8d7450", "#94794f", "#a86f35", "#d2682c", .052, .32, true, true, L_HEN},
  {"duckling",    .13, .075, .055, .022, .045, .092, .048, .022, .020, .012, .003, .016, "#5b4a2c", "#cdb264", "#d9c075", "#d2b660", "#d2b660", "#57504a", "#6a5a40", .020, .36, false, false, L_DUCKLING},
  {"coot",        .34, .17, .110, .055, .050, .165, .125, .033, .032, .014, .006, .029, "#2b2e31", "#303336", "#26292c", "#121315", "#17181a", "#eeeae2", "#8c9a72", .065, .26, true, false, L_COOT},
  {"moorhen",     .29, .14, .095, .045, .095, .150, .115, .027, .030, .012, .005, .024, "#4a3a28", "#33383f", "#34393f", "#23262a", "#2a2e33", "#c8321f", "#a9b13e", .070, .24, true, false, L_MOORHEN},
  {"canadaGoose", .78, .32, .215, .110, .170, .520, .300, .052, .062, .030, .010, .036, "#6d5c49", "#93806a", "#c9bba4", "#131313", "#151515", "#161616", "#1c1c1c", .150, .36, true, true, L_GOOSE},
  {"muteSwan",   1.05, .44, .330, .130, .300, .760, .440, .070, .100, .034, .030, .046, "#f1efe8", "#f3f1ea", "#f3f1ea", "#efe8d8", "#f1ece0", "#d8702a", "#26262a", .130, .38, false, true, L_SWAN},
  {"grebe",       .42, .17, .085, .070, .060, .275, .150, .034, .058, .012, .002, .021, "#4a3a2f", "#8a6447", "#ece8e0", "#e9e2d8", "#e6e0d6", "#b0786a", "#4a5040", .040, .34, false, false, L_GREBE},
  {"bufflehead",  .30, .16, .095, .050, .060, .155, .105, .040, .028, .014, .004, .030, "#17181b", "#f0efea", "#f0efea", "#1a2a2a", "#eeeeea", "#7d8b98", "#c08a80", .035, .30, false, false, L_BUFFLE},
  {"ruddyDuck",   .33, .18, .105, .055, .160, .165, .115, .037, .045, .023, .006, .031, "#8c4322", "#96502c", "#8a4425", "#15161a", "#7f3b20", "#4b93c8", "#5a6068", .035, .26, false, false, L_RUDDY},
  {"brownPelican",.95, .36, .270, .100, .130, .520, .350, .060, .300, .034, .060, .050, "#6b6259", "#77706a", "#544a42", "#e6d9a8", "#8a5a3a", "#8d8578", "#2b2b2b", .120, .30, false, false, L_PELICAN},
  {"cormorant",   .66, .19, .100, .110, .040, .370, .235, .036, .062, .013, .003, .028, "#1f211f", "#191b1b", "#17191a", "#17191b", "#17191b", "#8d7c4a", "#161616", .060, .36, false, false, L_CORMORANT}};
  return K; }

// ---------------------------------------------------------------- the mesh
struct Mesh { std::vector<float> pos, nrm, uv, col; std::vector<uint32_t> idx; };   // col: follows the head, .5 a leg / 1 an open wing, sky seen, 1
constexpr double BODY_V = .62, HEAD_V = .97;   // the picture: body below, neck and head above it, bill, legs and wing as three flat fields at the top
inline void head0(const Kind& k, double o[3]) { o[0] = 0; o[1] = k.neck; o[2] = k.headFwd; }
/** half height, half width and middle of the trunk at t (0 tail tip .. 1 breast) */
inline void trunk(const Kind& k, double t, double& z, double& y, double& h, double& w) {
  static const double F[][2] = {{0, .05}, {.10, .28}, {.24, .62}, {.42, .92}, {.60, 1}, {.76, .93}, {.88, .72}, {.96, .42}, {1, .06}}; double f = F[8][1];
  for (int i = 1; i < 9; i++) if (t <= F[i][0]) { const double q = (t - F[i - 1][0]) / (F[i][0] - F[i - 1][0]); f = F[i - 1][1] + (F[i][1] - F[i - 1][1]) * q; break; }
  const double mid = (k.up - k.deep) / 2, tail = 1 - ss(0, .42, t); z = (t - .5) * k.len; h = (k.up + k.deep) / 2 * f; w = k.wide / 2 * std::pow(f, .85); y = mid + (k.tailUp - mid) * tail + k.up * .10 * ss(.8, 1, t); }
inline Mesh meshOf(const Kind& k, bool fine) {
  Mesh m; const auto v = [&](double x, double y, double z, double u, double w, double hd, double part, double sky) { m.pos.insert(m.pos.end(), {(float)x, (float)y, (float)z}); m.uv.insert(m.uv.end(), {(float)u, (float)w}); m.col.insert(m.col.end(), {(float)hd, (float)part, (float)sky, 1.f}); return (uint32_t)(m.pos.size() / 3 - 1); };
  const auto rings = [&](int n, int s, const std::function<void(double, double, double&, double&, double&, double&, double&, double&)>& at) { uint32_t prev = 0; for (int r = 0; r <= n; r++) { uint32_t first = 0; for (int j = 0; j <= s; j++) { double x, y, z, u, w, hd; const double f = 2 * M_PI * j / s; at((double)r / n, f, x, y, z, u, w, hd); const uint32_t q = v(x, y, z, u, w, hd, 0, .55 + .45 * (.5 - .5 * std::cos(f))); if (!j) first = q; }
      if (r) for (int j = 0; j < s; j++) { const uint32_t a = prev + (uint32_t)j, b = first + (uint32_t)j; m.idx.insert(m.idx.end(), {a, b, b + 1, a, b + 1, a + 1}); } prev = first; } };
  const auto around = [](double f) { return f <= M_PI ? f / M_PI : 2 - f / M_PI; };   // 0 belly .. 1 back, both sides the same
  rings(fine ? 9 : 4, fine ? 10 : 6, [&](double r, double f, double& x, double& y, double& z, double& u, double& w, double& hd) { double h, wd; trunk(k, r, z, y, h, wd); x = std::sin(f) * wd; const double c = -std::cos(f); y += c * h * (c > 0 ? 1 - .10 * std::fabs(std::sin(f)) : 1); u = .01 + .98 * r; w = .01 + (BODY_V - .02) * around(f); hd = 0; });
  double H[3]; head0(k, H); double fz, fy, fh, fw; trunk(k, .84, fz, fy, fh, fw); const double R = k.head, ny = fy + fh * .25;
  // neck and head in one skin: an S that leaves the breast forward and comes to the head from below; then the head's ball
  const int nn = fine ? 9 : 3, ns = fine ? 7 : 4, split = fine ? 4 : 1;
  rings(nn, ns, [&](double r, double f, double& x, double& y, double& z, double& u, double& w, double& hd) { const double q = r * nn / split, c = -std::cos(f), s = std::sin(f);
    if (q < 1) { const double e = 1 - q, base = std::min(fh * .85, k.neckR * 1.9), rad = k.neckR * (1 - e * e) + base * e * e, bow = std::sin(M_PI * q) * (H[1] - ny) * .16; const double cy = ny + (H[1] - R * .55 - ny) * (q * .85 + .15 * q * q), cz = fz + (H[2] - R * .30 - fz) * ss(0, 1, q) + bow * (q < .5 ? .5 : -.35);
      const double lean = .9 * (1 - q) + .35; x = s * std::min(rad, fw); y = cy + c * rad * lean * .8; z = cz - c * rad * (1.1 - lean * .4); hd = ss(0, 1, q); u = .01 + .49 * q; }
    else { const double p = split == nn ? 1 : (r * nn - split) / (nn - split), th = M_PI * (.18 + .82 * p), uz = -std::cos(th), ur = std::sin(th); x = s * ur * R * .86 * (1 - .22 * ss(0, 1, uz)); y = H[1] + c * ur * R * (uz > 0 ? 1 - .22 * uz : 1) - ss(.2, 1, uz) * R * .15; z = H[2] + uz * R * 1.22; hd = 1; u = .51 + .48 * p; }
    w = BODY_V + .01 + (HEAD_V - BODY_V - .02) * around(f); });
  const auto flat = [&](int field) { return .10 + .3 * field; };   // u of a flat field
  { const double z0 = H[2] + R * .95, y0 = H[1] - R * .22, b = k.bill, bw = k.billW, bh = bw * (k.look == L_GREBE || k.look == L_CORMORANT ? .8 : .72) + (k.look == L_PELICAN ? .02 : 0); const int n = fine ? 3 : 1; uint32_t prev = 0;   // the bill: high at its root, broad and flat at its tip
    for (int r = 0; r <= n; r++) { const double q = (double)r / n, round = k.look == L_GREBE || k.look == L_COOT || k.look == L_MOORHEN || k.look == L_CORMORANT || k.look == L_PELICAN ? 1 - .85 * q : (q > .9 ? .55 : .85 + .15 * q), hh = bh * (1 - .78 * q), y = y0 - k.billDrop * q; const double sag = k.look == L_PELICAN ? .03 * std::sin(M_PI * std::min(1.0, q * 1.1)) : 0; const uint32_t a = v(0, y + hh * .75, z0 + b * q, flat(0), .985, 1, 0, 1); v(bw * .5 * round, y, z0 + b * q, flat(0), .985, 1, 0, .8); v(0, y - hh * .5 - sag, z0 + b * q, flat(0), .985, 1, 0, .6); v(-bw * .5 * round, y, z0 + b * q, flat(0), .985, 1, 0, .8);
      if (r) for (uint32_t j = 0; j < 4; j++) { const uint32_t p = prev + j, p1 = prev + (j + 1) % 4, c = a + j, c1 = a + (j + 1) % 4; m.idx.insert(m.idx.end(), {p, c, c1, p, c1, p1}); } prev = a; } }
  if (fine) for (double sd : {1.0, -1.0}) {
    { const double x = sd * R * .84, y = H[1] + R * .22, z = H[2] + R * .42, e = R * .17; const uint32_t a = v(x * .93, y - e, z, flat(1) + .1, .985, 1, 0, 1); v(x * .93, y, z + e, flat(1) + .1, .985, 1, 0, 1); v(x * .93, y + e, z, flat(1) + .1, .985, 1, 0, 1); v(x * .93, y, z - e, flat(1) + .1, .985, 1, 0, 1); const uint32_t c = v(x * 1.05, y, z, flat(1) + .1, .985, 1, 0, 1); for (uint32_t j = 0; j < 4; j++) m.idx.insert(m.idx.end(), {a + j, a + (j + 1) % 4, c}); }   // eye
    { const double rx = k.wide * .36, y = k.up * .78, sp = k.len * 1.05, ch = k.len * .34; uint32_t prev = 0; const double back[4] = {0, -.02, -.10, -.42}, wide[4] = {1, 1, .82, .16}; for (int r = 0; r < 4; r++) { const double q = r / 3.0; const uint32_t a = v(sd * (rx + sp * q), y, k.len * .20 + back[r] * ch, flat(2), .985, 0, 1, 1); v(sd * (rx + sp * q), y, k.len * .20 + (back[r] - wide[r]) * ch, flat(2), .985, 0, 1, .8); if (r) m.idx.insert(m.idx.end(), {prev, a, a + 1, prev, a + 1, prev + 1}); prev = a; } }   // an open wing
    { const double x = sd * k.wide * .22, y0 = -k.deep * .7, y1 = -k.deep - k.leg, rr = std::max(.004, k.len * .012), ft = k.len * .075; const uint32_t a = v(x - rr, y0, 0, flat(1), .985, 0, .5, .7); v(x + rr, y0, 0, flat(1), .985, 0, .5, .7); v(x + rr, y1, 0, flat(1), .985, 0, .5, .7); v(x - rr, y1, 0, flat(1), .985, 0, .5, .7); v(x, y0, rr, flat(1), .985, 0, .5, .7); v(x, y1, rr, flat(1), .985, 0, .5, .7); v(x, y1, -rr, flat(1), .985, 0, .5, .7); v(x, y0, -rr, flat(1), .985, 0, .5, .7); v(x, y1 + .004, -rr, flat(1), .985, 0, .5, .8); v(x + ft * .6, y1 + .003, ft, flat(1), .985, 0, .5, .8); v(x - ft * .6, y1 + .003, ft, flat(1), .985, 0, .5, .8); m.idx.insert(m.idx.end(), {a, a + 1, a + 2, a, a + 2, a + 3, a + 4, a + 5, a + 6, a + 4, a + 6, a + 7, a + 8, a + 9, a + 10}); } }   // leg and webbed foot
  // normals: smooth, seams welded by place
  const size_t n = m.pos.size() / 3; std::map<std::array<int, 4>, std::array<double, 3>> N; const auto key = [&](uint32_t i) { return std::array<int, 4>{(int)std::lround(m.pos[i * 3] * 20000), (int)std::lround(m.pos[i * 3 + 1] * 20000), (int)std::lround(m.pos[i * 3 + 2] * 20000), (int)std::lround(m.col[i * 4 + 1] * 2)}; };
  for (size_t t = 0; t < m.idx.size(); t += 3) { const float *a = &m.pos[m.idx[t] * 3], *b = &m.pos[m.idx[t + 1] * 3], *c = &m.pos[m.idx[t + 2] * 3]; const double e[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, f[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]}, q[3] = {e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]}; for (int j = 0; j < 3; j++) { auto& o = N[key(m.idx[t + (size_t)j])]; for (size_t i = 0; i < 3; i++) o[i] += q[i]; } }
  for (uint32_t i = 0; i < n; i++) { const auto& o = N[key(i)]; const double l = std::max(1e-12, std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2])); for (size_t j = 0; j < 3; j++) m.nrm.push_back((float)(o[j] / l)); }
  return m;
}

// ---------------------------------------------------------------- the paint: every border a soft curve
inline std::vector<uint8_t> paintOf(const Kind& k, int N = 256) {
  const auto hex = [](const char* s) { return birds::hexRgb(std::string(s).substr(0, 7)); }; const RGB back = hex(k.back), flank = hex(k.flank), breast = hex(k.breast), hd = hex(k.hd), nk = hex(k.nk), bill = hex(k.billC), leg = hex(k.legC), white{.93, .92, .89}, black{.06, .06, .065}; const Look L = k.look;
  std::vector<uint8_t> px((size_t)N * (size_t)N * 4);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { const double u = (x + .5) / N, v = (y + .5) / N, g = birds::gm::hash3(x * .13, y * .17, k.len); RGB c = back; double sheen = 0;
    if (v < BODY_V) { const double t = u, q = v / BODY_V;   // t tail .. breast, q belly .. back
      const double edge = .53 + .13 * ss(.45, .78, t) - .05 * ss(.4, 0, t) + .012 * std::sin(t * 60), wing = ss(edge - .035, edge + .035, q) * ss(.80, .70, t + .10 * (1 - q));   // the folded wing's lower line: lifts toward the shoulder
      c = mix(flank, back, wing); c = mix(c, breast, ss(.70, .80, t + .05 * std::sin(q * 5)) ); const double row = t * 26, col = q * 15 + .5 * ((int)std::floor(row) & 1), fa = row - std::floor(row), fo = std::fabs(col - std::floor(col) - .5) * 2, lace = ss(.16, .03, std::fabs(fa - .86 + .55 * fo * fo)) * (.6 + .4 * birds::gm::hash3(std::floor(row), std::floor(col), 2));   // feathers, one over the other
      if (L == L_HEN) c = mix(c, {.24, .17, .11}, .8 * lace); else if (L == L_GOOSE) c = mix(c, {.80, .74, .65}, .42 * ss(.5, .1, fa) * ss(.2, .5, t)); else if (L == L_SWAN) c = birds::gm::shade(c, 1 - .07 * lace * wing); else c = birds::gm::shade(c, 1 - .16 * lace * (L == L_COOT || L == L_DUCKLING ? .4 : 1));
      if (wing > .3 && L != L_SWAN && L != L_COOT && L != L_BUFFLE) c = mix(c, birds::gm::shade(back, .55), .7 * ss(.34, .20, t) * ss(.62, .74, q));   // the primaries over the tail
      if (L == L_DRAKE) { c = mix(c, black, ss(.21, .16, t + .03 * std::cos(q * 6)) * ss(.02, .08, t)); c = mix(c, white, ss(.10, .06, t)); c = mix(c, {.16, .22, .55}, ss(.018, .008, std::fabs(q - edge - .055)) * ss(.27, .30, t) * ss(.44, .40, t)); c = mix(c, white, .8 * (1 - ss(.006, .013, std::fabs(q - edge - .082))) * ss(.27, .30, t) * ss(.44, .40, t)); }
      if (L == L_HEN) c = mix(c, {.18, .24, .52}, ss(.018, .008, std::fabs(q - edge - .05)) * ss(.28, .31, t) * ss(.42, .38, t));
      if (L == L_DUCKLING) c = mix(c, hex("#d8c070"), .8 * ss(.05, .02, std::hypot((t - .55) * .5, q - .74)));
      if (L == L_GOOSE) { c = mix(c, white, ss(.27, .20, t) * ss(.62, .48, q)); c = mix(c, black, ss(.11, .07, t) * ss(.45, .6, q)); }
      if (L == L_MOORHEN) { c = mix(c, white, .9 * (1 - ss(.014, .026, std::fabs(q - edge + .035))) * ss(.2, .3, t) * ss(.72, .6, t)); c = mix(c, white, ss(.16, .10, t) * ss(.55, .4, q)); }
      if (L == L_BUFFLE) c = mix(white, black, ss(.68, .78, q) * ss(.84, .74, t)); if (L == L_GREBE) c = mix(c, white, ss(.50, .30, q) * .6); if (L == L_PELICAN) c = mix(c, {.62, .59, .55}, .5 * (1 - lace) * wing);
      if (L == L_CORMORANT) sheen = .25 * wing; if (L == L_RUDDY) c = mix(c, black, ss(.16, .10, t)); c = birds::gm::shade(c, 1 - .22 * ss(.10, 0, std::fabs(q - edge)) * ss(.8, .7, t) * (L == L_SWAN ? .5 : 1)); }
    else if (v < HEAD_V) { const double q = (v - BODY_V) / (HEAD_V - BODY_V), n = clamp(u / .5, 0, 1), h = clamp((u - .5) / .5, 0, 1);   // q throat .. crown, n up the neck, h back of the head .. forehead
      c = u < .5 ? mix(breast, nk, ss(.05, .35, n)) : mix(nk, hd, ss(0, .15, h));
      if (L == L_DRAKE) { c = u < .5 ? mix(breast, hd, ss(.36, .42, n)) : hd; c = mix(c, white, 1 - ss(.05, .08, std::fabs(n - .36) + (u >= .5 ? 1 : 0))); sheen = u > .22 ? .85 : 0; }
      if (L == L_HEN) { c = birds::gm::shade(c, 1 + .16 * g); if (u > .5) { c = mix(c, hex("#4a3725"), .8 * ss(.72, .84, q)); c = mix(c, hex("#4a3725"), .75 * (1 - ss(.03, .07, std::fabs(q - .60)))); } }
      if (L == L_DUCKLING && u > .5) { c = mix(c, hex("#5b4a2c"), ss(.70, .82, q)); c = mix(c, hex("#5b4a2c"), .9 * (1 - ss(.03, .06, std::fabs(q - .58)))); }
      if (L == L_GOOSE && u > .5) c = mix(c, white, ss(.62, .52, q + 1.1 * std::fabs(h - .36) * std::fabs(h - .36)) * ss(.12, .22, h) * ss(.66, .54, h)); if (L == L_GOOSE && u <= .5) c = mix(breast, nk, ss(.10, .17, n));
      if (L == L_COOT && h > .5) c = mix(c, white, ss(.72, .82, h) * ss(.45, .6, q)); if (L == L_MOORHEN && h > .5) c = mix(c, bill, ss(.74, .82, h) * ss(.45, .6, q)); if (L == L_SWAN && h > .5) c = mix(c, black, ss(.74, .82, h + .1 * std::fabs(q - .55)));
      if (L == L_GREBE) { c = u < .5 ? mix(white, hex("#5a4436"), ss(.72, .86, q)) : c; if (u > .5) { c = mix(c, hex("#1d1715"), ss(.70, .78, q)); c = mix(c, hex("#a5552a"), .9 * ss(.34, .16, h) * ss(.25, .4, q)); } }
      if (L == L_BUFFLE && u > .5) { sheen = .6; c = mix(c, white, ss(.52, .60, q) * ss(.52, .42, h)); } if (L == L_RUDDY && u > .5) c = mix(c, white, ss(.58, .50, q) * ss(.10, .22, h)); if (L == L_PELICAN) c = u < .5 ? mix(hex("#5a3a28"), white, .85 * ss(.45, .2, q)) : mix(c, white, .4); if (L == L_CORMORANT && h > .5) c = mix(c, hex("#d08a35"), ss(.70, .82, h) * ss(.62, .5, q)); c = birds::gm::shade(c, 1 + .05 * g); }
    else c = u < .25 ? bill : u < .45 ? leg : u < .6 ? (L == L_COOT || L == L_GREBE ? RGB{.35, .04, .03} : RGB{.02, .02, .02}) : L == L_SWAN ? white : mix(back, black, .25);
    uint8_t* o = &px[((size_t)y * (size_t)N + (size_t)x) * 4]; for (size_t j = 0; j < 3; j++) o[j] = (uint8_t)std::lround(255 * clamp(c[j] * (1 + .03 * g), 0, 1)); o[3] = (uint8_t)std::lround(255 * sheen); }
  return px;
}

// ---------------------------------------------------------------- the life
enum Act { SWIM, REST, DABBLE, PREEN, SLEEP, GRAZING, WALK, FLY };
struct Pose { double x = 0, y = 0, z = 0, heading = 0, pitch = 0, headDy = 0, headDz = 0, headPitch = 0, headYaw = 0, flap = 0, bright = 1, speed = 0; bool open = false, legs = false; };
struct Bird { int kind = 0; double size = 1, seed = 0, tx = 0, tz = 0, left = 0, clock = 0, side = 0, behind = 0, fx = 0, fz = 0, fy = 0, dy0 = 0, stuck = 0; int act = REST; bool ashore = false; Pose p; };
struct Group { std::vector<Bird> b; double hx = 0, hz = 0, sx = 0, sz = 0, left = 0; bool shore = false, sea = false; birds::Rng rnd{0}; };
struct World {
  std::function<std::optional<double>(double, double)> level;   // the water's level, islands left out
  std::function<double(double, double)> ground;                 // the drawn ground's height
  std::function<bool(double, double)> lawn;                     // grass or garden, no paving, no building
  std::function<bool(double, double)> soft;                     // lawn or wood
  std::function<double(double, double)> pathGap;                // m to the edge of the nearest street or path
  std::function<bool(double, double)> loaded;
  std::function<bool(double)> sea;                              // is this level the Seine's or the Bay's
  bool riverTown = false; std::function<double(double, double)> gift;   // more birds at some places (the Waterfowl Pond); null = 1
};
/** what a tile knows of its ponds and what lies round them; empty where it has no water */
struct Tile {
  struct Ring { std::vector<double> r; double x0 = 1e18, z0 = 1e18, x1 = -1e18, z1 = -1e18; void set(const std::vector<double>& q) { r = q; for (size_t i = 0; i + 1 < r.size(); i += 2) { x0 = std::min(x0, r[i]); x1 = std::max(x1, r[i]); z0 = std::min(z0, r[i + 1]); z1 = std::max(z1, r[i + 1]); } } bool in(double x, double z) const { return x >= x0 && x <= x1 && z >= z0 && z <= z1 && birds::inRingXZ(r, x, z); } };
  struct Water { Ring ring; std::vector<Ring> holes; double level = 0; }; struct Area { Ring ring; std::vector<Ring> holes; int soft = 0; };   // 0 paving, pitch, sand; 1 wood; 2 grass
  struct Way { Ring box; double half = 0; };
  std::vector<Water> water; std::vector<Area> areas; std::vector<Ring> houses; std::vector<Way> ways;
};
inline bool greenKind(const std::string& k) { for (const char* g : {"grass", "park", "garden", "lawn", "meadow", "wood", "forest", "scrub", "green"}) if (k == g) return true; return false; }
inline Tile tileOf(const TileData& t) { Tile o; const auto holes = [](const TileArea& a) { std::vector<Tile::Ring> h; for (const auto& q : a.holes) { h.emplace_back(); h.back().set(q); } return h; };
  for (const TileArea& a : t.areas) if (a.kind == "water" && a.level) { Tile::Water w; w.ring.set(a.ring); w.holes = holes(a); w.level = *a.level; o.water.push_back(std::move(w)); } if (o.water.empty()) return o;
  for (const TileArea& a : t.areas) if (a.kind != "water") { Tile::Area q; q.ring.set(a.ring); q.holes = holes(a); q.soft = a.surface || !greenKind(a.kind) ? 0 : a.kind == "wood" || a.kind == "forest" || a.kind == "scrub" ? 1 : 2; o.areas.push_back(std::move(q)); }
  for (const PackedBuilding& b : t.buildings) { o.houses.emplace_back(); o.houses.back().set(b.ring); } for (const PackedEdge& e : t.edges) { Tile::Way w; w.box.set(e.points); w.half = e.width / 2 + std::max(0.0, e.walk); o.ways.push_back(std::move(w)); } return o; }
struct Land {   // the tiles in reach, for World's questions
  double T; std::map<std::pair<int, int>, std::shared_ptr<const Tile>> tiles; explicit Land(double tile) : T(tile) {}
  const Tile* at(double x, double z) const { const auto it = tiles.find({(int)std::floor(x / T), (int)std::floor(z / T)}); return it == tiles.end() ? nullptr : it->second.get(); }
  static bool holed(const std::vector<Tile::Ring>& h, double x, double z) { for (const auto& r : h) if (r.in(x, z)) return true; return false; }
  std::optional<double> level(double x, double z) const { if (const Tile* t = at(x, z)) for (const auto& w : t->water) if (w.ring.in(x, z) && !holed(w.holes, x, z)) return w.level; return std::nullopt; }
  bool lawn(double x, double z, int least = 2) const { const Tile* t = at(x, z); if (!t) return false; bool g = false; for (const auto& a : t->areas) if (a.ring.in(x, z) && !holed(a.holes, x, z)) { if (a.soft < least) return false; g = true; } if (g) for (const auto& h : t->houses) if (x > h.x0 - 1 && x < h.x1 + 1 && z > h.z0 - 1 && z < h.z1 + 1) return false; return g; }
  double pathGap(double x, double z) const { double m = 99; for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (const Tile* t = at(x + i * T, z + j * T)) for (const auto& w : t->ways) { const auto& p = w.box; const double far = w.half + 6; if (x < p.x0 - far || x > p.x1 + far || z < p.z0 - far || z > p.z1 + far) continue; for (size_t k = 0; k + 3 < p.r.size(); k += 2) m = std::min(m, birds::segDist({p.r[k], p.r[k + 1], p.r[k + 2], p.r[k + 3]}, x, z) - w.half); } return m; }
  void fill(World& w) const { w.level = [this](double x, double z) { return level(x, z); }; w.lawn = [this](double x, double z) { return lawn(x, z); }; w.soft = [this](double x, double z) { return lawn(x, z, 1); }; w.pathGap = [this](double x, double z) { return pathGap(x, z); }; w.loaded = [this](double x, double z) { return at(x, z) != nullptr; }; }
};
struct Fowl {
  World w; std::map<std::pair<int, int>, std::vector<Group>> cells; int alive = 0; std::map<std::pair<int, int>, double> areas;
  explicit Fowl(World world) : w(std::move(world)) {}
  bool wet(double x, double z, double r) const { if (!w.level(x, z)) return false; for (int k = 0; k < 6; k++) if (!w.level(x + r * std::cos(k * 1.0472), z + r * std::sin(k * 1.0472))) return false; return true; }
  bool land(double x, double z) const { return !w.level(x, z) && w.lawn(x, z) && w.pathGap(x, z) > PATH_GAP; }
  static double room(const Bird& b) { return kinds()[(size_t)b.kind].len * .5 + .35; }
  /** m2 of the water round (x, z), counted no further than `most` */
  double body(double x, double z, double most) const { std::map<std::pair<int, int>, bool> seen; std::vector<std::pair<int, int>> todo{{0, 0}}; double a = 0; seen[{0, 0}] = true; while (!todo.empty() && a < most) { const auto q = todo.back(); todo.pop_back(); a += 16; for (const auto& d : {std::pair<int, int>{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) { const std::pair<int, int> n{q.first + d.first, q.second + d.second}; if (!seen[n]) { seen[n] = true; if (w.level(x + n.first * 4, z + n.second * 4)) todo.push_back(n); } } } return a; }
  std::vector<Group> decide(int cx, int cz) {
    std::vector<Group> out; birds::Rng r((double)((uint32_t)(cx * 73856093) ^ (uint32_t)(cz * 19349663) ^ 0x5bd1e995u)); int n = 0; double wx = 0, wz = 0;
    for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) { const double x = (cx + (i + .5) / 8) * CELL, z = (cz + (j + .5) / 8) * CELL; if (w.level(x, z)) { n++; wx = x; wz = z; } }
    if (!n) return out; const double lv = *w.level(wx, wz); const bool sea = w.sea(lv); if (sea && w.riverTown) return out;
    const double body_ = body(wx, wz, 6000); areas[{cx, cz}] = body_; if (body_ < MIN_AREA) return out;
    if (body_ < 5900 && !sea) { int bank = 0; for (int k = 0; k < 16; k++) { const double dx = std::cos(k * .3927), dz = std::sin(k * .3927); double d = 0; while (d < 90 && w.level(wx + dx * d, wz + dz * d)) d += 1.5; for (double e : {1.5, 4.0, 7.0}) if (w.soft(wx + dx * (d + e), wz + dz * (d + e))) { bank++; break; } } if (bank < 5) return out; }   // a basin in paving is a fountain, a pond has green banks
    int dry = 0; for (int k = 0; k < 8; k++) dry += !w.level((cx + .5) * CELL + 55 * std::cos(k * .7854), (cz + .5) * CELL + 55 * std::sin(k * .7854)); if (sea && !dry) return out;
    const double gift = w.gift ? w.gift((cx + .5) * CELL, (cz + .5) * CELL) : 1; double want = PER_HA * n * 36 / 1e4 * (sea ? SHORE_SHARE : dry ? 1 : OPEN_SHARE) * gift; want = std::min(CELL_CAP * std::max(1.0, gift * .7), std::floor(want + r()));
    struct Mix { int what; double pond, lake; };   // the last three numbers of a kind of company: how likely on a pond, on a lake
    static const Mix RIVER[] = {{0, 5, 5}, {1, 2.4, 1.6}, {2, 2, 3.2}, {3, 3, 1.4}, {4, .7, 1.2}, {5, .35, .7}, {6, .1, 1.3}}, BAY[] = {{0, 5, 5}, {1, 2.4, 1.4}, {2, 2.6, 3.2}, {3, .3, .2}, {4, 1.6, 2.0}, {5, .04, .12}, {6, .2, .8}, {7, 1.0, 1.6}, {8, 1.4, 1.8}}, SEA[] = {{9, 2, 2}, {10, 3, 3}, {7, 1.5, 1.5}};
    const Mix* M = sea ? SEA : w.riverTown ? RIVER : BAY; const int nm = sea ? 3 : w.riverTown ? 7 : 9; const bool pond = body_ < 5900; int have = 0;
    for (int guard = 0; have < want && guard < 14; guard++) { double sum = 0; for (int i = 0; i < nm; i++) sum += pond ? M[i].pond : M[i].lake; double q = r() * sum; int what = M[nm - 1].what; for (int i = 0; i < nm; i++) if ((q -= pond ? M[i].pond : M[i].lake) < 0) { what = M[i].what; break; }
      if (gift > 1) what = std::array<int, 9>{0, 4, 8, 2, 7, 1, 5, 3, 6}[(size_t)((cx * 4 + cz * 7 + guard) % 9 + 9) % 9];   // every kind in turn
      std::vector<int> who; const auto many = [&](int k, int lo, int hi) { for (int i = lo + (int)(r() * (hi - lo + 1)); i > 0; i--) who.push_back(k); };
      switch (what) { case 0: who = {MALLARD_HEN, MALLARD}; if (r() < .25) who.push_back(MALLARD); break; case 1: who = {MALLARD_HEN}; many(DUCKLING, 4, 8); break; case 2: many(COOT, 1, 3); break; case 3: many(MOORHEN, 1, 2); break; case 4: many(GOOSE, 2, 6); break; case 5: who = {SWAN, SWAN}; break; case 6: many(GREBE, 1, 2); break; case 7: many(BUFFLEHEAD, 2, 4); break; case 8: many(RUDDY, 2, 4); break; case 9: many(PELICAN, 1, 3); break; default: many(CORMORANT, 1, 3); }
      if (have + (int)who.size() > want + 2) continue; Group g; g.sea = sea; bool ok = false; const double need = kinds()[(size_t)who[0]].len + .9;
      for (int t = 0; t < 30 && !ok; t++) { g.hx = (cx + r()) * CELL; g.hz = (cz + r()) * CELL; ok = wet(g.hx, g.hz, need); for (const Group& o : out) ok = ok && std::hypot(o.hx - g.hx, o.hz - g.hz) > 3; } if (!ok) continue;
      g.rnd = birds::Rng((double)(uint32_t)(r() * 4e9)); g.left = 8 + 40 * r(); g.sx = g.hx; g.sz = g.hz; const double head = r() * 6.283;
      for (size_t i = 0; i < who.size(); i++) { Bird b; b.kind = who[i]; b.size = .94 + .12 * r(); b.seed = r(); const bool line = who[i] == DUCKLING; b.behind = i ? (line ? .30 + .20 * i : .55 + .45 * i) * (line ? 1 : kinds()[(size_t)who[i]].len / .45) : 0; b.side = i ? (line ? .05 * std::sin(i * 2.4) : (i & 1 ? .5 : -.5) * (1 + r()) * kinds()[(size_t)who[i]].len / .45) : 0; b.p.heading = head; b.left = 2 + 6 * r(); b.clock = r() * 50; b.p.bright = .92 + .16 * r();
        b.p.x = g.hx - std::sin(head) * b.behind + std::cos(head) * b.side; b.p.z = g.hz - std::cos(head) * b.behind - std::sin(head) * b.side; if (!wet(b.p.x, b.p.z, room(b))) { b.p.x = g.hx; b.p.z = g.hz; } b.tx = b.p.x; b.tz = b.p.z; b.p.y = w.level(b.p.x, b.p.z).value_or(lv) + FLOAT_UP; g.b.push_back(b); }
      have += (int)g.b.size(); out.push_back(std::move(g)); }
    return out;
  }
  bool clear(double ax, double az, double bx, double bz, double r, bool shore) const { const double d = std::hypot(bx - ax, bz - az); const int n = (int)std::ceil(d / .6); for (int i = 1; i <= n; i++) { const double x = ax + (bx - ax) * i / n, z = az + (bz - az) * i / n; if (!wet(x, z, r) && !(shore && (w.level(x, z) || land(x, z)))) return false; } return true; }
  void plan(Group& g) {   // the leader chooses: across the water, or ashore to graze
    const bool grazers = kinds()[(size_t)g.b[0].kind].graze && !g.sea && (g.b.size() < 2 || g.b.back().kind != DUCKLING); g.left = 12 + 30 * g.rnd(); Bird& l = g.b[0];
    if (grazers && g.rnd() < GRAZE) for (int t = 0; t < 14; t++) { const double a = g.rnd() * 6.283, d = 4 + 22 * g.rnd(), x = l.p.x + std::sin(a) * d, z = l.p.z + std::cos(a) * d; if (!land(x, z) || std::fabs(w.ground(x, z) - l.p.y) > 1.3 || !clear(l.p.x, l.p.z, x, z, room(l), true)) continue; g.shore = true; g.sx = x; g.sz = z; g.left += 25; return; }
    const bool back = l.ashore; for (int t = 0; t < 16; t++) { const double a = g.rnd() * 6.283, d = 5 + 20 * g.rnd(), x = (back ? g.hx : l.p.x) + std::sin(a) * d * (t < 8 ? 1 : .4), z = (back ? g.hz : l.p.z) + std::cos(a) * d * (t < 8 ? 1 : .4); if (std::hypot(x - g.hx, z - g.hz) > 34 || !wet(x, z, room(l)) || !clear(l.p.x, l.p.z, x, z, room(l), back)) continue; g.shore = false; g.sx = x; g.sz = z; return; }
    if (back) { fly(g, l); g.shore = false; } g.sx = g.hx; g.sz = g.hz; }
  void fly(Group& g, Bird& b) { b.act = FLY; b.fx = b.p.x; b.fz = b.p.z; b.fy = b.p.y; b.clock = 0; for (int t = 0; t < 20; t++) { const double a = g.rnd() * 6.283, d = 1 + 7 * g.rnd() * (t < 12 ? 1 : .3); b.tx = g.hx + std::sin(a) * d; b.tz = g.hz + std::cos(a) * d; if (wet(b.tx, b.tz, room(b))) return; } b.tx = g.hx; b.tz = g.hz; }
  void step(Group& g, size_t i, double dt, double rx, double rz, double rv) {
    Bird& b = g.b[i]; const Kind& k = kinds()[(size_t)b.kind]; Pose& p = b.p; b.clock += dt; b.left -= dt; const auto ease = [&](double& v, double to, double rate) { v += (to - v) * std::min(1.0, dt * rate); };
    if (b.act == FLY) { const double D = std::max(.5, std::hypot(b.tx - b.fx, b.tz - b.fz)), q = std::min(1.0, b.clock * 5.5 / D); p.x = b.fx + (b.tx - b.fx) * q; p.z = b.fz + (b.tz - b.fz) * q; const auto l = w.level(b.tx, b.tz); const double y1 = (l ? *l : b.fy) + FLOAT_UP; p.y = b.fy + (y1 - b.fy) * q + std::min(1.6, D * .14) * 4 * q * (1 - q); p.heading = std::atan2(b.tx - b.fx, b.tz - b.fz); p.open = true; p.legs = false; p.flap = std::sin(b.clock * 6.283 * (k.len > .7 ? 3.6 : 7)); p.pitch = -.22 * (1 - q); ease(p.headDy, -k.len * .08, 6); ease(p.headDz, k.len * .12, 6); ease(p.headPitch, 0, 6); ease(p.headYaw, 0, 6); p.speed = 0; if (q >= 1) { b.act = REST; b.left = 1 + 3 * g.rnd(); p.open = false; p.pitch = 0; p.y = y1; b.ashore = false; b.tx = p.x; b.tz = p.z; } return; }
    const double dr = std::hypot(p.x - rx, p.z - rz); const bool scared = dr < SHY * (b.ashore ? 1 : .7) && rv > .4;
    if (scared && b.ashore && (dr < SHY * .75 && rv > 2.2)) { fly(g, b); g.shore = false; g.sx = g.hx; g.sz = g.hz; g.left = 25; return; }
    if (scared) { const double ax = (p.x - rx) / std::max(.1, dr), az = (p.z - rz) / std::max(.1, dr); for (double turn : {0.0, .7, -.7, 1.3, -1.3}) { const double c = std::cos(turn), s = std::sin(turn), x = p.x + (ax * c + az * s) * 3, z = p.z + (az * c - ax * s) * 3; if (b.ashore ? (land(x, z) || wet(x, z, room(b))) : wet(x, z, room(b))) { b.tx = x; b.tz = z; b.act = b.ashore ? WALK : SWIM; b.left = 2; break; } } }
    else if (i && g.shore == b.ashore && !g.shore) { const Pose& a = g.b[0].p; if (g.b[0].act == SWIM || std::hypot(a.x - p.x, a.z - p.z) > b.behind + 2.5) { const double x = a.x - std::sin(a.heading) * b.behind + std::cos(a.heading) * b.side, z = a.z - std::cos(a.heading) * b.behind - std::sin(a.heading) * b.side; if (std::hypot(x - p.x, z - p.z) > .18 && wet(x, z, room(b))) { b.tx = x; b.tz = z; b.act = SWIM; b.left = 1; } } }
    else if (g.shore != b.ashore && b.act != WALK && b.act != SWIM) { for (int t = 0; t < 6; t++) { const double a = g.rnd() * 6.283, d = i ? (.7 + 2.2 * g.rnd()) : 0, x = g.sx + std::sin(a) * d, z = g.sz + std::cos(a) * d; if (g.shore ? land(x, z) : wet(x, z, room(b))) { b.tx = x; b.tz = z; b.act = b.ashore ? WALK : SWIM; b.left = 30; break; } } }
    if (b.left <= 0 && !scared) { const double q = g.rnd(); if (b.ashore) { if (q < .22) { const double a = p.heading + (g.rnd() - .5) * 2.4, d = .5 + 1.4 * g.rnd(), x = p.x + std::sin(a) * d, z = p.z + std::cos(a) * d; if (land(x, z)) { b.tx = x; b.tz = z; b.act = WALK; } b.left = 4; } else { b.act = q < .80 ? GRAZING : q < .92 ? REST : PREEN; b.left = 3 + 6 * g.rnd(); } }
      else { if (i == 0 && std::hypot(g.sx - p.x, g.sz - p.z) > 1 && !g.shore) { b.tx = g.sx; b.tz = g.sz; b.act = SWIM; b.left = 40; } else if (b.kind == DUCKLING) { b.act = REST; b.left = 2; } else { b.act = q < .34 ? REST : q < .62 ? (k.dabble ? DABBLE : REST) : q < .82 ? PREEN : q < .92 ? SLEEP : REST; b.left = b.act == DABBLE ? 2.5 + 3 * g.rnd() : b.act == SLEEP ? 20 + 30 * g.rnd() : 3 + 6 * g.rnd(); } } }
    if (b.act == SWIM || b.act == WALK) { const double dx = b.tx - p.x, dz = b.tz - p.z, d = std::hypot(dx, dz); double v = (b.ashore ? .30 : k.speed) * (scared ? 3 : i && d > .5 ? 1 + std::min(1.2, d - .5) : 1);
      if (d < .12) { b.act = REST; b.left = std::min(b.left, 1.0); if (b.left <= 0) b.left = .5; v = 0; } else { double to = std::remainder(std::atan2(dx, dz) - p.heading, 2 * M_PI); const double turn = clamp(to, -2.6 * dt, 2.6 * dt); p.heading += turn; v *= std::max(.12, std::cos(clamp(to, -1.45, 1.45))); v = std::min(v, d / std::max(dt, .02));
        const double x = p.x + std::sin(p.heading) * v * dt, z = p.z + std::cos(p.heading) * v * dt; const bool toShore = g.shore || b.ashore; if (wet(x, z, room(b)) || (toShore && (w.level(x, z) || land(x, z)))) { p.x = x; p.z = z; b.stuck = 0; } else { p.heading += (b.seed > .5 ? 2.0 : -2.0) * dt; v = 0; if ((b.stuck += dt) > 2.5) { b.stuck = 0; b.act = REST; b.left = 1; b.tx = p.x; b.tz = p.z; if (!i) g.left = 0; else if (!wet(p.x, p.z, room(b))) fly(g, b); } } } ease(p.speed, v, 4); } else ease(p.speed, 0, 2);
    const auto lv = w.level(p.x, p.z); b.ashore = !lv; const bool stand = b.ashore; const double sz = b.size, yTo = stand ? w.ground(p.x, p.z) + (k.deep + k.leg) * sz : *lv + FLOAT_UP; const double bob = stand ? 0 : .012 * k.len * std::sin(b.clock * 1.9 + b.seed * 6) + (p.speed > .1 ? .004 * std::sin(b.clock * 9) : 0);
    b.dy0 += (yTo - (p.y - b.dy0) - b.dy0) * 0; const double was = p.y; p.y = was + (yTo + bob - was) * std::min(1.0, dt * 9); p.legs = stand; p.open = false; const double wave = std::sin(b.clock * 1.3 + b.seed * 40), slow = std::sin(b.clock * .31 + b.seed * 17);
    double pitch = 0, dy = 0, dz = 0, hp = 0, hy = .55 * slow * std::fabs(slow), rate = 5; const double drop = k.neck + (stand ? k.deep + k.leg : 0);
    switch (b.act) {
      case SWIM: dz = .018 * k.len * std::sin(b.clock * 7); hy *= .4; p.flap = 0; break;
      case WALK: dz = .03 * k.len * std::sin(b.clock * 8); p.flap = std::sin(b.clock * 8); break;
      case DABBLE: rate = 3; if (b.seed > .35 && b.left > .5) { pitch = 1.42 + .08 * std::sin(b.clock * 5); dz = k.len * .1; } else if (b.left > .5) { dy = -drop * .93; dz = k.bill + k.len * .14; hp = .95; } hy = 0; break;   // tail up, or only the head under
      case GRAZING: if (b.left > .5 && std::sin(b.clock * .8 + b.seed * 9) > -.7) { dy = -drop + k.head * .5 + k.bill * .75 + .012 * std::sin(b.clock * 11); dz = k.len * .18; hp = 1.05; hy = .18 * wave; } break;
      case PREEN: dy = -(k.neck - k.up) * .62; dz = -k.headFwd * .55; hy = (b.seed > .5 ? 1 : -1) * (2.0 + .15 * std::sin(b.clock * 7)); hp = .55 + .12 * std::sin(b.clock * 9); break;
      case SLEEP: dy = -(k.neck - k.up) + k.head * .55; dz = -k.headFwd + k.len * .16; hy = (b.seed > .5 ? 1 : -1) * 2.75; hp = .22; rate = 2; break;
      default: p.flap = 0; }
    if (b.kind == PELICAN && (b.act == SWIM || b.act == REST)) hp += .75; if (b.kind == SWAN && (b.act == SWIM || b.act == REST)) hp += .12; if (stand && b.act != WALK) p.flap = 0;
    ease(p.pitch, pitch, rate); ease(p.headDy, dy, rate); ease(p.headDz, dz, rate); ease(p.headPitch, hp, rate); ease(p.headYaw, hy, rate);
  }
  /** (rx, rz) the rider, rv his speed. One square decided a call */
  void update(double dt, double rx, double rz, double rv, int budget = 1) {
    dt = std::min(dt, .1); const int c0 = (int)std::floor(rx / CELL), k0 = (int)std::floor(rz / CELL), R = (int)std::ceil(REACH / CELL); const auto off = [&](int cx, int cz) { return std::hypot((cx + .5) * CELL - rx, (cz + .5) * CELL - rz); };
    for (auto it = cells.begin(); it != cells.end();) if (off(it->first.first, it->first.second) > REACH + 60) { for (const Group& g : it->second) alive -= (int)g.b.size(); areas.erase(it->first); it = cells.erase(it); } else ++it;
    for (int ring = 0; ring <= R && budget > 0; ring++) for (int i = -ring; i <= ring && budget > 0; i++) for (int j = -ring; j <= ring && budget > 0; j++) { if (std::max(std::abs(i), std::abs(j)) != ring) continue; const int cx = c0 + i, cz = k0 + j; if (off(cx, cz) > REACH || cells.count({cx, cz})) continue; const double mx = (cx + .5) * CELL, mz = (cz + .5) * CELL; if (alive >= TOTAL_CAP || !w.loaded(mx, mz) || !w.loaded(mx - 90, mz - 90) || !w.loaded(mx + 90, mz - 90) || !w.loaded(mx - 90, mz + 90) || !w.loaded(mx + 90, mz + 90)) continue; auto g = decide(cx, cz); if (areas.count({cx, cz})) budget--; for (const Group& q : g) alive += (int)q.b.size(); cells[{cx, cz}] = std::move(g); }
    for (auto& kv : cells) for (Group& g : kv.second) { if ((g.left -= dt) <= 0) plan(g); for (size_t i = 0; i < g.b.size(); i++) step(g, i, dt, rx, rz, rv); }
  }
  template <class F> void each(F f) const { for (const auto& kv : cells) for (const Group& g : kv.second) for (const Bird& b : g.b) f(b); }
};
/** the matrix rows (3x4) and four numbers the shader wants */
inline void instance(const Bird& b, float* q) { const Pose& p = b.p; const double c = std::cos(p.heading), s = std::sin(p.heading), cp = std::cos(p.pitch), sp = std::sin(p.pitch), z = b.size;
  const float R[12] = {(float)(c * z), (float)(s * sp * z), (float)(s * cp * z), (float)p.x, 0, (float)(cp * z), (float)(-sp * z), (float)p.y, (float)(-s * z), (float)(c * sp * z), (float)(c * cp * z), (float)p.z}; std::copy(R, R + 12, q);
  q[12] = (float)(std::floor(clamp(p.flap * .5 + .5, 0, 1) * 127) + (p.open ? 128 : 0) + (p.legs ? 256 : 0) + clamp(p.bright * .5, 0, .99)); q[13] = (float)p.headDy; q[14] = (float)p.headDz; q[15] = (float)(std::floor(clamp((p.headPitch + 2) * 128, 0, 511)) + clamp((p.headYaw + 3.2) / 6.4, 0, .999)); }
}}
