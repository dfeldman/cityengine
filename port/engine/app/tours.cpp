// app/tours.cpp — see tours.hpp. No deliveries while a tour runs: its stops are the GPS's destinations one after another, so the rider's own turn still wins and a wrong one is only a new route.
// Nothing here waits for ever: the picker, the cards and the end put themselves away, and a stop that cannot be reached is passed over.
#include "tours.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <vector>
#include "app.hpp"
#include "cities.hpp"
#include "places/tours.hpp"
#include "profile/profile.hpp"
#include "ride_port.h"
#include "settings.hpp"
#include "ui/turns.hpp"
#include "sokol_app.h"   // key codes only
#include "transit.hpp"
#include "ui/jobs.hpp"
#include "ui/menu.hpp"
#include "ui/options.hpp"
#include "ui/ui.hpp"
#include "viewpoints.hpp"
#include "game/transit_loop.hpp"
using namespace godot;
namespace app {
using namespace ui; using namespace geo::game;
constexpr double CARD_S = 16, END_AFTER_S = 9, SIGHT_GAP = 250, SIGHT_CLEAR = 250, SIGHT_EVERY_S = 0.25;   // ui/tour.ts, game.ts: metres between a tour's cards, and how far off the next stop must be for a sight's
constexpr double CARD_THERE_S = 7, CARD_WAIT_S = 40;   // a stop's card: after the arrival at least this long; before it at most this much longer than usual
static bool fromSplash = false; constexpr double SPLASH_PICK_S = 25;   // chose Tours on the splash page: with no answer the marked tour starts by itself
constexpr double PICK_S = stage::PICKER_S, END_S = 45, NO_ROUTE_S = 20, NO_NEARER_S = 900, NEARER_M = 20;              // PORT-ONLY: nobody answers; a stop with no way to it, or none nearer after so long, is passed over (seconds of the ride)
constexpr float CARD_W = 380, PICK_W = 680, TOUR_H = 84, PLAIN_LEAST = 44, EDGE = 12;
static float plainH() { return tapSize(PLAIN_LEAST) / u() + (finger() ? 5 : 0); }   // (5: between two rows)
static RidePort* ride = nullptr; static std::unique_ptr<TourGuide> guide; static std::unique_ptr<Sights> sights; static std::string cityIs, wanted; static bool ready = false, asked = false, over = false, jobsWere = false;
static struct { double m = 0, s = 0; } from; static double lastCardAt = -1e18, lastM = 0, lastS = 0, noRoute = 0, nearest = 1e18, nearAt = 0, sightT = 0, endIn = -1; static int stopsDone = 0;
static struct Card { bool on = false, end = false; int stop = -1; double left = 0; std::string pill, name, text, next; } card; static std::string endName, endText;
static struct { bool on = false, follow = false; int focus = 0; float at = 0; double idle = 0; } pick; struct Row { std::string name, blurb, meta, diff; std::function<void()> run; }; static std::vector<Row> rows;

static void log(const char* what, const std::string& name, int n, int of, const RidePort::Hud& h) { static const bool on = args().test || std::getenv("ENGINE_DO") || std::getenv("GP_DEBUG"); if (on) say("RIDE-TOUR %s '%s' %d/%d sim=%.0f dist=%.0f", {what, name.c_str(), n, of, h.sim, h.dist}); }
static bool loading() { return loadingUp() && !args().test; }   // (a test has no loading screen, and its flag stays up)
static TourPt local(double lat, double lon) { TourPt p; if (ride) ride->to_xz(lat, lon, p.x, p.z); return p; }
static void show(const std::string& pill, const std::string& name, const std::string& text, const std::string& next) { card = {true, false, -1, CARD_S, pill, name, text, next}; }
static void fresh() { noRoute = 0; nearest = 1e18; nearAt = lastS; }
static void aim() { if (const StopAt* t = guide ? guide->target() : nullptr) ride->tour_route(true, t->x, t->z); }
/** the tour given up or finished: what the rider had before comes back */
static void endTour() { if (!guide) return; guide.reset(); if (ride) { ride->tour_route(false); if (jobsWere) ride->set_deliveries(true); } }
static void freeRide() { endTour(); endIn = -1; card.on = false; if (ride) ride->banner(ride->deliveries_on() ? "Back to work" : "Free ride", ride->deliveries_on() ? "the next order is on its way" : "ride wherever you like"); }
static bool begin(const Tour& t) {
  const TourPt a = local(t.stops[0].lat, t.stops[0].lon), b = t.stops.size() > 1 ? local(t.stops[1].lat, t.stops[1].lon) : a;
  const bool had = guide != nullptr, jobs = had ? jobsWere : ride->deliveries_on(); endIn = -1; card.on = false; if (auto* q = ride->transit(); q && q->aboard()) q->escape(); viewDown();
  if (!ride->go_to_xz(a.x, a.z, std::atan2(b.x - a.x, b.z - a.z))) { ride->banner("Could not start the tour", "its first stop is off the streets"); return false; }   // facing the second stop, so it starts looking at the landmark
  jobsWere = jobs; ride->set_deliveries(false); guide = std::make_unique<TourGuide>(t, local); const auto h = ride->hud(); from = {h.dist, h.sim}; lastCardAt = -1e18; stopsDone = 0; lastS = h.sim; fresh(); aim(); ride->banner(t.name, std::to_string(guide->count()) + " stops", 6000); log("start", t.id, 0, guide->count(), h); return true;
}
static void onGuide(const std::vector<GuideEvent>& evs, const RidePort::Hud& h) {
  for (auto& e : evs) {
    if (!guide) return;
    if (e.kind == GuideEvent::approach) { const StopAt* n = guide->upcoming(e.stop.i + 1); lastCardAt = h.dist; show("Stop " + std::to_string(e.stop.n) + " of " + std::to_string(guide->count()), e.stop.name, e.stop.text, n ? "Next: " + n->name : "The last stop"); card.stop = e.stop.i; continue; }
    if (card.on && card.stop == e.stop.i) { card.stop = -1; card.left = std::clamp(card.left, CARD_THERE_S, CARD_S); }   // (there: a look at it, then away)
    stopsDone++; fresh(); log("stop", e.stop.name, e.stop.n, guide->count(), h); if (e.next) { aim(); continue; }
    if (sights) { sights->seen(e.stop.name); for (auto& q : guide->stops) if (!q.name.empty() && std::hypot(q.x - e.stop.x, q.z - e.stop.z) < TourGuide::REVISIT) { sights->seen(q.name); break; } }
    endName = guide->tour.name; endText = jobs::far(h.dist - from.m, options::imperial(ride->profile())) + " in " + jobs::clock(h.sim - from.s) + " \u00b7 " + std::to_string(guide->count()) + " stops"; log("end", guide->tour.id, guide->count(), guide->count(), h); endIn = e.stop.n ? END_AFTER_S : 0; over = true; endTour();
  }
}

// ---- the picker ----
static void shut() { if (!pick.on) return; pick.on = false; if (ride) ride->set_paused(false); }
static void take(std::function<void()> f) { shut(); f(); }
void toursPick() {
  if (!ride || !ride->is_ready() || pick.on) return; rows.clear(); const CityTours& c = ride->profile().places<geo::places::Tours>(); const bool im = options::imperial(ride->profile());
  if (guide) { rows.push_back({"Skip this stop", "", "", "", [] { if (guide) if (auto e = guide->skip()) onGuide({*e}, ride->hud()); }}); rows.push_back({"End the tour", "", "", "", freeRide}); }
  for (auto& t : c.tours) {
    int n = 0; for (auto& q : t.stops) n += !q.text.empty(); std::string m; char b[80]; const TourStats& s = t.stats;
    if (s.ok) { if (im) std::snprintf(b, sizeof b, "%.1f mi  \u00b7  %d ft climbing", s.km / 1.609344, (int)std::lround(s.climb * 3.28084 / 10) * 10); else std::snprintf(b, sizeof b, "%.1f km  \u00b7  %d m climbing", s.km, (int)s.climb); m = std::string(b) + "  \u00b7  " + tourDuration(minutesOf(s, ride->speedup())) + "  \u00b7  "; }
    rows.push_back({t.name, t.blurb, m + std::to_string(n) + " stops", s.ok ? difficultyOf(s) : "", [&t] { begin(t); }});
  }
  if (!guide) rows.push_back({"Free ride", "No route: ride wherever you like, with a note on each sight as you pass it.", "", "", [] { ride->set_deliveries(false); settings::set("deliveries", 0.0); freeRide(); }});
  fromSplash = false; pick = {true, true, 0, 0, 0}; card.on = card.on && !card.end; endIn = -1; ride->hold(0);
}
bool toursOpen() { return pick.on; }
double toursLeft(const RidePort::Hud& h) {   // the tour's own length less what is ridden, never less than the way to the next stop (he may have gone round)
  if (!guide || !ride) return -1; const double next = std::max(0.0, ride->route_left()), all = guide->tour.stats.km * 1000 - (h.dist - from.m); return std::max(next, all);
}
bool toursEnded() { return over; }
static void move(int d) { const int n = (int)rows.size(); if (n) pick.focus = (pick.focus + d + n) % n; pick.follow = true; }
bool toursKey(int k, bool down) {
  if (pick.on) {
    if (!down) return true; pick.idle = 0; finger(false);
    switch (k) { case SAPP_KEYCODE_UP: case SAPP_KEYCODE_W: case SAPP_KEYCODE_LEFT: move(-1); break; case SAPP_KEYCODE_DOWN: case SAPP_KEYCODE_S: case SAPP_KEYCODE_RIGHT: move(1); break; case SAPP_KEYCODE_ESCAPE: case SAPP_KEYCODE_BACKSPACE: shut(); break;
      case SAPP_KEYCODE_ENTER: case SAPP_KEYCODE_KP_ENTER: case SAPP_KEYCODE_SPACE: if (pick.focus < (int)rows.size()) take(rows[(size_t)pick.focus].run); break; default: break; }
    return true;
  }
  if (!down || !card.on || mapOn() || viewOn()) return false;
  if (card.end && (k == SAPP_KEYCODE_ENTER || k == SAPP_KEYCODE_KP_ENTER)) { card.on = false; menu::endRide(); return true; } if (k == SAPP_KEYCODE_ESCAPE) { if (card.end) freeRide(); card.on = false; return true; } return false;
}

// ---- the pictures ----
static void drawPick() {
  const float U = u(), P = 18 * U; const Rect s = screen(); modal(); rect(args().w / 2.f, args().h / 2.f, args().w + 4.f, args().h + 4.f, 0, {6, 8, 14, 190}); hit({0, 0, (float)args().w, (float)args().h}, shut);
  const float W = std::min(s.w - 20 * U, PICK_W * U), head = 92 * U, foot = finger() ? 12 * U : 30 * U; auto tall = [&](const Row& r) { return (r.blurb.empty() ? plainH() : r.meta.empty() ? TOUR_H - 20 : TOUR_H) * U; }; float sum = 0; for (auto& r : rows) sum += tall(r); const float H = std::min(s.h - 20 * U, head + sum + foot); const Rect r{s.cx() - W / 2, s.cy() - H / 2, W, H};
  box(r, 20 * U, SOLID); ring(r, 20 * U, 1.5f * U, LINE); hit(r, nullptr); text(r.x + P, r.y + 28 * U, std::string("Tours of ") + cities::title(ride->profile().city), 24 * U, true, INK);
  { const float t = tapSize(42); const Rect b{r.right() - 6 * U - t, r.y + 4 * U, t, t}; icon(CLOSE, b.cx(), b.cy(), 18 * U, MUTED); hit(b, shut); } float y = r.y + 53 * U; for (auto& l : wrap("Pick a tour: the route guides you from stop to stop, and you can always turn off and find your own way.", 12.5f * U, false, W - 2 * P, 2)) { text(r.x + P, y, l, 12.5f * U, false, MUTED); y += 16 * U; }
  const Rect list{r.x + 8 * U, r.y + head, W - 16 * U, H - head - foot}; if (pick.follow) { pick.follow = false; float a = 0; for (int i = 0; i < pick.focus; i++) a += tall(rows[(size_t)i]); pick.at = std::clamp(pick.at, a + tall(rows[(size_t)pick.focus]) - list.h, a); }
  scroll(list, &pick.at, sum - list.h); flush(); clip(&list); y = list.y - pick.at;
  for (int i = 0; i < (int)rows.size(); i++) {
    const Row& t = rows[(size_t)i]; const Rect q{list.x, y, list.w, tall(t) - 5 * U}; y += tall(t); if (q.foot() < list.y || q.y > list.foot()) continue; const bool lit = i == pick.focus; box(q, 11 * U, lit ? Col{255, 255, 255, 44} : ROW); if (lit) ring(q, 11 * U, 1.8f * U, AMBER); const float x = q.x + 14 * U, in = q.w - 28 * U; float right = 0;
    if (!t.diff.empty()) { const Col c = t.diff == "Easy" ? LIME : t.diff == "Moderate" ? AMBER : t.diff == "Hard" ? Col{225, 70, 190, 255} : RED; const float w = width(t.diff, 10.5f * U, true) + 14 * U; right = w + 8 * U; box({q.right() - 12 * U - w, q.y + 8 * U, w, 17 * U}, 9 * U, c); text(q.right() - 12 * U - w / 2, q.y + 16.5f * U, t.diff, 10.5f * U, true, t.diff == "Hard" ? INK : DARK, 0); }
    if (t.blurb.empty()) text(x, q.cy(), t.name, 15.5f * U, true, INK, -1, in); else { text(x, q.y + 16 * U, t.name, 15.5f * U, true, INK, -1, in - right); float l = q.y + 33 * U; for (auto& b : wrap(t.blurb, 11.5f * U, false, in, 2)) { text(x, l, b, 11.5f * U, false, MUTED); l += 14 * U; } if (!t.meta.empty()) text(x, q.foot() - 12 * U, t.meta, 11.5f * U, true, INK, -1, in); }
    hit(q, [i] { if (i < (int)rows.size()) { const auto f = rows[(size_t)i].run; take(f); } }, [i] { pick.focus = i; });
  }
  scroll(list, nullptr, 0); clip(nullptr); if (sum > list.h + 1) box({r.right() - 6 * U, list.y + list.h * pick.at / sum, 3 * U, list.h * list.h / sum}, 1.5f * U, {255, 255, 255, 70}); if (!finger()) text(r.cx(), r.foot() - 14 * U, "Up and down choose  \u00b7  Enter rides  \u00b7  Esc goes back", 11 * U, false, MUTED, 0);
}
static bool waits = false;   // the card is not up yet (ui/stage.hpp): its time stands
/** bottom left over the energy; on an upright screen under the numbers */
static void drawCard() {
  const float U = u(), P = 14 * U, W = std::min(screen().w - 2 * EDGE * U, CARD_W * U), in = W - 2 * P; const Rect s = screen(); const auto name = wrap(card.name, 18 * U, true, in, 2), words = wrap(card.text, 13 * U, false, in, 3); const float a = (float)std::clamp(card.left / 0.4, 0.0, 1.0);
  const std::string by = transitState(); const bool pill = by.find(" station=") != std::string::npos || by.find("prompt=''") == std::string::npos;   // a pill of the transit's: the card stands clear of it
  const float H = 2 * P + 20 * U + name.size() * 22 * U + words.size() * 17.5f * U + (card.next.empty() ? 0 : 20 * U) + (card.end ? tapSize(38) + 12 * U : 0); Rect r{s.x + EDGE * U, portrait() ? std::max(hudTop(), s.y) + 46 * U : args().h - hudLow() - (pill ? tapSize(42) + 8 * U : 0) - H, W, H}; if (!portrait() && r.right() > s.cx() - 110 * U) r.y = std::min(r.y, args().h - hudFoot() - 8 * U - H);
  r.y = std::max(r.y, s.y + EDGE * U);
   box(r, 16 * U, SOLID.with(a)); ring(r, 16 * U, 1.2f * U, LINE.with(a)); hit(r, nullptr);
  const float pw = width(card.pill, 11 * U, true) + 16 * U; box({r.x + P, r.y + P - 2 * U, pw, 19 * U}, 10 * U, AMBER.with(a)); text(r.x + P + pw / 2, r.y + P + 7.5f * U, card.pill, 11 * U, true, DARK.with(a), 0); { const float t = tapSize(36); const Rect b{r.right() - 2 * U - t, r.y + 2 * U, t, t}; icon(CLOSE, b.cx(), b.cy(), 14 * U, MUTED.with(a)); hit(b, [] { if (card.end) freeRide(); card.on = false; }); }
  float y = r.y + P + 33 * U; for (auto& l : name) { text(r.x + P, y, l, 18 * U, true, INK.with(a)); y += 22 * U; } y -= 1 * U; for (auto& l : words) { text(r.x + P, y, l, 13 * U, false, INK.with(a), -1, in); y += 17.5f * U; }
  if (card.end) { const float g = 6 * U, w = (in - 2 * g) / 3; const Rect b{r.x + P, y - 2 * U, w, tapSize(38)}; button(b, "Keep riding", "", GO, [] { freeRide(); }); button({b.x + w + g, b.y, w, b.h}, "Another", "", QUIET, toursPick); button({b.x + 2 * (w + g), b.y, w, b.h}, "End ride", "", QUIET, [] { card.on = false; menu::endRide(); }); y += b.h + 10 * U; }
  if (!card.next.empty()) text(r.x + P, y + 2 * U, card.next, 11.5f * U, true, MUTED.with(a), -1, in);
}
/** the way: which stop, how far to it, how far ridden of the whole (game.ts:3711) */
static void drawLine(const RidePort::Hud& h) {
  if (!guide || !options::hud("order")) return; const float U = u(); const bool im = options::imperial(ride->profile()); const StopAt* n = guide->upcoming(); const double left = ride->route_left(), km = guide->tour.stats.km, k = im ? 1609.344 : 1000; char b[64];
  if (km > 0) std::snprintf(b, sizeof b, "%.1f of %.1f %s", (h.dist - from.m) / k, km * 1000 / k, im ? "mi" : "km"); else std::snprintf(b, sizeof b, "%.1f %s ridden", (h.dist - from.m) / k, im ? "mi" : "km");
  const std::string a = "Stop " + std::to_string(n ? n->n : guide->count()) + "/" + std::to_string(guide->count()) + (left >= 0 ? "  \u00b7  " + jobs::far(left, im) : ""), t = n ? n->name : ""; const Rect s = screen(); const float W = std::min((portrait() ? s.w - 2 * EDGE * U : s.w * 0.45f), std::max(width(a + "  \u00b7  " + b, 12 * U, false) + 24 * U, width(t, 14.5f * U, true) + 24 * U)); const Rect r{s.x + EDGE * U, std::max(hudTop() + 8 * U, s.y + EDGE * U), W, 44 * U};
  box(r, 14 * U, panel()); if (portrait() && card.on) { text(r.x + 12 * U, r.cy(), a + "  \u00b7  " + b, 12 * U, false, INK, -1, W - 24 * U); return; } text(r.x + 12 * U, r.y + 14 * U, t, 14.5f * U, true, INK, -1, W - 24 * U); text(r.x + 12 * U, r.y + 31 * U, a + "  \u00b7  " + b, 12 * U, false, MUTED, -1, W - 24 * U);
}

void toursInit(RidePort* r, const std::string& id) {
  shut(); ride = r; ready = false; if (!r) return; menu::setTours(toursPick); wanted = id; asked = !id.empty(); over = false; const std::string c = r->get_city().s; if (c != cityIs) { guide.reset(); card = {}; endIn = -1; } cityIs = c; sights.reset();
}
static void guideStep(const RidePort::Hud& h, double dt) {
  const bool aboard = h.aboard; const TourPt at{h.x, h.z};
  if (guide && !aboard && !ride->observing()) {
    if (ride->deliveries_on()) { jobsWere = false; guide.reset(); ride->tour_route(false); card.on = false; return; }   // the menu's Play: Deliveries: the tour is off
    const StopAt* t = guide->target(); double x = 0, z = 0; if (t && (!ride->destination(x, z) || x != t->x || z != t->z)) aim();   // (a jump or a ride aboard dropped it)
    const double left = ride->route_left(); double ex = 0, ez = 0; const bool have = left >= 0 && ride->route_end(ex, ez); const double sim = h.sim - lastS;
    noRoute = have ? 0 : noRoute + sim; if (have && left < nearest - NEARER_M) { nearest = left; nearAt = h.sim; }
    if (noRoute > NO_ROUTE_S || h.sim - nearAt > NO_NEARER_S) { log("passed over", t ? t->name : "", t ? t->n : 0, guide->count(), h); if (auto e = guide->skip()) onGuide({*e}, h); }
    else onGuide(guide->update(at, have ? std::optional<double>(left) : std::nullopt, have ? std::optional<TourPt>(TourPt{ex, ez}) : std::nullopt), h);
  }
  if ((sightT -= dt) <= 0 && !aboard && !ride->deliveries_on() && settings::get("hud.sights", 1.0) > 0) {   // a tour's sights on the way: not over a stop's card, not just before the next stop's, and spaced out
    sightT = SIGHT_EVERY_S; if (!sights) sights = std::make_unique<Sights>(ride->profile().places<geo::places::Tours>(), local); std::optional<Sight> q;
    if (guide) { std::vector<TourPt> own; for (auto& s : guide->stops) if (s.n) own.push_back({s.x, s.z}); const double left = ride->route_left(); q = sights->update(at, own, [&] { return !card.on && (left < 0 || left > SIGHT_CLEAR) && h.dist - lastCardAt > SIGHT_GAP; }, true, h.heading); if (q) lastCardAt = h.dist; }
    else q = sights->update(at, {}, [] { return !card.on && endIn < 0; }, false, h.heading);
    if (q) { show(guide ? "On the way" : "Sight", q->name, q->text, q->meta); log("sight", q->name, 0, 0, h); }
  }
}
void toursStep(double dt) {
  if (!ride || !ride->is_ready()) return; const RidePort::Hud h = ride->hud(); if (!h.ok) return;
  if (!ready) { ready = true; if (guide) { from.m = h.dist - (lastM - from.m); from.s = h.sim - (lastS - from.s); lastCardAt = -1e18; ride->set_deliveries(false); aim(); lastS = h.sim; fresh(); } }   // (the same tour in a new ride: its distances begin again)
  if (wanted == "pick") { if (!loading()) { wanted.clear(); asked = false; if (!guide) { toursPick(); fromSplash = pick.on; } } }   // the splash page's Tours: the picker, once the street is up
  else if (!wanted.empty()) { const std::string id = wanted; wanted.clear(); const Tour* t = nullptr; std::string all; for (auto& q : ride->profile().places<geo::places::Tours>().tours) { all += " " + q.id; if (q.id == id) t = &q; } if (!t || !begin(*t)) { std::fprintf(stderr, "no tour '%s' in %s; there are:%s\n", id.c_str(), cityIs.c_str(), all.c_str()); over = true; } }
  if (pick.on) { ride->set_paused(true); if ((pick.idle += dt) > (fromSplash ? SPLASH_PICK_S : PICK_S)) { if (fromSplash && pick.focus < (int)rows.size()) { const auto f = rows[(size_t)pick.focus].run; take(f); } else shut(); } }
  else if (!loading() && !ride->get_paused()) {
    guideStep(h, args().test ? h.sim - lastS : dt); const double w = args().test ? h.sim - lastS : dt; const auto* due = guide ? guide->target() : nullptr; const bool coming = card.stop >= 0 && due && due->i == card.stop;   // a stop's card stays until the stop is reached (its approach begins 140 m off: 16 s end short of it)
    if (card.on && !waits && (card.left -= w) <= (coming ? -CARD_WAIT_S : 0)) { if (card.end) freeRide(); card.on = false; }
    if (endIn >= 0 && (endIn -= w) <= 0) { endIn = -1; card = {true, true, -1, END_S, "Tour complete", endName, endText, "Rides on by itself"}; }
  }
  waits = false; lastM = h.dist; lastS = h.sim; if (args().mode == HEADLESS || loading() || mapOn() || menu::isOpen()) return; static const bool off = std::getenv("GP_NOHUD") && std::string(std::getenv("GP_NOHUD")) == "1";
  if (pick.on) drawPick(); else if (!hidden() && !off && !viewOn()) { drawLine(h); if (card.on) { waits = !stage::ask(stage::STOP); if (!waits) drawCard(); } }
}
std::string toursState() {
  std::string s = std::string(" tour=") + (guide ? guide->tour.id : "no"); if (guide) { const StopAt* t = guide->upcoming(); s += " stop=" + std::to_string(t ? t->n : guide->count()) + "/" + std::to_string(guide->count()) + " left=" + std::to_string((int)(ride ? ride->route_left() : -1)); }
  if (card.on) s += " card='" + card.pill + ": " + card.name + "'"; if (pick.on) s += " picker=" + std::to_string(pick.focus) + "/" + std::to_string(rows.size()) + (pick.focus < (int)rows.size() ? " '" + rows[(size_t)pick.focus].name + "'" : ""); if (asked) s += " tour_over=" + std::to_string((int)over); return s;
}
}  // namespace app
