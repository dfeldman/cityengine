// profile/locale.hpp — language, clock and measures.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct Locale {
  std::string language = "en";             // port/data/languages/<language>
  std::string timeZone;                    // "Europe/Paris"
  bool imperial = false;                   // miles and feet
};

inline void parse(Locale& l, const Json& j) {
  take(j, "language", l.language);
  take(j, "timeZone", l.timeZone);
  l.imperial = j["units"].type == Json::Str && j["units"].s == "imperial";
}

}  // namespace profile
}  // namespace geo
