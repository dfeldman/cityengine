// palette.hpp — the colours a building style can be painted in (styles.json, and a region's own in its profile).
#pragma once
#include <optional>
#include <string>
#include <vector>
#include "json.hpp"

namespace geo {

// facade.ts:65
struct Palette {
  std::string wall, trim, roof, accent;
  std::optional<std::string> ground;  // the ground floor's own paint
  std::optional<double> weight;       // how often drawn against the others (default 1)
  std::optional<std::string> glass;   // the window glass's tint
};

inline Palette paletteFromJson(const Json& j) {
  Palette p;
  p.wall = j["wall"].s; p.trim = j["trim"].s; p.roof = j["roof"].s; p.accent = j["accent"].s;
  if (const Json& v = j["ground"]; v.type == Json::Str) p.ground = v.s;
  if (const Json& v = j["weight"]; v.type == Json::Num) p.weight = v.n;
  if (const Json& v = j["glass"]; v.type == Json::Str) p.glass = v.s;
  return p;
}
inline std::vector<Palette> palettesFromJson(const Json& j) {
  std::vector<Palette> v;
  for (const Json& x : j.a) v.push_back(paletteFromJson(x));
  return v;
}

}  // namespace geo
