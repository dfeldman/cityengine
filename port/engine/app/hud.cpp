// app/hud.cpp — the display over the ride (src/ui/hud.ts, delivery-card.ts), drawn anew each frame with app/ui: where each thing goes. The speed, what is left and the next turn large (ui/glance.hpp), the rest small.
// Lying down: the large ones at the top, the order at the left, the small numbers, the energy and the money at the bottom left. Upright (or beside a video): one column at the top, the small ones at the bottom; the middle is the rider's.
#include <algorithm>
#include <cmath>
#include "app.hpp"
#include "render.hpp"
#include "ride_port.h"
#include "settings.hpp"
#include "tours.hpp"
#include "tune.hpp"
#include "ui/glance.hpp"
#include "ui/jobs.hpp"
#include "ui/menu.hpp"
#include "ui/options.hpp"
#include "ui/turns.hpp"
#include "ui/ui.hpp"
using namespace godot;
namespace app {
using namespace ui;
TUNE(double, STALE_S, 4);   // stage.hpp
namespace stage {
static Turns turns;   // turns.hpp
void frame() { turns.frame(now()); } bool ask(Kind k) { return turns.ask(k); } bool on(Kind k) { return turns.owner == k; } bool invite(const char* s) { return turns.invite(s, now()); }
}
constexpr float EDGE = 12, ROUND = 22, CARD = 300, LINE_H = 38, SHORT_H = 480;   // LINE_H: a row of small ones and its gap; SHORT_H: a column less high than this leaves the small numbers out
 constexpr double BANNER_IN = 0.2, NOTE_S = 2.5;
static float topY = 0, footY = 0, lowY = 0; static std::string said; static double saidUntil = 0, bannerUntil = 0, bannerFrom = 0, bannerS = 0, bannerAsked = -1, seq = 0; static std::string bTitle, bSub; static bool touchedOnce = false; static float cardRight = 0, cardFoot = 0; static double hintUntil = 0, wakeUntil = 0;
constexpr double HINT_S = 3, HINT_START_S = 8, WAKE_S = 4;   // the display hidden: how long the words about K stay, and the button that a tap brings
void hudHint(bool on) { hintUntil = on ? now() + HINT_S : 0; wakeUntil = 0; } void hudWake() { wakeUntil = now() + WAKE_S; }
float hudTop() { return topY; } float hudFoot() { return footY; } float hudLow() { return lowY; }
void hudOff() { topY = footY = lowY = 0; }
static bool drew = false; bool hudNote(const std::string& s) { if (!drew) return false; said = s; saidUntil = now() + NOTE_S; return true; }
static std::vector<double> exitIds; double hudExitEdge(int n) { return n < 1 || n > (int)exitIds.size() ? 0 : exitIds[(size_t)n - 1]; }
/** the energy, the level and the money, bottom left; returns the right end */
static float purse(const RidePort::Hud& h, bool jobsOn, float x, float y) {
  const float U = u(), H = 30 * U; auto pill = [&](float w, Col c) { const Rect r{x, y - H, w, H}; box(r, H / 2, c); x += w + 6 * U; return r; };
  if (h.energyOn && options::hud("energy")) { const float bar = 96 * U; const Rect r = pill(bar + (h.bonked ? 92 : 44) * U, panel()); const Col c = h.bonked ? RED : h.energy < 0.25 ? AMBER : LIME; icon(BOLT, r.x + 17 * U, r.cy(), 17 * U, c); const Rect b{r.x + 30 * U, r.cy() - 4 * U, bar, 8 * U}; box(b, 4 * U, {255, 255, 255, 36}); if (h.energy > 0.02) box({b.x, b.y, bar * (float)h.energy, b.h}, 4 * U, c); if (h.bonked) text(b.right() + 8 * U, r.cy(), "spent", 13 * U, true, RED); }
  if (jobsOn && options::hud("money")) { const std::string l = "Lv " + std::to_string(h.level), m = jobs::money(jobs::earned()); const float lw = width(l, 13 * U, true), mw = width(m, 14 * U, true); const Rect r = pill(lw + mw + 34 * U, panel()); text(r.x + 12 * U, r.cy(), l, 13 * U, true, MUTED); text(r.right() - 12 * U, r.cy(), m, 14 * U, true, GREEN, 1); }
  return x;
}
/** the turn at the next junction and a big one's exits by name (slow input); returns the top of what it drew */
float factsDraw(RidePort* ride, const RidePort::Hud& h, double dt, float x, float foot, float room, bool may);   // facts.cpp
static float ways(const RidePort::Hud& h, RidePort* ride, const Rect& s, float foot, float leftUsed, float leftTop, float right) {
  exitIds.clear(); if (!h.picking) return foot; const bool arrows = options::hud("turns"); const float U = u(), z = tapSize(38), bar = z + 6 * U, W = z * 4 + 22 * U, x0 = std::max(s.x, std::min(s.cx() - W / 2, right - W)); if (x0 < leftUsed + 6 * U) foot = std::min(foot, leftTop); const Rect r{x0, foot - (arrows ? bar : 0), W, arrows ? bar : 0}; const bool live = h.junction && !h.deadEnd; if (arrows) {
  box(r, 22 * U, panel()); hit(r, nullptr);
  if (h.deadEnd && h.junction) { icon(UTURN, r.x + 28 * U, r.cy(), 24 * U, AMBER); text(r.x + 48 * U, r.cy(), "dead end, " + jobs::far(h.ahead, options::imperial(ride->profile())), 13 * U, true, INK, -1, W - 60 * U); }
  else for (int i = -1; i <= 1; i++) { const Rect b{r.x + 8 * U + (i + 1) * z, r.y + 3 * U, z, z}; const bool on = live && (h.offered >> (i + 1) & 1), pick = live && h.want == i; if (pressedOn(b)) box(b, z / 2, {255, 255, 255, 40}); icon(UP, b.cx(), b.cy(), 25 * U, pick ? (h.committed ? LIME : AMBER) : INK.with(on ? 0.8f : 0.2f), i * 1.5708f); hit(b, [ride, i] { ride->steer(i); }); }
  if (!h.deadEnd) { const Rect b{r.x + 14 * U + 3 * z, r.y + 3 * U, z, z}; line(b.x - 1 * U, r.y + 12 * U, b.x - 1 * U, r.foot() - 12 * U, 1.2f * U, LINE); if (pressedOn(b)) box(b, z / 2, {255, 255, 255, 40}); icon(UTURN, b.cx(), b.cy(), 23 * U, INK.with(0.7f)); hit(b, [ride] { ride->steer(2); }); }
  }
  static const size_t least = std::getenv("GP_EXITS") ? (size_t)std::atoi(std::getenv("GP_EXITS")) : 4;   // (hud.ts: a crossing of four ways out is where left and right no longer say enough; GP_EXITS: a test finds one sooner)
  if (!live || h.exits.size() < least || !options::hud("names")) return r.y;
  std::vector<RidePort::HudExit> x = h.exits; std::stable_sort(x.begin(), x.end(), [](const auto& a, const auto& b) { return a.angle < b.angle; }); const float px = 13 * U, bh = tapSize(32), gap = 6 * U, room = std::min(s.w - 2 * EDGE * U, 640 * U), most = portrait() ? room / 2 - gap : room / 3; struct Put { float x, w; int row; }; std::vector<Put> put; std::vector<float> rows{0};
  for (size_t i = 0; i < x.size(); i++) { exitIds.push_back(x[i].edge); const float w = std::min(most, width(x[i].name.empty() ? "on" : x[i].name, px, true) + (finger() ? 44 : 58) * U); if (rows.back() > 0 && rows.back() + gap + w > room) rows.push_back(0); if (rows.back() > 0) rows.back() += gap; put.push_back({rows.back(), w, (int)rows.size() - 1}); rows.back() += w; }
  const float top = r.y - gap - rows.size() * (bh + gap) + gap; for (size_t i = 0; i < x.size(); i++) { const Rect b{s.cx() - rows[(size_t)put[i].row] / 2 + put[i].x, top + put[i].row * (bh + gap), put[i].w, bh}; const bool pick = x[i].edge == h.picked; box(b, 10 * U, pick ? AMBER : pressedOn(b) ? Col{70, 80, 98, 235} : panel()); const Col c = pick ? DARK : INK; float tx = b.x + 10 * U; if (!finger()) { text(tx, b.cy(), std::to_string(i + 1), 11 * U, false, c.with(0.7f)); tx += 14 * U; } icon(UP, tx + 8 * U, b.cy(), 16 * U, c, (float)x[i].angle); text(tx + 22 * U, b.cy(), x[i].name.empty() ? "on" : x[i].name, px, true, c, -1, b.right() - tx - 30 * U); const double id = x[i].edge; hit(b, [ride, id] { ride->take_exit(id); }); }
  return top;
}
void hudDraw(RidePort* ride, double dt, bool show) {
  if (args().mode == HEADLESS) return; stage::frame(); static const bool off = std::getenv("GP_NOHUD") && std::string(std::getenv("GP_NOHUD")) == "1"; const RidePort::Hud h = ride->hud(); if (!h.ok) return; jobs::step(h, dt);
  if (h.bumpSeq != seq) { seq = h.bumpSeq; bTitle = h.bumpTitle; bSub = h.bumpSub; bannerAsked = now(); bannerUntil = 0; bannerS = h.bumpMs / 1000; } if (finger()) touchedOnce = true;
  topY = footY = lowY = 0; drew = !(off || !show || loadingUp() || mapOn()); if (off || !show || loadingUp() || mapOn()) {
    exitIds.clear(); if (off || show || loadingUp() || mapOn() || menu::isOpen()) return; const float U = u(); const Rect s = screen(); const double t = now();
    static bool told = false; if (!told) { told = true; hintUntil = t + HINT_START_S; }   // (kept hidden from the last ride: said once, or the menu cannot be found)
    if (finger() && t < std::max(hintUntil, wakeUntil)) { const float w = width("Show the display", 13 * U, true) + 30 * U; button({s.right() - EDGE * U - w, s.y + EDGE * U, w, tapSize(40)}, "Show the display", "", PLAIN, [] { setHidden(false); }); }
    else if (t < hintUntil) { const std::string k = "K brings the display back, Esc opens the menu"; const float w = width(k, 14 * U, true) + 28 * U; box({s.cx() - w / 2, s.y + s.h * 0.22f, w, 32 * U}, 16 * U, {18, 22, 30, 205}); text(s.cx(), s.y + s.h * 0.22f + 16 * U, k, 14 * U, true, INK, 0); } return;
  }
  const float U = u(), e = EDGE * U, R = ROUND * U, gap = 8 * U; const Rect s = screen(); const bool up = portrait(), jobsOn = ride->deliveries_on(), quiet = menu::isOpen();
  // the buttons, top right: always there, or a finger could not get them back
  const float T = std::max(R * 2, tapSize(0)), step = T + (finger() ? 2 * U : gap), tx = s.right() - e - T / 2, ty = s.y + e + T / 2;   // T: a finger's; beside each other, or in the column under each other
  round(tx, ty, R, MENU, [] { menu::open(); }); round(up ? tx : tx - step, up ? ty + step : ty, R, MAP, [] { openMap(false); }); const float buttons = up ? T : T + step;
  // each side has a line that what is put there moves on: left, middle, right. Upright there is one column
  float top[3] = {s.y + e, s.y + e, s.y + e + T + (up ? step : 0) + gap}, low[3] = {s.foot() - e, s.foot() - e, s.foot() - e}; auto level = [&] { if (up) { top[0] = top[1] = std::max(top[0], top[1]); low[0] = low[1] = low[2] = std::min({low[0], low[1], low[2]}); } };
  auto side = [](const std::string& p) { return p.find("left") != std::string::npos ? 0 : p.find("right") != std::string::npos ? 2 : 1; }; auto atX = [&](int i, float w) { return i == 0 ? s.x + e : i == 2 ? s.right() - e - w : s.cx() - w / 2; };
  float bannerY = s.y + e;
  const double tourLeft = toursLeft(h); const glance::Look look = glance::measure(ride, h, tourLeft); const float wideTop = s.right() - e - buttons - gap - s.x - e;   // what the buttons leave of the top
  {
    const std::string p = settings::get("hud.position", std::string("top")); const bool under = p.rfind("bottom", 0) == 0; int i = side(p);
    if (look.w > 0) {
      const float group = look.w + gap + look.turnW; float x = up ? s.x + e : atX(i, i == 1 ? group : look.w);   // (in the middle: the turn has its place beside the numbers, there or not, so that they stand still)
      if (!up && i == 1) { x = std::min(x, s.right() - e - group - (under ? 0 : buttons + gap)); const float card = s.x + e + CARD * U + gap; if (x < card) x = card + group <= s.right() - e - (under ? 0 : buttons + gap) ? card : s.x + e; }   // (beside the order's card, or over it)
      float y; if (under) { y = low[i] - look.h; low[i] = y - gap; } else { if (up) i = 0; y = top[i]; top[i] = y + look.h + gap; if (i == 1 && x < s.x + e + CARD * U + gap) top[0] = std::max(top[0], top[1]); bannerY = y + look.h; }
      glance::numbers(look, x, y); if (!up) { const float after = x + look.w + gap, most = s.right() - e - (under ? 0 : buttons + gap) - after, w = i == 2 ? look.turnW : std::max(look.turnW, std::min(look.turnFull, most)); glance::turn(look, i == 2 ? x - gap - w : after, y, w); }
      level();
    } else if (!up) { glance::turn(look, s.cx() - look.turnW / 2, top[1], look.turnW); top[1] += look.h + gap; bannerY = top[1] - gap; }
  }
  // the bottom: the small numbers and the purse at the left, the ways in the middle, the effort at the right
  const double want = settings::get("controls", -1.0); const bool pedals = !quiet && !h.aboard && want != 0 && (want > 0 || touchedOnce);
  {
    const float room = s.w - 2 * e - (pedals ? T + gap : 0), middle = s.cx() - 190 * U; float used = purse(h, jobsOn, s.x + e, low[0]), clear = s.foot();   // clear: over the rows at the left that reach the middle
    if (used > s.x + e + 1) { low[0] -= LINE_H * U; if (used > middle) clear = low[0]; }
    if (!up || s.h > SHORT_H * U) if (const float w = glance::small(ride, look, s.x + e, low[0], room); w > 0) { low[0] -= LINE_H * U; used = std::max(used, s.x + e + w); if (s.x + e + w > middle) clear = low[0]; }
    const float foot = ways(h, ride, s, up ? std::min(low[0], low[1]) : low[1], up ? 0 : used, low[0], s.right() - e - (pedals ? T + gap : 0)); low[1] = std::min(low[1], foot - (h.picking ? gap : 0));
    if (up) low[0] = low[1] = std::min(low[0], low[1]);
    footY = args().h - std::min(clear, low[1]); lowY = args().h - low[0];
  }
  if (pedals) { const float x = s.right() - e - T / 2; float y = low[2] - T / 2; if (!h.picking) { round(x, y, R, UTURN, [ride] { ride->steer(2); }); y -= step; } round(x, y, R, MINUS, [] { tap('-'); }); y -= step; round(x, y, R, PLUS, [] { tap('+'); }); low[2] = y - T / 2 - gap; }
  // the order
  topY = top[0] - gap; cardRight = 0; if (const float H = jobs::height(h, options::hud("order"), !glance::says(look)); H > 0) {
    const std::string p = settings::get("hud.order_at", std::string("top_left")); const bool under = p.rfind("bottom", 0) == 0; const int i = side(p); float w = std::min(CARD * U, s.w - 2 * e); if (!up) w = std::min(w, s.w * 0.45f); if (up) w = std::min(w, wideTop); const float x = up ? s.x + e : atX(i, w); float y = under ? low[up ? 1 : i] - H : top[i]; if (!under && i == 2 && !up && s.cx() + 170 * U > x) y = std::max(y, bannerY + gap); y = std::max(s.y + e, y);
    jobs::draw(h, x, y, w); if (under) { if (up || (x < s.cx() + 110 * U && x + w > s.cx() - 110 * U)) footY = std::max(footY, args().h - y + gap); } else { top[i] = std::max(top[i], y + H + gap); if (i == 0 || up) topY = y + H; if (up) { top[0] = std::max(top[0], y + H + gap); bannerY = y + H; } else if (i == 0) { cardRight = x + w; cardFoot = y + H; } }
  }
  if (up) {   // the turn: the lowest of the column, next to the road; on a tour its place is kept, for the tour's line stands under it
    if (look.turn) { glance::turn(look, s.x + e, top[0], std::min(wideTop, std::max(look.w, look.turnFull))); bannerY = top[0] + look.h; } if (look.turn || tourLeft >= 0) { top[0] += look.h + gap; topY = top[0] - gap; }
  }
  { static double was = now(); const double dt = std::min(0.25, now() - was); was = now(); const float foot = s.x + e + CARD * U > s.cx() - 110 * U ? std::min(low[0], low[1]) : low[0]; factsDraw(ride, h, dt, s.x + e, foot, foot - top[0], !quiet && !up && !h.aboard); }
  if (settings::get("hud.fps", 0.0) > 0) { static double t0 = 0, seen = 0; static int n = 0; n++; if (now() - t0 >= 0.5) { seen = n / (now() - t0); t0 = now(); n = 0; } char b[40]; std::snprintf(b, sizeof b, "%.0f fps \u00b7 %.0f %%", seen, options::scaleNow() * 100); const float w = width(b, 12 * U, true) + 18 * U, y = s.y + e + T + (up ? step : 0) + gap * 0.5f; box({s.right() - e - w, y, w, 22 * U}, 11 * U, panel()); text(s.right() - e - w / 2, y + 11 * U, b, 12 * U, true, INK, 0); }
  // what just happened, and the short notes
  const double t = now(); float by = std::max(bannerY + 34 * U, s.y + s.h * (up ? 0.27f : 0.22f));
  if (bannerAsked >= 0 && !bTitle.empty()) { if (stage::ask(stage::BANNER)) { bannerFrom = t; bannerUntil = t + bannerS; bannerAsked = -1; } else if (t - bannerAsked > STALE_S) bannerAsked = -1; }
  if (t < bannerUntil && !bTitle.empty()) { stage::ask(stage::BANNER); const float a = (float)std::clamp(std::min((t - bannerFrom) / BANNER_IN, (bannerUntil - t) / BANNER_IN), 0.0, 1.0), from = cardRight > 0 && cardFoot > by - 24 * U ? cardRight + gap : s.x + e, most = s.right() - e - from - 36 * U, w = std::min(most, std::max(width(bTitle, 24 * U, true), width(bSub, 13.5f * U, false))) + 36 * U; const auto sub = wrap(bSub, 13.5f * U, false, most, 2); const float H = (48 + (sub.empty() ? 0 : 3) + 17 * (float)sub.size()) * U; Rect r{s.cx() - w / 2, by - 24 * U, w, H}; r.x = std::max(from, std::min(r.x, s.right() - e - w)); box(r, 18 * U, panel().with(a)); text(r.cx(), r.y + 24 * U, bTitle, 24 * U, true, INK.with(a), 0, most); for (size_t i = 0; i < sub.size(); i++) text(r.cx(), r.y + (50 + 17 * i) * U, sub[i], 13.5f * U, false, INK.with(a * 0.85f), 0, most); by = r.foot() + 26 * U; }
  if (t < saidUntil && t < bannerUntil) saidUntil = t + NOTE_S;   // (after the banner)
  else if (t < saidUntil && !said.empty()) { const float a = (float)std::clamp((saidUntil - t) / 0.3, 0.0, 1.0), w = std::min(s.w - 2 * e, width(said, 14 * U, true) + 28 * U); float x = s.cx() - w / 2; if (cardRight > x && cardFoot > by - 16 * U) x = std::min(cardRight + gap, s.right() - w - e); box({x, by - 16 * U, w, 32 * U}, 16 * U, panel().with(a)); text(x + w / 2, by, said, 14 * U, true, INK.with(a), 0, w - 24 * U); }
  jobs::confetti();
}
}  // namespace app
