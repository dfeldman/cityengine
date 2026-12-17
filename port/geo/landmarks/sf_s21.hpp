// sfS21 dispatcher: art.ts / park-sights.ts / sf-memorials.ts / sf-modern-pieces.ts / (ships, yerba-buena, first-harrison as they land).
// One has()/build() for the test and Godot; each file's builders live in their own header.
#pragma once
#include <string>
#include "sf_art_pieces.hpp"
#include "sf_park_sights.hpp"
#include "sf_memorials.hpp"
#include "sf_modern_pieces.hpp"
#include "sf_ships.hpp"
#include "sf_yerba_buena.hpp"
#include "sf_first_harrison.hpp"

namespace geo {
namespace sf_s21 {

inline bool has(const std::string& k) {
  return sf_art_pieces_ts::has(k) || sf_park_sights_ts::has(k) || sf_memorials_ts::has(k) || sf_modern_pieces_ts::has(k) ||
         sf_ships_ts::has(k) || sf_yerba_buena_ts::has(k) || sf_first_harrison_ts::has(k);
}
inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  return sf_art_pieces_ts::build(k, out, f) || sf_park_sights_ts::build(k, out, f) || sf_memorials_ts::build(k, out, f) || sf_modern_pieces_ts::build(k, out, f) ||
         sf_ships_ts::build(k, out, f) || sf_yerba_buena_ts::build(k, out, f) || sf_first_harrison_ts::build(k, out, f);
}

}  // namespace sf_s21
}  // namespace geo
