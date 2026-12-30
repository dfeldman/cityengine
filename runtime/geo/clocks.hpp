// clocks.hpp -- port of src/render/clocks.ts: the public clocks tell the time. clockTime (the hour and minute in a region's time zone), handAngles, and the hands'
// geometry (Clocks.raise: an hour and a minute hand quad per dial). The Babylon side (meshes parented to the model, rotated once a second) is the port's shader:
// godot/src/clocks_port.cpp + shaders/clock-hands-port.gdshaderinc rotate the baked quads about their pivots by handAngles.
// Time zones: Intl needs the tz database; the four the regions use (timeZone in runtime/data) are written out: the EU and US daylight-saving rules.
// Line-by-line, `// clocks.ts:<line>`.
#pragma once
#include <cmath>
#include <cstdint>
#include <ctime>
#include <string>
#include <vector>
#include "mesh_builder.hpp"

namespace geo {
namespace clocks {

struct Time { double h = 0, m = 0; };
struct Angles { double hour = 0, minute = 0; };

// days since 1970-01-01 of a civil date (Howard Hinnant's days_from_civil)
inline int64_t daysFromCivil(int64_t y, int m, int d) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const int64_t yoe = y - era * 400;
  const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
inline void civilFromDays(int64_t z, int64_t& y, int& m, int& d) {
  z += 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const int64_t doe = z - era * 146097;
  const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  y = yoe + era * 400;
  const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const int64_t mp = (5 * doy + 2) / 153;
  d = (int)(doy - (153 * mp + 2) / 5 + 1);
  m = (int)(mp < 10 ? mp + 3 : mp - 9);
  y += m <= 2;
}
inline int weekday(int64_t days) { return (int)(((days % 7) + 11) % 7); }  // 0 = Sunday (1970-01-01 was a Thursday)
inline int64_t nthSunday(int64_t y, int month, int n) {  // days of the n-th Sunday (n >= 1) of the month
  const int64_t first = daysFromCivil(y, month, 1);
  return first + (7 - weekday(first)) % 7 + (int64_t)(n - 1) * 7;
}
inline int64_t lastSunday(int64_t y, int month) {
  const int64_t last = daysFromCivil(y, month + 1, 1) - 1;
  return last - weekday(last);
}

/** the UTC offset (seconds) of `tz` at unix time `sec`, or false for a zone not known here */
inline bool offsetOf(const std::string& tz, int64_t sec, int64_t& off) {
  int64_t y; int m, d;
  civilFromDays((int64_t)std::floor((double)sec / 86400.0), y, m, d);
  if (tz == "Europe/Paris") {  // last Sunday of March 01:00 UTC to last Sunday of October 01:00 UTC
    const int64_t a = lastSunday(y, 3) * 86400 + 3600, b = lastSunday(y, 10) * 86400 + 3600;
    off = 3600 + (sec >= a && sec < b ? 3600 : 0);
    return true;
  }
  int64_t std_ = 0;
  if (tz == "America/Los_Angeles") std_ = -8 * 3600; else if (tz == "America/New_York") std_ = -5 * 3600; else if (tz == "America/Chicago") std_ = -6 * 3600; else return false;
  // second Sunday of March 02:00 local standard to first Sunday of November 02:00 local daylight
  const int64_t a = nthSunday(y, 3, 2) * 86400 + 2 * 3600 - std_, b = nthSunday(y, 11, 1) * 86400 + 2 * 3600 - (std_ + 3600);
  off = std_ + (sec >= a && sec < b ? 3600 : 0);
  return true;
}

// clocks.ts:19 clockTime(now, timeZone?): the time of day in a time zone, as hours (0-12, fractional) and minutes (0-60, fractional)
inline Time clockTime(int64_t nowMs, const std::string& timeZone = "") {
  const int64_t sec = (int64_t)std::floor((double)nowMs / 1000.0);
  int h, m, s;
  int64_t off = 0;
  if (!timeZone.empty() && offsetOf(timeZone, sec, off)) {
    int64_t t = sec + off;
    int64_t sod = ((t % 86400) + 86400) % 86400;
    h = (int)(sod / 3600); m = (int)(sod / 60 % 60); s = (int)(sod % 60);
  } else {  // an unknown zone: the device's own time
    const time_t tt = (time_t)sec; struct tm lt; localtime_r(&tt, &lt);
    h = lt.tm_hour; m = lt.tm_min; s = lt.tm_sec;
  }
  const double minutes = m + s / 60.0;
  return {(double)(h % 12) + minutes / 60, minutes};
}

// clocks.ts:34 handAngles: clockwise from twelve, in radians
inline Angles handAngles(const Time& t) { return {(t.h / 12) * M_PI * 2, (t.m / 60) * M_PI * 2}; }

// clocks.ts:44 Clocks.raise: per dial, an hour and a minute hand, each a quad pointing to twelve about the dial's centre, a hair proud of the dial. Vertices are
// absolute (the dial's own position added: the TS parents each hand to its model and sets position = (c.x, c.y, c.z)); `out.colors` carries (pivot x, y, z, minute 0|1)
// for the shader, which turns each vertex about the pivot and the normal (the dial's outward axis) by the hand's angle. `groundAt` adds the terrain (city.ts:6808).
template <class HeightAt>
inline void raise(const std::vector<ClockReq>& clocks, MeshBuilder& out, const HeightAt& groundAt) {
  for (const ClockReq& c0 : clocks) {
    ClockReq c = c0;
    c.y += groundAt(c.x, c.z);
    const std::array<double, 3> colour = c.hasHands ? c.hands : std::array<double, 3>{0.08, 0.08, 0.08};
    const double tx = -c.nz, tz = c.nx;
    for (int minute = 0; minute < 2; minute++) {
      const double len = (minute ? 0.86 : 0.56) * c.r, w = (minute ? 0.035 : 0.06) * c.r, d = minute ? 0.04 : 0.02;
      const auto P = [&](double u, double v) -> V3 { return {c.x + tx * u + c.nx * d, c.y + v, c.z + tz * u + c.nz * d}; };
      const size_t v0 = out.vertexCount();
      out.quad({{P(-w, -0.12 * c.r), P(w, -0.12 * c.r), P(w * 0.4, len), P(-w * 0.4, len)}}, {c.nx, 0, c.nz}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, colour, 0);
      for (size_t i = v0; i < out.vertexCount(); i++) { out.colors[i * 4] = c.x; out.colors[i * 4 + 1] = c.y; out.colors[i * 4 + 2] = c.z; out.colors[i * 4 + 3] = minute; }
    }
  }
}

}  // namespace clocks
}  // namespace geo
