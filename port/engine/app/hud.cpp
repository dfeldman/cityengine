// app/hud.cpp — the display over the ride (src/ui/hud.ts, delivery-card.ts), drawn anew each frame with app/ui: the speed large and the rest small, the order, the way at a junction, the buttons for a finger.
// Lying down: the numbers at the top in the middle, the order at the left, the energy and the money at the bottom left. Upright: the numbers and the order at the top, the energy at the bottom; the middle is the rider's.
#include <algorithm>
#include <cmath>
#include "app.hpp"
#include "render.hpp"
#include "ride_port.h"
#include "settings.hpp"
#include "trainer.hpp"
#include "tune.hpp"
#include "ui/jobs.hpp"
#include "ui/menu.hpp"
#include "ui/options.hpp"
#include "ui/stage.hpp"
#include "ui/ui.hpp"
using namespace godot;
namespace app {
using namespace ui;
TUNE(double, GAP_S, 0.6); TUNE(double, STALE_S, 4); TUNE(double, INVITE_S, 20); TUNE(double, FORGET_S, 8);   // stage.hpp; FORGET_S: an invitation away for that long is a new one
namespace stage {
static bool asked[KINDS] = {}, first = true; static int owner = -1; static double freeAt = 0, inviteFrom = 0, inviteSeen = -1e9; static std::string inviting;
void frame() {
  int w = 0; while (w < KINDS && !asked[w]) w++; const double t = now(); if (owner >= 0 && (!asked[owner] || (owner >= INVITE && w < owner))) { owner = -1; freeAt = t; }
  if (owner < 0 && w < KINDS && t - freeAt >= GAP_S) owner = w; for (bool& a : asked) a = false; first = true;
}
bool ask(Kind k) { asked[k] = true; return owner == k; } bool on(Kind k) { return owner == k; }
bool invite(const char* s) {
  if (!first) return false; first = false; const double t = now(); if (inviting != s || t - inviteSeen > FORGET_S) { inviting = s; inviteFrom = -1; } inviteSeen = t;
  if (inviteFrom >= 0 && t - inviteFrom > INVITE_S) return false; const bool up = ask(INVITE); if (up && inviteFrom < 0) inviteFrom = t; return up;
}
}
constexpr float EDGE = 12, ROUND = 22, CARD = 300; constexpr double BANNER_IN = 0.2, NOTE_S = 2.5;
static float topY = 0, footY = 0; static std::string said; static double saidUntil = 0, bannerUntil = 0, bannerFrom = 0, bannerS = 0, bannerAsked = -1, seq = 0; static std::string bTitle, bSub; static bool touchedOnce = false; static float cardRight = 0, cardFoot = 0; static double hintUntil = 0, wakeUntil = 0;
constexpr double HINT_S = 3, HINT_START_S = 8, WAKE_S = 4;   // the display hidden: how long the words about K stay, and the button that a tap brings
void hudHint(bool on) { hintUntil = on ? now() + HINT_S : 0; wakeUntil = 0; } void hudWake() { wakeUntil = now() + WAKE_S; }
float hudTop() { return topY; } float hudFoot() { return footY; }
void hudOff() { topY = footY = 0; }
static bool drew = false; bool hudNote(const std::string& s) { if (!drew) return false; said = s; saidUntil = now() + NOTE_S; return true; }
static std::vector<double> exitIds; double hudExitEdge(int n) { return n < 1 || n > (int)exitIds.size() ? 0 : exitIds[(size_t)n - 1]; }
struct Bit { Icon i; bool pic; std::string v, unit; };
static float bitW(const Bit& b, float px) { return (b.pic ? px * 1.05f : 0) + width(b.v, px, true) + (b.unit.empty() ? 0 : px * 0.22f + width(b.unit, px * 0.62f, false)); }
static void bit(const Bit& b, float x, float y, float px) { if (b.pic) { icon(b.i, x + px * 0.4f, y, px * 0.86f, AMBER); x += px * 1.05f; } x += text(x, y, b.v, px, true, INK); if (!b.unit.empty()) text(x + px * 0.22f, y + px * 0.1f, b.unit, px * 0.62f, false, MUTED); }

/** the numbers, as big as they need: measured first, then put somewhere */
struct Numbers { std::string speed, unit; std::vector<Bit> v; bool tall = false; float big = 0, px = 0, sw = 0, w = 0, h = 0; };
static Numbers measure(const RidePort::Hud& h, bool im, double watts, float room) {
  const float U = u(); Numbers n; n.tall = portrait(); char d[24]; std::snprintf(d, sizeof d, "%.2f", jobs::session().metres / (im ? 1609.344 : 1000)); n.unit = im ? "mph" : "km/h";
  if (options::hud("speed")) n.speed = h.speed < 0.3 ? "0" : std::to_string((int)std::lround(h.speed * (im ? 2.23694 : 3.6))); if (trainer::on() || (watts > 0 && options::hud("power"))) n.v.push_back({BOLT, true, std::to_string((int)std::lround(watts)), "W"}); if (trainer::cadence() >= 0) n.v.push_back({BOLT, false, std::to_string((int)std::lround(trainer::cadence())), "rpm"}); if (trainer::heart() > 0) n.v.push_back({BOLT, false, std::to_string((int)std::lround(trainer::heart())), "bpm"}); if (options::hud("distance")) n.v.push_back({ROAD, true, d, im ? "mi" : "km"}); if (options::clock(playMode())) n.v.push_back({CLOCK, true, jobs::clock(jobs::session().seconds), ""});
  if (n.speed.empty() && n.v.empty()) return n; n.big = (n.tall ? 54 : 40) * U; n.px = 17 * U; n.sw = n.speed.empty() ? 0 : std::max(width("00", n.big, true), width(n.speed, n.big, true));
  if (n.tall) { float most = 0; for (auto& b : n.v) most = std::max(most, bitW(b, n.px)); n.h = n.speed.empty() ? (18 + 23 * n.v.size()) * U : 78 * U; n.w = std::min(room, 28 * U + n.sw + (n.v.empty() ? 0 : (n.speed.empty() ? 0 : 18 * U) + std::max(most, 96 * U))); return n; }
  n.h = 50 * U; n.w = 14 * U + (n.speed.empty() ? 0 : n.sw + 22 * U + width(n.unit, 12 * U, false)); for (auto& b : n.v) n.w += bitW(b, n.px) + 18 * U; return n;
}
static void draw(const Numbers& n, const Rect& r) {
  const float U = u(); box(r, (n.tall ? 20 : 18) * U, panel());
  if (n.tall) {   // the speed at the left, the rest beside it in rows
    float x = r.x + 14 * U; if (!n.speed.empty()) { text(x + n.sw / 2, r.y + 32 * U, n.speed, n.big, true, INK, 0); text(x + n.sw / 2, r.y + 65 * U, n.unit, 12 * U, false, MUTED, 0); x += n.sw + 18 * U; if (!n.v.empty()) line(x - 9 * U, r.y + 14 * U, x - 9 * U, r.foot() - 14 * U, 1.2f * U, LINE); }
    const float step = n.v.size() > 2 ? 22 * U : 27 * U; float y = r.cy() - step * ((float)n.v.size() - 1) / 2; for (auto& b : n.v) { bit(b, x, y, n.px); y += step; } return;
  }
  float x = r.x + 14 * U; if (!n.speed.empty()) { text(x + n.sw, r.cy(), n.speed, n.big, true, INK, 1); x += n.sw + 6 * U; x += text(x, r.cy() + 8.5f * U, n.unit, 12 * U, false, MUTED) + 16 * U; } bool first = n.speed.empty();
  for (auto& b : n.v) { if (!first) line(x - 8 * U, r.y + 14 * U, x - 8 * U, r.foot() - 14 * U, 1.2f * U, LINE); first = false; bit(b, x, r.cy(), n.px); x += bitW(b, n.px) + 18 * U; }
}
/** the energy, the level and the money, bottom left; returns the right end */
static float purse(const RidePort::Hud& h, bool jobsOn, float x, float y) {
  const float U = u(), H = 30 * U; auto pill = [&](float w, Col c) { const Rect r{x, y - H, w, H}; box(r, H / 2, c); x += w + 6 * U; return r; };
  if (h.energyOn && options::hud("energy")) { const float bar = 96 * U; const Rect r = pill(bar + (h.bonked ? 92 : 44) * U, panel()); const Col c = h.bonked ? RED : h.energy < 0.25 ? AMBER : LIME; icon(BOLT, r.x + 17 * U, r.cy(), 17 * U, c); const Rect b{r.x + 30 * U, r.cy() - 4 * U, bar, 8 * U}; box(b, 4 * U, {255, 255, 255, 36}); if (h.energy > 0.02) box({b.x, b.y, bar * (float)h.energy, b.h}, 4 * U, c); if (h.bonked) text(b.right() + 8 * U, r.cy(), "spent", 13 * U, true, RED); }
  if (jobsOn && options::hud("money")) { const std::string l = "Lv " + std::to_string(h.level), m = jobs::money(jobs::earned()); const float lw = width(l, 13 * U, true), mw = width(m, 14 * U, true); const Rect r = pill(lw + mw + 34 * U, panel()); text(r.x + 12 * U, r.cy(), l, 13 * U, true, MUTED); text(r.right() - 12 * U, r.cy(), m, 14 * U, true, GREEN, 1); }
  return x;
}
/** the turn at the next junction and a big one's exits by name (slow input); returns the top of what it drew */
float factsDraw(RidePort* ride, const RidePort::Hud& h, double dt, float x, float foot, float room, bool may);   // facts.cpp
static float ways(const RidePort::Hud& h, RidePort* ride, const Rect& s, float foot, float leftUsed) {
  exitIds.clear(); if (!h.picking) return foot; const bool arrows = options::hud("turns"); const float U = u(), z = (finger() ? 44 : 38) * U, bar = z + 6 * U, W = z * 4 + 22 * U; if (s.cx() - W / 2 < leftUsed + 6 * U) foot -= 36 * U; const Rect r{s.cx() - W / 2, foot - (arrows ? bar : 0), W, arrows ? bar : 0}; const bool live = h.junction && !h.deadEnd; if (arrows) {
  box(r, 22 * U, panel()); hit(r, nullptr);
  if (h.deadEnd && h.junction) { icon(UTURN, r.x + 28 * U, r.cy(), 24 * U, AMBER); text(r.x + 48 * U, r.cy(), "dead end, " + jobs::far(h.ahead, options::imperial(ride->profile())), 13 * U, true, INK, -1, W - 60 * U); }
  else for (int i = -1; i <= 1; i++) { const Rect b{r.x + 8 * U + (i + 1) * z, r.y + 3 * U, z, z}; const bool on = live && (h.offered >> (i + 1) & 1), pick = live && h.want == i; if (pressedOn(b)) box(b, z / 2, {255, 255, 255, 40}); icon(UP, b.cx(), b.cy(), 25 * U, pick ? (h.committed ? LIME : AMBER) : INK.with(on ? 0.8f : 0.2f), i * 1.5708f); hit(b, [ride, i] { ride->steer(i); }); }
  if (!h.deadEnd) { const Rect b{r.x + 14 * U + 3 * z, r.y + 3 * U, z, z}; line(b.x - 1 * U, r.y + 12 * U, b.x - 1 * U, r.foot() - 12 * U, 1.2f * U, LINE); if (pressedOn(b)) box(b, z / 2, {255, 255, 255, 40}); icon(UTURN, b.cx(), b.cy(), 23 * U, INK.with(0.7f)); hit(b, [ride] { ride->steer(2); }); }
  }
  static const size_t least = std::getenv("GP_EXITS") ? (size_t)std::atoi(std::getenv("GP_EXITS")) : 4;   // (hud.ts: a crossing of four ways out is where left and right no longer say enough; GP_EXITS: a test finds one sooner)
  if (!live || h.exits.size() < least || !options::hud("names")) return r.y;
  std::vector<RidePort::HudExit> x = h.exits; std::stable_sort(x.begin(), x.end(), [](const auto& a, const auto& b) { return a.angle < b.angle; }); const float px = 13 * U, bh = (finger() ? 44 : 32) * U, gap = 6 * U, room = std::min(s.w - 2 * EDGE * U, 640 * U), most = portrait() ? room / 2 - gap : room / 3; struct Put { float x, w; int row; }; std::vector<Put> put; std::vector<float> rows{0};
  for (size_t i = 0; i < x.size(); i++) { exitIds.push_back(x[i].edge); const float w = std::min(most, width(x[i].name.empty() ? "on" : x[i].name, px, true) + (finger() ? 44 : 58) * U); if (rows.back() > 0 && rows.back() + gap + w > room) rows.push_back(0); if (rows.back() > 0) rows.back() += gap; put.push_back({rows.back(), w, (int)rows.size() - 1}); rows.back() += w; }
  const float top = r.y - gap - rows.size() * (bh + gap) + gap; for (size_t i = 0; i < x.size(); i++) { const Rect b{s.cx() - rows[(size_t)put[i].row] / 2 + put[i].x, top + put[i].row * (bh + gap), put[i].w, bh}; const bool pick = x[i].edge == h.picked; box(b, 10 * U, pick ? AMBER : pressedOn(b) ? Col{70, 80, 98, 235} : panel()); const Col c = pick ? DARK : INK; float tx = b.x + 10 * U; if (!finger()) { text(tx, b.cy(), std::to_string(i + 1), 11 * U, false, c.with(0.7f)); tx += 14 * U; } icon(UP, tx + 8 * U, b.cy(), 16 * U, c, (float)x[i].angle); text(tx + 22 * U, b.cy(), x[i].name.empty() ? "on" : x[i].name, px, true, c, -1, b.right() - tx - 30 * U); const double id = x[i].edge; hit(b, [ride, id] { ride->take_exit(id); }); }
  return top;
}
void hudDraw(RidePort* ride, double dt, bool show) {
  if (args().mode == HEADLESS) return; stage::frame(); static const bool off = std::getenv("GP_NOHUD") && std::string(std::getenv("GP_NOHUD")) == "1"; const RidePort::Hud h = ride->hud(); if (!h.ok) return; jobs::step(h, dt);
  if (h.bumpSeq != seq) { seq = h.bumpSeq; bTitle = h.bumpTitle; bSub = h.bumpSub; bannerAsked = now(); bannerUntil = 0; bannerS = h.bumpMs / 1000; } if (finger()) touchedOnce = true;
  topY = footY = 0; drew = !(off || !show || loadingUp() || mapOn()); if (off || !show || loadingUp() || mapOn()) {
    exitIds.clear(); if (off || show || loadingUp() || mapOn() || menu::isOpen()) return; const float U = u(); const Rect s = screen(); const double t = now();
    static bool told = false; if (!told) { told = true; hintUntil = t + HINT_START_S; }   // (kept hidden from the last ride: said once, or the menu cannot be found)
    if (finger() && t < std::max(hintUntil, wakeUntil)) { const float w = width("Show the display", 13 * U, true) + 30 * U; button({s.right() - EDGE * U - w, s.y + EDGE * U, w, 40 * U}, "Show the display", "", PLAIN, [] { setHidden(false); }); }
    else if (t < hintUntil) { const std::string k = "K brings the display back, Esc opens the menu"; const float w = width(k, 14 * U, true) + 28 * U; box({s.cx() - w / 2, s.y + s.h * 0.22f, w, 32 * U}, 16 * U, {18, 22, 30, 205}); text(s.cx(), s.y + s.h * 0.22f + 16 * U, k, 14 * U, true, INK, 0); } return;
  }
  const float U = u(), e = EDGE * U, R = ROUND * U, gap = 8 * U; const Rect s = screen(); const bool up = portrait(), jobsOn = ride->deliveries_on(), quiet = menu::isOpen();
  // the buttons, top right: always there, or a finger could not get them back
  round(s.right() - e - R, s.y + e + R, R, MENU, [] { menu::open(); }); round(s.right() - e - R * 3 - gap, s.y + e + R, R, MAP, [] { openMap(false); }); const float buttons = R * 4 + gap;
  // each side has a line that what is put there moves on: left, middle, right. Upright there is one column
  float top[3] = {s.y + e, s.y + e, s.y + e + R * 2 + gap}, low[3] = {s.foot() - e, s.foot() - e, s.foot() - e}; auto level = [&] { if (up) { top[0] = top[1] = top[2] = std::max({top[0], top[1], top[2]}); low[0] = low[1] = low[2] = std::min({low[0], low[1], low[2]}); } };
  auto side = [](const std::string& p) { return p.find("left") != std::string::npos ? 0 : p.find("right") != std::string::npos ? 2 : 1; }; auto atX = [&](int i, float w) { return i == 0 ? s.x + e : i == 2 ? s.right() - e - w : s.cx() - w / 2; };
  float bannerY = s.y + e;
  { const std::string p = settings::get("hud.position", std::string("top")); const bool under = p.rfind("bottom", 0) == 0; const Numbers n = measure(h, options::imperial(ride->profile()), ride->get_power(), s.w - 2 * e - (under ? 0 : buttons + gap)); if (n.w > 0) { int i = side(p); Rect r{atX(i, n.w), 0, n.w, n.h};
      if (under) { r.y = low[i] - n.h; low[i] = r.y - gap; } else { if (up) { i = 0; r.x = s.x + e; } r.y = top[i]; if (!up && i == 1 && r.right() > s.right() - e - buttons - gap) r.x = s.right() - e - buttons - gap - n.w; top[i] = r.foot() + gap; if (i == 1 && r.x < s.x + e + CARD * U + gap) top[0] = std::max(top[0], top[1]); } draw(n, r); level(); if (!under) bannerY = r.foot(); } }
  // the bottom: the purse at the left, the ways in the middle, the effort at the right
  const float used = purse(h, jobsOn, s.x + e, low[0]); const bool purseUp = used > s.x + e + 1; if (purseUp) low[0] -= 30 * U + gap; low[1] = std::min(low[1], ways(h, ride, s, up ? std::min(low[1], low[0]) : low[1], up ? 0 : used) - (h.picking ? gap : 0)); if (up) low[0] = low[1] = std::min(low[0], low[1]);
  const double want = settings::get("controls", -1.0); if (!quiet && !h.aboard && want != 0 && (want > 0 || touchedOnce)) { const float x = s.right() - e - R; float y = (up ? low[1] : low[2]) - R; if (!h.picking) { round(x, y, R, UTURN, [ride] { ride->steer(2); }); y -= R * 2 + gap; } round(x, y, R, MINUS, [] { tap('-'); }); y -= R * 2 + gap; round(x, y, R, PLUS, [] { tap('+'); }); low[2] = y - R - gap; }
  footY = args().h - (purseUp && used > s.cx() - 130 * U ? std::min(low[0], low[1]) : low[1]);
  // the order
  topY = top[0] - gap; cardRight = 0; if (const float H = jobs::height(h, options::hud("order")); H > 0) {
    const std::string p = settings::get("hud.order_at", std::string("top_left")); const bool under = p.rfind("bottom", 0) == 0; const int i = side(p); float w = std::min(CARD * U, s.w - 2 * e); if (!up) w = std::min(w, s.w * 0.45f); if (under && up && touchedOnce) w = std::min(w, s.w - 3 * e - R * 2); const float x = up ? s.x + e : atX(i, w); float y = under ? low[up ? 1 : i] - H : top[i]; if (!under && i == 2 && !up && s.cx() + 170 * U > x) y = std::max(y, bannerY + gap); y = std::max(s.y + e, y);
    jobs::draw(h, x, y, w); if (under) { if (up || (x < s.cx() + 110 * U && x + w > s.cx() - 110 * U)) footY = std::max(footY, args().h - y + gap); } else { top[i] = std::max(top[i], y + H + gap); if (i == 0 || up) topY = y + H; if (up) bannerY = y + H; else if (i == 0) { cardRight = x + w; cardFoot = y + H; } }
  }
  { static double was = now(); const double dt = std::min(0.25, now() - was); was = now(); const float foot = s.x + e + CARD * U > s.cx() - 110 * U ? std::min(low[0], low[1]) : low[0]; factsDraw(ride, h, dt, s.x + e, foot, foot - top[0], !quiet && !up && !h.aboard); }
  if (settings::get("hud.fps", 0.0) > 0) { static double t0 = 0, seen = 0; static int n = 0; n++; if (now() - t0 >= 0.5) { seen = n / (now() - t0); t0 = now(); n = 0; } char b[40]; std::snprintf(b, sizeof b, "%.0f fps \u00b7 %.0f %%", seen, options::scaleNow() * 100); const float w = width(b, 12 * U, true) + 18 * U, y = s.y + e + R * 2 + gap * 0.5f; box({s.right() - e - w, y, w, 22 * U}, 11 * U, panel()); text(s.right() - e - w / 2, y + 11 * U, b, 12 * U, true, INK, 0); }
  // what just happened, and the short notes
  const double t = now(); float by = std::max(bannerY + 34 * U, s.y + s.h * (up ? 0.27f : 0.22f));
  if (bannerAsked >= 0 && !bTitle.empty()) { if (stage::ask(stage::BANNER)) { bannerFrom = t; bannerUntil = t + bannerS; bannerAsked = -1; } else if (t - bannerAsked > STALE_S) bannerAsked = -1; }
  if (t < bannerUntil && !bTitle.empty()) { stage::ask(stage::BANNER); const float a = (float)std::clamp(std::min((t - bannerFrom) / BANNER_IN, (bannerUntil - t) / BANNER_IN), 0.0, 1.0), from = cardRight > 0 && cardFoot > by - 24 * U ? cardRight + gap : s.x + e, most = s.right() - e - from - 36 * U, w = std::min(most, std::max(width(bTitle, 24 * U, true), width(bSub, 13.5f * U, false))) + 36 * U; const auto sub = wrap(bSub, 13.5f * U, false, most, 2); const float H = (48 + (sub.empty() ? 0 : 3) + 17 * (float)sub.size()) * U; Rect r{s.cx() - w / 2, by - 24 * U, w, H}; r.x = std::max(from, std::min(r.x, s.right() - e - w)); box(r, 18 * U, panel().with(a)); text(r.cx(), r.y + 24 * U, bTitle, 24 * U, true, INK.with(a), 0, most); for (size_t i = 0; i < sub.size(); i++) text(r.cx(), r.y + (50 + 17 * i) * U, sub[i], 13.5f * U, false, INK.with(a * 0.85f), 0, most); by = r.foot() + 26 * U; }
  if (t < saidUntil && t < bannerUntil) saidUntil = t + NOTE_S;   // (after the banner)
  else if (t < saidUntil && !said.empty()) { const float a = (float)std::clamp((saidUntil - t) / 0.3, 0.0, 1.0), w = std::min(s.w - 2 * e, width(said, 14 * U, true) + 28 * U); float x = s.cx() - w / 2; if (cardRight > x && cardFoot > by - 16 * U) x = std::min(cardRight + gap, s.right() - w - e); box({x, by - 16 * U, w, 32 * U}, 16 * U, panel().with(a)); text(x + w / 2, by, said, 14 * U, true, INK.with(a), 0, w - 24 * U); }
  jobs::confetti();
}
}  // namespace app
