// app/facts.cpp — ui/landmark-card.ts: a few lines about the landmark the rider is nearest, where the region has notes (public/landmarks/<region>-info.json): its name, what and when, how far and which way.
// I shows or hides it (setting `facts`, on); it changes only when the nearest landmark does.
#include "app.hpp"
#include "settings.hpp"
#include "ui/options.hpp"
#include "ui/stage.hpp"
#include "ui/ui.hpp"
#include "tune.hpp"
#include "ride_port.h"
#include "city_data.hpp"
#include "datafs.hpp"
#include <cmath>
#include <map>
namespace app {
using namespace godot;
TUNE(double, FACT_S, 15);   // how long a landmark's card stays; then it is not shown again until another was the nearest
struct Fact { std::string kind, year, text; };
static double shownS = 0;
float factsDraw(RidePort* ride, const RidePort::Hud& h, double dt, float x, float foot, float room, bool may) {
  constexpr double NEAR_M = 300, EVERY_S = 0.4, HERE_M = 40, FADE = 4; static std::map<std::string, Fact> notes; static std::string of, name, where; static double left = 0, seen = 0; static bool any = false;
  if (h.region != of) {
    of = h.region; notes.clear(); name.clear(); seen = 0; const std::string f = ride->dataRoot() + "/public/landmarks/" + of + "-info.json"; geo::datafs::Info i;
    if (geo::datafs::stat(f, i)) try { for (const auto& kv : geo::Json::parse(geo::cityReadFile(f)).o) notes[kv.first] = {kv.second["kind"].s, kv.second["year"].s, kv.second["text"].s}; } catch (const std::exception&) {}
  }
  if (notes.empty() || settings::get("facts", 1.0) <= 0) return 0;
  if ((left -= dt) <= 0) {
    left = EVERY_S; double best = INFINITY, bx = 0, bz = 0, bd = 0; std::string got;
    for (const auto& p : ride->landmarkPlaces()) {
      const double dx = p.x - h.x, dz = p.z - h.z, d = std::hypot(dx, dz); if (d > NEAR_M) continue; auto it = notes.find(p.name); if (it == notes.end()) { const size_t k = p.name.find(" \u2014 "); if (k != std::string::npos) it = notes.find(p.name.substr(0, k)); } if (it == notes.end()) continue;
      const double ahead = (dx * std::sin(h.heading) + dz * std::cos(h.heading)) / std::max(d, 1.0), score = d * (ahead < -0.3 ? 1.5 : 1); if (score < best) { best = score; got = it->first; bx = dx; bz = dz; bd = d; }   // (what comes up is what one wants to know about)
    }
    any = !got.empty(); if (any) {
      if (got != name) { name = got; seen = 0; shownS = 0; } const double b = std::atan2(bx, bz) - h.heading, rel = std::atan2(std::sin(b), std::cos(b)); const char* side = std::fabs(rel) < 0.4 ? " ahead" : std::fabs(rel) > 2.6 ? " behind" : rel > 0 ? " on your right" : " on your left"; const bool im = options::imperial(ride->profile());
      where = bd < HERE_M ? "here" : std::to_string((int)std::lround(bd * (im ? 3.28084 : 1) / 10) * 10) + (im ? " ft" : " m") + side;
    }
  }
  const int fit = std::min(3, (int)((room / ui::u() - 62) / 17)); const bool up = any && may && fit > 0 && shownS < FACT_S && stage::ask(stage::FACT); if (up) shownS += dt;
  seen = std::max(0.0, std::min(1.0, seen + (up ? dt : -dt) * FADE)); if (seen <= 0 || name.empty()) return 0;
  const Fact& f = notes[name]; const float U = ui::u(), w = std::min(300 * U, ui::screen().w * 0.44f), p = 14 * U, k = (float)seen; const auto lines = ui::wrap(f.text, 13 * U, false, w - 2 * p, std::max(1, fit)); const float H = 62 * U + lines.size() * 17 * U, y = foot - H + (1 - k) * 8 * U;
  ui::box({x, y, w, H}, 16 * U, ui::panel().with(k)); ui::text(x + p, y + 20 * U, name, 17 * U, true, ui::INK.with(k), -1, w - 2 * p); ui::text(x + p, y + 39 * U, f.kind + (f.year.empty() ? "" : " \u00b7 " + f.year), 12 * U, true, ui::MUTED.with(k), -1, w * 0.5f); ui::text(x + w - p, y + 39 * U, where, 12 * U, true, ui::AMBER.with(k), 1);
  float ty = y + 60 * U; for (const auto& l : lines) { ui::text(x + p, ty, l, 13 * U, false, ui::INK.with(0.92f * k), -1, w - 2 * p); ty += 17 * U; } return H;
}
}
