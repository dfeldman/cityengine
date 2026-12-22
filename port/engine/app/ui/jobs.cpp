// app/ui/jobs.cpp — see jobs.hpp
#include "../sound.hpp"
#include "jobs.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include "app.hpp"
#include "game/deliveries.hpp"
#include "game/rating.hpp"
#include "options.hpp"
#include "settings.hpp"
namespace app::jobs {
using namespace ui; using godot::RidePort; using geo::game::DeliveryEvent;
constexpr double RECEIPT_S = 5.5, STAR_FIRST = 0.27, STAR_EACH = 0.12, CONFETTI_S = 2.5, EAT_EVERY_S = 60; constexpr size_t KEPT = 200;   // KEPT: a ride of days must not grow
static RidePort* ride = nullptr; static Session tally; static double money_ = 0, eatHint = 0; static int count = 0, accepted = -1; static double lastDist = -1, lastSim = -1;
static struct { bool on = false; double t = 0; std::string emoji, title; geo::game::Rating r; double seconds = 0; int level = 0; } slip;
static double chance() { static std::mt19937 g(std::random_device{}()); return std::uniform_real_distribution<double>(0, 1)(g); }
Session& session() { return tally; }
double earned() { return money_; } int delivered() { return count; }
static std::string key(const char* k) { return std::string(k) + "." + ride->get_city().s; }
std::string far(double m, bool imperial) { char b[32]; if (imperial) { const double mi = m / 1609.344; if (mi >= 0.1) std::snprintf(b, sizeof b, "%.1f mi", mi); else std::snprintf(b, sizeof b, "%d ft", (int)std::lround(m / 0.3048 / 50) * 50); } else if (m >= 950) std::snprintf(b, sizeof b, "%.1f km", m / 1000); else std::snprintf(b, sizeof b, "%d m", (int)std::lround(m / 10) * 10); return b; }
std::string clock(double s) { const long t = std::max(0L, (long)s); char b[32]; if (t >= 3600) std::snprintf(b, sizeof b, "%ld:%02ld:%02ld", t / 3600, t / 60 % 60, t % 60); else std::snprintf(b, sizeof b, "%ld:%02ld", t / 60, t % 60); return b; }
std::string money(double v) { char b[32]; std::snprintf(b, sizeof b, "$%.2f", v); return b; }

static void keep(const geo::game::Job& j, decltype(Done::how) how, int stars, double dollars, double seconds) {
  Done d; d.emoji = j.item ? j.item->emoji : ""; d.what = j.item ? j.item->name : "A parcel"; d.from = j.source ? j.source->name : j.pickup.label; d.to = j.dropoff.label; d.stars = stars; d.dollars = dollars; d.seconds = seconds; d.how = how; tally.done.push_back(d); if (tally.done.size() > KEPT) tally.done.erase(tally.done.begin());
}
static void event(const DeliveryEvent& e) {
  const auto& j = e.job; const std::string what = j.item ? j.item->name : "order"; const bool paris = ride->region() == "paris"; const std::string by = j.source ? "at " : "near ";
  switch (e.kind) {
    case DeliveryEvent::offer: slip.on = false; break;
    case DeliveryEvent::accepted: accepted = j.id; eatHint = 0; ride->banner("Go!", "pick up " + (j.item ? "the " + what + " " : std::string()) + by + j.pickup.label, 3000); break;
    case DeliveryEvent::pickedUp: sound::pickup(); ride->banner("Picked up!", std::string(j.item && j.item->fragile ? "FRAGILE \u2014 no crashes! " : "") + "now deliver near " + j.dropoff.label, 3000); break;
    case DeliveryEvent::forfeit: if (accepted == j.id) { ride->banner("Delivery off", "the " + what + " goes back \u00b7 no pay", 3500); keep(j, Done::FORFEIT, 0, 0, 0); } break;
    case DeliveryEvent::spoiled: sound::spoiled(); ride->banner("Splat!", "the " + what + " did not survive \u00b7 job cancelled", 4500); keep(j, Done::SPOILED, 0, 0, 0); break;
    case DeliveryEvent::eaten: { ride->refill(); slip = {}; slip.on = true; slip.emoji = j.item ? j.item->emoji : "\U0001F37D"; slip.title = "Ate the " + what; slip.r.stars = 1; slip.r.line = geo::game::pickLine(geo::game::ateLines(paris), chance()); slip.seconds = e.seconds; keep(j, Done::EATEN, 1, 0, e.seconds); break; }
    case DeliveryEvent::delivered: {
      const int was = geo::game::DeliveryDriver::levelFor(count); count++; const int now_ = geo::game::DeliveryDriver::levelFor(count); const auto r = geo::game::rate(j.metres, e.seconds, e.bumps, was, geo::game::STEADY_PACE * ride->speedup(), chance(), paris);
      money_ += r.fee + r.tip; settings::set(key("earned"), std::round(money_ * 100) / 100); settings::set(key("delivered"), (double)count); keep(j, Done::DELIVERED, r.stars, r.fee + r.tip, e.seconds);
      slip = {}; slip.on = true; slip.emoji = j.item ? j.item->emoji : ""; slip.title = "Delivered!"; slip.r = r; slip.seconds = e.seconds; slip.level = now_ > was ? now_ : 0; if (slip.level) sound::levelUp(); else sound::chime(r.stars); break; }
    default: break;
  }
}
void init(RidePort* r) { ride = r; money_ = settings::get(key("earned"), 0.0); count = (int)settings::get(key("delivered"), 0.0); accepted = -1; slip = {}; lastDist = lastSim = -1; eatHint = 0; if (count) r->set_delivered(count); r->onJob = event; }
void step(const RidePort::Hud& h, double dt) {
  if (lastSim >= 0 && h.sim > lastSim) { tally.metres += std::max(0.0, h.dist - lastDist); if (!loadingUp()) tally.seconds += h.sim - lastSim; } lastDist = h.dist; lastSim = h.sim;
  if (slip.on && (slip.t += dt) > RECEIPT_S) slip.on = false;
  if (h.late && !h.held) { if ((eatHint -= dt) <= 0) { eatHint = EAT_EVERY_S; ride->banner("Running very late\u2026", (finger() ? "tap Eat" : "press E") + std::string(" to eat the ") + (h.item.empty() ? "order" : h.item) + (h.energyOn ? " \u2014 full energy, no pay" : " \u2014 no pay"), 5000); } } else if (!h.late) eatHint = 0;
}

static std::string big(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] -= 32; return s; }
static void tag(float x, float yMid, const char* s, float px, Col back) { const float w = width(s, px, true) + px * 0.9f; box({x, yMid - px * 0.75f, w, px * 1.5f}, px, back); text(x + px * 0.45f, yMid, s, px, true, INK); }
static void stop(float x, float& y, float w, int n, const std::string& what, const std::string& where) { const float U = u(); disc(x + 11 * U, y + 16 * U, 10.5f * U, n == 1 ? AMBER : GREEN); text(x + 11 * U, y + 16 * U, std::to_string(n), 12.5f * U, true, DARK, 0); text(x + 32 * U, y + 8 * U, what, 11 * U, false, MUTED, -1, w - 32 * U); text(x + 32 * U, y + 23.5f * U, where, 14 * U, true, INK, -1, w - 32 * U); y += 36 * U; }
static void take() { if (ride) ride->accept(); } static void leave() { if (ride) ride->decline(); } static void eat() { if (ride) ride->eat(); }
static float offer(const RidePort::Hud& h, float x, float y, float w) {
  const float U = u(), p = 14 * U, in = w - 2 * p; const bool im = options::imperial(h.region); const std::vector<std::string> joke = h.blurb.empty() ? std::vector<std::string>() : wrap(h.blurb, 11.5f * U, false, in - 60 * U, 2);
  const float H = 224 * U; const Rect r{x, y, w, H}; box(r, 18 * U, SOLID); ring(r, 18 * U, 1.5f * U, LINE); hit(r, nullptr);
  food(h.emoji, {x + p, y + p - 2 * U, 50 * U, 50 * U}); const float tx = x + p + 60 * U, tag_ = h.fragile ? 58 * U : 0; float ty = y + p + (joke.size() > 1 ? 8 : joke.empty() ? 24 : 14) * U;
  const float nw = text(tx, ty, h.item.empty() ? "New delivery" : big(h.item), 17 * U, true, INK, -1, in - 60 * U - tag_); if (h.fragile) tag(tx + nw + 8 * U, ty, "FRAGILE", 9 * U, RED); ty += 19 * U; for (auto& l : joke) { text(tx, ty, l, 11.5f * U, false, MUTED, -1, in - 60 * U); ty += 14.5f * U; }
  y += 68 * U; stop(x + p, y, in, 1, h.hasSource ? "Pick up at" : "Pick up near", h.from); stop(x + p, y, in, 2, "Deliver near", h.to);
  const double left = std::max(0.0, h.offerLasts - h.jobS); y += 10 * U; const float pw = text(x + p, y, money(geo::game::feeFor(h.metres, h.level)), 15 * U, true, GREEN); text(x + p + pw + 5 * U, y, "and a tip \u00b7 " + far(h.metres, im) + (h.autoTake ? " \u00b7 taken in " + std::to_string((int)std::ceil(left)) + " s" : ""), 12 * U, false, MUTED, -1, in - pw - 5 * U);
  y += 14 * U; const float bw = (in - 8 * U) / 2; button({x + p, y, bw, 38 * U}, "Take it", "Y", GO, take); button({x + p + bw + 8 * U, y, bw, 38 * U}, "No thanks", "X", QUIET, leave);
  y += 46 * U; const float k = (float)std::clamp(left / std::max(1.0, h.offerLasts), 0.0, 1.0); box({x + p, y, in, 3 * U}, 1.5f * U, ROW); if (k > 0.01f) box({x + p, y, in * k, 3 * U}, 1.5f * U, AMBER); return r.foot();
}
static float leg(const RidePort::Hud& h, float x, float y, float w) {
  const float U = u(); const bool drop = h.phase == 3, im = options::imperial(h.region); const Col c = drop ? GREEN : AMBER; const Rect r{x, y, w, 58 * U}; box(r, 16 * U, panel()); box({x, y + 12 * U, 4 * U, 34 * U}, 2 * U, c); hit(r, nullptr);
  food(h.emoji, {x + 12 * U, y + 9 * U, 40 * U, 40 * U}); const float tx = x + 60 * U, room = w - 60 * U - 62 * U;
  text(tx, y + 14 * U, drop ? "Deliver near" : h.hasSource ? "Pick up at" : "Pick up near", 11 * U, false, MUTED, -1, room); text(tx, y + 29 * U, drop ? h.to : h.from, 15 * U, true, INK, -1, room); text(tx, y + 45.5f * U, (h.item.empty() ? std::string("Delivery") : big(h.item)) + " \u00b7 " + clock(h.jobS), 11.5f * U, false, MUTED, -1, room);
  if (h.hasTarget) { const double dx = h.targetX - h.x, dz = h.targetZ - h.z; icon(UP, r.right() - 34 * U, y + 22 * U, 28 * U, c, (float)(std::atan2(dx, dz) - h.heading)); text(r.right() - 34 * U, y + 46 * U, far(std::hypot(dx, dz), im), 12 * U, true, INK, 0); }
  if (!h.late) return r.foot(); const std::string s = "Eat the " + (h.item.empty() ? std::string("order") : h.item); const float bw = std::min(w, width(s, 14 * U, true) + 60 * U); button({x, r.foot() + 6 * U, bw, 34 * U}, s, "E", PLAIN, eat); return r.foot() + 40 * U;
}
static float receipt(float x, float y, float w) {
  const float U = u(), in = (float)std::clamp(slip.t / 0.25, 0.0, 1.0), pop = 1 + 0.06f * std::sin(in * 3.14159f), H = (slip.level ? 196 : 172) * U; const Rect r{x + w * (1 - pop) / 2, y + (1 - in) * -10 * U, w * pop, H}; box(r, 18 * U, SOLID); ring(r, 18 * U, 2 * U, slip.r.fee > 0 ? GREEN : LINE); const float cx = r.cx(); y = r.y; hit(r, [] { slip.on = false; });
  const float tw = width(slip.title, 20 * U, true), all = tw + 42 * U; food(slip.emoji, {cx - all / 2, y + 12 * U, 34 * U, 34 * U}); text(cx - all / 2 + 42 * U, y + 29 * U, slip.title, 20 * U, true, INK, -1, w - 70 * U);
  for (int i = 0; i < 5; i++) { const double at = slip.t - STAR_FIRST - i * STAR_EACH; if (at <= 0) continue; const float k = (float)std::min(1.0, at / 0.2), z = 26 * U * (k < 1 ? 0.3f + 0.9f * k : 1); icon(STAR, cx + (i - 2) * 32 * U, y + 66 * U, z, i < slip.r.stars ? Col{255, 201, 60, 255} : Col{255, 255, 255, 50}); }
  float ty = y + 96 * U; for (auto& l : wrap(slip.r.line, 13 * U, false, w - 28 * U, 1)) text(cx, ty, l, 13 * U, false, INK.with(0.9f), 0, w - 28 * U);
  ty += 28 * U; const std::string v[3] = {money(slip.r.fee), "+" + money(slip.r.tip), clock(slip.seconds)}; const char* n[3] = {"fee", "tip", "time"}; for (int i = 0; i < 3; i++) { const float X = cx + (i - 1) * w * 0.3f; text(X, ty, v[i], 18 * U, true, i < 2 ? GREEN : INK, 0); text(X, ty + 18 * U, n[i], 11 * U, false, MUTED, 0); }
  if (slip.level) text(cx, y + 176 * U, "Level " + std::to_string(slip.level) + "! Deliveries go further now", 13.5f * U, true, AMBER, 0, w - 20 * U); return r.foot();
}
/** what the card needs, 0: none is up. An order to answer shows even when the rider keeps the order off the display */
float height(const RidePort::Hud& h, bool shown) { const float U = u(); return h.phase == 1 ? 224 * U : !shown ? 0 : slip.on ? (slip.level ? 196 : 172) * U : h.phase >= 2 ? (h.late ? 98 : 58) * U : 0; }
void draw(const RidePort::Hud& h, float x, float y, float w) { if (h.phase == 1) offer(h, x, y, w); else if (slip.on) receipt(x, y, w); else if (h.phase >= 2) leg(h, x, y, w); }
/** a burst for four stars and more, two seconds and a half */
void confetti() {
  if (!slip.on || slip.t > CONFETTI_S || (slip.r.stars < 4 && !slip.level)) return; static double born = -1; struct Bit { float x, y, vx, vy, turn, spin, w, h; Col c; }; static std::vector<Bit> bits; const float U = u();
  if (born < 0 || slip.t < born || bits.empty()) { bits.clear(); static const Col C[6] = {{255, 201, 60, 255}, GREEN, RED, {76, 195, 255, 255}, INK, {176, 124, 255, 255}}; for (int i = 0; i < (slip.r.stars == 5 || slip.level ? 110 : 60); i++) { const float a = (float)chance() - 0.5f; bits.push_back({a * 0.4f, 0, ((float)chance() - 0.5f) * 700, -250 - (float)chance() * 420, (float)chance() * 6, ((float)chance() - 0.5f) * 14, 6 + (float)chance() * 6, 3 + (float)chance() * 4, C[(int)(chance() * 6) % 6]}); } } born = slip.t;
  const float t = (float)slip.t, fade = std::clamp(1 - (t - 1.6f) / 0.9f, 0.f, 1.f), W = (float)args().w, H = (float)args().h; for (auto& b : bits) { const float drag = (1 - std::exp(-1.2f * t)) / 1.2f; rect(W * (0.5f + b.x) + b.vx * drag * U, H * 0.3f + (b.vy * t + 450 * t * t) * U, b.w * U, b.h * U * std::fabs(std::cos(b.spin * t)) + U, b.turn + b.spin * t, b.c.with(fade)); }
}
}  // namespace app::jobs
