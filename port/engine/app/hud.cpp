// app/hud.cpp — the display over the ride (src/ui/hud.ts, delivery-card.ts), drawn anew each frame with app/ui: the speed large and the rest small, the order, the way at a junction, the buttons for a finger.
// Lying down: the numbers at the top in the middle, the order at the left, the energy and the money at the bottom left. Upright: the numbers and the order at the top, the energy at the bottom; the middle is the rider's.
#include <algorithm>
#include <cmath>
#include "app.hpp"
#include "render.hpp"
#include "ride_port.h"
#include "settings.hpp"
#include "ui/jobs.hpp"
#include "ui/menu.hpp"
#include "ui/options.hpp"
#include "ui/ui.hpp"
using namespace godot;
namespace app {
using namespace ui;
constexpr float EDGE = 12, ROUND = 22; constexpr double BANNER_IN = 0.2, NOTE_S = 2.5;
static float topY = 0, footY = 0; static std::string said; static double saidUntil = 0, bannerUntil = 0, bannerFrom = 0, seq = 0; static std::string bTitle, bSub; static bool touchedOnce = false;
float hudTop() { return topY; } float hudFoot() { return footY; }
void hudOff() { topY = footY = 0; }
static bool drew = false; bool hudNote(const std::string& s) { if (!drew) return false; said = s; saidUntil = now() + NOTE_S; return true; }
static std::vector<double> exitIds; double hudExitEdge(int n) { return n < 1 || n > (int)exitIds.size() ? 0 : exitIds[(size_t)n - 1]; }
struct Bit { Icon i; bool pic; std::string v, unit; };
static float bitW(const Bit& b, float px) { return (b.pic ? px * 1.05f : 0) + width(b.v, px, true) + (b.unit.empty() ? 0 : px * 0.22f + width(b.unit, px * 0.62f, false)); }
static void bit(const Bit& b, float x, float y, float px) { if (b.pic) { icon(b.i, x + px * 0.4f, y, px * 0.86f, AMBER); x += px * 1.05f; } x += text(x, y, b.v, px, true, INK); if (!b.unit.empty()) text(x + px * 0.22f, y + px * 0.1f, b.unit, px * 0.62f, false, MUTED); }

/** the numbers; returns their panel */
static Rect numbers(const RidePort::Hud& h, double watts, const Rect& s, float most) {
  const float U = u(); const bool im = options::imperial(h.region), up = portrait(), timed = options::clock(playMode()); const auto& t = jobs::session(); char d[24]; std::snprintf(d, sizeof d, "%.2f", t.metres / (im ? 1609.344 : 1000));
  const std::string speed = h.speed < 0.3 ? "0" : std::to_string((int)std::lround(h.speed * (im ? 2.23694 : 3.6))), unit = im ? "mph" : "km/h"; std::vector<Bit> v; if (watts > 0) v.push_back({BOLT, true, std::to_string((int)std::lround(watts)), "W"}); v.push_back({ROAD, true, d, im ? "mi" : "km"}); if (timed) v.push_back({CLOCK, true, jobs::clock(t.seconds), ""});
  if (up) {   // the speed at the left, the rest beside it in rows
    const float big = 54 * U, sw = std::max(width("00", big, true), width(speed, big, true)), px = 17 * U, H = 78 * U; const Rect r{s.x + EDGE * U, s.y + EDGE * U, most, H}; box(r, 20 * U, PANEL); text(r.x + 14 * U + sw / 2, r.y + 32 * U, speed, big, true, INK, 0); text(r.x + 14 * U + sw / 2, r.y + 65 * U, unit, 12 * U, false, MUTED, 0);
    const float x = r.x + 14 * U + sw + 18 * U, step = v.size() > 2 ? 22 * U : 27 * U; float y = r.cy() - step * (v.size() - 1) / 2; line(x - 9 * U, r.y + 14 * U, x - 9 * U, r.foot() - 14 * U, 1.2f * U, LINE); for (auto& b : v) { bit(b, x, y, px); y += step; } return r;
  }
  const float big = 40 * U, px = 17 * U, sw = std::max(width("00", big, true), width(speed, big, true)), uw = width(unit, 12 * U, false); float W = 16 * U + sw + 6 * U + uw + 14 * U; for (auto& b : v) W += bitW(b, px) + 18 * U; const Rect r{s.cx() - W / 2, s.y + EDGE * U * 0.8f, W, 50 * U}; box(r, 18 * U, PANEL); text(r.x + 16 * U + sw, r.cy(), speed, big, true, INK, 1); float x = r.x + 16 * U + sw + 6 * U; text(x, r.cy() + 8.5f * U, unit, 12 * U, false, MUTED); x += uw + 14 * U;
  for (auto& b : v) { line(x - 5 * U, r.y + 14 * U, x - 5 * U, r.foot() - 14 * U, 1.2f * U, LINE); bit(b, x + 3 * U, r.cy(), px); x += bitW(b, px) + 18 * U; } return r;
}
/** the energy, the level and the money, bottom left; returns the right end */
static float purse(const RidePort::Hud& h, bool jobsOn, float x, float y) {
  const float U = u(), H = 30 * U; auto pill = [&](float w, Col c) { const Rect r{x, y - H, w, H}; box(r, H / 2, c); x += w + 6 * U; return r; };
  if (h.energyOn) { const float bar = 96 * U; const Rect r = pill(bar + (h.bonked ? 92 : 44) * U, PANEL); const Col c = h.bonked ? RED : h.energy < 0.25 ? AMBER : LIME; icon(BOLT, r.x + 17 * U, r.cy(), 17 * U, c); const Rect b{r.x + 30 * U, r.cy() - 4 * U, bar, 8 * U}; box(b, 4 * U, {255, 255, 255, 36}); if (h.energy > 0.02) box({b.x, b.y, bar * (float)h.energy, b.h}, 4 * U, c); if (h.bonked) text(b.right() + 8 * U, r.cy(), "spent", 13 * U, true, RED); }
  if (jobsOn) { const std::string l = "Lv " + std::to_string(h.level), m = jobs::money(jobs::earned()); const float lw = width(l, 13 * U, true), mw = width(m, 14 * U, true); const Rect r = pill(lw + mw + 34 * U, PANEL); text(r.x + 12 * U, r.cy(), l, 13 * U, true, MUTED); text(r.right() - 12 * U, r.cy(), m, 14 * U, true, GREEN, 1); }
  return x;
}
/** the turn at the next junction and a big one's exits by name (slow input); returns the top of what it drew */
static float ways(const RidePort::Hud& h, RidePort* ride, const Rect& s, float foot, float leftUsed) {
  exitIds.clear(); if (!h.picking) return foot; const float U = u(), z = 38 * U, W = z * 4 + 22 * U; if (s.cx() - W / 2 < leftUsed + 6 * U) foot -= 36 * U; const Rect r{s.cx() - W / 2, foot - 44 * U, W, 44 * U}; box(r, 22 * U, PANEL); hit(r, nullptr); const bool live = h.junction && !h.deadEnd;
  if (h.deadEnd && h.junction) { icon(UTURN, r.x + 28 * U, r.cy(), 24 * U, AMBER); text(r.x + 48 * U, r.cy(), "dead end, " + jobs::far(h.ahead, options::imperial(h.region)), 13 * U, true, INK, -1, W - 60 * U); }
  else for (int i = -1; i <= 1; i++) { const Rect b{r.x + 8 * U + (i + 1) * z, r.y + 3 * U, z, z}; const bool on = live && (h.offered >> (i + 1) & 1), pick = live && h.want == i; if (pressedOn(b)) box(b, z / 2, {255, 255, 255, 40}); icon(UP, b.cx(), b.cy(), 25 * U, pick ? (h.committed ? LIME : AMBER) : INK.with(on ? 0.8f : 0.2f), i * 1.5708f); hit(b, [ride, i] { ride->steer(i); }); }
  if (!h.deadEnd) { const Rect b{r.x + 14 * U + 3 * z, r.y + 3 * U, z, z}; line(b.x - 1 * U, r.y + 12 * U, b.x - 1 * U, r.foot() - 12 * U, 1.2f * U, LINE); if (pressedOn(b)) box(b, z / 2, {255, 255, 255, 40}); icon(UTURN, b.cx(), b.cy(), 23 * U, INK.with(0.7f)); hit(b, [ride] { ride->steer(2); }); }
  if (!live || h.exits.size() < 4) return r.y;
  std::vector<RidePort::HudExit> x = h.exits; std::stable_sort(x.begin(), x.end(), [](const auto& a, const auto& b) { return a.angle < b.angle; }); const float px = 13 * U, bh = 32 * U, gap = 6 * U, room = std::min(s.w - 2 * EDGE * U, 640 * U), most = portrait() ? room / 2 - gap : room / 3; struct Put { float x, w; int row; }; std::vector<Put> put; std::vector<float> rows{0};
  for (size_t i = 0; i < x.size(); i++) { exitIds.push_back(x[i].edge); const float w = std::min(most, width(x[i].name.empty() ? "on" : x[i].name, px, true) + (finger() ? 44 : 58) * U); if (rows.back() > 0 && rows.back() + gap + w > room) rows.push_back(0); if (rows.back() > 0) rows.back() += gap; put.push_back({rows.back(), w, (int)rows.size() - 1}); rows.back() += w; }
  const float top = r.y - gap - rows.size() * (bh + gap) + gap; for (size_t i = 0; i < x.size(); i++) { const Rect b{s.cx() - rows[(size_t)put[i].row] / 2 + put[i].x, top + put[i].row * (bh + gap), put[i].w, bh}; const bool pick = x[i].edge == h.picked; box(b, 10 * U, pick ? AMBER : pressedOn(b) ? Col{70, 80, 98, 235} : PANEL); const Col c = pick ? DARK : INK; float tx = b.x + 10 * U; if (!finger()) { text(tx, b.cy(), std::to_string(i + 1), 11 * U, false, c.with(0.7f)); tx += 14 * U; } icon(UP, tx + 8 * U, b.cy(), 16 * U, c, (float)x[i].angle); text(tx + 22 * U, b.cy(), x[i].name.empty() ? "on" : x[i].name, px, true, c, -1, b.right() - tx - 30 * U); const double id = x[i].edge; hit(b, [ride, id] { ride->take_exit(id); }); }
  return top;
}
void hudDraw(RidePort* ride, double dt, bool show) {
  if (args().mode == HEADLESS) return; static const bool off = std::getenv("GP_NOHUD") && std::string(std::getenv("GP_NOHUD")) == "1"; const RidePort::Hud h = ride->hud(); if (!h.ok) return; jobs::step(h, dt);
  if (h.bumpSeq != seq) { seq = h.bumpSeq; bTitle = h.bumpTitle; bSub = h.bumpSub; bannerFrom = now(); bannerUntil = bannerFrom + h.bumpMs / 1000; } if (finger()) touchedOnce = true;
  topY = footY = 0; drew = !(off || !show || loadingUp() || mapOn()); if (off || !show || loadingUp() || mapOn()) { exitIds.clear(); return; }
  const float U = u(), e = EDGE * U; const Rect s = screen(); const bool up = portrait(), jobsOn = ride->deliveries_on(), quiet = menu::isOpen(); const float R = ROUND * U;
  // the buttons, top right
  round(s.right() - e - R, s.y + e + R, R, MENU, [] { menu::open(); }); round(s.right() - e - R * 3 - 8 * U, s.y + e + R, R, MAP, [] { openMap(false); });
  const Rect n = numbers(h, ride->get_power(), s, s.w - 2 * e - R * 4 - 16 * U);
  // the order
  const float cardW = up ? s.w - 2 * e : std::min(340 * U, s.w * 0.46f); const bool beside = !up && n.x - s.x > cardW + 2 * e; const float cy = beside ? s.y + e : n.foot() + 8 * U; const float cardFoot = jobs::draw(h, s.x + e, cy, up ? std::min(cardW, 460 * U) : cardW, 0); topY = std::max(cardFoot, beside ? cy : n.foot());
  // the bottom
  const float foot = s.foot() - e; const float used = purse(h, jobsOn, s.x + e, foot); float low = (h.energyOn || jobsOn) ? foot - 30 * U : foot; low = std::min(low, ways(h, ride, s, foot, used)); footY = args().h - low + 8 * U;
  const double want = settings::get("controls", -1.0); if (!quiet && !h.aboard && want != 0 && (want > 0 || touchedOnce)) { const float x = s.right() - e - R; float y = foot - R; if (!h.picking) { round(x, y, R, UTURN, [ride] { ride->steer(2); }); y -= R * 2 + 8 * U; } round(x, y, R, MINUS, [] { tap('-'); }); y -= R * 2 + 8 * U; round(x, y, R, PLUS, [] { tap('+'); }); }
  // what just happened, and the short notes
  const double t = now(); float by = std::max(up ? topY + 34 * U : n.foot() + 34 * U, s.y + s.h * (up ? 0.27f : 0.22f));
  if (t < bannerUntil && !bTitle.empty()) { const float a = (float)std::clamp(std::min((t - bannerFrom) / BANNER_IN, (bannerUntil - t) / BANNER_IN), 0.0, 1.0), most = s.w - 4 * e, w = std::min(most, std::max(width(bTitle, 24 * U, true), width(bSub, 13.5f * U, false))) + 36 * U, H = (bSub.empty() ? 48 : 68) * U; Rect r{s.cx() - w / 2, by - 24 * U, w, H}; if (!up && r.x < s.x + e + cardW && cardFoot > r.y && !beside) r.x = std::min(s.x + e + cardW + 8 * U, s.right() - w - e); box(r, 18 * U, PANEL.with(a)); text(r.cx(), r.y + 24 * U, bTitle, 24 * U, true, INK.with(a), 0, most); if (!bSub.empty()) text(r.cx(), r.y + 50 * U, bSub, 13.5f * U, false, INK.with(a * 0.85f), 0, most); by = r.foot() + 26 * U; }
  if (t < saidUntil && !said.empty()) { const float a = (float)std::clamp((saidUntil - t) / 0.3, 0.0, 1.0), w = std::min(s.w - 2 * e, width(said, 14 * U, true) + 28 * U); box({s.cx() - w / 2, by - 16 * U, w, 32 * U}, 16 * U, PANEL.with(a)); text(s.cx(), by, said, 14 * U, true, INK.with(a), 0, w - 24 * U); }
  jobs::confetti();
}
}  // namespace app
