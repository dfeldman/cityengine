// places/golf_courses.hpp — golf-courses.json: the outline of each golf course.
#pragma once
#include "places.hpp"

namespace geo::places {
struct GolfCourses {
  static constexpr const char* KIND = "golf-courses";
  struct Course { std::string name; std::vector<LatLon> ring; };
  std::vector<Course> courses;
};
inline void parse(GolfCourses& g, const Json& j) {
  forEach(j, "courses", [&](const Json& e) {
    GolfCourses::Course c;
    take(e, "name", c.name); take(e, "ring", c.ring);
    g.courses.push_back(std::move(c));
  });
}
}  // namespace geo::places
