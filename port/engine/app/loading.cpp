// app/loading.cpp — the loading screen: the first start, and after a jump until the streets round the rider are there. It always lets go (LONGEST_S): the game must run with nobody at it.
#include <algorithm>
#include <cmath>
#include <map>
#include "app.hpp"
#include "render.hpp"
#include "ride_port.h"
#include "text.hpp"
#include "ui/ui.hpp"
using namespace godot;
namespace app {
bool rush = false, resting = false;   // ENGINE_LIVE (src/window.inl script(), main.cpp): a script waits for tiles; a game with no steps to do
constexpr double LONGEST_S = 60, MADE_MOST_S = 300, FADE_S = 0.45, TIP_S = 5, JUMP_AFTER_S = 0.15, JUMP_M = 100; constexpr int BAR_W = 420, BAR_H = 6;   // JUMP_AFTER_S: a jump to streets already there shows nothing
#ifdef __EMSCRIPTEN__
constexpr double SHADERS_MOST_S = 2.5;   // (a first visit: the last few come while riding)
#else
constexpr double SHADERS_MOST_S = 8;
#endif
constexpr uint8_t BACK_TOP[3] = {22, 32, 46}, BACK_LOW[3] = {52, 74, 96}, BAR[3] = {255, 190, 70}, INK[3] = {240, 244, 248}, DIM[3] = {168, 182, 198};
static const char* const TIPS[] = {"Left and right turn at the next junction", "Up and down change your power", "M opens the map: click a street to go there", "H looks through the rider's eyes", "Space stops the ride and lets you look round",
                                   "Y takes an order, X turns it down", "Paste a latitude and longitude to go there", "J shows where you can ride"};
static struct { bool up = true; double shown = 0, waited = 0, fade = 0, bar = 0; bool first = true, jumped = false; double had = 0, made = 0, late = 0, x = 0, z = 0; bool at = false; std::string city; } L;
struct Line { Ref<ImageTexture> tex; int w = 0, h = 0; };
static const Line& line(const std::string& t, float px, bool bold) {
  static std::map<std::string, Line> c; if (c.size() > 24) c.clear(); Line& l = c[std::to_string((int)px) + (bold ? "b" : "r") + t]; if (l.tex.is_valid()) return l;
  const eng::TextBitmap b = eng::textBitmap(t, px, bold); PackedByteArray a; a.resize((int64_t)b.w * b.h * 4); for (size_t i = 0; i < b.a.size(); i++) { a.ptrw()[i * 4] = a.ptrw()[i * 4 + 1] = a.ptrw()[i * 4 + 2] = 255; a.ptrw()[i * 4 + 3] = b.a[i]; }
  l.w = b.w; l.h = b.h; l.tex = ImageTexture::create_from_image(Image::create_from_data(b.w, b.h, false, Image::FORMAT_RGBA8, a)); return l;
}
static void box(float x, float y, float w, float h, const uint8_t top[3], const uint8_t low[3], float a, Texture2D* tex = nullptr) {
  auto v = [&](float X, float Y, const uint8_t* c, float u, float t) { eng::Vert2D q; q.x = X; q.y = Y; for (int k = 0; k < 3; k++) q.rgba[k] = c[k]; q.rgba[3] = (uint8_t)std::lround(255 * a); q.u = u; q.v = t; return q; };
  const eng::Vert2D p = v(x, y, top, 0, 0), q = v(x + w, y, top, 1, 0), r = v(x + w, y + h, low, 1, 1), s = v(x, y + h, low, 0, 1); eng::draw2D({p, q, r, p, r, s}, tex);
}
bool loadingUp() { return L.up; }
void loadingStep(RidePort* r, double dt) {
  dt = std::min(dt, 0.25); const double at = r->loading(); L.city = r->get_city().s; const auto p = r->place();
  if (p.ok) { if (L.at && std::hypot(p.x - L.x, p.z - L.z) > JUMP_M) { L.jumped = true; L.waited = 0; } L.x = p.x; L.z = p.z; L.at = true; }   // (riding on into streets that are late is not a jump)
  if (L.up && at >= 1 && (eng::shadersLate() || eng::upLate > 0)) L.late += dt; else L.late = 0;
  const bool wait = (at < 1 && L.waited < LONGEST_S) || (L.late > 0 && L.late < SHADERS_MOST_S);
  if (!r->is_ready() && L.made < MADE_MOST_S) { L.made += dt; L.waited = 0; }   // (nothing to ride on yet: without the city there is only sea. A slow browser needs minutes)
  if (at >= 1) { L.waited = 0; L.had = 0; } else { if (at > L.had + 1e-3 && r->is_ready()) L.waited = 0; L.had = at; L.waited += dt; }   // LONGEST_S is without a new tile
  if (at >= 1) L.jumped = false; if (!L.up && L.jumped && wait && L.waited > JUMP_AFTER_S && !mapOn()) { L.up = true; L.jumped = false; L.shown = L.bar = 0; L.fade = 0; }
  if (L.up) { L.shown += dt; L.bar = std::max(L.bar, L.bar + (at - L.bar) * std::min(1.0, dt * 8)); if (!wait) { L.fade += dt; if (L.fade > FADE_S) L.up = L.first = false; } }
  r->loadingScreen = (L.up && !L.fade) || rush; eng::upFast = r->loadingScreen; if (L.up) loadingDraw(); if ((!L.up || L.fade) && !eng::streetUp) { eng::streetUp = true; std::fprintf(stderr, "RIDE-SEEN after %.1f s: the street is on the screen\n", eng::wallS()); }
  { constexpr double STAND_S = 0.7, LONG_S = 2.5, SLOW = 0.3; static double stood = 0; const auto h = r->hud(); stood = h.ok && h.speed < SLOW ? stood + dt : 0; eng::quiet = L.up || padMenus() || stood > LONG_S ? 2 : stood > STAND_S ? 1 : 0; }
}
void loadingDraw() {
  const Args& A = args(); const float W = (float)A.w, H = (float)A.h, d = std::max(1.f, std::min(W, H) / 640.f), a = (float)std::clamp(1 - L.fade / FADE_S, 0.0, 1.0); hudOff(); box(0, 0, W, H, BACK_TOP, BACK_LOW, a);
  auto put = [&](const std::string& t, float px, bool bold, float y, const uint8_t* c) { const float room = W * 0.9f, w0 = eng::textWidth(t, px, bold); if (w0 > room) px *= room / w0; const Line& l = line(t, std::floor(px), bold); box((W - l.w) / 2, y - l.h / 2.f, (float)l.w, (float)l.h, c, c, a, l.tex.ptr()); };
  const bool paris = L.city.find("paris") != std::string::npos || L.city.find("mini") != std::string::npos, sf = L.city.find("francisco") != std::string::npos || L.city.rfind("sf", 0) == 0;
  put(sf ? "San Francisco" : paris ? "Paris" : "City Ride", 54 * d, true, H * 0.4f, INK); put(L.first ? (L.bar < 0.4 ? "Reading the city" : "Putting up the streets") : "On the way there", 20 * d, false, H * 0.4f + 58 * d, DIM);
  const float bw = std::min(BAR_W * d, W * 0.8f), bh = BAR_H * d, x = (W - bw) / 2, y = H * 0.4f + 96 * d; const uint8_t rail[3] = {90, 108, 128}; box(x, y, bw, bh, rail, rail, a * 0.6f); box(x, y, bw * (float)L.bar, bh, BAR, BAR, a);
  static const char* const TOUCH[] = {"Tap the left or right side to turn at the next junction", "The + and \u2212 buttons change your power", "The map button: tap a street to go there", "Tap the middle to stop and look round"};
  put(ui::handheld() ? TOUCH[(size_t)(L.shown / TIP_S + (L.first ? 0 : 3)) % (sizeof TOUCH / sizeof *TOUCH)] : TIPS[(size_t)(L.shown / TIP_S + (L.first ? 0 : 3)) % (sizeof TIPS / sizeof *TIPS)], 16 * d, false, H * 0.86f, DIM);
}
}  // namespace app
