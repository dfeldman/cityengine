// app/ui/glance.cpp — see glance.hpp; how large: legible.hpp
#include "glance.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
#include "app.hpp"
#include "jobs.hpp"
#include "legible.hpp"
#include "options.hpp"
#include "trainer.hpp"
#include "tune.hpp"
namespace app::glance {
using namespace ui; using godot::RidePort;
TUNE(double, TURN_NOTICE_S, 22); TUNE(double, TURN_NOTICE_LEAST, 120); TUNE(double, TURN_NOTICE_MOST, 400);   // seconds before the turn it is said, and metres: at 30 km/h 183 m
constexpr double FEET_TO = 290, FOOT = 0.3048;                   // metres: a turn nearer than this is told in feet, where miles are used
TUNE(double, TURN_NOW, 15);                                    // metres: nearer than this it is "now"
constexpr float PAD = 14, TOP = 12, WORD = 14, UNDER = 23, STREET = 24, STREET_MOST = 330, SMALL = 17, SMALL_H = 30, BETWEEN = 20;   // points of u(): round the figures, the words' font, the room under the figures, the street's font
constexpr double MPS_MPH = 2.23694, MPS_KMH = 3.6, MILE = 1609.344, KM = 1000;

static float big() { const float d = std::max(0.5f, args().dpi); return glancePoints(u() / d, handheld()) * d; }
static Col plate() { Col c = panel(); c.a = std::max(c.a, (uint8_t)(255 * PLATE_LEAST)); return c; }
/** "1.4 mi" is a figure and its unit */
static Figure split(const std::string& s) { const size_t i = s.rfind(' '); return i == std::string::npos ? Figure{s, ""} : Figure{s.substr(0, i), s.substr(i + 1)}; }
static float wide(const Figure& f, float px) { return std::max(width(f.v, px, true), width(f.unit, WORD * u(), true)); }
/** how far to the turn: a tenth of a mile is too coarse for that */
static Figure near(double m, bool im) {
  if (!im || m >= FEET_TO) return split(jobs::far(m, im));
  const double ft = m / FOOT, step = ft < 100 ? 10 : 50; return {std::to_string((int)(std::lround(ft / step) * (long)step)), "ft"};
}
static bool timed() { return options::clock(playMode()); }

static std::string seen = " turn=no"; std::string state() { return seen; }
static RidePort::HudTurn upcoming(RidePort* ride, double speed) {
  static double node = 0; static bool said = false;   // (once said it stays, also when he slows down)
  const auto t = ride->next_turn(TURN_NOTICE_MOST); if (!t.ok) { said = false; return t; } if (t.node != node) { node = t.node; said = false; }
  said = said || t.ahead <= std::clamp(speed * TURN_NOTICE_S, (double)TURN_NOTICE_LEAST, (double)TURN_NOTICE_MOST);
  return said ? t : RidePort::HudTurn{};
}
Look measure(RidePort* ride, const RidePort::Hud& h, double left) {
  Look l; const bool im = options::imperial(ride->profile()); const float U = u(), px = big();
  if (options::hud("speed")) l.speed = {h.speed < 0.3 ? "0" : std::to_string((int)std::lround(h.speed * (im ? MPS_MPH : MPS_KMH))), im ? "mph" : "km/h"};
  if (left < 0 && h.hasTarget) { left = ride->route_left(); if (left < 0) left = std::hypot(h.targetX - h.x, h.targetZ - h.z); }
  if (options::hud("distance") && left >= 0) { l.way = split(jobs::far(left, im)); l.way.unit += " left"; }
  else if (timed()) l.way = {jobs::clock(jobs::session().seconds), "riding"};
  else if (options::hud("distance")) { char b[24]; const double d = jobs::session().metres / (im ? MILE : KM); std::snprintf(b, sizeof b, d < 100 ? "%.1f" : "%.0f", d); l.way = {b, im ? "mi ridden" : "km ridden"}; }
  l.h = px * CAPITAL + (TOP + UNDER + 5) * U;
  if (!l.speed.v.empty()) l.w = std::max(width("00", px, true), wide(l.speed, px)); if (!l.way.v.empty()) l.w += (l.w > 0 ? BETWEEN * U : 0) + std::max(wide(l.way, px), width("0.00", px, true)); if (l.w > 0) l.w += 2 * PAD * U;
  l.turnW = (2 * PAD + 10) * U + px * 0.95f + width("000", px, true) + width("ft", px * 0.5f, true) + 6 * U;
  seen = " turn=no"; if (!options::hud("turns") || h.aboard) return l;
  if (const auto t = upcoming(ride, h.speed); t.ok) { l.turn = true; char b[40]; std::snprintf(b, sizeof b, " turn=%.0f,%.0f,", t.ahead, t.angle * 57.29578); seen = b + t.street; l.round = t.round; l.angle = (float)t.angle; l.street = t.round ? "turn round" : t.street.substr(0, t.street.find(" (")); l.ahead = t.ahead < TURN_NOW ? Figure{"now", ""} : near(t.ahead, im); l.turnFull = std::clamp(width(l.street, STREET * U, true) + 2 * PAD * U + 1, l.turnW, STREET_MOST * U); }
  return l;
}
void numbers(const Look& l, float x, float y) {
  if (l.w <= 0) return; const float U = u(), px = big(), cap = px * CAPITAL, mid = y + TOP * U + cap / 2, low = y + l.h - (UNDER / 2 + 2) * U; box({x, y, l.w, l.h}, 18 * U, plate()); x += PAD * U; const float right = x + l.w - 2 * PAD * U;
  if (!l.speed.v.empty()) { const float w = std::max(width("00", px, true), wide(l.speed, px)); text(x + w / 2, mid, l.speed.v, px, true, INK, 0); text(x + w / 2, low, l.speed.unit, WORD * U, true, INK.with(0.85f), 0); x += w; if (!l.way.v.empty()) line(x + BETWEEN * U / 2, y + 14 * U, x + BETWEEN * U / 2, y + l.h - 14 * U, 1.2f * U, LINE); x += BETWEEN * U; }
  if (!l.way.v.empty()) { text((x + right) / 2, mid, l.way.v, px, true, INK, 0); text((x + right) / 2, low, l.way.unit, WORD * U, true, INK.with(0.85f), 0); }
}
void turn(const Look& l, float x, float y, float w) {
  if (!l.turn) return; const float U = u(), px = big(), cap = px * CAPITAL, mid = y + TOP * U + cap / 2, step = 0.7853982f; box({x, y, w, l.h}, 18 * U, plate()); x += PAD * U;
  const float all = px * 0.95f + 10 * U + width(l.ahead.v, px, true) + (l.ahead.unit.empty() ? 0 : 5 * U + width(l.ahead.unit, px * 0.5f, true)); float at = x + std::max(0.f, (w - 2 * PAD * U - all) / 2);
  if (l.round) icon(UTURN, at + px * 0.45f, mid, px * 0.95f, AMBER); else icon(UP, at + px * 0.45f, mid, px * 1.05f, AMBER, std::round(l.angle / step) * step);   // (to the eighth of a circle: a glance wants left, half left, right)
  at += px * 0.95f + 10 * U; at += text(at, mid, l.ahead.v, px, true, INK); if (!l.ahead.unit.empty()) text(at + 5 * U, mid + cap / 2 - px * 0.25f * CAPITAL, l.ahead.unit, px * 0.5f, true, INK);
  if (!l.street.empty()) { const float in = w - 2 * PAD * U, sw = std::min(in, width(l.street, STREET * U, true)); text(x + (in - sw) / 2, y + l.h - (UNDER / 2 + 2) * U, l.street, STREET * U, true, INK, -1, in); }
}
bool says(const Look& l) { return l.way.unit.find("left") != std::string::npos; }

float small(RidePort* ride, const Look& l, float x, float foot, float most) {
  struct Bit { Icon i; bool pic; std::string v, unit; }; std::vector<Bit> v; const bool im = options::imperial(ride->profile()); const double watts = ride->get_power();
  if (trainer::on() || (watts > 0 && options::hud("power"))) v.push_back({BOLT, true, std::to_string((int)std::lround(watts)), "W"});
  if (trainer::cadence() >= 0) v.push_back({BOLT, false, std::to_string((int)std::lround(trainer::cadence())), "rpm"});
  if (trainer::heart() > 0) v.push_back({BOLT, false, std::to_string((int)std::lround(trainer::heart())), "bpm"});
  if (options::hud("distance") && (says(l) || timed())) { char d[24]; std::snprintf(d, sizeof d, "%.2f", jobs::session().metres / (im ? MILE : KM)); v.push_back({ROAD, true, d, im ? "mi" : "km"}); }
  if (timed() && says(l)) v.push_back({CLOCK, true, jobs::clock(jobs::session().seconds), ""});
  const float U = u(), px = SMALL * U, gap = 16 * U; auto wideOf = [&](const Bit& b) { return (b.pic ? px * 1.05f : 0) + width(b.v, px, true) + (b.unit.empty() ? 0 : px * 0.22f + width(b.unit, px * 0.62f, false)); };
  float w = 2 * 12 * U - gap; size_t n = 0; for (; n < v.size(); n++) { const float more = wideOf(v[n]) + gap; if (w + more > most) break; w += more; } if (!n) return 0;
  const float y = foot - SMALL_H * U / 2; box({x, foot - SMALL_H * U, w, SMALL_H * U}, SMALL_H * U / 2, panel()); x += 12 * U;
  for (size_t i = 0; i < n; i++) { const Bit& b = v[i]; const float next = x + wideOf(b) + gap; if (b.pic) { icon(b.i, x + px * 0.4f, y, px * 0.86f, AMBER); x += px * 1.05f; } x += text(x, y, b.v, px, true, INK); if (!b.unit.empty()) text(x + px * 0.22f, y + px * 0.1f, b.unit, px * 0.62f, false, MUTED); x = next; }
  return w;
}
}  // namespace app::glance
