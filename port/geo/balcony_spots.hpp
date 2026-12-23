// balcony_spots.hpp — where a tile's balconies are (2026-12-23): buildings.hpp notes the low ones as it builds them, green_places.hpp hangs flower boxes on some. Same worker, same tile, one after the other.
#pragma once
#include <vector>
namespace geo { namespace greens {
struct Balcony { double x0, y, z0, x1, z1, nx, nz, depth; };   // its rail's foot from end to end, the world's own place; n: outward
inline std::vector<Balcony>& balconies() { static thread_local std::vector<Balcony> v; return v; }
inline void balcony(const Balcony& b) { auto& v = balconies(); if (v.size() < 6000) v.push_back(b); }
} }
