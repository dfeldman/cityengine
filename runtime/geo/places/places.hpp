// places/places.hpp — the lists of single places a city has (golf courses, stairs, kiosks ...), each read when first asked for.
// Source: runtime/data/cities/<city>/places/<kind>.json, copied by `runtime/tools/postbake.py CITY` to public/cities/<city>/post/places/.
// A kind is one small header in this folder: a struct with KIND (the file's name) and a parse function found by its argument.
// The profile names the files the city has ("places"), so a missing one costs nothing; its list is then empty and the module off.
//   const auto& golf = profile.places<places::GolfCourses>();
#pragma once
#include <atomic>
#include <cstdio>
#include <exception>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include "../profile/read.hpp"
#include "datafs.hpp"
#include "stage_ms.hpp"

namespace geo {
namespace places {

using profile::take;

class Places {
 public:
  Places() = default;
  Places(std::string folder, std::set<std::string> kinds) : dir(std::move(folder)), present(std::move(kinds)) {}

  bool has(const std::string& kind) const { return present.count(kind) != 0; }

  /** the list of this kind; the reference holds as long as the profile does. Any thread may ask. */
  template <class T> const T& get() const {
    std::lock_guard<std::mutex> guard(lock);
    std::shared_ptr<const void>& slot = held[T::KIND];
    if (!slot) slot = load<T>();
    return *static_cast<const T*>(slot.get());
  }

 private:
  std::string dir;
  std::set<std::string> present;
  mutable std::mutex lock;
  mutable std::map<std::string, std::shared_ptr<const void>> held;

  template <class T> std::shared_ptr<const T> load() const {
    auto list = std::make_shared<T>();
    if (!has(T::KIND)) return list;
    const std::string path = dir + "/" + T::KIND + ".json";
    std::string text;
    if (!datafs::read(path, text)) { std::fprintf(stderr, "[places] no %s\n", path.c_str()); return list; }
    try { parse(*list, Json::parse(text)); }
    catch (const std::exception& e) {
      std::fprintf(stderr, "[places] %s does not parse: %s\n", path.c_str(), e.what());
      return std::make_shared<T>();
    }
    return list;
  }
};

/** calls each(entry) for every entry of the list named k */
template <class F> void forEach(const Json& j, const char* k, F each) {
  if (const Json* v = j.find(k); v && v->type == Json::Arr) for (const Json& e : v->a) each(e);
}
/** a place written as "at": [lat, lon] */
inline LatLon at(const Json& j, const char* k = "at") {
  const Json* v = j.find(k);
  return v && v->a.size() >= 2 ? LatLon{v->a[0].n, v->a[1].n} : LatLon{};
}

/** a line or an outline: "k": [[lat, lon], ...] */
inline std::vector<LatLon> ring(const Json& j, const char* k) {
  std::vector<LatLon> r;
  if (const Json* v = j.find(k)) for (const Json& p : v->a) if (p.a.size() >= 2) r.push_back({p.a[0].n, p.a[1].n});
  return r;
}

}  // namespace places
}  // namespace geo
