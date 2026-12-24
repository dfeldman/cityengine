// The light of a ride: the hour's look, the city's own light, the weather, the sky dome's per-ride uniforms and the fog density.
// Ports (names kept):
//   src/render/facade-material.ts  LOOKS 900-940, setTimeOfDay 954, flatten 995, setWeather 1002, DAYLIGHT 1016 (NIGHT, OVERCAST, WETNESS)
//   src/render/city-looks.ts       CITY_LOOKS 29, keyOf 55, applyCityLook 58
//   src/render/sky.ts              CLOUD_COVER_* 280, dome uniforms 203-213 (night, cover, shade)
//   src/render/photo.ts            PBR_FOG 47;   src/game.ts 500 (Settings fog off), 459-463 (OBSERVE_FOG, placeAir);   far-massing.ts 35 FAR_FOG
// Pure math, doubles, no Godot. The game's order: setTimeOfDay -> applyCityLook -> setWeather -> (fog setting).
#pragma once
#include "tune.hpp"
#include <cmath>
#include <cstring>
#include <string>
#include "js_atrig.hpp"
#include "js_trig.hpp"

namespace geo {
namespace daylight {

struct V3 { double x = 0, y = 0, z = 0; };  // Babylon Vector3 / Color3 (r,g,b = x,y,z)
inline double len(const V3& v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }

// facade-material.ts:884 SkyLook, + the `night` field LOOKS carries
struct SkyLook {
  V3 sun, sunColour, skyColour, groundColour, fogColour, zenith, horizon;
  double fogDensity = 0;
  double night = 0;
};
enum class TimeOfDay { dawn, day, dusk, night };
enum class Weather { clear, overcast, rain, downpour };   // rain: a drizzle

// facade-material.ts:902
inline const SkyLook& LOOK(TimeOfDay t) {
  static const SkyLook L[4] = {
    {{-0.80, -0.30, 0.52}, {1.32, 0.88, 0.62}, {0.40, 0.40, 0.52}, {0.20, 0.18, 0.19}, {0.82, 0.72, 0.68}, {0.34, 0.44, 0.74}, {0.95, 0.76, 0.62}, 0.0026, 0.25},   // dawn
    {{-0.42, -0.72, 0.55}, {1.16, 1.05, 0.87}, {0.42, 0.47, 0.58}, {0.22, 0.21, 0.19}, {0.72, 0.76, 0.82}, {0.40, 0.55, 0.82}, {0.80, 0.85, 0.92}, 0.0012, 0},     // day
    {{0.84, -0.22, -0.48}, {1.40, 0.74, 0.44}, {0.36, 0.34, 0.46}, {0.17, 0.15, 0.17}, {0.72, 0.58, 0.58}, {0.24, 0.30, 0.60}, {0.96, 0.62, 0.42}, 0.0030, 0.55},  // dusk
    {{-0.35, -0.80, 0.48}, {0.20, 0.23, 0.34}, {0.10, 0.12, 0.19}, {0.05, 0.05, 0.07}, {0.10, 0.11, 0.17}, {0.03, 0.04, 0.09}, {0.13, 0.14, 0.22}, 0.0042, 1},     // night: the moon
  };
  return L[(int)t];
}

// facade-material.ts:1016 DAYLIGHT (starts as the day look) and the module lets NIGHT / OVERCAST / WETNESS (951, 991, 988)
struct State {
  SkyLook d = LOOK(TimeOfDay::day);
  double NIGHT = 0, OVERCAST = 0, WETNESS = 0, POUR = 0;   // POUR: how hard it falls (0.12 a drizzle, 1 a downpour)
};

// facade-material.ts:954
inline void setTimeOfDay(State& s, TimeOfDay when) { const SkyLook& l = LOOK(when); s.d = l; s.NIGHT = l.night; }

// city-looks.ts:29 CITY_LOOKS (day only; fields left out keep the base look)
struct CityLook {
  bool hasEl = false, hasAz = false; double sunElevationDeg = 0, sunAzimuthDeg = 0;
  bool hasC[6] = {false, false, false, false, false, false};   // sunColour, skyColour, groundColour, fogColour, zenith, horizon
  V3 c[6];
  bool hasFog = false; double fogDensity = 0;
};
inline const CityLook* cityLook(const std::string& key) {
  static const CityLook sf = {true, false, 58, 0, {true, true, true, true, true, true},
    {{1.26, 1.15, 0.98}, {0.39, 0.46, 0.62}, {0.21, 0.20, 0.19}, {0.70, 0.77, 0.86}, {0.32, 0.50, 0.86}, {0.76, 0.84, 0.94}}, true, 0.0010};
  static const CityLook paris = {true, false, 44, 0, {true, true, true, true, true, true},
    {{1.14, 1.02, 0.84}, {0.50, 0.52, 0.58}, {0.23, 0.22, 0.20}, {0.78, 0.77, 0.78}, {0.46, 0.58, 0.80}, {0.86, 0.87, 0.90}}, true, 0.0015};
  return key == "sf" ? &sf : key == "paris" ? &paris : nullptr;
}
// city-looks.ts:55  /^(sf|san-francisco)/ and /^paris/ ; "" = none
inline std::string keyOf(const std::string& city) {
  if (city.compare(0, 2, "sf") == 0 || city.compare(0, 13, "san-francisco") == 0) return "sf";
  if (city.compare(0, 5, "paris") == 0) return "paris";
  return "";
}
// city-looks.ts:58
inline void applyCityLook(State& st, const std::string& city, TimeOfDay when) {
  const std::string key = keyOf(city);
  const CityLook* l = key.empty() ? nullptr : cityLook(key);
  if (!l || when != TimeOfDay::day) return;
  constexpr double PI = 3.141592653589793;
  if (l->hasEl || l->hasAz) {
    const V3 s = st.d.sun;
    const double az = l->hasAz ? (l->sunAzimuthDeg * PI) / 180 : jsAtan2(s.z, s.x);
    const double el = ((l->hasEl ? l->sunElevationDeg : (std::asin(-s.y / len(s)) * 180) / PI) * PI) / 180;
    st.d.sun = {jsCos(az) * jsCos(el), -jsSin(el), jsSin(az) * jsCos(el)};
  }
  V3* dst[6] = {&st.d.sunColour, &st.d.skyColour, &st.d.groundColour, &st.d.fogColour, &st.d.zenith, &st.d.horizon};
  for (int i = 0; i < 6; i++) if (l->hasC[i]) *dst[i] = l->c[i];
  if (l->hasFog) st.d.fogDensity = l->fogDensity;
}

// facade-material.ts:995 flatten: pull a colour towards its own luminance, then scale it
inline void flatten(V3& c, double desaturate, double gain) {
  const double l = c.x * 0.30 + c.y * 0.59 + c.z * 0.11;
  c.x = (c.x + (l - c.x) * desaturate) * gain;
  c.y = (c.y + (l - c.y) * desaturate) * gain;
  c.z = (c.z + (l - c.z) * desaturate) * gain;
}
// facade-material.ts:1002
inline void setWeather(State& st, Weather w) {
  st.WETNESS = w == Weather::rain || w == Weather::downpour ? 1 : 0; st.POUR = w == Weather::downpour ? 1 : w == Weather::rain ? 0.12 : 0;
  st.OVERCAST = w == Weather::clear ? 0 : 1;
  if (w == Weather::clear) return;
  SkyLook& d = st.d;
  flatten(d.sunColour, 0.88, 0.30);
  flatten(d.skyColour, 0.72, 1.38);
  flatten(d.groundColour, 0.65, 1.18);
  flatten(d.fogColour, 0.78, 0.94);
  flatten(d.zenith, 0.70, 0.86);
  flatten(d.horizon, 0.78, 0.90);
  d.fogDensity *= w == Weather::downpour ? 4.5 : w == Weather::rain ? 3.2 : 2.1;
}

// the whole game.ts:493-500 sequence. fog = settings().fog (game.ts:500: off clears the air)
inline State ride(const std::string& city, TimeOfDay when = TimeOfDay::day, Weather w = Weather::clear, bool fog = true, bool cityLook = true) {
  State s;
  setTimeOfDay(s, when);
  if (cityLook) applyCityLook(s, city, when);
  setWeather(s, w);
  if (!fog) s.d.fogDensity = 0;
  return s;
}

// ---- sky.ts: the dome's per-ride uniforms (constructor, 202-213) ----
TUNE(double, CLOUD_COVER_CLEAR, 0.45); TUNE(double, CLOUD_COVER_OVERCAST, 0.85); TUNE(double, CLOUD_COVER_NIGHT, 0.25);  // sky.ts:280-282
TUNE(double, SKY_RADIUS, 520);  // sky.ts:260
struct Dome { double night, cover, time; V3 zenith, horizon, sunDir, sunColour, shade; };
inline Dome dome(const State& s, double t = 0) {
  Dome o;
  o.night = s.d.fogDensity > 0.004 ? 1 : 0;                                                          // sky.ts:203
  o.cover = s.OVERCAST > 0 ? CLOUD_COVER_OVERCAST : s.NIGHT >= 1 ? CLOUD_COVER_NIGHT : CLOUD_COVER_CLEAR;  // sky.ts:211
  o.time = t;
  o.zenith = s.d.zenith; o.horizon = s.d.horizon; o.sunDir = s.d.sun; o.sunColour = s.d.sunColour;   // sky.ts:204-207
  const double k = s.OVERCAST > 0 ? 0.62 : 0.86;                                                      // sky.ts:213 horizon.scale
  o.shade = {s.d.horizon.x * k, s.d.horizon.y * k, s.d.horizon.z * k};
  return o;
}

// photo.ts:47 PBR_FOG: Babylon's own fog on the PBR trees is a quarter of the shaders' (game.ts:613)
TUNE(double, PBR_FOG, 0.25);
inline double pbrFogDensity(const State& s) { return s.d.fogDensity * PBR_FOG; }
// game.ts:459,463 + far-massing.ts:35: the place's air overrides (observe table, the far city); <0 = none (the hour's own)
TUNE(double, OBSERVE_FOG, 0.00012); TUNE(double, FAR_FOG, 0.00022);
inline double placeAir(const State& s, bool observeAir, bool farShown, double parkDensity /* <0: not in a park */) {
  if (observeAir) return OBSERVE_FOG;
  if (farShown) return FAR_FOG;
  return parkDensity >= 0 ? parkDensity : s.d.fogDensity;
}

}  // namespace daylight
}  // namespace geo
