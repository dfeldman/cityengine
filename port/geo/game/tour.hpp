// tour.hpp — src/game/tour.ts and tour-same.ts: a guided tour under way (which stop is next, when its card comes up, when it is reached), the sights ridden past, a tour's difficulty and length.
// The tours themselves: tours_data.hpp (baked by port/tools/tours-bake.mjs).
#pragma once
#include <cctype>
#include <cmath>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace geo {
namespace game {
struct TourStop { double lat = 0, lon = 0; std::string name, text; };   // text empty: it only shapes the route
struct TourStats { bool ok = false; double km = 0, climb = 0, descent = 0, steepest = 0; };
struct Tour { std::string id, name, blurb; TourStats stats; std::vector<TourStop> stops; };
struct RideBySight { double lat = 0, lon = 0; std::string name, text, meta; };
struct CityTours { std::vector<Tour> tours; std::vector<RideBySight> sights, notes; };   // notes: the landmarks' own (ui/landmark-card.ts)
struct TourPt { double x = 0, z = 0; };
using ToLocal = std::function<TourPt(double lat, double lon)>;

inline const char* difficultyOf(const TourStats& s) {
  const double perKm = s.climb / std::max(0.1, s.km); const char* d = perKm < 10 ? "Easy" : perKm < 16 ? "Moderate" : perKm < 30 ? "Hard" : "Extreme"; return perKm < 10 && s.steepest >= 6 ? "Moderate" : d;
}
/** 18 km/h on the flat and 10 minutes for every 100 m climbed, over the mode's speedup */
inline double minutesOf(const TourStats& s, double speedup) { return (s.km / 18 * 60 + s.climb / 10) / std::max(1.0, speedup); }
/** ui/tour.ts: "~45 min", "~1 h 10 min" */
inline std::string tourDuration(double min) { const int m = (int)std::max(5.0, std::floor(min / 5 + 0.5) * 5); return m < 60 ? "~" + std::to_string(m) + " min" : "~" + std::to_string(m / 60) + " h" + (m % 60 ? " " + std::to_string(m % 60) + " min" : ""); }

// tour-same.ts
namespace tourwords {
/** the accents this data has, taken off (the TS: NFD, then the marks dropped); a letter that does not come apart (œ) splits the word, as there */
inline std::string plain(const std::string& s) {
  static const char* BASE = "aaaaaa\1ceeeeiiii\1nooooo\1\1uuuuy\1y";   // U+00E0..U+00FF; \1: no letter
  std::string o; for (size_t i = 0; i < s.size(); i++) {
    const unsigned char c = (unsigned char)s[i]; if (c < 0x80) { o += (char)std::tolower(c); continue; }
    if (c == 0xC3 && i + 1 < s.size()) { unsigned k = (unsigned char)s[++i] & 0x3F; if (k < 0x20 && k != 0x17 && k != 0x1F) k += 0x20; o += k >= 0x20 ? BASE[k - 0x20] : '\1'; continue; }
    if ((c == 0xCC && i + 1 < s.size()) || (c == 0xCD && i + 1 < s.size() && (unsigned char)s[i + 1] < 0xB0)) { i++; continue; }   // a mark of its own
    o += '\1'; while (i + 1 < s.size() && ((unsigned char)s[i + 1] & 0xC0) == 0x80) i++;
  } return o;
}
/** (the accented ones of the TS list never match there either: the words are compared with their accents off) */
inline std::vector<std::string> words(const std::string& n) {
  static const std::set<std::string> COMMON{"place", "palais", "saint", "sainte", "notre", "\u00e9glise", "mus\u00e9e", "jardin", "fontaine", "avenue", "square", "grand", "grande", "tower", "their"};
  std::vector<std::string> v; std::string w; for (char c : plain(n) + " ") { if (c >= 'a' && c <= 'z') { w += c; continue; } if (w.size() >= 5 && !COMMON.count(w)) v.push_back(w); w.clear(); } return v;
}
}  // namespace tourwords
struct Sight { std::string name, text, meta; double x = 0, z = 0; };
/** a stop's name and a landmark note's for one thing ("The Eiffel Tower", "Tour Eiffel"): near each other, sharing a name word */
inline bool sameThing(const Sight& a, const Sight& b, double within = 300) {
  if (!(std::hypot(a.x - b.x, a.z - b.z) < within)) return false; const auto p = tourwords::words(a.name), q = tourwords::words(b.name); for (auto& w : p) for (auto& u : q) if (w == u) return true; return false;
}

/** n: its number among the announced stops (0: unannounced); revisit: it is where an earlier stop was (a loop's end) */
struct StopAt { std::string name, text; double x = 0, z = 0; int i = 0, n = 0; bool revisit = false; };
struct GuideEvent { enum Kind { approach, arrive } kind; StopAt stop; std::optional<StopAt> next; int skipped = 0; };

/** One tour under way. The GPS's route to `target` is the game's; this is told how much of it is left and where the rider is, and says what happened. */
class TourGuide {
 public:
  static constexpr double ARRIVE = 30, APPROACH_ROUTE = 140, APPROACH_NEAR = 90, REVISIT = 150;
  Tour tour; std::vector<StopAt> stops; int next = 0;
  TourGuide(const Tour& t, const ToLocal& toLocal) : tour(t) {
    int n = 0; for (auto& s : t.stops) { const TourPt p = toLocal(s.lat, s.lon); StopAt a; a.name = s.name; a.text = s.text; a.x = p.x; a.z = p.z; a.i = (int)stops.size(); a.n = s.text.empty() ? 0 : ++n; for (auto& q : stops) a.revisit |= std::hypot(q.x - p.x, q.z - p.z) < REVISIT; stops.push_back(a); }
  }
  int count() const { int c = 0; for (auto& s : stops) c += s.n > 0; return c; }
  const StopAt* target() const { return next < (int)stops.size() ? &stops[(size_t)next] : nullptr; }
  bool done() const { return next >= (int)stops.size(); }
  const StopAt* upcoming(int from = -1) const { for (size_t i = (size_t)(from < 0 ? next : from); i < stops.size(); i++) if (stops[i].n) return &stops[i]; return nullptr; }   // the next announced one
  /** each frame: the rider, the route's length to the target (none between plans), the route's end on the streets */
  std::vector<GuideEvent> update(TourPt at, std::optional<double> routeLeft, std::optional<TourPt> onGraph) {
    std::vector<GuideEvent> out; const StopAt* t = target(); if (!t) return out;
    const TourPt end = onGraph.value_or(TourPt{t->x, t->z}); const double crow = std::hypot(end.x - at.x, end.z - at.z);
    if (t->n && announced != t->i && ((routeLeft && *routeLeft < APPROACH_ROUTE) || crow < APPROACH_NEAR)) { announced = t->i; out.push_back({GuideEvent::approach, *t, std::nullopt, 0}); }
    if ((routeLeft && *routeLeft < ARRIVE) || crow < ARRIVE * 0.7) { out.push_back(arrive(next)); return out; }   // (the route's end, not the stop: a monument in a park is reached at the nearest street)
    for (int j = next + 1; j < (int)stops.size(); j++) {   // a later stop reached first, but not a loop's end, which is where the rider started
      const StopAt& s = stops[(size_t)j]; if (s.revisit || !(std::hypot(s.x - at.x, s.z - at.z) < ARRIVE)) continue;
      if (s.n && announced != s.i) { announced = s.i; out.push_back({GuideEvent::approach, s, std::nullopt, 0}); } out.push_back(arrive(j)); break;
    }
    return out;
  }
  std::optional<GuideEvent> skip() { return done() ? std::nullopt : std::optional<GuideEvent>(arrive(next)); }
 private:
  int announced = -1;
  GuideEvent arrive(int j) { const int skipped = j - next; next = j + 1; const StopAt* t = target(); return {GuideEvent::arrive, stops[(size_t)j], t ? std::optional<StopAt>(*t) : std::nullopt, skipped}; }
};

/** The points of interest ridden past: the ride-by sights, every announced stop of every tour once by name, and the landmarks with a note. */
class Sights {
 public:
  static constexpr double NEAR = 130, NEAR_NOTE = 190, AWAY = 400, SAME = 160, AHEAD = 0.95;   // AHEAD: 54 degrees, about the picture's edge
  Sights(const CityTours& c, const ToLocal& toLocal) {
    std::set<std::string> had; auto add = [&](std::vector<Sight>& v, const std::string& n, const std::string& t, const std::string& m, double lat, double lon) { const TourPt p = toLocal(lat, lon); v.push_back({n, t, m, p.x, p.z}); };
    for (auto& s : c.sights) { had.insert(s.name); add(places, s.name, s.text, s.meta, s.lat, s.lon); }
    for (auto& t : c.tours) for (auto& s : t.stops) { if (s.text.empty() || s.name.empty() || had.count(s.name)) continue; if (s.name.rfind("Back at", 0) == 0 || s.name.rfind("The finish", 0) == 0 || s.name.rfind("Down to", 0) == 0) continue; had.insert(s.name); add(places, s.name, s.text, "", s.lat, s.lon); }
    for (auto& s : c.notes) { std::vector<Sight> one; add(one, s.name, s.text, s.meta, s.lat, s.lon); bool same = false; for (auto& q : places) same |= q.name == one[0].name || sameThing(q, one[0]); if (!same) notes.push_back(one[0]); }
  }
  void seen(const std::string& name) { if (!name.empty()) shown.insert(name); }
  /** the sight to show here, if any. skip: the points of the tour being ridden; canShow: while it says no a sight in range waits; once: never the same one twice */
  std::optional<Sight> update(TourPt at, const std::vector<TourPt>& skip = {}, const std::function<bool()>& canShow = [] { return true; }, bool once = false, double heading = NAN) {   // heading: only what lies ahead of it (radians, 0 = +z), the rest waits until it does
    std::optional<Sight> hit; auto look = [&](const Sight& p, double near) {
      const double d = std::hypot(p.x - at.x, p.z - at.z); if (d > AWAY) { if (!once) shown.erase(p.name); return; } if (!(d < near) || shown.count(p.name) || hit) return; if (d > 25 && std::fabs(std::remainder(std::atan2(p.x - at.x, p.z - at.z) - heading, 2 * M_PI)) > AHEAD) return;
      for (auto& q : skip) if (std::hypot(q.x - p.x, q.z - p.z) < SAME) { shown.insert(p.name); return; } if (canShow()) { shown.insert(p.name); hit = p; }
    };
    for (auto& p : places) look(p, NEAR); for (auto& p : notes) look(p, NEAR_NOTE); return hit;
  }
  std::vector<Sight> places, notes;
 private:
  std::set<std::string> shown;
};
}  // namespace game
}  // namespace geo
