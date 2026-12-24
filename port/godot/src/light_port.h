// light_port.h — the traced light of the hour (engine/trace.hpp eng::Light) from the ride's time of day and weather. Linear units, "over a white wall".
// (The old day looks, geo/daylight.hpp, still colour the few shaders not converted; the sun's place comes from there.)
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include "daylight.hpp"
#include "engine/trace.hpp"
namespace lk {
struct HourLight { float sun[3], zenith[3], horizon[3], cover, exposure, fog; };
//                                   sun (a wall facing it)      overhead                 low in the sky           cloud  exposure fog a metre
inline HourLight HOUR_DAY   = {{2.75f, 2.50f, 2.14f}, {0.33f, 0.50f, 0.86f}, {0.92f, 1.0f, 1.12f}, 0.34f, 0.44f, 0.00042f};
inline HourLight HOUR_DAWN  = {{1.75f, 0.98f, 0.52f}, {0.16f, 0.24f, 0.46f}, {0.86f, 0.62f, 0.50f}, 0.38f, 0.62f, 0.00075f};
inline HourLight HOUR_DUSK  = {{1.35f, 0.58f, 0.22f}, {0.085f, 0.13f, 0.30f}, {0.62f, 0.34f, 0.22f}, 0.46f, 0.95f, 0.00060f};
inline HourLight HOUR_NIGHT = {{0.016f, 0.021f, 0.034f}, {0.0085f, 0.0125f, 0.0265f}, {0.050f, 0.041f, 0.040f}, 0.30f, 2.1f, 0.00055f};
TUNE_AT(HOUR_DAY, sun[0]); TUNE_AT(HOUR_DAY, sun[1]); TUNE_AT(HOUR_DAY, sun[2]); TUNE_AT(HOUR_DAY, zenith[0]); TUNE_AT(HOUR_DAY, zenith[1]); TUNE_AT(HOUR_DAY, zenith[2]); TUNE_AT(HOUR_DAY, horizon[0]); TUNE_AT(HOUR_DAY, horizon[1]); TUNE_AT(HOUR_DAY, horizon[2]); TUNE_AT(HOUR_DAY, cover); TUNE_AT(HOUR_DAY, exposure); TUNE_AT(HOUR_DAY, fog);
TUNE_AT(HOUR_DAWN, sun[0]); TUNE_AT(HOUR_DAWN, sun[1]); TUNE_AT(HOUR_DAWN, sun[2]); TUNE_AT(HOUR_DAWN, zenith[0]); TUNE_AT(HOUR_DAWN, zenith[1]); TUNE_AT(HOUR_DAWN, zenith[2]); TUNE_AT(HOUR_DAWN, horizon[0]); TUNE_AT(HOUR_DAWN, horizon[1]); TUNE_AT(HOUR_DAWN, horizon[2]); TUNE_AT(HOUR_DAWN, cover); TUNE_AT(HOUR_DAWN, exposure); TUNE_AT(HOUR_DAWN, fog);
TUNE_AT(HOUR_DUSK, sun[0]); TUNE_AT(HOUR_DUSK, sun[1]); TUNE_AT(HOUR_DUSK, sun[2]); TUNE_AT(HOUR_DUSK, zenith[0]); TUNE_AT(HOUR_DUSK, zenith[1]); TUNE_AT(HOUR_DUSK, zenith[2]); TUNE_AT(HOUR_DUSK, horizon[0]); TUNE_AT(HOUR_DUSK, horizon[1]); TUNE_AT(HOUR_DUSK, horizon[2]); TUNE_AT(HOUR_DUSK, cover); TUNE_AT(HOUR_DUSK, exposure); TUNE_AT(HOUR_DUSK, fog);
TUNE_AT(HOUR_NIGHT, sun[0]); TUNE_AT(HOUR_NIGHT, sun[1]); TUNE_AT(HOUR_NIGHT, sun[2]); TUNE_AT(HOUR_NIGHT, zenith[0]); TUNE_AT(HOUR_NIGHT, zenith[1]); TUNE_AT(HOUR_NIGHT, zenith[2]); TUNE_AT(HOUR_NIGHT, horizon[0]); TUNE_AT(HOUR_NIGHT, horizon[1]); TUNE_AT(HOUR_NIGHT, horizon[2]); TUNE_AT(HOUR_NIGHT, cover); TUNE_AT(HOUR_NIGHT, exposure); TUNE_AT(HOUR_NIGHT, fog);
TUNE(float, OVERCAST_SKY, 0.62f); TUNE(float, OVERCAST_SUN, 0.0f); TUNE(float, RAIN_SKY, 0.50f); TUNE(float, POUR_SKY, 0.30f); TUNE(float, POUR_FOG, 7.0f); TUNE(float, RAIN_FOG, 2.6f); TUNE(float, OVERCAST_FOG, 1.5f); TUNE(float, SUN_LEAST, 0.09f);   // SUN_LEAST: how low the sun may stand, as the sine of its height
inline void setLight(const geo::daylight::State& s, const char* hour, double fogMul);
inline std::function<void()> relight = [] {};   // the same hour again, with the numbers as they are now
inline void setLight(const geo::daylight::State& s, const char* hour, double fogMul) {
  relight = [s, h = std::string(hour ? hour : ""), fogMul] { setLight(s, h.c_str(), fogMul); };
  const std::string h = hour && *hour ? hour : "day"; const HourLight& L = h == "night" ? HOUR_NIGHT : h == "dusk" ? HOUR_DUSK : h == "dawn" ? HOUR_DAWN : HOUR_DAY; eng::Light& e = eng::light();
  e.toSun[0] = -(float)s.d.sun.x; e.toSun[1] = std::max(-(float)s.d.sun.y, SUN_LEAST); e.toSun[2] = -(float)s.d.sun.z; const float o = (float)std::clamp(s.OVERCAST, 0.0, 1.0), w = (float)std::clamp(s.WETNESS, 0.0, 1.0), grey = (L.zenith[0] + L.zenith[1] + L.zenith[2] + L.horizon[0] + L.horizon[1] + L.horizon[2]) / 6 * (s.POUR > 0.5 ? POUR_SKY : w > 0.3f ? RAIN_SKY : OVERCAST_SKY) * 1.6f;
  for (int c = 0; c < 3; c++) { const float t[3] = {0.95f, 1.0f, 1.07f}; e.sun[c] = L.sun[c] * (1 + (OVERCAST_SUN - 1) * o); e.zenith[c] = L.zenith[c] + (grey * 1.15f * t[c] - L.zenith[c]) * o; e.horizon[c] = L.horizon[c] + (grey * t[c] - L.horizon[c]) * o; }
  e.night = (float)s.NIGHT; e.cover = L.cover + (1 - L.cover) * o; e.wet = w; e.pour = (float)s.POUR; e.exposure = L.exposure * (1 + 0.55f * o); e.fog = L.fog * (float)fogMul * (s.POUR > 0.5 ? POUR_FOG : w > 0.3f ? RAIN_FOG : 1 + (OVERCAST_FOG - 1) * o);
}
}  // namespace lk
