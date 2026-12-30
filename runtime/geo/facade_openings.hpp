// facade_openings.hpp — written by tools/facade-openings.py: a painted cell's opening (shares of the cell, y from its top) and its depth in metres
#pragma once
namespace geo {
struct Opening { const char* element; double x0, x1, y0, y1, depth; };
inline constexpr Opening OPENINGS[] = {
  {"haussmann/window", 0.2417, 0.7625, 0.1167, 0.9333, 0.32},
  {"haussmann/shopfront", 0.0500, 0.9542, 0.2250, 0.8833, 0.18},
  {"haussmann/carriage", 0.1000, 0.9042, 0.0000, 0.9542, 0.34},
  {"brownstone/window", 0.2708, 0.7333, 0.1583, 0.8208, 0.22},
  {"classical/window", 0.2792, 0.7208, 0.1500, 0.8042, 0.30},
  {"classical/arcade", 0.2333, 0.7667, 0.1458, 0.9167, 0.35},
  {"brick/window", 0.2500, 0.7542, 0.2000, 0.7833, 0.22},
  {"brick/shopfront", 0.0500, 0.9542, 0.2250, 0.8917, 0.18},
  {"bauhaus/window", 0.0292, 0.9708, 0.3000, 0.7208, 0.14},
  {"brutalist/window", 0.2125, 0.7875, 0.2583, 0.7000, 0.34},
  {"marais/window", 0.3000, 0.7042, 0.1375, 0.8208, 0.24},
  {"marais/shopfront", 0.1458, 0.8958, 0.0667, 0.9042, 0.18},
  {"marais/carriage", 0.1000, 0.9042, 0.0000, 0.9542, 0.34},
  {"tenement/window", 0.2917, 0.7125, 0.1583, 0.8208, 0.22},
  {"tenement/shopfront", 0.0500, 0.9542, 0.2250, 0.8917, 0.18},
  {"chicago/window", 0.0667, 0.9333, 0.1375, 0.8375, 0.26},
  {"victorian/window", 0.2375, 0.7625, 0.1208, 0.9083, 0.16},
  {"opera/window", 0.1542, 0.8500, 0.0792, 0.9250, 0.32},
  {"stucco/window", 0.2583, 0.7458, 0.2167, 0.8375, 0.24},
  {"stucco/garage", 0.0667, 0.9375, 0.2083, 0.9375, 0.22},
  {"sfapartment/window", 0.2708, 0.7333, 0.1583, 0.8208, 0.20},
  {"chinatown/window", 0.2708, 0.7333, 0.1375, 0.8000, 0.20},
  {"chinatown/shopfront", 0.0500, 0.9542, 0.2250, 0.8833, 0.18},
  {"edwardian/window", 0.2708, 0.7333, 0.1583, 0.8208, 0.17},
  {"edwardian/garage", 0.0667, 0.9375, 0.2083, 0.9375, 0.22},
  {"towerblock/window", 0.2875, 0.7167, 0.2000, 0.7833, 0.18},
  {"presidio/window", 0.3208, 0.6833, 0.0833, 0.8750, 0.20},
  {"presidioBrick/window", 0.2792, 0.7208, 0.1042, 0.8500, 0.22},
  {"presidioStucco/window", 0.2917, 0.7125, 0.1667, 0.8042, 0.26},
  {"capecod/window", 0.2708, 0.7333, 0.1583, 0.8208, 0.12},
  {"wharf/window", 0.2583, 0.7417, 0.1500, 0.8042, 0.24},
  {"wharf/shopfront", 0.0375, 0.9625, 0.0500, 0.8917, 0.18},
};
}  // namespace geo
