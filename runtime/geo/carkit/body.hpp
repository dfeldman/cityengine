// carkit/body.hpp — assetkit/carkit/src/geometry/body.ts: a vehicle body from a spec, cross-section rings swept from the tail to the nose.
// Line-by-line: every `// body.ts:N` tag is the TS line the block starts at. Math.min/max are jsMin/jsMax (NaN and -0 as JS), Math.acos is the
// fdlibm one (js_atrig.hpp), Math.sin/cos are V8's (js_trig.hpp), Set<number> is an insertion-ordered NumSet, Array.sort is std::stable_sort.
#pragma once
#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "builder.hpp"
#include "spec.hpp"

namespace geo {
namespace carkit {

// body.ts:30
struct WheelSlot {
  double x = 0, y = 0, z = 0, radius = 0, width = 0;  // centre in the vehicle frame at rest on flat ground
  bool steers = false;
  int side = 1;  // -1 left, +1 right
};

// body.ts:42
struct CarLayout {
  CarSpec spec;
  std::vector<WheelSlot> wheels;
  double wheelbase = 0, track = 0, frontAxleZ = 0, rearAxleZ = 0;
  V3 min{}, max{};  // the body's extent, mirrors and roof furniture included
  double maxSteer = 0;
};

// body.ts:57  colours
constexpr Rgb DARK{0.13, 0.13, 0.14}, TRIM{0.18, 0.18, 0.19}, BED{0.2, 0.2, 0.21}, PLATE{0.92, 0.92, 0.88}, HEAD{0.93, 0.93, 0.88},
    TAIL{0.55, 0.06, 0.06}, AMBER{0.9, 0.5, 0.08}, REVERSE{0.85, 0.85, 0.85}, SIGN{0.95, 0.9, 0.7}, STRIPE{0.85, 0.12, 0.1},
    SIGN_WHITE{1.0, 0.97, 0.88}, INK{0.05, 0.05, 0.05}, TAXI_BLUE{0.08, 0.2, 0.62}, FR_BLUE{0.05, 0.16, 0.55}, FR_RED{0.85, 0.08, 0.1},
    GOLD{0.95, 0.75, 0.2}, CHROME{0.75, 0.77, 0.8};
// body.ts:75  bus door width, roof pod heights (metres)
struct BusT { double door, acH, podH; };
constexpr BusT BUS{1.25, 0.22, 0.3};
// body.ts:86  An open car (convertible): DROP is the windscreen frame's back face, COCKPIT the seats, headrests and folded hood.
struct OpenT { double drop, seatX, seatW, seatZ, seatT, backLo, backHi, headHi, headW, hoodH, hoodL, rail, wheelZ; Rgb leather, fabric; };
constexpr OpenT OPEN{0.03, 0.36, 0.42, 0.1, 0.13, 0.22, 0.32, 0.47, 0.2, 0.12, 0.22, 0.08, 0.38, {0.55, 0.33, 0.19}, {0.07, 0.07, 0.08}};
// body.ts:95  A smart's safety cell
struct SmartT { double gap, band; };
constexpr SmartT SMART{0.03, 0.17};
// body.ts:97  Tunables for the glasshouse
struct GlasshouseT {
  double beltRise, slantRear, slantLast, slantLastBox, corner, slantShare, header, headerBig, aFrac, aPillar, dPillar, pillar, pillarBig, pillarSchool, seam, seamOut;
};
constexpr GlasshouseT GLASSHOUSE{0.06, 0.03, 0.38, 0.14, 0.06, 0.3, 0.075, 0.16, 0.3, 0.15, 0.42, 0.12, 0.14, 0.16, 0.012, 0.004};
// body.ts:114  Taxi signs and checker band, metres
struct TaxiT { double signW, signH, signD, letterFill, checkerH, darkW, darkH, darkD; };
constexpr TaxiT TAXI_DIM{0.66, 0.17, 0.26, 0.62, 0.12, 0.52, 0.13, 0.2};

struct Knot { double z, y; };  // body.ts:117 type Knot = [z, y]

// body.ts:120  A piecewise-linear line along the car; outside its knots it holds the end values. Knots by decreasing z.
struct Line {
  std::vector<Knot> knots;
  double operator()(double z) const {
    if (z >= knots[0].z) return knots[0].y;
    for (size_t i = 0; i + 1 < knots.size(); i++) {
      double z0 = knots[i].z, y0 = knots[i].y;
      double z1 = knots[i + 1].z, y1 = knots[i + 1].y;
      if (z <= z0 && z >= z1) return z0 - z1 < 1e-9 ? y1 : y0 + ((z - z0) / (z1 - z0)) * (y1 - y0);
    }
    return knots.back().y;
  }
};
inline Line line(std::vector<Knot> knots) { return Line{std::move(knots)}; }

// body.ts:133  Keep knots strictly ordered front to back, at least `gap` apart, never past `floor`.
inline std::vector<double> ordered(const std::vector<double>& zs, double gap, double floor) {
  std::vector<double> out = zs;
  for (size_t i = 1; i < out.size(); i++) out[i] = jsMax(floor, jsMin(out[i], out[i - 1] - gap));
  return out;
}

// a JS Set<number>: insertion order, SameValueZero
struct NumSet {
  std::vector<double> v;
  void add(double x) {
    for (double e : v) if (e == x || (std::isnan(e) && std::isnan(x))) return;
    v.push_back(x);
  }
};

struct Station { double z, side, well, tie; };  // body.ts:139

struct BuildResult { Builder body; CarLayout layout; };

// body.ts:141
inline BuildResult buildBody(const CarSpec& input) {
  const CarSpec s = sanitize(input);
  Builder out;
  const double L = s.length, W = s.width, H = s.height;
  const double w = W / 2;
  const double R = s.wheelRadius;
  const double Ra = R * 1.1;
  const double wb = s.wheelbase;
  const double zFA = wb / 2, zRA = -wb / 2;
  const double zF = zFA + s.frontOverhang;
  const double zR = zF - L;
  const double yF = s.clearance;
  const bool big = H > 2.6;  // buses and trucks: squarer corners, chunkier lamps
  const double scale = jsMin(1.4, W / 1.8);
  const double ch = 0.07 * scale;                  // shoulder chamfer
  const double rc = (big ? 0.12 : 0.07) * scale;   // roof edge chamfer
  const double lip = 0.025;
  const double noseCh = big ? 0.12 : 0.24;
  const double tailCh = big ? 0.1 : 0.18;
  // cars get a body-colour front and back with a dark intake; vans, trucks and buses keep black bumpers
  const bool vanLike = s.archetype == "van" || s.archetype == "postvan";
  const bool open = s.archetype == "convertible";
  const bool smart = s.archetype == "smart";
  const double cellB = zRA + Ra + SMART.gap, cellA = cellB + SMART.band;
  auto inCell = [&](double z) -> bool { return smart && z > cellB && z < cellA; };
  const bool car = !big && !vanLike && s.archetype != "pickup";
  // the side bulges: widest a little below the shoulder, tucked in at the sill
  const double tuck = (big ? 0.02 : 0.045) * scale;
  // the roof and bonnet are crowned, not flat
  const double crown = (big ? 0.025 : 0.04) * scale;
  // fender flares over the wheels (body.ts:166)
  double flare = 0;
  if (s.archetype == "coupe") flare = 0.05;
  else if (s.archetype == "convertible") flare = 0.045;
  else if (s.archetype == "smart") flare = 0.03;
  else if (s.archetype == "suv") flare = 0.035;
  else if (s.archetype == "pickup") flare = 0.03;
  else if (s.archetype == "hatchback") flare = 0.025;
  else if (s.archetype == "sedan") flare = 0.02;
  const bool school = s.archetype == "schoolbus";
  const double wIn = w - s.wheelWidth * (s.tail == "cargo" || s.archetype == "bus" || school ? 1.5 : 1) - 0.06;
  const double sill = yF + 0.05;
  const bool cargo = s.tail == "cargo";

  // ---- where things are along the car, front to back --------------------------------------------------  body.ts:178
  const double zMin = zR + tailCh + 0.05;
  std::vector<double> o3 = ordered({zF - s.hoodLength, zF - s.hoodLength - s.windscreenRake, zF - s.hoodLength - s.windscreenRake - s.cabinLength}, 0.05, zMin);
  double ws0 = o3[0], ws1 = o3[1], re = o3[2];
  ws0 = jsMin(ws0, zF - 0.02);
  double rw1 = re;
  if (s.tail == "notch" || s.tail == "fast" || s.tail == "hatch") {
    rw1 = jsMax(re - s.rearRake, s.tail == "hatch" ? zR + 0.1 : zR + 0.3);
    if (rw1 >= re - 0.05) { re = jsMax(rw1 + 0.05, re); }
  }
  const double deck = s.deckHeight;
  const double beltH = s.beltHeight;
  // a cab-over's cab is taller (the driver sits on the engine); a deflector on its roof meets the box  body.ts:197
  const double cabH = !cargo ? H : s.archetype == "trucheu" ? jsMin(H - 0.25, jsMax(2.9, H * 0.8)) : jsMin(H - 0.45, jsMax(2.3, H * 0.74));

  // the belt: bonnet, beltline, then whatever the tail does  body.ts:200
  std::vector<Knot> beltKnots = {{zF, s.noseHeight - (big ? 0.04 : 0.08)}, {zF - noseCh * 0.4, s.noseHeight - 0.015},
                                 {zF - noseCh, s.noseHeight}, {ws0, beltH}, {re, beltH + (car && s.tail != "box" ? GLASSHOUSE.beltRise : 0)}};
  // the roof: rises up the windscreen from the bonnet, then the tail's own shape
  std::vector<Knot> roofKnots = {{ws0, beltH}, {ws1, cabH}};
  double roofEnd = re;
  if (s.tail == "notch" || s.tail == "fast") {
    // an open car: the windscreen frame, then straight down to the cockpit at the beltline
    if (open) { roofKnots.push_back({ws1 - OPEN.drop, beltH + 0.01}); roofKnots.push_back({re, beltH}); roofKnots.push_back({rw1, deck}); }
    else { roofKnots.push_back({re, H}); roofKnots.push_back({rw1, deck}); }
    beltKnots.push_back({rw1, deck}); beltKnots.push_back({zR + tailCh, deck}); beltKnots.push_back({zR + tailCh * 0.4, deck - 0.02}); beltKnots.push_back({zR, deck - 0.07});
    roofEnd = open ? ws1 - OPEN.drop : rw1;
  } else if (s.tail == "hatch") {
    roofKnots.push_back({re, H}); roofKnots.push_back({rw1, deck});
    beltKnots.push_back({rw1, deck}); beltKnots.push_back({zR, deck - 0.05});
    roofEnd = rw1;
  } else if (s.tail == "box") {
    const double top = zR + jsMax(s.rearRake, 0.04);
    roofKnots.push_back({top, H}); roofKnots.push_back({zR, H - s.rearRake * 0.8});
    beltKnots.push_back({zR, beltH});
    roofEnd = zR;
  } else if (s.tail == "bed") {
    roofKnots.push_back({re, H});
    beltKnots.push_back({re - 0.01, deck}); beltKnots.push_back({zR + tailCh, deck}); beltKnots.push_back({zR, deck - 0.04});
  } else if (s.tail == "cargo") {
    roofKnots.push_back({re, cabH});
  }
  const Line yB = line(beltKnots);
  const Line roofLine = line(roofKnots);
  const double zBack = cargo ? re : zR;
  auto yT = [&](double z) -> double { return (z > ws0 || z < roofEnd - 1e-6) ? yB(z) : jsMax(yB(z), roofLine(z)); };
  const double noseIn = (big ? 0.035 : 0.09) * W;
  const double tailIn = (big ? 0.03 : 0.06) * W;
  const Line baseW = line({{zF, w - noseIn}, {zF - noseCh * 0.4, w - noseIn * 0.3}, {zF - noseCh, w}, {zBack + tailCh, w},
                           {zBack + tailCh * 0.4, w - tailIn * 0.3}, {zBack, w - tailIn}});
  const std::vector<double> axleZs = cargo ? std::vector<double>{zFA} : std::vector<double>{zFA, zRA};  // `cargo ? [zFA] : [zFA, zRA]`
  auto flareAt = [&](double z) -> double {  // body.ts:238
    double f = 0;
    for (double za : axleZs) f = jsMax(f, flare * jsMax(0, jsMin(1, (Ra * 1.7 - std::fabs(z - za)) / (Ra * 0.5))));
    return f;
  };
  auto halfW = [&](double z) -> double { return baseW(z) + flareAt(z); };

  // ---- the side windows, and the pillars between them ----------------------------------------------------  body.ts:248
  const double windowEnd = s.tail == "box" ? zR + jsMax(s.rearRake, 0.04) + (big ? 0.25 : vanLike ? 0.18 : GLASSHOUSE.dPillar) : re;
  const double pillar = school ? GLASSHOUSE.pillarSchool : big ? GLASSHOUSE.pillarBig : GLASSHOUSE.pillar;
  const double header = big ? GLASSHOUSE.headerBig : GLASSHOUSE.header;
  std::vector<std::pair<double, double>> windows;
  {
    const double n = jsMax(1, s.sideWindows);
    const double span = ws1 - windowEnd;
    const double each = (span - (n + 1) * pillar) / n;
    if (each > 0.15 && !open) {
      for (int i = 0; i < n; i++) {
        double top = ws1 - pillar * (i == 0 ? 0.5 : 1) - i * (each + pillar);
        windows.push_back({top, top - each});
      }
      // the first window reaches forward down the windscreen's rake (cars: on a bus the rake is a few cm)
      if (!big && !vanLike) windows[0].first = ws1 + (ws0 - ws1) * GLASSHOUSE.aFrac;
    }
  }
  auto glassAllowed = [&](size_t i) -> bool { return s.sideGlass == "full" || (s.sideGlass == "front" && i == 0); };

  // ---- stations: every z where some line bends ------------------------------------------------------------  body.ts:268
  NumSet keys;
  for (double k : {zF, zF - noseCh * 0.4, zF - noseCh, ws0, ws1, re, zBack + tailCh, zBack + tailCh * 0.4, zBack}) keys.add(k);
  if (flare > 0) for (double za : axleZs) for (double d : {-1.7, -1.2, 1.2, 1.7}) keys.add(za + d * Ra);
  if (rw1 != re) keys.add(rw1);
  if (open) keys.add(ws1 - OPEN.drop);
  if (smart) { keys.add(cellA); keys.add(cellB); }
  if (s.tail == "box") keys.add(zR + jsMax(s.rearRake, 0.04));
  if (s.tail == "bed") keys.add(re - 0.01);
  for (auto& ab : windows) { keys.add(ab.first); keys.add(ab.second); }
  // the window shaping (below) bends the glass's top line here
  std::vector<double> slants;
  for (size_t i = 0; i < windows.size(); i++) {
    double a = windows[i].first, b = windows[i].second;
    slants.push_back(big ? 0 : i == windows.size() - 1
                                   ? jsMin((a - b) * GLASSHOUSE.slantShare, s.tail == "box" ? GLASSHOUSE.slantLastBox : GLASSHOUSE.slantLast)
                                   : GLASSHOUSE.slantRear);
  }
  for (size_t i = 0; i < windows.size(); i++) {
    double a = windows[i].first, b = windows[i].second;
    if (slants[i] > 0) keys.add(jsMin(a - 0.02, b + slants[i]));
    if (!big && i > 0) keys.add(a - GLASSHOUSE.corner);
  }
  const std::vector<double>& axles = axleZs;
  // the side's lower edge: the sill, a little chin at each end, and an arch over each axle  body.ts:292
  const Line sillAt = line({{zF, sill + 0.08}, {zF - noseCh, sill}, {zBack + tailCh, sill}, {zBack, sill + 0.06}});
  const int ARCH = 6;
  const double PI = 3.141592653589793;  // Math.PI
  auto archAt = [&](double za, double z) -> double {
    // the arch is the polygon through the points at theta = k pi/6; interpolate along its edges
    double t = jsAcos(jsMax(-1, jsMin(1, (z - za) / Ra)));
    double k = jsMin(ARCH - 1, std::floor(t / (PI / ARCH)));
    double t0 = (k * PI) / ARCH, t1 = ((k + 1) * PI) / ARCH;
    double z0 = za + Ra * jsCos(t0), z1 = za + Ra * jsCos(t1);
    double y0 = R + Ra * jsSin(t0), y1 = R + Ra * jsSin(t1);
    return y0 + ((z - z0) / (z1 - z0)) * (y1 - y0);
  };
  std::vector<Station> stations;
  auto inArch = [&](double z) -> std::optional<double> {
    for (double za : axles) if (std::fabs(z - za) < Ra - 1e-6) return za;
    return std::nullopt;
  };
  for (double z : keys.v) {
    if (z > zF + 1e-9 || z < zBack - 1e-9) continue;
    auto za = inArch(z);
    if (!za) stations.push_back({z, sillAt(z), yF, 0});
    else { double y = archAt(*za, z); stations.push_back({z, y, y, 0}); }
  }
  for (double za : axles) {
    stations.push_back({za - Ra, sillAt(za - Ra), yF, -1});
    stations.push_back({za + Ra, sillAt(za + Ra), yF, 1});
    for (int k = 0; k <= ARCH; k++) {
      double t = (k * PI) / ARCH;
      double y = R + Ra * jsSin(t);
      stations.push_back({za + Ra * jsCos(t), y, y, 0});
    }
  }
  std::stable_sort(stations.begin(), stations.end(), [](const Station& a, const Station& b) {
    double d = a.z - b.z;
    double c = (d != 0 && !std::isnan(d)) ? d : a.tie - b.tie;  // a.z - b.z || a.tie - b.tie
    return c < 0;
  });
  // drop near-duplicates that would only make slivers (but keep the deliberate same-z arch pairs)
  std::vector<Station> st;
  for (const Station& x : stations) {
    if (!st.empty()) {
      const Station& prev = st.back();
      if (std::fabs(prev.z - x.z) < 1e-4 && std::fabs(prev.side - x.side) < 1e-4) continue;
    }
    st.push_back(x);
  }

  // ---- rings ------------------------------------------------------------------------------------------  body.ts:323
  auto ring = [&](const Station& x) -> std::vector<V3> {
    const double z = x.z;
    const double hw = halfW(z);
    const double b = yB(z);
    const double t = yT(z);
    const double wD = hw - ch;
    const double side = jsMin(x.side, b - ch * 0.5);
    const double well = jsMin(x.well, side);
    const double shoulder = jsMax(side, b - ch);
    const double mid = side + (shoulder - side) * 0.42;
    const double hG = jsMax(0, t - b);
    const double k = jsMin(1, hG / jsMax(0.2, H - beltH));
    const double e0 = wD - 0.02 * k, e1 = b + jsMin(lip, hG);
    const double f0 = wD - s.tumblehome * k, f1 = b + jsMax(jsMin(lip, hG), hG - rc * k);
    // the top of the side glass, a header strip below f, on the same plane
    double hy = jsMax(e1, f1 - (z > ws1 && !big && !vanLike ? GLASSHOUSE.aPillar : header) * k);
    // Shaped windows, not rectangles: inside a window the glass's top drops toward its rear edge
    for (size_t i = 0; i < windows.size(); i++) {
      double wa = windows[i].first, wbk = windows[i].second;
      if (z > wa + 1e-6 || z < wbk - 1e-6) continue;
      double G = hy - e1;
      double cut = 0;
      if (slants[i] > 0) cut = jsMax(cut, G * jsMax(0, jsMin(1, (wbk + slants[i] - z) / slants[i])));
      if (!big && i > 0) cut = jsMax(cut, G * 0.35 * jsMax(0, jsMin(1, (z - (wa - GLASSHOUSE.corner)) / GLASSHOUSE.corner)));
      hy -= cut;
    }
    const double ht = f1 - e1 > 1e-6 ? (hy - e1) / (f1 - e1) : 0;
    const double h0 = e0 + (f0 - e0) * ht, h1 = hy;
    // the crown: over the roof the edges drop (the spec height is the ridge); over the bonnet the ridge rises
    const double g0 = wD - s.tumblehome * k - rc * k, g1 = t - crown * k;
    const double top = t + crown * (1 - k);
    const double bx = hw - tuck, cx = hw - 0.012;
    return {{-wIn, yF, z}, {wIn, yF, z}, {wIn, well, z}, {bx, side, z}, {hw, mid, z}, {cx, shoulder, z}, {wD, b, z},
            {e0, e1, z}, {h0, h1, z}, {f0, f1, z}, {g0, g1, z}, {0, top, z}, {-g0, g1, z}, {-f0, f1, z},
            {-h0, h1, z}, {-e0, e1, z}, {-wD, b, z}, {-cx, shoulder, z}, {-hw, mid, z}, {-bx, side, z}, {-wIn, well, z}};
  };
  // what each segment of the ring is, in ring order  body.ts:367
  enum Seg { FLOOR, WELL, SIDE, GLASS_, HEADER, CHAMFER, TOP };
  static const Seg SEG[21] = {FLOOR, WELL, WELL, SIDE, SIDE, SIDE, SIDE, GLASS_, HEADER, CHAMFER, TOP, TOP, CHAMFER,
                              HEADER, GLASS_, SIDE, SIDE, SIDE, SIDE, WELL, WELL};
  std::vector<std::vector<V3>> rings;
  for (const Station& x : st) rings.push_back(ring(x));

  auto topRole = [&](double z) -> RoleId {  // body.ts:371
    if (z > ws0) return Role::PAINT;
    if (z > ws1) return Role::GLASS;
    // the cockpit is the dark interior, between the windscreen frame and the folded hood
    if (open) return z > ws1 - OPEN.drop ? Role::PAINT : z > re ? Role::FIXED : Role::PAINT;
    if (s.tail == "bed" && z < re) return Role::FIXED;
    if (z > re || s.tail == "box") return Role::PAINT2;
    if (z > rw1) return Role::GLASS;
    return Role::PAINT;
  };
  auto glassRole = [&](double z) -> RoleId {  // body.ts:381
    if (open) return Role::PAINT;
    if (inCell(z)) return Role::PAINT2;
    if (z < windowEnd) return Role::PAINT2;
    if (z > ws1 && !(!windows.empty() && z < windows[0].first && glassAllowed(0))) return z > ws1 ? Role::PAINT : Role::PAINT2;
    for (size_t i = 0; i < windows.size(); i++) {
      double a = windows[i].first, b = windows[i].second;
      if (z < a && z > b) return glassAllowed(i) ? Role::GLASS : Role::PAINT;
    }
    return (s.sideGlass == "full" || z > (windows.empty() ? ws1 : windows[0].second)) ? Role::PAINT2 : Role::PAINT;
  };
  auto segRole = [&](int seg, int r) -> RoleId {  // body.ts:392
    if (seg < 0) return Role::PAINT;  // the end caps
    double zm = (st[r].z + st[r + 1].z) / 2;
    switch (SEG[seg]) {
      case FLOOR: case WELL: return Role::FIXED;
      case SIDE: return inCell(zm) ? Role::PAINT2 : Role::PAINT;
      case GLASS_: return glassRole(zm);
      // the frame over the glass: body colour wherever there is glass below it
      case HEADER: { RoleId g = glassRole(zm); return g == Role::PAINT ? Role::PAINT : Role::PAINT2; }
      // the roof's edge chamfer, in the roof's colour wherever there is a roof
      case CHAMFER: return (zm <= ws1 && zm >= jsMax(roofEnd, s.tail == "bed" ? re : -std::numeric_limits<double>::infinity())) ? Role::PAINT2 : Role::PAINT;
      case TOP: return topRole(zm);
    }
    return Role::PAINT;
  };
  // FIXED faces in the sweep (the wheel wells, the floor, a pickup's bed) take the dark trim colour
  out.sweep(rings, std::function<RoleId(int, int)>(segRole), DARK);

  // ---- boxes: lamps, bumpers, mirrors, plates --------------------------------------------------------------  body.ts:411
  const double sides[2] = {-1, 1};
  auto box = [&](double x0, double x1, double y0, double y1, double z0, double z1, RoleId role, Rgb colour = DARK, double bevel = 0) {
    out.box({jsMin(x0, x1), y0, z0}, {jsMax(x0, x1), y1, z1}, role, colour, bevel);
  };
  const double wF = halfW(zF);
  const double noseTop = yB(zF);
  // headlamps: slim slits in the upper nose that wrap round the corner (on a bus or truck, square, low down)
  const double lampH = (big ? 0.16 : car ? 0.075 : 0.1) * scale;
  const double headY = big ? yF + 0.45 : noseTop - 0.05 - lampH;
  const double bumperTop = yF + (big ? 0.32 : car ? 0.2 : 0.16) * jsMax(1, scale * 0.9);
  const double zC = zF - noseCh * 0.4;
  for (double sd : sides) {
    box(sd * wF * 0.42, sd * wF * 0.995, headY, headY + lampH, zF - 0.12, zF + 0.012, Role::HEAD, HEAD, 0.01);
    if (!big) {
      // the wrap: a short return along the wing
      box(sd * (halfW(zC) - 0.03), sd * (halfW(zC) + 0.006), headY + lampH * 0.15, headY + lampH, zC - 0.16, zC + 0.02, Role::HEAD, HEAD);
    }
    // indicators in the bumper's outer corners on a car, beside the lamps on anything bigger
    if (car) box(sd * wF * 0.74, sd * wF * 0.93, bumperTop - 0.06, bumperTop - 0.02, zF - 0.1, zF + 0.055, sd < 0 ? Role::IND_L : Role::IND_R, AMBER);
    else box(sd * wF * 0.87, sd * wF * 0.97, headY - lampH * 0.65, headY - 0.01, zF - 0.1, zF + 0.012, sd < 0 ? Role::IND_L : Role::IND_R, AMBER);
  }
  if (car) {  // body.ts:437
    // a body-colour bumper, a slim grille between the lamps, a wide dark intake and a lip below it
    box(-(wF + 0.012), wF + 0.012, yF + 0.03, bumperTop, zF - 0.28, zF + 0.04, Role::PAINT, DARK, 0.035);
    box(-wF * 0.36, wF * 0.36, headY + 0.012, headY + lampH - 0.008, zF - 0.1, zF + 0.01, Role::FIXED, TRIM);
    box(-wF * 0.58, wF * 0.58, yF + 0.07, bumperTop - 0.05, zF - 0.1, zF + 0.048, Role::FIXED, TRIM, 0.015);
    box(-(wF - 0.04), wF - 0.04, yF - 0.015, yF + 0.04, zF - 0.3, zF + 0.035, Role::FIXED, DARK);
    box(-0.22, 0.22, bumperTop - 0.17, bumperTop - 0.07, zF + 0.048, zF + 0.06, Role::FIXED, PLATE);
  } else {
    // a pickup's grille is a big square truck grille; a van's or a bus's is a band between the lamps
    const bool tall = s.archetype == "pickup" || s.archetype == "truckus";
    box(-wF * (tall ? 0.42 : 0.44), wF * (tall ? 0.42 : 0.44), tall ? bumperTop + 0.02 : headY + 0.01,
        jsMin(headY + lampH, noseTop - 0.04) - (tall ? 0 : 0.01), zF - 0.08, zF + 0.008, Role::FIXED, TRIM);
    box(-(wF + 0.015), wF + 0.015, yF - 0.02, bumperTop, zF - 0.3, zF + 0.05, Role::FIXED, TRIM, 0.03);
    box(-0.24, 0.24, yF + 0.04, yF + 0.04 + 0.11, zF + 0.05, zF + 0.065, Role::FIXED, PLATE);
  }
  // side repeaters on the front wings  body.ts:452
  for (double sd : sides) {
    double zr = jsMin(zF - noseCh - 0.05, zFA + Ra + 0.12);
    double yr = jsMax(archAt(zFA, zFA) + 0.04, yB(zr) - ch - 0.1);
    if (yr < yB(zr) - ch) box(sd * (halfW(zr) - 0.01), sd * (halfW(zr) + 0.012), yr, yr + 0.035, zr - 0.06, zr, sd < 0 ? Role::IND_L : Role::IND_R, AMBER);
  }
  // mirrors, at the foot of the windscreen  body.ts:459
  const double mz = jsMin(ws0 - 0.08, zF - 0.2);
  const double mh = big ? 0.32 : 0.1;
  const double my = big ? H * 0.62 : beltH + 0.02;
  for (double sd : sides) {
    box(sd * (halfW(mz) - 0.05), sd * (halfW(mz) + (big ? 0.24 : 0.13)), my, my + mh, mz - (big ? 0.12 : 0.14), mz, Role::PAINT2, DARK, big ? 0.015 : 0.025);
  }

  // ---- door shut lines and handles (cars): thin dark strips laid on the side's profile  body.ts:468
  const bool carDoors = !big && s.archetype != "van";
  if (carDoors && !windows.empty()) {
    auto seamAt = [&](double z) {
      auto za = inArch(z);
      double yS = (!za ? sillAt(z) : archAt(*za, z)) + 0.01;
      double b = yB(z), hw = halfW(z);
      double yTop = b - ch - 0.01;
      if (yTop - yS < 0.15) return;
      double yMid = yS + (jsMax(yS, b - ch) - yS) * 0.42;
      double o = GLASSHOUSE.seamOut, d = GLASSHOUSE.seam / 2;
      // the profile, bottom to top: tucked at the sill, widest at the middle, a hair in at the shoulder
      const double prof[3][2] = {{hw - tuck * jsMax(0, (yMid - yS) / jsMax(1e-3, yMid - sill)), yS}, {hw, yMid}, {hw - 0.012, yTop}};
      for (double sd : sides) {
        for (int i = 0; i < 2; i++) {
          double x0 = prof[i][0], y0 = prof[i][1], x1 = prof[i + 1][0], y1 = prof[i + 1][1];
          auto p = [&](double x, double y, double zz) -> V3 { return {sd * (x + o), y, zz}; };
          V3 A = p(x0, y0, z - d), B = p(x0, y0, z + d), C = p(x1, y1, z + d), D = p(x1, y1, z - d);
          // outward for either side: wind by the side's sign
          if (sd > 0) { out.tri(A, C, B, Role::FIXED, DARK); out.tri(A, D, C, Role::FIXED, DARK); }
          else { out.tri(A, B, C, Role::FIXED, DARK); out.tri(A, C, D, Role::FIXED, DARK); }
        }
      }
    };
    auto handle = [&](double z) {
      double y = yB(z) - ch - 0.1;
      for (double sd : sides) box(sd * (halfW(z) - 0.01), sd * (halfW(z) + 0.018), y, y + 0.035, z - 0.17, z - 0.03, Role::FIXED, TRIM, 0.008);
    };
    const double zDoor0 = jsMin(ws0 - 0.04, jsMax(zFA - Ra - 0.06, windows[0].first - 0.05));
    seamAt(zDoor0);
    const size_t last = windows.size() - 1;
    const double zB = windows[0].second - pillar / 2;
    seamAt(zB);
    handle(zB - 0.03);
    if (windows.size() > 1 && s.tail != "box") {
      const double zC2 = jsMax(windows[last].second - 0.03, zRA + Ra * 0.55);
      seamAt(zC2);
      handle(zC2 + 0.02);
      if (last > 1) seamAt(windows[1].second - pillar / 2);
    } else if (windows.size() > 1) {
      // a box tail's rear door ends at the C pillar; the window behind is a fixed quarter light
      const double zC2 = windows[1].second - pillar / 2;
      seamAt(zC2);
      handle(zC2 + 0.02);
    }
  }

  // the tail  body.ts:516
  const double tailZ = cargo ? zR : zBack;
  const double tailTop = cargo ? jsMax(deck, R * 2 + 0.12) + 0.3 : yB(zR);
  const double wR = cargo ? w - 0.02 : halfW(zR);
  const bool tallTail = s.tail == "box" || cargo;
  const double rearBumperTop = cargo ? yF + 0.22 : bumperTop;
  for (double sd : sides) {
    if (tallTail) {
      const double y0 = cargo ? jsMax(deck, R * 2 + 0.12) + 0.05 : jsMax(bumperTop + 0.05, beltH - 0.45);
      const double y1 = cargo ? y0 + 0.28 : beltH + 0.08;
      const double yM = y0 + (y1 - y0) * 0.6;
      box(sd * wR * 0.8, sd * wR * 0.96, yM, y1, tailZ - (big ? 0.05 : 0.012), tailZ + 0.04, Role::TAIL, TAIL);
      box(sd * wR * 0.8, sd * wR * 0.96, y0 + (yM - y0) * 0.45, yM - 0.01, tailZ - (big ? 0.05 : 0.012), tailZ + 0.035, sd < 0 ? Role::IND_L : Role::IND_R, AMBER);
      box(sd * wR * 0.8, sd * wR * 0.96, y0, y0 + (yM - y0) * 0.4, tailZ - (big ? 0.05 : 0.012), tailZ + 0.03, Role::REVERSE, REVERSE);
    } else {
      // a slim lamp cluster across the tail that wraps round the corner, indicator and reversing lamp inboard
      const double y1 = tailTop - 0.05, y0 = y1 - 0.09 * scale;
      box(sd * wR * 0.42, sd * wR * 0.995, y0, y1, zR - 0.015, zR + 0.12, Role::TAIL, TAIL, 0.006);
      const double zT = zR + tailCh * 0.4;
      box(sd * (halfW(zT) - 0.03), sd * (halfW(zT) + 0.006), y0, y1, zT - 0.02, zT + 0.14, Role::TAIL, TAIL);
      box(sd * wR * 0.22, sd * wR * 0.41, y0 + 0.01, y1, zR - 0.012, zR + 0.012, sd < 0 ? Role::IND_L : Role::IND_R, AMBER);
      box(sd * wR * 0.6, sd * wR * 0.8, rearBumperTop - 0.07, rearBumperTop - 0.025, zR - 0.055, zR + 0.1, Role::REVERSE, REVERSE);
    }
  }
  if (car) {  // body.ts:543
    box(-(wR + 0.012), wR + 0.012, yF + 0.03, rearBumperTop, zR - 0.04, zR + 0.25, Role::PAINT, DARK, 0.035);
    box(-(wR - 0.06), wR - 0.06, yF - 0.015, yF + 0.07, zR - 0.05, zR + 0.3, Role::FIXED, TRIM, 0.01);
    box(-0.22, 0.22, rearBumperTop + 0.02, rearBumperTop + 0.12, zR - 0.012, zR + 0.0, Role::FIXED, PLATE);
  } else {
    box(-(wR + 0.015), wR + 0.015, yF - 0.02, rearBumperTop, zR - 0.05, zR + (cargo ? 0.12 : 0.3), Role::FIXED, TRIM, 0.03);
    box(-0.24, 0.24, rearBumperTop + 0.03, rearBumperTop + 0.14, zR - 0.065, zR - 0.05, Role::FIXED, PLATE);
  }

  // ---- an open car's cockpit: two seats with headrests, the wheel, the folded hood, the door tops ---------------  body.ts:552
  if (open) {
    const double cs = W / 1.8;
    const double zs = re + OPEN.seatZ;
    for (double sd : sides) {
      const double x0 = sd * (OPEN.seatX - OPEN.seatW / 2) * cs, x1 = sd * (OPEN.seatX + OPEN.seatW / 2) * cs;
      box(x0, x1, beltH - OPEN.backLo, beltH + OPEN.backHi, zs, zs + OPEN.seatT, Role::FIXED, OPEN.leather, 0.03);
      const double hx = sd * OPEN.seatX * cs;
      box(hx - OPEN.headW / 2, hx + OPEN.headW / 2, beltH + OPEN.backHi, jsMin(beltH + OPEN.headHi, H - 0.03), zs + 0.02, zs + OPEN.seatT - 0.02,
          Role::FIXED, OPEN.leather, 0.03);
      // the door tops: a body-colour capping along each side of the cockpit
      const double wd = halfW((re + ws1) / 2) - ch;
      box(sd * (wd - OPEN.rail), sd * (wd + 0.005), beltH - 0.01, beltH + 0.035, re, ws1 - OPEN.drop, Role::PAINT, DARK);
    }
    // the steering wheel on the left (-x), leaning back off the dash
    const double wx = -OPEN.seatX * cs;
    box(wx - 0.17, wx + 0.17, beltH + 0.02, beltH + 0.2, ws1 - OPEN.wheelZ - 0.03, ws1 - OPEN.wheelZ, Role::FIXED, DARK);
    // the hood folded into a stack behind the seats
    const double hw = halfW(re) - ch - 0.12;
    box(-hw, hw, beltH - 0.02, beltH + OPEN.hoodH, re - OPEN.hoodL, re + 0.02, Role::FIXED, OPEN.fabric, 0.04);
  }

  // a box tail's rear window is on the tail cap; so is a pickup cab's  body.ts:574
  if (s.tail == "box") {
    const double top = H - s.rearRake * 0.8 - (school ? 0.4 : 0.08);
    const double gw = (w - s.tumblehome - ch) * (big ? 0.85 : 0.78);
    // a bus's or a truck's back is seen from 50 m behind it in traffic: its glass stands 5 cm out
    if (top - beltH > 0.2) box(-gw, gw, beltH + 0.06, top, zR - (big ? 0.05 : 0.012), zR + 0.01, Role::GLASS, DARK);
  }
  if (s.tail == "bed" || cargo) {
    const double gw = (w - s.tumblehome - ch) * 0.7;
    box(-gw, gw, beltH + 0.07, cabH - rc - 0.06, re - 0.012, re + 0.01, Role::GLASS, DARK);
  }
  if (s.tail == "bed") {
    // the bed's floor is the dark top band; give it a lip and a tailgate seam so it reads as open
    const double top = yB(zR + tailCh + 0.1);
    box(-(w - 0.08), w - 0.08, top - 0.005, top + 0.01, zR + 0.1, re - 0.1, Role::FIXED, BED);
  }

  // ---- the box truck's box, on a chassis -------------------------------------------------------------------  body.ts:592
  if (cargo) {
    const double floor = jsMax(deck, R * 2 + 0.12);
    box(-wIn * 0.92, wIn * 0.92, yF, floor, zR + 0.15, re + 0.05, Role::FIXED, DARK);
    box(-(w + 0.03), w + 0.03, floor, H, zR, re - 0.1, Role::PAINT2, DARK, 0.05);
    // a fire engine's or an ambulance's bodywork comes down to the sill, cut round the rear wheels
    if (s.archetype == "firetruck" || s.archetype == "boxambulance") {
      const double lo = sill + 0.06;
      for (double sd : sides) {
        const double ab[2][2] = {{re - 0.1, zRA + Ra + 0.04}, {zRA - Ra - 0.04, zR}};
        for (auto& pr : ab) {
          double a = pr[0], b = pr[1];
          if (a - b > 0.1) box(sd * (w - 0.1), sd * (w + 0.03), lo, floor, b, a, Role::PAINT2, DARK);
        }
        box(sd * (w - 0.1), sd * (w + 0.03), R + Ra, floor, zRA - Ra - 0.04, zRA + Ra + 0.04, Role::PAINT2, DARK);
      }
    }
    // mud flaps / guards over the rear wheels
    for (double sd : sides) {
      box(sd * (w - s.wheelWidth * 1.5 - 0.04), sd * (w + 0.01), floor - 0.06, floor, zRA - Ra - 0.05, zRA + Ra + 0.05, Role::FIXED, DARK);
    }
  }

  // ---- liveries ------------------------------------------------------------------------------------------  body.ts:614
  /** lettering on a sign's front (+z) and back faces: a label quad `wd` wide, `h` tall, `zc` the sign's middle, `hd` half its depth */
  auto letters = [&](const std::string& text, double y0, double h, double zc, double hd, const Rgb& colour, double wd) {
    double x = wd / 2, y1 = y0 + h, zf = zc + hd + 0.003, zb = zc - hd - 0.003;
    // from in front, +x (the driver's right) is on the viewer's left
    out.label(text, {x, y0, zf}, {-x, y0, zf}, {-x, y1, zf}, {x, y1, zf}, {0, 0, 1}, Role::LETTER, colour);
    out.label(text, {-x, y0, zb}, {x, y0, zb}, {x, y1, zb}, {-x, y1, zb}, {0, 0, -1}, Role::LETTER, colour);
  };
  /** lettering on both sides, centred on `zc`, a label `h` tall and up to `maxW` long standing proud of the side at `x` */
  auto sideText = [&](const std::string& text, double zc, double y0, double h, double maxW, double x, const Rgb& colour, RoleId role = Role::LETTER) {
    double Wh = jsMin(maxW, h * LABEL_ASPECT) / 2, y1 = y0 + h;
    RoleId r = role == Role::PAINT ? Role::LETTER_PAINT : role == Role::PAINT2 ? Role::LETTER_PAINT2 : role == Role::FIXED ? Role::LETTER : role;
    double o = x + (big ? 0.02 : 0.008);
    out.label(text, {o, y0, zc - Wh}, {o, y0, zc + Wh}, {o, y1, zc + Wh}, {o, y1, zc - Wh}, {1, 0, 0}, r, colour);
    out.label(text, {-o, y0, zc + Wh}, {-o, y0, zc - Wh}, {-o, y1, zc - Wh}, {-o, y1, zc + Wh}, {-1, 0, 0}, r, colour);
  };
  /** a horizontal strip on both sides from `za` back to `zb`, following the body's width (stripes, bands) */
  auto sideStrip = [&](double za, double zb, double y0, double y1, RoleId role, Rgb colour = DARK, double out_ = 0.005) {
    if (za <= zb || y1 <= y0) return;
    std::vector<double> zs = {za, zb};
    for (const Station& x : st) if (x.z < za && x.z > zb) zs.push_back(x.z);
    std::stable_sort(zs.begin(), zs.end(), [](double a, double b) { return (b - a) < 0; });  // .sort((a, b) => b - a)
    for (size_t i = 0; i + 1 < zs.size(); i++) {
      double z0 = zs[i + 1], z1 = zs[i];
      for (double sd : sides) {
        double x0 = sd * (halfW(z0) + out_), x1 = sd * (halfW(z1) + out_);
        V3 A{x0, y0, z0}, B{x1, y0, z1}, C{x1, y1, z1}, D{x0, y1, z0};
        if (sd > 0) { out.tri(A, C, B, role, colour); out.tri(A, D, C, role, colour); }
        else { out.tri(A, B, C, role, colour); out.tri(A, C, D, role, colour); }
      }
    }
  };
  /** the cab's checker band: a strip on each side from behind the front wheel to the rear wheel, just under the shoulder */
  auto checkerBand = [&]() {
    double y1 = beltH - ch - 0.05;
    sideStrip(zFA - Ra * 0.9, zRA + Ra * 0.9, y1 - TAXI_DIM.checkerH, y1, Role::CHECKER);
  };
  auto textOr = [&](const char* d) -> std::string { return s.text ? *s.text : std::string(d); };  // s.text ?? 'X'
  const double roofMid = (ws1 + jsMax(re, roofEnd)) / 2;
  const double roofW = w - s.tumblehome - ch - rc;
  double top = H;
  if (s.livery == "taxi") {  // body.ts:658
    // a big lightbox on a dark base, TAXI across both faces in black, and the checker band along both sides
    const double signW = TAXI_DIM.signW, signH = TAXI_DIM.signH, signD = TAXI_DIM.signD;
    box(-signW * 0.4, signW * 0.4, H - 0.01, H + 0.025, roofMid - signD * 0.35, roofMid + signD * 0.35, Role::FIXED, DARK, 0.008);
    box(-signW / 2, signW / 2, H + 0.025, H + 0.025 + signH, roofMid - signD / 2, roofMid + signD / 2, Role::SIGN, SIGN_WHITE, 0.025);
    letters(geo::words::thing("taxi.roof"), H + 0.025 + signH * 0.12, signH * 0.76, roofMid, signD / 2, INK, signW * 0.9);
    top = H + 0.025 + signH;
    checkerBand();
  } else if (s.livery == "taxi-dark") {
    // the white TAXI PARISIEN lightbox, blue letters, and the green "for hire" lamp below its face
    const double darkW = TAXI_DIM.darkW, darkH = TAXI_DIM.darkH, darkD = TAXI_DIM.darkD;
    box(-darkW / 2, darkW / 2, H - 0.01, H + darkH, roofMid - darkD / 2, roofMid + darkD / 2, Role::SIGN, SIGN_WHITE, 0.025);
    letters(geo::words::thing("taxi.roof"), H + darkH * 0.28, darkH * 0.64, roofMid, darkD / 2, TAXI_BLUE, darkW * 0.92);
    for (double f : {1.0, -1.0}) box(-darkW * 0.3, darkW * 0.3, H + 0.005, H + darkH * 0.22,
                                     roofMid + f * darkD / 2 - (f > 0 ? 0.005 : 0.012), roofMid + f * darkD / 2 + (f > 0 ? 0.012 : 0.005), Role::TAXI_LAMP, Rgb{0.1, 0.5, 0.2});
    top = H + darkH;
  } else if (s.livery == "police" || s.livery == "police-fr") {
    const bool fr = s.livery == "police-fr";
    const double z0 = ws1 - jsMin(0.45, (ws1 - re) * 0.35);
    const Rgb red = fr ? FR_BLUE : Rgb{0.6, 0.08, 0.08};
    box(-roofW * 0.85, roofW * 0.85, H - 0.01, H + 0.05, z0 - 0.13, z0 + 0.13, Role::FIXED, DARK, 0.02);
    box(-roofW * 0.83, -0.02, H + 0.05, H + 0.13, z0 - 0.11, z0 + 0.11, Role::BEACON_A, red, 0.02);
    box(0.02, roofW * 0.83, H + 0.05, H + 0.13, z0 - 0.11, z0 + 0.11, Role::BEACON_B, Rgb{0.08, 0.12, 0.6}, 0.02);
    const double za = zFA - Ra - 0.06, zb = zRA + Ra + 0.06;
    if (!fr) {
      // the doors in the second paint: the classic black-and-white, POLICE across them
      for (double sd : sides) {
        if (za > zb) box(sd * (w - 0.01), sd * (w + 0.006), sill + 0.06, beltH - ch - 0.02, zb, za, Role::PAINT2, DARK);
      }
      const double y0 = sill + 0.06 + (beltH - ch - 0.08 - sill) * 0.35;
      if (za > zb) sideText(textOr(geo::words::thing("van.police")), (za + zb) / 2, y0, 0.13, (za - zb) * 0.8, w + 0.006, INK);
    } else {
      // Police nationale: a blue band the length of the car above the arches, a red line over it, POLICE in white
      const double y0 = R + Ra + 0.03, y1 = jsMin(y0 + 0.2, beltH - ch - 0.04);
      sideStrip(zF - noseCh, zR + tailCh, y0, y1, Role::FIXED, FR_BLUE);
      sideStrip(zF - noseCh, zR + tailCh, y1 + 0.015, y1 + 0.04, Role::FIXED, FR_RED);
      if (za > zb) sideText(textOr(geo::words::thing("van.police")), (za + zb) / 2, y0, y1 - y0, (za - zb) * 0.8, w + 0.012, SIGN_WHITE);
    }
    top = H + 0.13;
  } else if (s.livery == "ambulance" || s.livery == "ambulance-fr") {
    const bool fr = s.livery == "ambulance-fr";
    const Rgb ink = fr ? FR_BLUE : STRIPE;
    const double roofZ[2] = {cargo ? re - 0.25 : ws1 - 0.1, cargo ? zR + 0.15 : zR + 0.12};
    for (double sd : sides) {
      for (double zz : roofZ) {
        box(sd * roofW * 0.6, sd * roofW * 0.95, H - 0.01, H + 0.1, zz - 0.09, zz + 0.09, (sd < 0 || fr) ? Role::BEACON_A : Role::BEACON_B,
            (sd < 0 || !fr) ? Rgb{0.6, 0.08, 0.08} : Rgb{0.08, 0.12, 0.6}, 0.02);
      }
    }
    if (cargo) {
      // the patient box: a stripe round it and the cab, lettering above, red corner lamps
      const double floor = jsMax(deck, R * 2 + 0.12);
      const double ys = floor + 0.25;
      sideStrip(zF - noseCh, re + 0.02, ys, ys + 0.16, Role::FIXED, ink);
      for (double sd : sides) box(sd * (w + 0.025), sd * (w + 0.04), ys, ys + 0.16, zR + 0.05, re - 0.12, Role::FIXED, ink);
      sideText(textOr(geo::words::thing("van.ambulance")), (zR + re) / 2, ys + 0.3, jsMin(0.32, H - ys - 0.45), (re - zR) * 0.85, w + 0.04, ink);
    } else {
      const double y0 = (beltH + sill) / 2;
      for (double sd : sides) box(sd * (w - 0.01), sd * (w + 0.006), y0, y0 + 0.16, zR + 0.15, ws0 - 0.1, Role::FIXED, ink);
      const double zb = windows.empty() ? ws1 : windows[0].second;
      sideText(textOr(geo::words::thing("van.ambulance")), (zb + zR) / 2, beltH + 0.1, jsMin(0.45, H - beltH - 0.35), (zb - zR - 0.3) * 0.9, w + 0.006, ink);
    }
    top = H + 0.1;
  } else if (s.livery == "mail" || s.livery == "mail-fr") {
    const bool fr = s.livery == "mail-fr";
    const double zb = (windows.empty() ? ws1 : windows[0].second) - 0.05;
    const double y0 = R + Ra + 0.04;
    if (fr) {
      // La Poste: a blue band low down, LA POSTE in blue above it
      sideStrip(zF - noseCh, zR + tailCh, y0, y0 + 0.1, Role::FIXED, FR_BLUE);
    } else {
      // a red and a blue stripe along the waist, US MAIL in blue above them
      sideStrip(zF - noseCh, zR + tailCh, y0, y0 + 0.06, Role::FIXED, STRIPE);
      sideStrip(zF - noseCh, zR + tailCh, y0 + 0.08, y0 + 0.14, Role::FIXED, FR_BLUE);
    }
    sideText(textOr(geo::words::thing("van.mail")), (zb + zR + 0.2) / 2, beltH + 0.08, jsMin(0.42, H - beltH - 0.3), (zb - zR - 0.3) * 0.9, halfW((zb + zR) / 2) + 0.004, FR_BLUE);
  }

  // ---- trucks: the US conventional, the European cab-over, the step van -----------------------------------  body.ts:752
  if (s.archetype == "truckus") {
    // a tall chrome grille on the long nose, exhaust stacks behind the cab, a sun visor, chrome fuel tanks
    box(-wF * 0.4, wF * 0.4, bumperTop + 0.02, noseTop - 0.05, zF - 0.06, zF + 0.03, Role::FIXED, CHROME, 0.02);
    for (double y = bumperTop + 0.1; y < noseTop - 0.08; y += 0.09) box(-wF * 0.38, wF * 0.38, y, y + 0.025, zF + 0.03, zF + 0.04, Role::FIXED, DARK);
    for (double sd : sides) {
      // the stacks stand outside the cab's back corners, where the box can't hide them
      box(sd * (w + 0.0), sd * (w + 0.11), beltH - 0.3, cabH + 0.7, re + 0.06, re + 0.17, Role::FIXED, CHROME);
      box(sd * (w - 0.18), sd * (w + 0.02), yF + 0.12, yF + 0.62, re + 0.05, jsMin(zFA - Ra - 0.15, re + 1.1), Role::FIXED, CHROME, 0.08);
    }
    box(-(w - 0.1), w - 0.1, cabH - 0.03, cabH + 0.04, ws1 - 0.02, ws1 + 0.32, Role::PAINT, DARK, 0.01);
    top = jsMax(top, cabH + 0.7);
  }
  if (s.archetype == "trucheu") {  // body.ts:766
    // a black grille band across the flat face, a step, the roof deflector up to the box, curtain straps on the box
    box(-wF * 0.8, wF * 0.8, headY + lampH + 0.08, beltH - 0.1, zF - 0.02, zF + 0.02, Role::FIXED, TRIM);
    for (double sd : sides) box(sd * (w - 0.3), sd * (w + 0.01), yF + 0.25, yF + 0.33, zF - 0.6, zF - 0.1, Role::FIXED, DARK);
    if (H - cabH > 0.15) {
      const double zd0 = re + 0.05, zd1 = ws1 - 0.25;
      box(-(w - 0.1), w - 0.1, cabH - 0.02, H - 0.1, zd0, zd1 - (zd1 - zd0) * 0.35, Role::PAINT, DARK, 0.12);
    }
    const double floor = jsMax(deck, R * 2 + 0.12);
    for (double sd : sides) {
      for (double z = zR + 0.6; z < re - 0.4; z += 0.62) box(sd * (w + 0.025), sd * (w + 0.038), floor + 0.08, H - 0.1, z - 0.025, z + 0.025, Role::FIXED, TRIM);
      box(sd * (w + 0.025), sd * (w + 0.045), H - 0.12, H - 0.02, zR, re - 0.1, Role::FIXED, TRIM);
    }
  }
  if (s.archetype == "stepvan") {  // body.ts:780
    // the split windscreen's centre bar, the folding door's outline on the kerb side, the roll-up rear door's slats
    box(-0.03, 0.03, beltH, H - 0.15, ws0 - 0.05, ws0 + 0.01, Role::FIXED, DARK);
    const double zd = (windows.empty() ? ws1 : windows[0].second) - 0.1;
    box(w - 0.005, w + 0.012, sill + 0.05, H - 0.2, zd - 0.75, zd, Role::FIXED, DARK);
    box(w + 0.006, w + 0.018, sill + 0.1, H - 0.25, zd - 0.7, zd - 0.05, Role::PAINT2, DARK);
    for (double y = bumperTop + 0.2; y < H - 0.3; y += 0.22) box(-(w - 0.15), w - 0.15, y, y + 0.02, zR - 0.02, zR + 0.01, Role::FIXED, DARK);
  }

  if (s.archetype == "firetruck") {  // body.ts:789
    const double floor = jsMax(deck, R * 2 + 0.12);
    const double z0 = zR + 0.1, z1 = re - 0.15;
    const double yBand = floor + (H - floor) * 0.18;
    for (double sd : sides) {
      box(sd * (w + 0.025), sd * (w + 0.042), yBand, yBand + 0.12, zR + 0.02, re - 0.12, Role::FIXED, SIGN_WHITE);
      // roller-shutter compartment seams
      const double n = jsMax(3, jsRound((z1 - z0) / 1.25));
      for (int i = 1; i < n; i++) {
        const double z = z0 + ((z1 - z0) * i) / n;
        box(sd * (w + 0.025), sd * (w + 0.045), yBand + 0.15, H - 0.12, z - 0.02, z + 0.02, Role::FIXED, DARK);
      }
      // chrome rails along the top edge
      box(sd * (w - 0.08), sd * (w - 0.02), H + 0.02, H + 0.08, zR + 0.2, re - 0.2, Role::FIXED, CHROME);
    }
    // the ladder: two rails and the rungs between, raised on a cradle
    const double lw = w * 0.42, ly = H + 0.18;
    for (double sd : sides) box(sd * (lw - 0.05), sd * (lw + 0.02), ly, ly + 0.12, zR + 0.05, re + 0.3, Role::FIXED, CHROME);
    for (double z = zR + 0.15; z < re + 0.25; z += 0.42) box(-lw, lw, ly + 0.03, ly + 0.07, z - 0.025, z + 0.025, Role::FIXED, CHROME);
    box(-lw * 0.6, lw * 0.6, H - 0.01, ly, re - 0.5, re - 0.2, Role::FIXED, DARK);
    box(-lw * 0.6, lw * 0.6, H - 0.01, ly, zR + 0.4, zR + 0.7, Role::FIXED, DARK);
    // the cab's light bar: red both halves
    box(-roofW * 0.85, -0.02, cabH - 0.01, cabH + 0.1, ws1 - 0.32, ws1 - 0.08, Role::BEACON_A, Rgb{0.75, 0.06, 0.05}, 0.02);
    box(0.02, roofW * 0.85, cabH - 0.01, cabH + 0.1, ws1 - 0.32, ws1 - 0.08, Role::BEACON_B, Rgb{0.75, 0.06, 0.05}, 0.02);
    sideText(textOr(geo::words::thing("van.fire")), (z0 + z1) / 2, yBand + 0.3, jsMin(0.55, H - yBand - 0.55), (z1 - z0) * 0.8, w + 0.045, GOLD);
    top = jsMax(top, ly + 0.12);
  }
  // a trade's lettering on a box truck's box, in the cab's paint (so each copy keeps its own pair of colours)  body.ts:817
  const bool hasText = s.text && !s.text->empty();  // `s.text` truthy
  if (s.livery == "delivery" && hasText && cargo) {
    const double floor = jsMax(deck, R * 2 + 0.12);
    sideText(*s.text, (zR + re) / 2, floor + (H - floor) * 0.3, jsMin(0.6, (H - floor) * 0.4), (re - zR) * 0.85, w + 0.03, DARK, Role::PAINT);
  } else if (s.livery == "delivery" && hasText) {
    const double zb = (windows.empty() ? ws1 : windows[0].second) - 0.05;
    // behind the step van's folding door (0.85 m behind the front window)
    const double zt = s.archetype == "stepvan" ? zb - 0.95 : zb;
    sideText(*s.text, (zt + zR) / 2, beltH + 0.1, jsMin(0.55, H - beltH - 0.4), (zt - zR - 0.3) * 0.9, w + 0.004, DARK, Role::PAINT2);
  }

  if (s.archetype == "bus") {  // body.ts:827
    // destination blind at the top of the windscreen, doors on the kerb side (right: SF and Paris drive right)
    box(-w * 0.62, w * 0.62, H - 0.32, H - 0.08, ws1 - 0.03, ws1 + 0.06, Role::SIGN, SIGN);
    // RATP's buses have three double doors (front, middle, behind the rear axle); Muni's two
    std::vector<std::pair<double, double>> doors = {{zF - 0.25, zFA + Ra + 0.1}};
    if (s.livery == "ratp") { doors.push_back({0.1 + BUS.door / 2, 0.1 - BUS.door / 2}); doors.push_back({zRA - Ra - 0.25, zRA - Ra - 0.25 - BUS.door}); }
    else doors.push_back({BUS.door / 2, -BUS.door / 2});
    for (auto& ab : doors) {
      double a = ab.first, b = ab.second;
      if (a - b < 0.6 || b < zR + 0.3) continue;
      // a dark frame, two glass leaves standing proud of it, and the rubber seam between them
      box(w - 0.01, w + 0.02, sill + 0.02, H - 0.38, b - 0.05, a + 0.05, Role::FIXED, DARK);
      double m = (a + b) / 2;
      box(w, w + 0.04, sill + 0.08, H - 0.45, m + 0.02, a, Role::GLASS, DARK);
      box(w, w + 0.04, sill + 0.08, H - 0.45, b, m - 0.02, Role::GLASS, DARK);
    }
    // roof pods: the air conditioning over the front, and (RATP's electric buses) the battery pod over the rear
    const double rw = w - s.tumblehome - rc;
    box(-rw * 0.62, rw * 0.62, H - 0.02, H + BUS.acH, zFA - 2.6, zFA - 0.6, Role::PAINT, DARK, 0.07);
    top = H + BUS.acH;
    if (s.livery == "ratp") {
      box(-rw * 0.7, rw * 0.7, H - 0.02, H + BUS.podH, zR + 0.9, jsMin(zFA - 3.2, zR + 0.9 + s.length * 0.35), Role::PAINT, DARK, 0.09);
      top = H + BUS.podH;
    }
  }

  if (school) {  // body.ts:852
    // black rub rails along both sides, the warning lamps (red, flashing left against right), the stop arm, and the door on the kerb side
    const double zFront = jsMin(ws0 - 0.05, zFA + Ra + 0.1);
    for (double sd : sides) {
      for (double y : {sill + 0.18, (sill + beltH) / 2, beltH - 0.06}) {
        box(sd * (w - 0.01), sd * (w + 0.012), y - 0.035, y + 0.035, zR + 0.12, zFront, Role::FIXED, DARK);
      }
      for (double zz : {ws1 - 0.02, zR + 0.05}) {
        const bool front = zz > 0;
        // in front they stand proud of the raked windscreen's top; behind, of the tail above the rear window
        const double z0 = front ? zz : zz - 0.05, z1 = front ? zz + 0.16 : zz + 0.02;
        box(sd * w * 0.42, sd * w * 0.62, H - 0.3, H - 0.12, z0, z1, sd < 0 ? Role::BEACON_A : Role::BEACON_B, Rgb{0.75, 0.06, 0.05});
        box(sd * w * 0.66, sd * w * 0.86, H - 0.3, H - 0.12, z0, z1, Role::FIXED, AMBER);
      }
    }
    const double zs = ws1 - 1.0;
    box(-(w + 0.012), -(w + 0.03), beltH - 0.05, beltH + 0.38, zs - 0.42, zs, Role::FIXED, Rgb{0.8, 0.07, 0.06});
    box(w - 0.01, w + 0.008, sill + 0.06, H - 0.4, ws1 - 1.05, ws1 - 0.15, Role::GLASS, DARK);
    // the "SCHOOL BUS" header board above the windscreen
    box(-w * 0.5, w * 0.5, H - 0.28, H - 0.1, ws1 - 0.03, ws1 + 0.07, Role::FIXED, Rgb{0.95, 0.75, 0.15});
  }

  // ---- wheels ------------------------------------------------------------------------------------------  body.ts:875
  std::vector<WheelSlot> wheels;
  const struct { double z; bool steers; } axleList[2] = {{zFA, true}, {zRA, false}};
  for (auto& ax : axleList) {
    const double z = ax.z;
    const bool steers = ax.steers;
    const bool dual = !steers && (s.archetype == "bus" || school || cargo || s.archetype == "stepvan");
    const double ww = s.wheelWidth * (dual ? 1.5 : 1);
    const double outX = flareAt(z) * 0.7;  // TS: `out` (shadows the builder inside this loop)
    for (double sd : sides) wheels.push_back({sd * (w + outX - ww / 2 - 0.02), R, z, R, ww, steers, (int)sd});
  }
  const double track = wheels[1].x - wheels[0].x;
  const double reach = big ? 0.24 : 0.15;
  CarLayout layout;
  layout.spec = s;
  layout.wheels = wheels;
  layout.wheelbase = wb;
  layout.track = track;
  layout.frontAxleZ = zFA;
  layout.rearAxleZ = zRA;
  layout.min = {-(w + flare + reach), 0, zR - 0.05};
  layout.max = {w + flare + reach, top, zF + 0.065};
  layout.maxSteer = big ? 0.6 : 0.62;
  return {std::move(out), std::move(layout)};
}

}  // namespace carkit
}  // namespace geo
