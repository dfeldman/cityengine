// landmarks/finish.hpp — what the famous buildings are made of, where the builder gave only a colour and the colour alone does not say (shaders/landmark-surface.gdshaderinc
// reads a face's surface id first, then its colour). Each row: a colour the builder uses and the surface it is; lighter and darker mixes of the same colour count too.
// Applied after the build (godot/src/landmarks_port.cpp), so the builders stay as their TS originals. GP_NOFINISH=1 leaves it out.
#pragma once
#include <cmath>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <vector>
#include "../tune.hpp"
#include "kit.hpp"

namespace geo {

struct FinishRow { Rgb colour; const char* surface; double tint = 1; };   // tint: the colour itself lighter or darker, where the painted one was wrong; surface "": as the colour says
TUNE(double, FINISH_NEAR, 0.022); TUNE(double, FINISH_LO, 0.62); TUNE(double, FINISH_HI, 1.45); TUNE(double, FINISH_IRON, 1.02);   // how near a colour must be, and how much darker or lighter it may be mixed

inline const std::unordered_map<std::string, std::vector<FinishRow>>& finishTable() {
  static const std::unordered_map<std::string, std::vector<FinishRow>> T = {
    // Paris
    {"louvrePalace", {{hex("#2b323b"), "tile", 1.25}, {hex("#696e72"), "metal"}, {hex("#86aaa2"), "glass"}, {{0.74, 0.73, 0.69}, "clapboard"}}},
    {"louvrePyramid", {{{0.4, 0.48, 0.54}, "glass"}, {{0.28, 0.3, 0.32}, "metal"}, {{0.3, 0.31, 0.32}, "granite"}}},
    {"notreDameFull", {{hex("#7a838a"), "metal"}}},
    {"hotelDeVille", {{hex("#4e555d"), "tile"}}},
    {"palaisGarnier", {{hex("#7c8588"), "metal"}, {hex("#7fa78f"), "copper"}, {hex("#a5c2ad"), "copper"}, {hex("#5f8d7f"), "copper"}}},
    {"grandPalais", {{{0.3, 0.37, 0.39}, "glass"}, {{0.24, 0.39, 0.32}, "metal"}, {{0.27, 0.43, 0.36}, "copper"}}},
    {"sacreCoeurFull", {{{0.83, 0.82, 0.785}, "", 0.88}, {{0.85, 0.84, 0.81}, "", 0.9}, {{0.32, 0.43, 0.37}, "copper"}}},
    {"invalidesDome", {{hex("#333d3e"), "metal", 1.35}, {hex("#4e5659"), "tile"}}},
    {"pantheonFull", {{{0.56, 0.6, 0.61}, "metal"}}},
    {"pompidou", {{{0.46, 0.55, 0.62}, "glass", 0.62}, {{0.93, 0.93, 0.92}, "metal"}, {{0.78, 0.79, 0.8}, "metal"}, {{0.72, 0.8, 0.84}, "glass"}, {{0.78, 0.14, 0.1}, "metal"}}},
    {"eiffelTowerFull", {{{0.34, 0.27, 0.205}, "metal"}, {{0.27, 0.215, 0.165}, "metal"}}},
    // San Francisco
    {"cityHall", {{{0.82, 0.81, 0.78}, "", 0.86}, {{0.88, 0.87, 0.84}, "", 0.84}, {{0.5, 0.55, 0.62}, "metal", 0.8}, {{0.38, 0.42, 0.48}, "metal", 0.85}}},
    {"transamericaPyramid", {{{0.9, 0.89, 0.86}, "concrete"}, {{0.72, 0.71, 0.69}, "concrete"}, {{0.22, 0.25, 0.3}, "glass"}}},
    {"salesforceTower", {{{0.5, 0.62, 0.74}, "glass"}, {{0.62, 0.72, 0.8}, "glass"}, {{0.62, 0.68, 0.76}, "glass"}, {{0.86, 0.88, 0.9}, "metal"}, {{0.74, 0.8, 0.86}, "metal", 0.95}}},
    {"coitTower", {{{0.6, 0.6, 0.58}, "concrete"}, {{0.56, 0.53, 0.49}, "concrete"}}},
    {"palaceOfFineArts_3301_lyon", {{{0.80, 0.73, 0.60}, "stucco"}, {{0.74, 0.60, 0.52}, "stucco"}}},
    {"goldenGateBridgeNear", {{{0.78, 0.25, 0.14}, "metal"}, {{0.8, 0.78, 0.72}, "concrete"}, {{0.6, 0.6, 0.58}, "concrete"}, {{0.66, 0.64, 0.6}, "concrete"}, {{0.58, 0.56, 0.52}, "concrete"}}},
    {"goldenGateBridge", {{{0.78, 0.25, 0.14}, "metal"}, {{0.6, 0.6, 0.58}, "concrete"}}},
    {"bayBridgeNear", {{{0.7, 0.72, 0.74}, "metal"}, {{0.86, 0.86, 0.82}, "metal"}, {{0.74, 0.72, 0.68}, "concrete"}, {{0.46, 0.36, 0.28}, "metal"}}},
    {"bayBridge", {{{0.7, 0.72, 0.74}, "metal"}, {{0.74, 0.72, 0.68}, "concrete"}}},
    {"paintedLady", {{{0.93, 0.92, 0.88}, "stucco"}, {{0.3, 0.3, 0.31}, "tile"}}},   // (all seven)
  };
  return T;
}

inline void finishLandmark(const std::string& proc, MeshBuilder& mb) {
  static const bool off = std::getenv("GP_NOFINISH") != nullptr; if (off) return;
  const auto it = finishTable().find(proc.rfind("paintedLady", 0) == 0 ? "paintedLady" : proc); if (it == finishTable().end()) return;
  for (size_t i = 0; i + 3 < mb.colors.size(); i += 4) {
    if (mb.colors[i + 3] != 0) continue;   // tagged by the builder, or a light
    const double r = mb.colors[i], g = mb.colors[i + 1], b = mb.colors[i + 2]; const FinishRow* best = nullptr; double near = FINISH_NEAR;
    for (const FinishRow& f : it->second) {
      const double k = (r + g + b) / (f.colour[0] + f.colour[1] + f.colour[2]); if (k < FINISH_LO || k > FINISH_HI) continue;
      const double d = std::max({std::fabs(r - k * f.colour[0]), std::fabs(g - k * f.colour[1]), std::fabs(b - k * f.colour[2])}) + 0.02 * std::fabs(k - 1); if (d < near) { near = d; best = &f; }
    }
    if (!best) continue;
    mb.colors[i + 3] = surfaceTag(best->surface); if (best->tint != 1) for (int k = 0; k < 3; k++) mb.colors[i + k] = std::min(1.0, mb.colors[i + k] * best->tint);
  }
}

/** a bridge has no windows: its cool dark faces are painted iron, not glass (the shader would take an upright one for a pane) */
inline void finishBridge(MeshBuilder& mb) {
  static const bool off = std::getenv("GP_NOFINISH") != nullptr; if (off) return;
  for (size_t i = 0; i + 3 < mb.colors.size(); i += 4) {
    const double r = mb.colors[i], g = mb.colors[i + 1], b = mb.colors[i + 2];
    if (mb.colors[i + 3] == 0 && b > r * FINISH_IRON && 0.3 * r + 0.59 * g + 0.11 * b < 0.62) mb.colors[i + 3] = surfaceTag("metal");
  }
}

}  // namespace geo
