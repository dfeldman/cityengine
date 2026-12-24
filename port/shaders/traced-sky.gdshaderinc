// traced-sky.gdshaderinc — the sky of the hour, linear, toward d (TS frame). b_tr: engine/src/trace.inl
// tr_skyMap() draws the whole of it, clouds marched through; it runs only for the sky's picture (engine/shaders/skymap.gdshader, a strip a frame), which mirrors, haze and bounced light read.
// tr_skyDome() is what the eye sees: the clear air worked out, the clouds taken from that picture as they are: soft.
// The clouds are a mist that is added up along the ray, not a surface that is looked for (that cut them out hard and showed the steps as slices). Each picture begins its steps elsewhere (sk_jit) and is laid over the last one (skymap.gdshader), so few steps make a smooth cloud.
#define sk_sun b_tr[0].xyz
#define sk_sunCol b_tr[1].rgb
#define sk_night b_tr[1].w
#define sk_cover fract(b_tr[84].w)
#define sk_kind floor(b_tr[84].w)   // the day's sky (GP_SKY; godot/src/sky_port.cpp): 0 small fair-weather clouds, 1 large broken ones, 2 high thin streaks, 3 a hazy day, 4 a bank of fog over the sea in the west
#define sk_time b_tr[85].w      // of the picture being drawn
#define sk_late b_tr[86].w      // seconds since the picture that is shown was begun
#define sk_now b_tr[23].w       // the clouds' clock
const vec3 SK_TOWN = vec3(1.25, 1.10, 1.0);   // the city's own light in the haze low over the roofs and trees at full night, times the horizon
const float SK_HOR = 0.875;        // the share of the picture's height that is above the horizon
const float SK_BLUE = 0.74;        // how much deeper the clear air is overhead than the light it gives (b_tr[84]): a clear sky is dark blue, its clouds make up the light
const float SK_BLUE_SAT = 1.65;    // ... and how much bluer
const float SK_PALE = 6.0;         // how quickly the paleness of the horizon is left behind
const float SK_LOW = 1.25;         // the clouds' base and thickness, km
#define SK_THICK (sk_kind == 1.0 ? 0.95 : 0.55)
#define SK_CELL (sk_kind == 1.0 ? 1.9 : 1.05)       // from one cloud to the next, about, km
const float SK_FEW = 0.74;         // the noise a cloud needs at no cover, and at half
const float SK_MANY = 0.54;
const float SK_WIND_X = 0.0085, SK_WIND_Z = 0.0032;   // drift, km a second
#define SK_FAR (sk_kind >= 3.0 ? 9.0 : 22.0)         // haze takes a cloud this far off, km
const float SK_TOP_SUN = 0.80, SK_TOP_SKY = 0.42, SK_BASE_SKY = 0.44;   // what lights a cloud: the sun on its tops, the sky on them, what is left under its base
const float SK_DIM = 2.6;          // how quickly the sun is lost inside
const float SK_DENSE = 15.0;       // how much of the light a km of full cloud takes: a thin part lets it through
const float SK_SOFT = 0.34;        // from the edge to full cloud, in thicknesses
const float SK_CIRRUS = 0.62;      // the high streaks at their thickest
const float SK_GLOW_LOW = 0.80, SK_GLOW_HIGH = 0.20;   // the town's light on the clouds at night: near the horizon, overhead
float sk_jit = 0.5;                // where in its first step the ray begins
const float SK_EYE = 0.84;         // what the eye gets of a fair day's sky, of what the streets get (a camera exposed for the street burns its clouds out)
const int SK_STEPS = 40;
const float SK_STRIDE = 0.028;      // the shortest step, km
const float SK_SWELL = 1.25;       // how high a cloud's middle stands, in thicknesses; how deep the creases between its heads go
const float SK_EAT = 0.62;
const float SK_SUN_FAR = 0.93, SK_SUN_NEAR = 0.985;   // cosines round the sun between which the clouds thin out to nothing: the street is in the sun, so none may stand before it
const float SK_SUN_RAGGED = 0.07;  // (else they end in a circle round it)
float sk_hash(vec2 p) { vec3 q = fract(vec3(p.x, p.y, p.x) * 0.1031); q += dot(q, vec3(q.y, q.z, q.x) + 33.33); return fract((q.x + q.y) * q.z); }
float sk_noise(vec2 p) { vec2 i = floor(p), f = fract(p); vec2 u = f * f * (3.0 - 2.0 * f); return mix(mix(sk_hash(i), sk_hash(i + vec2(1.0, 0.0)), u.x), mix(sk_hash(i + vec2(0.0, 1.0)), sk_hash(i + 1.0), u.x), u.y); }
float sk_fbm(vec2 p) { float v = 0.0, a = 0.5; for (int k = 0; k < 6; k++) { v += a * sk_noise(p); p = vec2(1.6 * p.x - 1.2 * p.y, 1.2 * p.x + 1.6 * p.y) + vec2(17.1, 9.2); a *= 0.5; } return v; }
float sk_noise3(vec3 p) { float z = floor(p.z), f = p.z - z; f = f * f * (3.0 - 2.0 * f); vec2 q = vec2(p.x, p.y) + z * vec2(37.0, 17.0); return mix(sk_noise(q), sk_noise(q + vec2(37.0, 17.0)), f); }
vec2 sk_uv(vec3 d) { float th = acos(clamp(d.y, -1.0, 1.0)) / 1.57079633; return vec2(atan(d.x, d.z) / 6.2831853, th < 1.0 ? th * SK_HOR : SK_HOR + (th - 1.0) * (1.0 - SK_HOR)); }
vec3 sk_dir(vec2 uv) { float th = 1.57079633 * (uv.y < SK_HOR ? uv.y / SK_HOR : 1.0 + (uv.y - SK_HOR) / (1.0 - SK_HOR)), a = uv.x * 6.2831853; return vec3(sin(th) * sin(a), cos(th), sin(th) * cos(a)); }
// the fire of a low sun is only on its own side: elsewhere the air near the horizon, and the clouds, are blue to violet (what walls in shade look at). engine/src/trace.inl has the same for the sky's mean
const vec3 SK_SHADE = vec3(0.80, 0.94, 1.62);   // that colour, for a brightness of 1
const float SK_COOL = 1.7, SK_FIRE_FROM = 0.50, SK_AWAY_DIM = 0.72, SK_AWAY_SUN = 0.70;   // how fully; from how near the sun's side; how much darker; what the clouds there lose of the sun
float sk_away(vec3 d) {
  float side = dot(normalize(vec2(d.x, d.z) + 1e-4), normalize(vec2(b_tr[0].x, b_tr[0].z) + 1e-4)) * 0.5 + 0.5, fire = clamp(1.0 - b_tr[85].b / max(b_tr[85].r, 1e-4), 0.0, 1.0) * (1.0 - smoothstep(0.05, 0.55, b_tr[0].y)) * (1.0 - smoothstep(0.6, 1.0, sk_night));
  return clamp(fire * SK_COOL, 0.0, 1.0) * (1.0 - smoothstep(SK_FIRE_FROM, 1.0, side) * (1.0 - smoothstep(0.35, 0.9, max(d.y, 0.0))));
}
vec3 sk_low(float away) { return mix(b_tr[85].rgb, dot(b_tr[85].rgb, vec3(0.2126, 0.7152, 0.0722)) * SK_SHADE * SK_AWAY_DIM, away); }
// the air alone: deeper blue overhead, paler and warmer toward the horizon, brightest round the sun
vec3 sk_air(vec3 d) {
  float up = max(d.y, 0.0), c = dot(d, sk_sun), cp = max(c, 0.0), grey = smoothstep(0.5, 0.95, sk_cover), day = (1.0 - grey) * (1.0 - sk_night); vec3 z = b_tr[84].rgb, h = sk_low(sk_away(d)); float zm = dot(z, vec3(0.3, 0.59, 0.11));
  vec3 deep = max(mix(vec3(zm), z, SK_BLUE_SAT), vec3(0.0)) * SK_BLUE; z = mix(z, deep, day);
  vec3 col = mix(h, z, 1.0 - exp(-up * mix(3.4, SK_PALE, day))); float side = dot(normalize(vec2(d.x, d.z) + 1e-4), normalize(vec2(b_tr[0].x, b_tr[0].z) + 1e-4)) * 0.5 + 0.5, lowSun = 1.0 - smoothstep(0.05, 0.55, b_tr[0].y);
  col *= mix(1.0, 0.55 + 0.75 * side, lowSun * exp(-up * 1.6)); col += h * vec3(1.0, 0.55, 0.28) * lowSun * pow(side, 5.0) * exp(-up * 7.0) * 0.9 * (1.0 - sk_night);
  col += h * SK_TOWN * exp(-up * 5.5) * smoothstep(0.6, 1.0, sk_night);
  if (sk_kind >= 3.0) col = mix(col, mix(h, vec3(dot(h, vec3(0.3, 0.59, 0.11))), 0.35) * 0.96, day * (sk_kind == 3.0 ? 0.80 : 0.45) * exp(-up * 1.5));
  col += sk_sunCol * (pow(cp, 9.0) * 0.045 + pow(cp, 70.0) * 0.12 + pow(cp, 900.0) * 0.9);
  return col;
}
// a cloud's thickness over the place p (km), 0 .. 1; the clouds stand in groups
float sk_cell(vec2 p) { p /= SK_CELL; float n = 0.60 * sk_noise(p) + 0.28 * sk_noise(p * 2.13 + 7.7) + 0.24 * sk_noise(p * 0.21 + 3.1), e = mix(SK_FEW, SK_MANY, clamp(sk_cover * 2.0, 0.0, 1.0)) + (sk_kind == 1.0 ? -0.02 : sk_kind == 0.0 ? 0.03 : 0.11); return clamp((n - e) / 0.30, 0.0, 1.0); }
vec4 sk_clouds(vec3 d) {   // light x cover, cover
  float R = 6371.0, y = max(d.y, 0.0), t0 = R * (sqrt(y * y + 2.0 * SK_LOW / R) - y), t1 = R * (sqrt(y * y + 2.0 * (SK_LOW + SK_THICK) / R) - y); if (t0 > SK_FAR * 3.0) return vec4(0.0);
  float dt = max((t1 - t0) / float(SK_STEPS), SK_STRIDE), t = t0 + dt * sk_jit, T = 1.0, cp = max(dot(d, sk_sun), 0.0), glow = 1.2 * pow(cp, 6.0) + 2.5 * pow(cp, 40.0), f2 = 1.0 - smoothstep(0.10, 0.45, dt), f3 = 1.0 - smoothstep(0.05, 0.20, dt);   // (billows finer than the steps are left out)
  vec3 L = vec3(0.0); vec2 wind = vec2(SK_WIND_X, SK_WIND_Z) * sk_time, sd = vec2(b_tr[0].x, b_tr[0].z) * 0.24; float sy = 0.24 * max(b_tr[0].y, 0.12) / SK_THICK, away = sk_away(d), seen = exp(-t0 / SK_FAR);
  vec3 low = sk_low(away), sunL = sk_sunCol * SK_TOP_SUN * (1.0 - SK_AWAY_SUN * away), top_ = mix(b_tr[84].rgb, low, 0.6) * SK_TOP_SKY, base = mix(b_tr[84].rgb, low, 0.75) * SK_BASE_SKY, town = low * SK_TOWN * (SK_GLOW_HIGH + SK_GLOW_LOW * exp(-y * 5.0)) * smoothstep(0.6, 1.0, sk_night);
  float clear_ = smoothstep(SK_SUN_FAR, SK_SUN_NEAR, cp + SK_SUN_RAGGED * (sk_noise(vec2(d.x, d.z) * 7.0) - 0.5));
  for (int i = 0; i < SK_STEPS; i++, t += dt) {
    if (t > t1) break;
    vec2 q = vec2(d.x, d.z) * t - wind; float m = sk_cell(q) - clear_; if (m <= 0.0) continue;
    float h = (y * t + t * t / (2.0 * R) - SK_LOW) / SK_THICK, up_ = sqrt(m) * SK_SWELL - h; if (up_ <= 0.0) continue;
    vec3 p = vec3(q.x, h * SK_THICK * 1.2, q.y); float ero = 0.46 * abs(2.0 * sk_noise3(p * 2.3) - 1.0); ero += f2 > 0.0 ? 0.31 * mix(0.5, sk_noise3(p * 6.1 + 4.0), f2) : 0.155; ero += f3 > 0.0 ? 0.23 * mix(0.5, sk_noise3(p * 15.0 + 9.0), f3) : 0.115;
    float body = up_ - SK_EAT * ero; if (body <= 0.0) continue;
    float in_ = smoothstep(0.0, SK_SOFT, body) * smoothstep(0.0, 0.14, h - 0.06 * ero), k = 1.0 - exp(-in_ * dt * SK_DENSE), over = max(sqrt(max(sk_cell(q + sd) - clear_, 0.0)) * SK_SWELL - SK_EAT * 0.45 - h - sy, 0.0), deep = 0.9 * body + 1.3 * over;
    vec3 c = sunL * (0.70 * exp(-SK_DIM * deep) + 0.30 * exp(-0.6 * SK_DIM * deep)) * (1.10 - 0.35 * ero) * (1.0 + glow * T * T) + mix(base, top_, clamp(0.75 * smoothstep(0.0, 0.7, h) + 0.45 * exp(-4.0 * body), 0.0, 1.0)) + town * (1.0 - 0.45 * clamp(h, 0.0, 1.0));
    L += T * k * c; T *= 1.0 - k; if (T < 0.015) { T = 0.0; break; }
  }
  return vec4(L * seen, (1.0 - T) * seen) * smoothstep(0.0, 0.03, d.y);
}
// ice high up: streaks combed by the wind, in patches; the light goes through them
float sk_cirrus(vec3 d) {
  float much = sk_kind == 2.0 ? 1.0 : sk_kind == 1.0 ? 0.0 : 0.35; if (much <= 0.0 || d.y < 0.02) return 0.0;
  vec2 q = vec2(d.x, d.z) / (d.y + 0.07) + vec2(sk_time * 0.0006, 0.0); q += 0.55 * vec2(sk_noise(q * 0.9), sk_noise(q * 0.9 + 21.0)); vec2 s = vec2(0.80 * q.x + 0.60 * q.y, 0.80 * q.y - 0.60 * q.x);
  float comb = sk_fbm(vec2(s.x * 0.9, s.y * 4.2)), patch_ = smoothstep(0.42, 0.75, sk_noise(q * 0.55 + 5.0) * 0.7 + 0.3 * sk_noise(q * 1.3)); return SK_CIRRUS * much * patch_ * smoothstep(0.34, 0.80, comb) * smoothstep(0.03, 0.22, d.y);
}
// fog lying on the sea: a low bank all along the west, its top torn and soft, thin arms before it
float sk_bank(vec3 d) {
  if (sk_kind != 4.0 || d.y > 0.25) return 0.0; vec2 a = normalize(vec2(d.x, d.z) + 1e-5); float west = smoothstep(-0.25, 0.65, -a.x), n = sk_fbm(vec2(a.y * 5.0 + sk_time * 0.0015, d.y * 11.0)), top_ = west * (0.045 + 0.115 * n); return west * (1.0 - smoothstep(top_ * 0.45, top_ * 1.15 + 0.004, d.y));
}
vec4 tr_skyMap(vec3 d) {   // the picture: colour; how much of it is cloud
  vec3 col = sk_air(d); float a = 0.0, up = max(d.y, 0.0), grey = smoothstep(0.5, 0.95, sk_cover);
  if (grey < 1.0) { float ci = sk_cirrus(d) * (1.0 - grey); if (ci > 0.0) { a = ci; col = mix(col, col * 0.45 + sk_sunCol * 0.27 + b_tr[85].rgb * 0.32, ci); } }
  if (grey < 1.0 && d.y > 0.0) { vec4 c = sk_clouds(d) * (1.0 - grey); a = 1.0 - (1.0 - a) * (1.0 - c.a); col = col * (1.0 - c.a) + c.rgb; }
  if (grey > 0.0 && d.y > 0.01) {   // a closed grey ceiling: folds in it, no edges
    vec2 q = vec2(d.x, d.z) / (d.y + 0.06) * 1.35 + vec2(sk_time * 0.004, sk_time * 0.0013); float n = sk_fbm(q + 0.6 * vec2(sk_noise(q * 0.7), sk_noise(q * 0.7 + 9.0))), e = mix(0.66, 0.30, sk_cover), dens = smoothstep(e - 0.05, e + 0.28, n), n2 = sk_fbm(q + normalize(vec2(b_tr[0].x, b_tr[0].z) + 1e-4) * 0.11 + 0.6 * vec2(sk_noise(q * 0.7), sk_noise(q * 0.7 + 9.0)));
    float lit = clamp(0.55 + (n - n2) * 4.5, 0.0, 1.0) * (1.0 - 0.45 * smoothstep(0.35, 1.0, dens)); vec3 body = mix(mix(b_tr[84].rgb, b_tr[85].rgb, 0.7) * 0.75, sk_sunCol * 0.42 + b_tr[85].rgb * 0.45, lit); col = mix(col, body, dens * 0.93 * smoothstep(0.01, 0.16, d.y) * grey);
  }
  float fog = sk_bank(d); if (fog > 0.0) { a = max(a, fog); col = mix(col, (sk_low(sk_away(d)) * 0.62 + sk_sunCol * 0.11) * (0.86 + 0.9 * max(d.y, 0.0) / 0.12 * 0.25), fog * 0.95); }
  return vec4(max(mix(col, b_tr[86].rgb, smoothstep(0.0, -0.06, d.y)), vec3(0.0)), a);
}
// the eye's sky. m: the picture at the place the clouds have drifted from (sk_uv(sk_from(d))), its level 0
vec3 sk_fromAt(vec3 d, float late) { return d.y < 0.02 ? d : normalize(d * ((SK_LOW + 0.3 * SK_THICK) / d.y) - vec3(SK_WIND_X, 0.0, SK_WIND_Z) * late); }
vec3 sk_from(vec3 d) { return sk_fromAt(d, sk_late); }
vec3 tr_skyDome(vec3 d, vec4 m) {
  vec3 col = m.rgb; float a = m.a; if (a <= 0.004 && sk_cover < 0.5 && d.y > 0.0) col = sk_air(d);   // (the picture's own air has drifted with its clouds, and the sun's glow with it)
  if (sk_night > 0.5 && d.y > 0.0) { vec2 g = vec2(d.x, d.z) / (0.25 + d.y) * 90.0, k = floor(g); float r = sk_hash(k), s = smoothstep(0.35, 0.0, length(fract(g) - 0.5)); col += vec3(0.10, 0.11, 0.13) * step(0.992, r) * s * d.y * (1.0 - a); }
  return col * mix(1.0, SK_EYE, smoothstep(0.02, 0.4, d.y) * (1.0 - sk_night) * (1.0 - sk_cover * sk_cover));
}
