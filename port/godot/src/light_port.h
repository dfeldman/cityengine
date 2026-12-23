// light_port.h — the traced light of the hour (engine/trace.hpp eng::Light) from the ride's time of day and weather. Linear units, "over a white wall".
// (The old day looks, geo/daylight.hpp, still colour the few shaders not converted; the sun's place comes from there.)
#pragma once
#include <algorithm>
#include <cmath>
#include "daylight.hpp"
#include "engine/trace.hpp"
namespace lk {
struct HourLight { float sun[3], zenith[3], horizon[3], cover, exposure, fog; };
//                                   sun (a wall facing it)      overhead                 low in the sky           cloud  exposure fog a metre
constexpr HourLight HOUR_DAY   = {{2.75f, 2.50f, 2.14f}, {0.33f, 0.50f, 0.86f}, {0.92f, 1.0f, 1.12f}, 0.34f, 0.44f, 0.00042f};
constexpr HourLight HOUR_DAWN  = {{1.75f, 0.98f, 0.52f}, {0.16f, 0.24f, 0.46f}, {0.86f, 0.62f, 0.50f}, 0.38f, 0.62f, 0.00075f};
constexpr HourLight HOUR_DUSK  = {{1.35f, 0.58f, 0.22f}, {0.085f, 0.13f, 0.30f}, {0.62f, 0.34f, 0.22f}, 0.46f, 0.95f, 0.00060f};
constexpr HourLight HOUR_NIGHT = {{0.016f, 0.021f, 0.034f}, {0.0035f, 0.0058f, 0.0135f}, {0.020f, 0.0165f, 0.0175f}, 0.30f, 1.9f, 0.00055f};
constexpr float OVERCAST_SKY = 0.62f, OVERCAST_SUN = 0.0f, RAIN_SKY = 0.44f, RAIN_FOG = 2.6f, OVERCAST_FOG = 1.5f, SUN_LEAST = 0.09f;   // SUN_LEAST: how low the sun may stand, as the sine of its height
inline void setLight(const geo::daylight::State& s, const char* hour, double fogMul) {
  const std::string h = hour && *hour ? hour : "day"; const HourLight& L = h == "night" ? HOUR_NIGHT : h == "dusk" ? HOUR_DUSK : h == "dawn" ? HOUR_DAWN : HOUR_DAY; eng::Light& e = eng::light();
  e.toSun[0] = -(float)s.d.sun.x; e.toSun[1] = std::max(-(float)s.d.sun.y, SUN_LEAST); e.toSun[2] = -(float)s.d.sun.z; const float o = (float)std::clamp(s.OVERCAST, 0.0, 1.0), w = (float)std::clamp(s.WETNESS, 0.0, 1.0), grey = (L.zenith[0] + L.zenith[1] + L.zenith[2] + L.horizon[0] + L.horizon[1] + L.horizon[2]) / 6 * (w > 0.3f ? RAIN_SKY : OVERCAST_SKY) * 1.6f;
  for (int c = 0; c < 3; c++) { const float t[3] = {0.95f, 1.0f, 1.07f}; e.sun[c] = L.sun[c] * (1 + (OVERCAST_SUN - 1) * o); e.zenith[c] = L.zenith[c] + (grey * 1.15f * t[c] - L.zenith[c]) * o; e.horizon[c] = L.horizon[c] + (grey * t[c] - L.horizon[c]) * o; }
  e.night = (float)s.NIGHT; e.cover = L.cover + (1 - L.cover) * o; e.wet = w; e.exposure = L.exposure * (1 + 0.55f * o); e.fog = L.fog * (float)fogMul * (w > 0.3f ? RAIN_FOG : 1 + (OVERCAST_FOG - 1) * o);
}
}  // namespace lk
