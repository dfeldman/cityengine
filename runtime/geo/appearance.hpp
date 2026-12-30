// appearance.hpp — src/city/appearance.ts, the `Look` type only. lookFor / loadLooks / LOOKS_MODE are NOT ported: the recorder has no
// call of them (the game runs with `?looks` generic, LOOKS_ON false) and the data is the experimental haiku.json. facade.hpp's `Look` is
// planFacade's view of this (palette, dress); this is the whole record, named AppearanceLook to keep both in namespace geo.
#pragma once
#include <optional>
#include <string>
#include "json.hpp"

namespace geo {

// appearance.ts:18
struct AppearanceLook {
  std::optional<std::string> style;
  /** the storeys the photograph shows */
  std::optional<double> levels;
  /** the roof the photograph shows */
  std::optional<std::string> roof;
  /** the words on its main sign */
  std::optional<std::string> sign;
  /** dormers in its roof */
  std::optional<bool> dormers;
  std::optional<Json> palette;  // Partial<Palette> as a JSON object
  std::optional<Json> dress;    // Partial<Dress> as a JSON object
};

}  // namespace geo
