// profile/read.hpp — reads one field of a JSON object into a typed variable. A field that is missing or of another type leaves the
// variable alone, so the default written in the struct holds. Every parse function of the profile is a list of these.
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "json.hpp"
#include "../projection.hpp"

namespace geo {
namespace profile {

inline void take(const Json& j, const char* k, double& out) { if (const Json* v = j.find(k); v && v->type == Json::Num) out = v->n; }
inline void take(const Json& j, const char* k, bool& out) { if (const Json* v = j.find(k); v && v->type == Json::Bool) out = v->b; }
inline void take(const Json& j, const char* k, std::string& out) { if (const Json* v = j.find(k); v && v->type == Json::Str) out = v->s; }

/** a list of words replaces the default list */
inline void take(const Json& j, const char* k, std::vector<std::string>& out) {
  const Json* v = j.find(k);
  if (!v || v->type != Json::Arr) return;
  out.clear();
  for (const Json& e : v->a) if (e.type == Json::Str) out.push_back(e.s);
}
inline void take(const Json& j, const char* k, std::set<std::string>& out) {
  std::vector<std::string> words;
  const Json* v = j.find(k);
  if (!v || v->type != Json::Arr) return;
  take(j, k, words);
  out = {words.begin(), words.end()};
}

/** a colour as three numbers from 0 to 1 */
inline void take(const Json& j, const char* k, std::array<double, 3>& out) {
  const Json* v = j.find(k);
  if (v && v->type == Json::Arr && v->a.size() == 3) out = {v->a[0].n, v->a[1].n, v->a[2].n};
}

/** a ring of [lat, lon] pairs */
inline void take(const Json& j, const char* k, std::vector<LatLon>& out) {
  const Json* v = j.find(k);
  if (!v || v->type != Json::Arr) return;
  out.clear();
  for (const Json& p : v->a) if (p.a.size() >= 2) out.push_back({p.a[0].n, p.a[1].n});
}

/** a circle round a place: {name, lat, lon, radius} */
struct Spot { std::string name; LatLon at; double radius = 0; };
inline void take(const Json& j, const char* k, std::vector<Spot>& out) {
  const Json* v = j.find(k);
  if (!v || v->type != Json::Arr) return;
  out.clear();
  for (const Json& e : v->a) {
    Spot s;
    take(e, "name", s.name); take(e, "lat", s.at.lat); take(e, "lon", s.at.lon); take(e, "radius", s.radius);
    out.push_back(std::move(s));
  }
}

/** a value that may be absent (last here: it calls the ones above) */
template <class T> void take(const Json& j, const char* k, std::optional<T>& out) {
  T got = out.value_or(T());
  const Json* v = j.find(k);
  if (!v || v->isNull()) return;
  take(j, k, got);
  out = got;
}

}  // namespace profile
}  // namespace geo
