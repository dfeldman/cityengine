// places test: every list of single places (geo/places) is read from the city's post-bake files, none is empty, and all of them
// together take no time worth naming. A new kind gets one line in `all`.
//   port/tools/test.sh places_test   (from the repo's root)
#include <chrono>
#include <cstdio>
#include "places/bridges.hpp"
#include "places/courts.hpp"
#include "places/golf_courses.hpp"
#include "places/kiosks.hpp"
#include "places/metro_entrances.hpp"
#include "places/mural_quarters.hpp"
#include "places/rail_gaps.hpp"
#include "places/roundabouts.hpp"
#include "places/stairs.hpp"
#include "places/stations.hpp"
#include "places/tours.hpp"
#include "places/viewpoints.hpp"
#include "profile/profile.hpp"
using namespace geo;

static int bad = 0;
static double total = 0;

/** reads one kind, counts its entries, compares with whether the file is there */
template <class T, class Count> void one(const Profile& p, Count count) {
  const auto t0 = std::chrono::steady_clock::now();
  const size_t n = count(p.places<T>());
  const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  total += ms;
  const bool there = p.placeFiles->has(T::KIND);
  if (there != (n > 0)) { bad++; std::printf("FAIL %s %s: file %d, entries %zu\n", p.city.c_str(), T::KIND, there, n); }
  else if (there) std::printf("  %-14s %-18s %5zu entries %.2f ms\n", p.city.c_str(), T::KIND, n, ms);
}

static void all(const Profile& p) {
  one<places::Bridges>(p, [](auto& l) { return l.bridges.size(); });
  one<places::Courts>(p, [](auto& l) { return l.courts.size(); });
  one<places::GolfCourses>(p, [](auto& l) { return l.courses.size(); });
  one<places::Kiosks>(p, [](auto& l) { return l.spots.size(); });
  one<places::MetroEntrances>(p, [](auto& l) { return l.listed.size(); });
  one<places::MuralQuarters>(p, [](auto& l) { return l.quarters.size(); });
  one<places::RailGaps>(p, [](auto& l) { return l.gaps.size(); });
  one<places::Roundabouts>(p, [](auto& l) { return l.roundabouts.size(); });
  one<places::Stairs>(p, [](auto& l) { return l.streets.size(); });
  one<places::Stations>(p, [](auto& l) { return l.stations.size(); });
  one<places::Tours>(p, [](auto& l) { return l.tours.size() + l.sights.size() + l.notes.size(); });
  one<places::Viewpoints>(p, [](auto& l) { return l.points.size(); });
}

int main() {
  for (const char* city : {"san-francisco", "paris-centre", "sf-mini"}) {
    const ProfilePtr p = profile::load(".", city);
    total = 0;
    all(*p);
    std::printf("%s: %.1f ms\n", city, total);
  }
  if (!profile::none()->places<places::Stairs>().streets.empty()) { bad++; std::printf("FAIL a city without files has places\n"); }
  std::printf(bad ? "places: FAIL\n" : "places: ok\n");
  return bad != 0;
}
