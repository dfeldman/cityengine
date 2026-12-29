// app/transit.cpp — see transit.hpp and pills.hpp
#include "profile/profile.hpp"
#include "transit.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include "app.hpp"
#include "game/transit_loop.hpp"
#include "pills.hpp"
#include "ui/ui.hpp"
#include "render.hpp"
#include "ride_port.h"
#include "sokol_app.h"   // key codes only
#include "text.hpp"
#include "ui/turns.hpp"
using namespace godot;
namespace app {
float hudFoot();   // hud.cpp: how much of the bottom the display uses, 0 = none of it is up
namespace pills {
constexpr float FONT = 16, PAD_X = 0.9f, PAD_Y = 0.42f, GAP = 0.35f, FOOT = 0.115f; static float row() { return ui::finger() ? ui::tapSize(0) / (FONT * ui::u()) + 0.2f : 1.75f; }   // FONT in points; the rest of the font's; FOOT of the window's height
struct Rgb { uint8_t r, g, b, a; }; constexpr Rgb AMBER_C{255, 190, 64, 245}, DARK_C{14, 18, 24, 225}, ON_AMBER{30, 22, 6, 255}, TEXT{240, 240, 240, 255}, SUB{170, 178, 188, 255};
struct Rect { float x, y, w, h; std::function<void()> act; }; static std::vector<Rect> rects; static float stack = 0; static bool shown = true; static bool finger = false;
struct Word { Ref<ImageTexture> tex; int w = 0, h = 0; long used = 0; }; static std::map<std::string, Word> words; static long frame = 0;
static Word& word(const std::string& s, float px, bool bold) {   // each line of words is one white picture, coloured as it is drawn; those not used for a while go
  Word& w = words[s + "|" + std::to_string((int)px) + (bold ? "b" : "")]; w.used = frame; if (w.tex.is_valid()) return w; const auto b = eng::textBitmap(s, px, bold); w.w = b.w; w.h = b.h; if (!b.w || !b.h) return w;
  PackedByteArray a; a.resize((int64_t)b.w * b.h * 4); uint8_t* q = a.ptrw(); for (int i = 0; i < b.w * b.h; i++) { q[i * 4] = q[i * 4 + 1] = q[i * 4 + 2] = 255; q[i * 4 + 3] = b.a[(size_t)i]; } w.tex = ImageTexture::create_from_image(Image::create_from_data(b.w, b.h, false, Image::FORMAT_RGBA8, a)); return w;
}
static void text(const std::string& s, float x, float y, float px, bool bold, Rgb c) { Word& w = word(s, px, bold); if (w.tex.is_null()) return; x = std::round(x); y = std::round(y); const eng::Vert2D a{x, y, 0, {c.r, c.g, c.b, c.a}, 0, 0}, b{x + w.w, y, 0, {c.r, c.g, c.b, c.a}, 1, 0}, d{x + w.w, y + w.h, 0, {c.r, c.g, c.b, c.a}, 1, 1}, e{x, y + w.h, 0, {c.r, c.g, c.b, c.a}, 0, 1}; eng::draw2D({a, b, d, a, d, e}, w.tex.ptr()); }
static void box(float x, float y, float w, float h, float r, Rgb c) {   // rounded: a fan round the middle
  constexpr int N = 7; r = std::min({r, w / 2, h / 2}); std::vector<std::pair<float, float>> p; const float cx[4] = {x + w - r, x + w - r, x + r, x + r}, cy[4] = {y + r, y + h - r, y + h - r, y + r};
  for (int k = 0; k < 4; k++) for (int i = 0; i <= N; i++) { const float a = ((float)k - 1 + (float)i / N) * 1.5707963f; p.push_back({cx[k] + std::cos(a) * r, cy[k] + std::sin(a) * r}); }
  std::vector<eng::Vert2D> v; auto at = [&](float X, float Y) { v.push_back({X, Y, 0, {c.r, c.g, c.b, c.a}}); }; for (size_t i = 0; i < p.size(); i++) { const auto& q = p[(i + 1) % p.size()]; at(x + w / 2, y + h / 2); at(p[i].first, p[i].second); at(q.first, q.second); } eng::draw2D(v);
}
static float font() { return FONT * ui::u(); }
void begin(bool show) { static const bool off = std::getenv("GP_NOHUD") && std::string(std::getenv("GP_NOHUD")) == "1"; shown = show && !off && !loadingUp(); rects.clear(); const float f = font(); stack = args().h - args().safe[2] - std::max({args().h * FOOT, f * 2.6f, hudFoot() - args().safe[2]}); if (hudFoot() > 0) stack = args().h - hudFoot(); if (++frame % 600 == 0) for (auto i = words.begin(); i != words.end();) i = frame - i->second.used > 600 ? words.erase(i) : std::next(i); }
void add(const std::string& s, Style st, std::function<void()> act, bool wayOut) {
  if (!shown || (!wayOut && !stage::invite(s.c_str()))) return; ui::Rect S = ui::screen(); if (ui::portrait() && ui::finger()) S.w -= ui::tapSize(0) + 12 * ui::u();   // (beside the buttons for the thumb)
  float f = font(); float w = (float)word(s, f, true).w; const float most = S.w - f * 3.4f; if (w > most) { f = std::max(10.f, std::floor(f * most / w)); w = (float)word(s, f, true).w; }
  const float wh = (float)word(s, f, true).h, h = std::max(wh + f * PAD_Y * 2, ui::tapSize(0)), W = w + f * PAD_X * 2, x = S.cx() - W / 2, y = stack - h; stack = y - f * GAP; if (st == DARK) box(x - 2, y - 2, W + 4, h + 4, h, AMBER_C); box(x, y, W, h, h, st == AMBER ? AMBER_C : DARK_C); text(s, x + f * PAD_X, y + (h - wh) / 2, f, true, st == AMBER ? ON_AMBER : TEXT); rects.push_back({x, y, W, h, std::move(act)});
}
void card(const std::string& title, const std::string& sub, const std::vector<std::pair<std::string, std::function<void()>>>& rows) {
  if (!shown) return; float f = font(); auto wide = [&] { float w = std::max((float)word(title, f * 1.15f, true).w, (float)word(sub, f * 0.8f, false).w); for (auto& r : rows) w = std::max(w, word(r.first, f, false).w + f); return w + f * 2.4f; }; const ui::Rect S = ui::screen(); const float room = S.h * 0.94f;
  int cols = 1; while (cols < 3 && f * (4.6f + row() * std::ceil(rows.size() / (float)cols)) > room && wide() * (cols + 1) < S.w * 0.96f) cols++;   // (beside each other, so that each stays large enough for a finger)
  const int deep = (int)std::ceil(rows.size() / (float)cols); const float tall = f * (4.6f + row() * deep); if (tall > room) f = std::max(9.f, std::floor(f * room / tall)); float W = wide() * cols; if (W > S.w * 0.96f) { f = std::max(9.f, std::floor(f * S.w * 0.96f / W)); W = wide() * cols; }
  const float H = f * (4.6f + row() * deep), x = S.cx() - W / 2; float y = S.cy() - H / 2; box(x, y, W, H, f, DARK_C); auto mid = [&](const std::string& s, float px, bool b, float Y, Rgb c) { text(s, S.cx() - word(s, px, b).w / 2.f, Y, px, b, c); };
  mid(title, f * 1.15f, true, y + f * 0.7f, TEXT); mid(sub, f * 0.8f, false, y + f * 2.3f, SUB); y += f * 3.7f; rects.insert(rects.begin(), {x, y - f * 3.7f, W, H, [] {}});   // (the panel itself: a press on it does nothing)
  const float w1 = (W - f * 1.4f) / cols;
  for (size_t i = 0; i < rows.size(); i++) {
    const auto& r = rows[i]; const float X = x + f * 0.7f + w1 * (float)((int)i / deep), Y = y + f * row() * (float)((int)i % deep), w = w1 - (cols > 1 ? f * 0.2f : 0);
    box(X, Y, w, f * (row() - 0.2f), f * 0.4f, {44, 52, 64, 235}); text(r.first, X + f * 0.5f, Y + f * (row() - 0.2f) / 2 - word(r.first, f, false).h / 2.f, f, false, TEXT); rects.push_back({X, Y, w, f * row(), r.second});
  }
}
void fade(float a) { if (a <= 0) return; const float w = (float)args().w, h = (float)args().h; const uint8_t A = (uint8_t)(std::min(1.f, a) * 255); const eng::Vert2D p{0, 0, 0, {0, 0, 0, A}}, q{w, 0, 0, {0, 0, 0, A}}, c{w, h, 0, {0, 0, 0, A}}, e{0, h, 0, {0, 0, 0, A}}; eng::draw2D({p, q, c, p, c, e}); }
bool over(float x, float y) { for (auto& r : rects) if (x >= r.x && y >= r.y && x <= r.x + r.w && y <= r.y + r.h) return true; return false; }
bool press(float x, float y) { for (size_t i = rects.size(); i-- > 0;) { const Rect& r = rects[i]; if (x < r.x || y < r.y || x > r.x + r.w || y > r.y + r.h) continue; const auto act = r.act; act(); return true; } return false; }
bool touch() { return finger || ui::handheld(); } void touched(bool f) { finger = f; }
}  // namespace pills

using geo::game::Station;
constexpr double FADE_S = 0.65, DARK_S = 0.9, CARD_MAX_S = stage::STATIONS_S;   // hud.ts travelled; CARD_MAX_S PORT-ONLY: a card nobody answers puts itself away
static RidePort* ride = nullptr; static bool on = true, travel = true; static std::vector<std::pair<const Station*, std::pair<double, double>>> here; static const Station *near_ = nullptr, *from = nullptr, *going = nullptr; static double goT = 0, cardT = 0; static bool jumped = false; static long trips = 0;
void transitInit(RidePort* r, bool t, bool tr) { ride = r; on = t; travel = tr; here.clear(); near_ = from = going = nullptr; pills::begin(false); r->onNote = [](const std::string& s) { note(s); }; }
static geo::game::TransitLoop* loop() { auto* t = ride && ride->is_ready() ? ride->transit() : nullptr; if (t) { t->on = on; t->touch = pills::touch(); } return t; }
static std::string swap(std::string s, const std::string& a, const std::string& b) { const size_t i = s.find(a); return i == std::string::npos ? s : s.replace(i, a.size(), b); }
static void open(const Station* s) { from = s; cardT = 0; }
static void leave(const Station* s) { from = nullptr; going = s; goT = 0; jumped = false; }
static std::vector<const Station*> choices() { return from ? geo::game::destinations(*from, ride->profile().places<geo::places::Stations>().stations) : std::vector<const Station*>(); }
static std::string line(const Station& s) { return s.ferry ? "Ferry" : ride->profile().places<geo::places::Stations>().metro; }
void transitStep(double dt) {
  auto* t = loop(); if (!t) return;
  if (going) {   // the screen goes dark, the rider is put down there, and it comes back (hud.ts:travel fade)
    goT += dt; if (goT >= FADE_S && !jumped) { jumped = true; double x, z; const bool ok = ride->to_xz(going->lat, going->lon, x, z) && ride->go_to_xz(x, z); if (ok) { trips++; ride->banner(line(*going) + " to " + going->name, "free"); } else note("No street there in this city"); }
    if (goT > FADE_S * 2 + DARK_S) going = nullptr;
  }
  static double look = 0; if ((look -= dt) <= 0) {   // which station the rider is at
    look = 0.2; near_ = nullptr; const auto p = ride->place(); if (travel && p.ok && !t->aboard() && !ride->observing()) {
      if (here.empty()) for (auto& s : ride->profile().places<geo::places::Stations>().stations) { double x, z; if (ride->to_xz(s.lat, s.lon, x, z)) here.push_back({&s, {x, z}}); }
      double best = 1e18; for (auto& h : here) { const double d = std::hypot(h.second.first - p.x, h.second.second - p.z); if (d < (h.first->ferry ? geo::game::FERRY_REACH : geo::game::METRO_REACH) && d < best) { best = d; near_ = h.first; } }
    }
  }
  if (from && (cardT += dt) > CARD_MAX_S) from = nullptr;
  if (mapOn() || loadingUp()) return; const bool tap = pills::touch();
  if (std::string s = t->prompt(); !s.empty() && !ride->observing()) { if (tap) { s = swap(s, "B \u00b7 board", "Tap \u00b7 board"); s = swap(s, "\u00b7 B to get off", "\u00b7 tap to get off"); s = swap(s, "\u00b7 Esc to get off", "\u00b7 tap to get off"); } pills::add(s, pills::AMBER, [] { if (auto* q = loop()) q->action(); }, s.find("get off") != std::string::npos); }
  if (near_ && !from && !going) { const Station* s = near_; pills::add(s->name + (tap ? " \u2014 tap to travel" : " \u2014 T (or click) to travel"), pills::DARK, [s] { open(s); }); }
  if (from) {
    std::vector<std::pair<std::string, std::function<void()>>> rows; int i = 0; for (const Station* s : choices()) { i++; rows.push_back({(i < 10 ? std::to_string(i) + "   " : "     ") + s->name, [s] { leave(s); }}); }
    rows.push_back({tap ? "Stay here" : "Stay here (Esc)", [] { from = nullptr; }}); pills::card("Where do you want to go?", line(*from) + " from " + from->name + " \u00b7 free", rows);
  }
  if (going) pills::fade((float)(goT < FADE_S ? goT / FADE_S : goT < FADE_S + DARK_S ? 1 : 1 - (goT - FADE_S - DARK_S) / FADE_S));
}
bool transitKey(int k) {
  auto* t = loop(); if (!t) return false;
  if (from) { if (k == SAPP_KEYCODE_ESCAPE || k == SAPP_KEYCODE_T) { from = nullptr; return true; } if (k >= SAPP_KEYCODE_1 && k <= SAPP_KEYCODE_9) { const auto c = choices(); const size_t i = (size_t)(k - SAPP_KEYCODE_1); if (i < c.size()) leave(c[i]); return true; } }
  if (k == SAPP_KEYCODE_T && near_ && !going) { open(near_); return true; }
  if (k == SAPP_KEYCODE_B && on && !ride->observing()) { t->action(); return true; }
  if (k == SAPP_KEYCODE_ESCAPE && t->aboard()) return t->escape();
  return false;
}
std::string transitState() { auto* t = loop(); if (!t) return ""; std::string s = " aboard=" + (t->aboard() ? std::string(geo::game::TransitLoop::kindName(t->transit.aboard()->kind)) : "no") + " prompt='" + t->prompt() + "'"; if (near_) s += " station='" + near_->name + "'"; if (from) s += " card=" + std::to_string(choices().size()); if (going) s += " going='" + going->name + "'"; return s; }
void transitSay() {
  auto* t = loop(); if (!t) return; const auto& q = t->stats; std::string by; for (auto& k : q.aboardS) by += (by.empty() ? "" : ",") + k.first + ":" + std::to_string((int)k.second); const double longest = std::max(q.longestS, t->aboardFor);
  std::printf("RIDE-TRANSIT boards=%ld alights=%ld put_off=%ld lifts=%ld trips=%ld aboard_s={%s} longest_s=%.0f aboard_now=%d for_s=%.0f\n", q.boards, q.alights, q.abandoned, q.lifts, trips, by.c_str(), longest, (int)t->aboard(), t->aboardFor); 
  if (std::getenv("GP_DEBUG") && t->trains) for (auto& i : t->trains->trainInfo()) { double la = 0, lo = 0; ride->to_ll(i.x, i.z, la, lo); std::printf("RIDE-TRAIN id=%d kind=%d at %.5f %.5f y=%.1f v=%.1f\n", i.id, i.kind, la, lo, i.y, i.v); }
  std::fflush(stdout);
}
bool transitStuck() { auto* t = loop(); return t && std::max(t->stats.longestS, t->aboardFor) > geo::game::AUTO_OFF_MAX_S + 5; }   // held aboard past every limit: a smoke run fails
}  // namespace app
