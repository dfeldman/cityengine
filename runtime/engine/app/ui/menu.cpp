// app/ui/menu.cpp — see menu.hpp. A list with one row lit: up, down, Enter and Esc are enough for all of it, and a mouse or a finger does as expected. The ride is held while it is up, and it puts itself away when nobody answers.
#include "menu.hpp"
#include <cstring>
#include <algorithm>
#include <cmath>
#include <vector>
#include "app.hpp"
#include "../cities.hpp"
#include "datafs.hpp"
#include "jobs.hpp"
#include "options.hpp"
#include "turns.hpp"
#include "ride_port.h"
#include "settings.hpp"
#include "sokol_app.h"   // key codes only
#include "transit.hpp"
#include "ui.hpp"
namespace app::menu {
using namespace ui;
constexpr double IDLE_S = stage::MENU_S, SUMMARY_S = stage::SUMMARY_S;   // PORT-ONLY: nobody there: the ride goes on
constexpr float ROW_LEAST = 44, INFO_H = 32, WIDE = 440;
static float rowH() { return tapSize(ROW_LEAST) / u() + (finger() ? 3 : 0); }   // (3: between two rows)
struct Item { enum Kind { ACT, SUB, CHOICE, INFO } kind = ACT; std::string label, value, note; std::function<void()> run; std::function<void(int)> step; std::function<std::vector<Item>()> sub; bool stay = false, off = false; };
struct Level { std::string title; std::function<std::vector<Item>()> items; int focus = -1; float at = 0; bool follow = false; };
static godot::RidePort* ride = nullptr; static std::vector<Level> stack; static std::vector<Item> items; static double idle = 0, sumLeft = 0; static bool summary = false, wasPaused = false; static float sumAt = 0; static std::function<void()> tours;
static std::string cityName(const std::string& id) { return cities::title(id); }
void init(godot::RidePort* r) { ride = r; stack.clear(); summary = false; }
void setTours(std::function<void()> f) { tours = std::move(f); }
static void held(bool on) { if (!ride) return; if (on) { wasPaused = ride->get_paused(); ride->hold(0); ride->set_paused(true); } else ride->set_paused(wasPaused); }
bool isOpen() { return summary || !stack.empty(); }
void close() { if (!isOpen()) return; stack.clear(); if (summary) { summary = false; auto& s = jobs::session(); s = jobs::Session(); } held(false); }

// ---- the pages ----
typedef std::vector<Item> Items;
static Item act(const std::string& l, const std::string& hint, std::function<void()> f) { Item i; i.label = l; i.value = hint; i.run = std::move(f); return i; }
static Item sub(const std::string& l, const std::string& hint, std::function<Items()> f) { Item i; i.kind = Item::SUB; i.label = l; i.value = hint; i.sub = std::move(f); return i; }
static Item info(const std::string& l, const std::string& v) { Item i; i.kind = Item::INFO; i.label = l; i.value = v; return i; }
static Item choice(const std::string& l, const std::string& v, std::function<void(int)> f, const std::string& note = "") { Item i; i.kind = Item::CHOICE; i.label = l; i.value = v; i.step = std::move(f); i.note = note; return i; }
static std::string hint(const char* k) { return finger() ? "" : k; }
static Items playItems() {
  const bool jobsOn = ride->deliveries_on(), couch = playMode() == "couch"; Items v;
  v.push_back(choice("Play", jobsOn ? "Deliveries" : "Free ride", [jobsOn](int) { ride->set_deliveries(!jobsOn); settings::set("deliveries", jobsOn ? 0.0 : 1.0); }, "Free ride: no orders, go where you like"));
  v.push_back(choice("Rider", couch ? "Couch" : "Trainer", [couch](int) { setPlayMode(couch ? "trainer" : "couch"); }, couch ? "Keyboard or touch: hold to steer, and watch the energy bar" : "A real bike: turns and orders are taken for you")); return v;
}
static Items group(const char* g) {
  Items v; if (std::string(g) == "HUD layout") { const int p = options::hudPreset(), n = (int)options::hudPresets().size(); v.push_back(choice("Preset", p < 0 ? "Your own" : options::hudPresets()[(size_t)p], [p, n](int d) { options::setHudPreset(p < 0 ? 0 : (p + d + n) % n); }, "Sets the parts below; each can then be changed")); }
  if (std::string(g) == "Ride") for (auto& i : playItems()) v.push_back(i);
  for (auto& o : options::all()) if (std::string(o.group) == g) v.push_back(choice(o.label, options::shown(o), [&o](int d) { const int n = (int)o.choices.size(); options::set(o, (options::at(o) + d + n) % n); }, o.ride ? "Takes effect when the ride restarts" : "Takes effect at once")); return v;
}
static Items settingsPage() { Items v; for (const char* g : options::groups()) v.push_back(sub(g, "", [g] { return group(g); })); return v; }
static Items keysPage() {
  if (finger()) return {info("Left or right side", "steer"), info("Middle", "pause and look round"), info("Paused: one finger", "turn the view"), info("Paused: two fingers", "move, closer, farther"), info("+ and \u2212", "power"), info("Pills over the road", "board, travel, look out"), info("Display hidden: tap", "a button to bring it back")};
  return {info("\u2190 \u2192 or A D", "steer, or pick a turn"), ride && !ride->get_free() ? info("S", "straight on") : info("S  /  W", "brake / hop, held"), info("V", "fly around, V again to land"), info("U", "turn round"), info("1 to 9", "an exit of a big junction"), info("\u2191 \u2193 or + \u2212", "power"), info("\u2193 or \u2212, held", "brake; standing: walk backwards"), info("Y  /  X  /  E", "take / refuse / eat an order"), info("B  /  T  /  O", "board / travel / look out"), info("Space or P", "pause and look round"), info("H", "the three views"), info("M  /  G or /", "map / search"), info("C", "copy the place"), info("cmd V or ctrl V", "go to a pasted place"), info("J", "where you can ride"), info("Z, held", "coast"), info("N", "clear the route"), info("I", "landmark notes"), info("K", "hide or show the whole display"), info("F", "full screen"), info("F3", "developer panel"), info("Esc", "this menu")};
}
static Items sessionPage() {
  const auto h = ride->hud(); const auto& s = jobs::session(); const bool im = options::imperial(ride->profile()); const auto p = ride->place(); char ll[64]; std::snprintf(ll, sizeof ll, "%.5f, %.5f", p.lat, p.lon); char sp[32]; std::snprintf(sp, sizeof sp, im ? "%.1f mph" : "%.1f km/h", s.seconds > 0 ? s.metres / s.seconds * (im ? 2.23694 : 3.6) : 0.0); char d[32]; std::snprintf(d, sizeof d, im ? "%.2f mi" : "%.2f km", s.metres / (im ? 1609.344 : 1000));
  Items v = {info("Riding time", jobs::clock(s.seconds)), info("Distance", d)}; if (s.seconds > 10) v.push_back(info("Average speed", sp)); if (h.energyOn) v.push_back(info("Energy", std::to_string((int)std::lround(h.energy * 100)) + " %")); v.push_back(info("Delivered here", std::to_string(jobs::delivered()))); v.push_back(info("Earned here", jobs::money(jobs::earned()))); v.push_back(info("Level", std::to_string(h.level))); v.push_back(info("Street", p.street.empty() ? "\u2014" : p.street)); v.push_back(info("Where", ll)); return v;
}
/** everybody whose work is in the game: assets/credits/credits.html and the statue photographers' list, as plain lines */
static Items creditLines(const std::string& t, bool html, float wide) {
  Items v; std::string line; auto put = [&] {
    size_t a = line.find_first_not_of(" |-#"); std::string l = a == std::string::npos ? "" : line.substr(a); line.clear(); while (!l.empty() && (l.back() == ' ' || l.back() == '|')) l.pop_back();
    static const char* const SIGNS[][2] = {{"&amp;", "&"}, {"&nbsp;", " "}, {"&#39;", "'"}, {"&#x27;", "'"}, {"&quot;", "\""}, {"&lt;", "<"}, {"&gt;", ">"}, {" | ", " \u00b7 "}};
    for (auto& e : SIGNS) for (size_t i; (i = l.find(e[0])) != std::string::npos;) l.replace(i, std::strlen(e[0]), e[1]);
    for (size_t i; (i = l.find("(http")) != std::string::npos;) { const size_t e = l.find("), ", i); l.erase(i ? i - 1 : 0, e == std::string::npos ? std::string::npos : e + 1 - (i ? i - 1 : 0)); }   // (the addresses are in the file)
    static const char* const NOTES[][2] = {{"Written by tools/", "do not edit. "}, {" (see tools/", ")"}}; for (auto& c : NOTES) if (const size_t i = l.find(c[0]); i != std::string::npos) { const size_t e = l.find(c[1], i); if (e != std::string::npos) l.erase(i, e + std::strlen(c[1]) - i); }   // (notes for whoever edits the files)
    for (size_t i = 0; i < l.size();) { const unsigned char c = (unsigned char)l[i]; if (c >= 0xE3 && c <= 0xED) l.erase(i, 3); else i++; }   // (Chinese, Japanese and Korean letters are not in the game's font: they showed as holes)
    if (l.empty() || l.find_first_not_of("-:| ") == std::string::npos) return; for (auto& w : wrap(l, 13 * u(), false, wide, 400)) v.push_back(info(w, "")); v.push_back(info("", ""));
  };
  bool tag = false, head = false; std::string name;
  for (char c : t) {
    if (html && c == '<') { tag = true; name.clear(); continue; }
    if (tag) { if (c != '>') { name += c; continue; } tag = false; if (name.rfind("style", 0) == 0 || name.rfind("title", 0) == 0) head = true; else if (name == "/style" || name == "/title") { head = false; line.clear(); } else if (name == "p" || name == "/p" || name == "br" || name == "li" || name == "/h1" || name == "/h2") put(); continue; }
    if (head) continue; if (c == '\n' && !html) { put(); continue; } line += c == '\n' ? ' ' : c;
  }
  put(); return v;
}
static Items creditsPage() {
  static Items v; static float at = 0; const float wide = std::min(screen().w - 20 * u(), WIDE * u()) - 54 * u();   // (as a note row has room, draw() below: wider and the lines were cut with dots) if (!v.empty() && std::fabs(at - wide) < 1) return v; v.clear(); at = wide;
  const std::string r = geo::datafs::root(); std::string t; if (geo::datafs::read(r + "/runtime/assets/credits/credits.html", t)) v = creditLines(t, true, wide);
  if (geo::datafs::read(r + "/docs/credits/statues.md", t)) for (auto& i : creditLines(t, false, wide)) v.push_back(i);
  if (v.empty()) v.push_back(info("The credits are missing from this copy", "")); return v;
}
static Items aboutPage() { return {info("Map data", "\u00a9 OpenStreetMap contributors, ODbL"), info("Order pictures", "Noto Emoji, Google, OFL / Apache 2.0"), info("Letters", "Open Sans, OFL"), info("Graphics", "sokol, zlib licence"), sub("Everybody's work", "", creditsPage)}; }
static Items cityPage() { Items v; for (auto& c : cities::all()) { const std::string id = c.id; const bool here = ride->get_city().s == id; v.push_back(act(c.title, here ? "you are here" : "", [id, here] { if (!here) restartRide(id); })); } return v; }
static Items root() {
  const auto h = ride->hud(); Items v;
  v.push_back(act("Resume", hint("Esc"), [] {}));
  for (auto& i : playItems()) v.push_back(i);
  if (h.phase == 3) v.push_back(act("Eat the order", h.energyOn ? "full energy, no pay" : "no pay", [] { ride->eat(); })); if (h.phase >= 2) v.push_back(act("Give the order up", hint("X"), [] { ride->decline(); }));
  { Item t = act("Tours", tours ? "" : "coming", [] { if (tours) tours(); }); t.off = !tours; v.push_back(t); }
  v.push_back(sub("City", cityName(ride->get_city().s), cityPage)); v.push_back(act("Map", hint("M"), [] { openMap(false); })); v.push_back(sub("This ride", jobs::clock(jobs::session().seconds), sessionPage)); v.push_back(sub("Settings", "", settingsPage)); v.push_back(sub(finger() ? "How to ride" : "Keys", "", keysPage)); v.push_back(sub("About", "", aboutPage)); v.push_back(act("End ride", "", [] { endRide(); })); return v;
}
void openKeys() { open(); if (isOpen()) stack.push_back({"Keys", keysPage, -1, 0, false}); }
void openSettings() { close(); open(); if (isOpen()) { stack.push_back({"Settings", settingsPage, -1, 0, false}); items.clear(); } }
void open() { if (isOpen() || !ride || !ride->is_ready() || loadingUp()) return; idle = 0; held(true); stack.push_back({"Paused", root, -1, 0, false}); }
void endRide() { if (!ride || summary) return; if (stack.empty()) held(true); stack.clear(); summary = true; sumAt = 0; sumLeft = SUMMARY_S; idle = 0; }

// ---- moving in it ----
static bool can(int i) { return i >= 0 && i < (int)items.size() && items[(size_t)i].kind != Item::INFO && !items[(size_t)i].off; }
static void back() { if (stack.size() > 1) stack.pop_back(); else close(); items.clear(); }
static void go(int i, int dir) {
  if (!can(i)) return; const Item t = items[(size_t)i]; stack.back().focus = i;
  if (t.kind == Item::CHOICE) t.step(dir); else if (dir < 0) back(); else if (t.kind == Item::SUB) { stack.push_back({t.label, t.sub, -1, 0, false}); items.clear(); } else { if (!t.stay) close(); t.run(); }
}
bool key(int k, bool down) {
  if (!isOpen()) return false; if (!down) return true; idle = 0; finger(false);
  if (summary) { if (k == SAPP_KEYCODE_ESCAPE || k == SAPP_KEYCODE_ENTER || k == SAPP_KEYCODE_KP_ENTER || k == SAPP_KEYCODE_SPACE) close(); else if (k == SAPP_KEYCODE_DOWN) sumAt += 40 * u(); else if (k == SAPP_KEYCODE_UP) sumAt = std::max(0.f, sumAt - 40 * u()); return true; }
  Level& l = stack.back(); auto move = [&](int d) { bool any = false; for (int i = l.focus + d; i >= 0 && i < (int)items.size(); i += d) if (can(i)) { l.focus = i; any = true; break; } if (!any && can(l.focus)) for (int i = d > 0 ? 0 : (int)items.size() - 1; i != l.focus; i += d) if (can(i)) { l.focus = i; any = true; break; } if (!any) l.at = std::max(0.f, l.at + d * INFO_H * 2 * u()); else l.follow = true; };
  const bool choice = can(l.focus) && items[(size_t)l.focus].kind == Item::CHOICE;
  switch (k) {
    case SAPP_KEYCODE_UP: case SAPP_KEYCODE_W: move(-1); break; case SAPP_KEYCODE_DOWN: case SAPP_KEYCODE_S: move(1); break;
    case SAPP_KEYCODE_LEFT: case SAPP_KEYCODE_A: if (choice) go(l.focus, -1); else back(); break;
    case SAPP_KEYCODE_RIGHT: case SAPP_KEYCODE_D: if (choice || (can(l.focus) && items[(size_t)l.focus].kind == Item::SUB)) go(l.focus, 1); break;
    case SAPP_KEYCODE_ENTER: case SAPP_KEYCODE_KP_ENTER: case SAPP_KEYCODE_SPACE: go(l.focus, 1); break;
    case SAPP_KEYCODE_ESCAPE: case SAPP_KEYCODE_BACKSPACE: back(); break; case SAPP_KEYCODE_P: close(); break; case SAPP_KEYCODE_R: if (options::pending()) { close(); restartRide(""); } break; default: break;
  }
  return true;
}

// ---- the picture ----
static void dim() { modal(); const Args& a = args(); rect(a.w / 2.f, a.h / 2.f, a.w + 4.f, a.h + 4.f, 0, {6, 8, 14, 150}); }
static void drawSummary(double dt) {
  if ((sumLeft -= dt) <= 0) { close(); return; } dim(); const float U = u(); const Rect s = screen(); const auto& t = jobs::session(); const auto h = ride->hud(); const bool im = options::imperial(ride->profile()); int n = 0, rated = 0, stars = 0; double cash = 0; for (auto& d : t.done) { cash += d.dollars; if (d.how == jobs::Done::DELIVERED) { n++; rated++; stars += d.stars; } }
  const float W = std::min(s.w - 24 * U, 560 * U), rows = t.done.empty() ? 40 * U : t.done.size() * 52 * U, top = 168 * U, foot = 86 * U, H = std::min(s.h - 24 * U, top + rows + foot); const Rect r{s.cx() - W / 2, s.cy() - H / 2, W, H}; box(r, 20 * U, SOLID); ring(r, 20 * U, 1.5f * U, LINE);
  text(r.cx(), r.y + 30 * U, "Ride over", 26 * U, true, INK, 0); text(r.cx(), r.y + 56 * U, cityName(ride->get_city().s), 13 * U, false, MUTED, 0);
  char dist[32], avg[16]; std::snprintf(dist, sizeof dist, im ? "%.2f mi" : "%.2f km", t.metres / (im ? 1609.344 : 1000)); std::snprintf(avg, sizeof avg, "%.1f", rated ? stars / (double)rated : 0.0); std::vector<std::pair<std::string, const char*>> v = {{dist, "ridden"}, {jobs::clock(t.seconds), "riding time"}}; if (ride->deliveries_on() || !t.done.empty()) { v.push_back({std::to_string(n), n == 1 ? "delivery" : "deliveries"}); if (rated) v.push_back({avg, "stars"}); v.push_back({jobs::money(cash), "earned"}); }
  const float cw = (W - 20 * U) / v.size(), big = std::min(21 * U, cw * 0.24f); for (size_t i = 0; i < v.size(); i++) { const float X = r.x + 10 * U + cw * (i + 0.5f); text(X, r.y + 98 * U, v[i].first, big, true, std::string(v[i].second) == "earned" ? GREEN : INK, 0, cw - 4 * U); text(X, r.y + 121 * U, v[i].second, 11 * U, false, MUTED, 0); }
  const Rect list{r.x + 10 * U, r.y + top - 20 * U, W - 20 * U, H - top - foot + 20 * U}; if (t.done.empty()) text(r.cx(), list.y + 30 * U, "No deliveries this time \u2014 just the ride.", 14 * U, false, MUTED, 0);
  else {
    scroll(list, &sumAt, rows - list.h); flush(); clip(&list); static const char* MISS[4] = {"", "eaten on the way \u00b7 ", "did not survive \u00b7 ", "given up \u00b7 "}; float y = list.y - sumAt;
    for (auto d = t.done.rbegin(); d != t.done.rend(); ++d, y += 52 * U) { if (y > list.foot() || y + 52 * U < list.y) continue; box({list.x, y, list.w, 47 * U}, 10 * U, ROW); food(d->emoji, {list.x + 8 * U, y + 7 * U, 32 * U, 32 * U}); const float room = list.w - 190 * U; std::string what = d->what; if (!what.empty() && what[0] >= 'a' && what[0] <= 'z') what[0] -= 32; text(list.x + 50 * U, y + 16 * U, what, 14 * U, true, INK, -1, room); text(list.x + 50 * U, y + 33 * U, MISS[d->how] + d->from + " to " + d->to, 11 * U, false, MUTED, -1, room); if (d->stars) for (int i = 0; i < 5; i++) icon(STAR, list.right() - 126 * U + i * 14 * U, y + 23 * U, 12 * U, i < d->stars ? Col{255, 201, 60, 255} : Col{255, 255, 255, 50}); text(list.right() - 8 * U, y + 23 * U, jobs::money(d->dollars), 14 * U, true, d->how == jobs::Done::DELIVERED ? GREEN : MUTED, 1); }
    hit(list, nullptr); scroll(list, nullptr, 0); clip(nullptr);
  }
  button({r.cx() - 80 * U, r.foot() - 24 * U - tapSize(42), 160 * U, tapSize(42)}, "Ride on", "Enter", GO, [] { close(); }); text(r.cx(), r.foot() - 13 * U, "goes on by itself in " + std::to_string((int)std::ceil(sumLeft)) + " s", 10.5f * U, false, MUTED, 0);
}
void draw(double dt) {
  if (!isOpen()) return; idle += dt; if (summary) { drawSummary(dt); return; } if (idle > IDLE_S) { close(); return; }
  Level& l = stack.back(); items = l.items(); if (!can(l.focus)) { l.focus = -1; for (int i = 0; i < (int)items.size(); i++) if (can(i)) { l.focus = i; break; } }
  dim(); const float U = u(); const Rect s = screen(); const bool wait = options::pending(); const std::string note = l.focus >= 0 ? items[(size_t)l.focus].note : ""; float rows = 0; for (auto& i : items) rows += (i.kind == Item::INFO ? INFO_H : rowH()) * U; const float head = tapSize(46) + 6 * U, noteH = 26 * U, foot = (noteH + (wait ? tapSize(40) + 10 * U : 0)), W = std::min(s.w - 20 * U, WIDE * U), H = std::min(s.h - 20 * U, head + rows + foot + 8 * U); const Rect r{s.cx() - W / 2, s.cy() - H / 2, W, H};
  hit({0, 0, (float)args().w, (float)args().h}, [] { close(); }); box(r, 20 * U, SOLID); ring(r, 20 * U, 1.5f * U, LINE); hit(r, nullptr);
  const bool deep = stack.size() > 1; if (deep) { const float t = tapSize(42); const Rect b{r.x + 2 * U, r.y, t, t}; icon(BACK, b.cx(), b.cy(), 20 * U, INK); hit(b, [] { back(); }); } text(r.x + (deep ? (finger() ? 62 : 50) : 18) * U, r.y + 27 * U, l.title, 20 * U, true, INK); { const float t = tapSize(42); const Rect b{r.right() - 2 * U - t, r.y, t, t}; icon(CLOSE, b.cx(), b.cy(), 18 * U, MUTED); hit(b, [] { close(); }); }
  const Rect list{r.x + 8 * U, r.y + head, W - 16 * U, H - head - foot - 6 * U}; if (l.follow) { l.follow = false; float y = 0; for (int i = 0; i < l.focus; i++) y += (items[(size_t)i].kind == Item::INFO ? INFO_H : rowH()) * U; l.at = std::clamp(l.at, y + rowH() * U - list.h, y); }
  scroll(list, &l.at, rows - list.h); flush(); clip(&list); float y = list.y - l.at;
  for (int i = 0; i < (int)items.size(); i++) {
    const Item& t = items[(size_t)i]; const float h = (t.kind == Item::INFO ? INFO_H : rowH()) * U; const Rect q{list.x, y, list.w, h - 3 * U}; y += h; if (q.foot() < list.y || q.y > list.foot()) continue; const bool lit = i == l.focus; if (lit) box(q, 11 * U, {255, 255, 255, 38}); if (lit) box({q.x + 1 * U, q.y + 9 * U, 3.5f * U, q.h - 18 * U}, 2 * U, AMBER);
    const Col c = t.off ? INK.with(0.4f) : t.kind == Item::INFO ? MUTED : INK; const float px = (t.kind == Item::INFO ? 13 : 15) * U, x = q.x + 14 * U; float right = q.right() - 12 * U;
    if (t.kind == Item::SUB) { icon(NEXT, right - 5 * U, q.cy(), 15 * U, MUTED); right -= 18 * U; }
    if (t.kind == Item::CHOICE) { const float vw = std::min(width(t.value, 14 * U, true), q.w * 0.52f); icon(NEXT, right - 5 * U, q.cy(), 15 * U, lit ? AMBER : MUTED); text(right - 18 * U, q.cy(), t.value, 14 * U, true, lit ? AMBER : INK, 1, q.w * 0.52f); const float bx = right - 18 * U - vw - 15 * U; icon(BACK, bx, q.cy(), 15 * U, lit ? AMBER : MUTED); text(x, q.cy(), t.label, px, false, c, -1, bx - 14 * U - x); hit(q, [i] { go(i, 1); }, [i] { if (!stack.empty()) stack.back().focus = i; }); hit({bx - tapSize(36) + 14 * U, q.y, tapSize(36), q.h}, [i] { go(i, -1); }, [i] { if (!stack.empty()) stack.back().focus = i; }); continue; }
    const float vw = t.value.empty() ? 0 : text(right, q.cy(), t.value, 13 * U, t.kind == Item::INFO, t.kind == Item::INFO ? INK : MUTED, 1, q.w * 0.62f); text(x, q.cy(), t.label, px, t.kind == Item::ACT, c, -1, right - vw - 10 * U - x);
    if (can(i)) hit(q, [i] { go(i, 1); }, [i] { if (!stack.empty()) stack.back().focus = i; }); else hit(q, nullptr);
  }
  scroll(list, nullptr, 0); clip(nullptr); if (rows > list.h + 1) { const float k = list.h / rows; box({r.right() - 6 * U, list.y + list.h * l.at / rows, 3 * U, list.h * k}, 1.5f * U, {255, 255, 255, 70}); }
  const float fy = r.foot() - foot; text(r.cx(), fy + 11 * U, note, 11.5f * U, false, MUTED, 0, W - 20 * U); if (wait) button({r.x + 14 * U, fy + noteH, W - 28 * U, tapSize(40)}, "Restart ride to apply", "R", GO, [] { close(); restartRide(""); });
}
std::string state() { if (summary) return " menu=summary"; if (stack.empty()) return ""; std::string s = " menu='" + stack.back().title + "'"; if (can(stack.back().focus)) s += " row='" + items[(size_t)stack.back().focus].label + "=" + items[(size_t)stack.back().focus].value + "'"; if (options::pending()) s += " pending"; return s; }
/** the interface's share of the mouse and the fingers: true: it was used */
bool pointer(int kind, float x, float y, float a) { idle = 0; if (isOpen() && summary) sumLeft = SUMMARY_S; return ui::pointer(kind, x, y, a) || isOpen(); }
}  // namespace app::menu
