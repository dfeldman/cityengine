// hud_test — the display for somebody who rides hard: how many mm the large figures are at 1 m, that they fit, that white on their plate reads before a white sky, that nothing waits for ever,
// that the corner for a video is free, and that the next turn is said in time and rightly (geo/ride/next_turn.hpp).
//   build/hud_test
#include <cmath>
#include <cstdio>
#include "../engine/app/ui/legible.hpp"
#include "../engine/app/ui/turns.hpp"
#include "ride/next_turn.hpp"
using namespace app::ui;
static int bad = 0, n = 0;
static void expect(bool ok, const char* what) { n++; if (!ok) { bad++; std::printf("FAIL %s\n", what); } }
struct Screen { const char* name; float w, h; bool phone; };   // points
static const Screen SCREENS[] = {{"iPhone 15 landscape", 852, 393, true}, {"iPhone 15 portrait", 393, 852, true}, {"14 inch Mac, window", 1280, 800, false}, {"14 inch Mac, full", 1512, 982, false}};

static void letters() {
  for (auto& s : SCREENS) for (float own : {0.8f, 1.f, 1.35f, 2.2f}) {
    const float u = unit(std::min(s.w, s.h), own), px = glancePoints(u, s.phone), mm = letterMm(px, s.phone);
    if (own == 1) std::printf("%-22s large %.1f mm  the street %.1f  small numbers %.1f  words %.1f\n", s.name, mm, letterMm(24 * u, s.phone), letterMm(17 * u, s.phone), letterMm(14 * u, s.phone));
    expect(mm >= READ_MM - 0.01f, "the large figures are 6 mm on the glass"); expect(TAP_POINTS * std::max(u, 1.f) >= 60, "a finger hits 60 points");
  }
}
static double light(double c) { c /= 255; return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); }
static double contrast(const double a[3], const double b[3]) { auto L = [](const double* c) { return 0.2126 * light(c[0]) + 0.7152 * light(c[1]) + 0.0722 * light(c[2]); }; const double p = L(a) + 0.05, q = L(b) + 0.05; return std::max(p, q) / std::min(p, q); }
static void plate() {
  const double white[3] = {245, 247, 250}, amber[3] = {255, 196, 60};
  for (double sky : {0.0, 128.0, 255.0}) for (float a : {PLATE_LEAST, PLATE_USUAL}) {
    double p[3]; for (int i = 0; i < 3; i++) p[i] = PLATE[i] * a + sky * (1 - a); const double w = contrast(white, p), y = contrast(amber, p);
    if (sky == 255) std::printf("before a white sky, plate %.2f: white %.1f to 1, amber %.1f to 1\n", a, w, y); expect(w >= 4.5 && y >= 3, "the figures stand out from their plate");
  }
}
static void corners() {
  for (auto& s : SCREENS) for (int c = 1; c <= 4; c++) {
    const Span all{0, 0, s.w, s.h}, v = video(all, (Corner)c, 1), r = beside(all, (Corner)c, 1);
    expect(r.x >= v.x + v.w - .01f || r.x + r.w <= v.x + .01f || r.y >= v.y + v.h - .01f || r.y + r.h <= v.y + .01f, "nothing of the display in the video's corner");
    expect(v.w >= s.w * .35f && r.w >= 320 && r.h >= 340, "room for both");
  }
  const Span all{0, 0, 852, 393}; expect(beside(all, NO_VIDEO, 1).w == 852, "off: the whole screen");
}
static void ends() {
  using namespace app::stage;
  for (auto& a : OPENED) expect(a.s > 0 && a.s <= 300, a.what);
  for (int k = 0; k < KINDS; k++) {   // asked for in every frame for ten minutes, by something whose own clock has died
    Turns t; double up = 0, most = 0; for (double s = 0; s < 600; s += .1) { t.frame(s); up = t.ask((Kind)k) ? up + .1 : 0; most = std::max(most, up); }
    expect(most > 1 && most <= LONGEST_S[k] + .3, "a prompt that never lets go is taken down");
  }
  Turns t; double shown = 0; for (double s = 0; s < 600; s += .1) { t.frame(s); shown += t.invite("board", s) ? .1 : 0; } expect(shown > INVITE_S - 1 && shown < INVITE_S + 1, "an invitation is made once");
}

using namespace geo; using namespace geo::ride;
static void edge(RideGraph& g, Id id, Id a, Id b, Point p, Point q, const char* name) { RideEdge e; e.id = id; e.a = a; e.b = b; e.points = {p, q}; e.length = distance(p, q); e.name = name; e.surface = "asphalt"; for (Id v : {a, b}) g.nodeList[g.nodeIdx.find(v)->second].edges.push_back(id); g.edgeIdx[id] = g.edgeList.size(); g.edgeList.push_back(std::move(e)); }
static void turns() {
  // north along A (300 m, a crossing at 100 m), at its end right into B; a goal on A before that; an end without a way on
  RideGraph g; const Point P[] = {{0, 0}, {0, 100}, {0, 300}, {100, 300}, {-100, 300}, {100, 100}, {0, 500}}; for (int i = 0; i < 7; i++) { Node v; v.id = i + 1; v.at = P[i]; g.nodeIdx[v.id] = g.nodeList.size(); g.nodeList.push_back(v); }
  edge(g, 1, 1, 2, P[0], P[1], "A"); edge(g, 2, 2, 3, P[1], P[2], "A"); edge(g, 3, 3, 4, P[2], P[3], "B"); edge(g, 4, 3, 5, P[2], P[4], "C"); edge(g, 5, 2, 6, P[1], P[5], "D"); edge(g, 6, 3, 7, P[2], P[6], "A");
  Navigator nav(g, {1, 20, false}); nav.routeAt = [](Id n) -> std::optional<Id> { return n == 2 ? 2 : n == 3 ? std::optional<Id>(3) : std::nullopt; };
  auto t = nextTurn(nav, g, 400); std::printf("next turn: %.0f m, %.0f degrees, %s\n", t.ahead, t.angle * 180 / JS_PI, t.street.c_str());
  expect(t.ok && !t.round && std::fabs(t.ahead - 280) < 1 && t.street == "B" && std::fabs(std::fabs(t.angle) - JS_PI / 2) < .1, "the turn behind the crossing he rides straight over");
  const double right = t.angle; nav.routeAt = [](Id n) -> std::optional<Id> { return n == 2 ? 2 : 4; }; t = nextTurn(nav, g, 400); expect(t.ok && t.street == "C" && t.angle * right < 0, "the other way");
  expect(!nextTurn(nav, g, 200).ok, "too far off: nothing yet"); expect(!nextTurn(nav, g, 400, Id(2)).ok, "the goal comes first");
  nav.routeAt = [](Id n) -> std::optional<Id> { return n == 2 ? 2 : 6; }; t = nextTurn(nav, g, 1000); expect(t.ok && t.round && std::fabs(t.ahead - 480) < 1, "straight on to a dead end: round");
}
int main() { letters(); plate(); corners(); ends(); turns(); std::printf("hud_test: %d checks, %d failed\n", n, bad); return bad ? 1 : 0; }
