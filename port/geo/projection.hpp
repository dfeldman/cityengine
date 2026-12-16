// Port of src/city/geo.ts Projection (+ lonScale/latScale). Local tangent plane, x east, z north.
#pragma once
#include <cmath>
#include "js_trig.hpp"

namespace geo {

struct LatLon { double lat = 0, lon = 0; };
struct Point { double x = 0, z = 0; };

// geo.ts:19
constexpr double GEO_R = 6378137;
constexpr double JS_PI = 3.141592653589793;  // Math.PI

// geo.ts:21 Metres per degree of longitude at this latitude — the only term that varies.
inline double lonScale(double lat) { return (JS_PI / 180) * GEO_R * jsCos((lat * JS_PI) / 180); }  // jsCos: V8's Math.cos (std::cos is 1 ulp off at the tuileries-mini and marais-mini origins)
// geo.ts:22
inline double latScale() { return (JS_PI / 180) * GEO_R; }

// geo.ts:24
class Projection {
 public:
  LatLon origin;
  // geo.ts:29
  explicit Projection(LatLon o) : origin(o), kx(lonScale(o.lat)), kz(latScale()) {}
  // geo.ts:35
  Point toLocal(LatLon p) const { return {(p.lon - origin.lon) * kx, (p.lat - origin.lat) * kz}; }
  // geo.ts:39
  LatLon toLatLon(Point p) const { return {origin.lat + p.z / kz, origin.lon + p.x / kx}; }

 private:
  double kx, kz;
};

}  // namespace geo
