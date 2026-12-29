// words/room_names.hpp — what a shop sells, by its name or its tag on the map (languages/<lang>/room-names.json): [pattern, trade], the
// first that fits. The trades are those of the language's own shops; shop_interiors.hpp finds the like in the city's set of rooms.
#pragma once
#include <regex>
#include <string>
#include <vector>
#include "../profile/read.hpp"

namespace geo {
namespace words {

struct RoomName { std::wregex re; std::string trade; };
using RoomNames = std::vector<RoomName>;

/** the patterns hold ASCII and Latin-1 letters only */
inline std::wstring latinWide(const std::string& s) {
  std::wstring w;
  for (size_t i = 0; i < s.size(); i++) {
    const unsigned char c = (unsigned char)s[i];
    if ((c == 0xC2 || c == 0xC3) && i + 1 < s.size()) w.push_back((wchar_t)(((c & 3) << 6) | ((unsigned char)s[++i] & 63)));
    else w.push_back((wchar_t)c);
  }
  return w;
}

inline void parse(RoomNames& r, const Json& j) {
  for (const Json& row : j["names"].a)
    if (row.a.size() == 2) r.push_back({std::wregex(latinWide(row.a[0].s), std::regex::ECMAScript), row.a[1].s});
}

}  // namespace words
}  // namespace geo
