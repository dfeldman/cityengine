// traced.gdshaderinc — the light of the traced renderer (docs/archive/runtime/TRACED.md): one sun, one sky, light that has bounced, and mirrors, all from the height grid (geo/trace_grid.hpp).
// Everything here is in the TS frame (x east, z north, y up, metres) and in LINEAR colours, "radiance over a white wall" (pi is already divided out).
// No noise anywhere: nothing needs blending over frames, so the edges keep the multisampling. Textures and b_tr[] are bound by the engine (engine/src/trace.inl).
uniform usampler2DArray tr_H : engine_tex, filter_nearest, repeat_disable;   // layer 0 fine (0.5 m), 1 coarse (4 m): ground, solid top, deck top, deck underside
uniform usampler2DArray tr_V : engine_tex, filter_nearest, repeat_disable;   // crown bottom, crown top, density | kind, covers
uniform usampler2DArray tr_C : engine_tex, filter_nearest, repeat_disable;   // colours, 5-6-5
uniform usampler2DArray tr_M : engine_tex, filter_nearest, repeat_disable;   // the highest of each block, 10 levels
uniform sampler2D tr_sky : engine_tex, filter_linear_mipmap, repeat_enable;     // the sky as seen, longitude and latitude (tr_skyUv); a = how much is cloud; read it by tr_skyAt
uniform sampler2D tr_probe : engine_tex, filter_linear, repeat_disable;         // bounced light: 6 faces x 2 windows across, 8 heights down
uniform sampler2DArray tr_matC : engine_tex, filter_linear_mipmap_anisotropic, repeat_enable;   // scanned materials (CC0): colour
uniform sampler2DArray tr_matN : engine_tex, filter_linear_mipmap_anisotropic, repeat_enable;   // normal x y, roughness
uniform sampler2DArrayShadow tr_shadow : engine_tex, filter_linear, repeat_disable;

#define tr_sunDir b_tr[0].xyz       // toward the sun (or the moon)
#define tr_on (b_tr[0].w > 0.5)     // the grid is there
#define tr_sun b_tr[1].rgb          // what it gives a white wall that faces it
#define tr_night b_tr[1].w
#define tr_valid(l) b_tr[2 + (l)]   // cells the window l holds: x0 z0 x1 z1
#define tr_pwin(l) b_tr[4 + (l)]    // the probes' window: first cell x, z; cell size; 1 = usable
#define tr_cas(k) mat4(b_tr[6 + (k) * 4], b_tr[7 + (k) * 4], b_tr[8 + (k) * 4], b_tr[9 + (k) * 4])
#define tr_texel(k) (k == 0 ? b_tr[18].x : k == 1 ? b_tr[18].y : b_tr[18].z)     // metres a texel, each cascade; 0: not drawn
#define tr_fogD b_tr[19].x
#define tr_unexpose b_tr[19].y      // what a display colour is multiplied by to come out as painted
#define tr_time b_tr[19].z
#define tr_wet b_tr[19].w
#define tr_pour b_tr[20].w         // how hard it rains: 0.12 a drizzle, 1 a downpour
#define tr_skyUp b_tr[20].rgb       // the sky's mean light on a flat roof
#define tr_skyLow b_tr[21].rgb      // ... and what comes back up from the ground
#define tr_eye b_tr[22].xyz
#define tr_mirrors b_tr[22].w       // 0: the sky only, 1: the city too
#define tr_lean (tr_mirrors < -0.5) // LOW (quality rayLean): how open the street is, asked once for a pixel with half the looks. A fifth of LOW's time for a pixel (24 Dec, build/live/notes/low)
#define tr_reach b_tr[87].x         // metres from the eye within which a mirror shows the city
#define tr_steps b_tr[87].y
#define tr_scans (b_tr[87].z > 0.5)
#define tr_grass b_tr[87].w         // lawn.gdshaderinc: 0 one flat picture, 1 tufts, 2 blades too
#define tr_him b_tr[88]             // the rider from behind, w: 1 = leaves before him are not drawn (godot/src/foliage_lit.h)
#define tr_lampN b_tr[23].x       // (.y the glass's level, .z the sky picture's further levels, .w the clouds' clock)
#define tr_lamp(i) b_tr[24 + (i) * 2]      // x y z of a lamp, reach
#define tr_lampC(i) b_tr[25 + (i) * 2]     // its colour

const float TR_YK = 1.0 / 64.0;
const float TR_Y0 = -256.0;
const int TR_STEPS = 110;
const vec2 TR_ATLAS = vec2(792.0, 528.0);

vec3 tr_lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }
vec3 tr_565(uint v) { return tr_lin(vec3(float(v >> 11u), float((v >> 5u) & 63u), float(v & 31u)) / vec3(31.0, 63.0, 31.0)); }
float tr_hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float tr_noise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(tr_hash(i), tr_hash(i + vec2(1.0, 0.0)), f.x), mix(tr_hash(i + vec2(0.0, 1.0)), tr_hash(i + vec2(1.0, 1.0)), f.x), f.y); }
const float TR_SKYHOR = 0.875;   // the share of the sky's picture above the horizon (traced-sky.gdshaderinc SK_HOR)
vec2 tr_skyUv(vec3 d) { float th = acos(clamp(d.y, -1.0, 1.0)) / 1.57079633; return vec2(atan(d.x, d.z) / 6.2831853, th < 1.0 ? th * TR_SKYHOR : TR_SKYHOR + (th - 1.0) * (1.0 - TR_SKYHOR)); }
vec3 tr_skyAt(vec3 d, float lod) { return textureLod(tr_sky, tr_skyUv(d), lod + min(lod, 1.0) * b_tr[23].z).rgb; }   // lod: 0 sharp .. 5 a tenth of the sky round (whatever the picture's size: b_tr[23].z more levels)
float tr_y(uint v) { return float(v) * TR_YK + TR_Y0; }
bool tr_in(int l, ivec2 c) { vec4 v = tr_valid(l); return float(c.x) >= v.x && float(c.y) >= v.y && float(c.x) < v.z && float(c.y) < v.w; }
float tr_cell(int l) { return l == 0 ? 0.5 : 4.0; }

// what stands at a place: -1e5 = nothing. Returns the window it came from (2: none)
int tr_at(vec2 xz, out uvec4 h, out uvec4 v, out ivec3 at) {
  for (int l = 0; l < 2; l++) { ivec2 c = ivec2(floor(xz / tr_cell(l))); if (tr_in(l, c)) { at = ivec3(c.x & 1023, c.y & 1023, l); h = texelFetch(tr_H, at, 0); v = texelFetch(tr_V, at, 0); return l; } }
  h = uvec4(0u); v = uvec4(0u); at = ivec3(0); return 2;
}
float tr_ground(vec2 xz, float other) { uvec4 h, v; ivec3 a; return tr_at(xz, h, v, a) == 2 || h.x == 0u ? other : tr_y(h.x); }

struct TrHit { float t; int kind; ivec3 at; float thru; float leaf; };   // kind: 0 sky, 1 ground, 2 a solid, 3 a deck, 4 unknown country · thru: what the crowns let by · leaf: how far off most of them were
// March the grid: whole blocks while the ray clears their highest thing, cells where it may not. A ray that starts inside a solid's cells gets out first.
TrHit tr_march(vec3 o, vec3 d, float tmax) {
  TrHit r; r.t = tmax; r.kind = 0; r.at = ivec3(0); r.thru = 1.0; r.leaf = 0.0; if (!tr_on) return r;
  d.x = abs(d.x) < 1e-5 ? 1e-5 : d.x; d.z = abs(d.z) < 1e-5 ? 1e-5 : d.z; vec2 up = step(vec2(0.0), d.xz);
  float t = 0.0; int l = 0, L = 1; bool out_ = false; float wleaf = 0.0;
  for (int i = 0; i < TR_STEPS; i++) {
    if (t >= tmax || float(i) >= tr_steps) break;
    float s = tr_cell(l); vec2 q = (o.xz + d.xz * t) / s; ivec2 c = ivec2(floor(q));
    if (!tr_in(l, c)) { if (l == 0) { l = 1; L = 1; continue; } r.kind = 4; r.t = t; break; }
    float y = o.y + d.y * t; if (y > 420.0 && d.y > 0.0) break;
    if (L >= 0) {
      ivec2 k = c >> (L + 1); float H = tr_y(texelFetch(tr_M, ivec3(k & (511 >> L), l), L).x);
      vec2 e = ((vec2(k) + up) * float(2 << L) * s - o.xz) / d.xz; float te = min(e.x, e.y) + 0.002 * s;
      if (min(y, o.y + d.y * te) > H) { t = max(te, t + 0.002 * s); L = min(L + 1, 6); } else L--;
      continue;
    }
    vec2 e = ((vec2(c) + up) * s - o.xz) / d.xz; float te = max(min(e.x, e.y) + 0.002 * s, t + 0.002 * s), y1 = o.y + d.y * te, lo = min(y, y1), hi = max(y, y1);
    ivec3 at = ivec3(c.x & 1023, c.y & 1023, l); uvec4 h = texelFetch(tr_H, at, 0); uvec4 v = texelFetch(tr_V, at, 0); float g = tr_y(h.x);
    bool inside = false;
    if (h.y > 0u && (v.w >> 4u) > 7u && lo < tr_y(h.y)) { if (out_ || t > 1.6 * s) { r.kind = 2; r.at = at; float top = tr_y(h.y); r.t = y > top ? t + (top - y) / d.y : t; break; } inside = true; }
    if (h.z > 0u && (v.w & 15u) > 7u && lo < tr_y(h.z) && hi > tr_y(h.w)) { if (out_ || t > 1.6 * s) { r.kind = 3; r.at = at; float top = tr_y(h.z), bot = tr_y(h.w); r.t = y > top ? t + (top - y) / d.y : y < bot ? t + (bot - y) / d.y : t; break; } inside = true; }
    if (h.x > 0u && lo < g && !inside) { r.kind = 1; r.at = at; r.t = y > g ? t + (g - y) / d.y : t; break; }
    if (v.y > 0u) { float a = g + float(v.x) * 0.25, b = g + float(v.y) * 0.25, len = (te - t) * clamp((min(hi, b) - max(lo, a)) / max(hi - lo, 1e-3), 0.0, 1.0); if (hi > a && lo < b && len > 0.0) { float k = exp(-0.034 * float(v.z >> 4u) * len); r.leaf += r.thru * (1.0 - k) * t; wleaf += r.thru * (1.0 - k); r.thru *= k; if (r.thru < 0.02) { r.t = te; r.kind = 2; r.at = at; break; } } }
    if (!inside) out_ = true; t = te; L = 0;
  }
  r.leaf /= max(wleaf, 1e-3); return r;
}

// ---- the sun: the shadow pictures near by, the grid beyond them ----
const float TR_HILLSELF = 45.0;   // m
float tr_sunSeen(vec3 p, vec3 n, bool soft) {
  float away = distance(p, tr_eye);
  for (int k = 0; k < 3; k++) {
    float tx = tr_texel(k); if (tx <= 0.0) continue;
    vec3 q = p + n * (tx * 1.7 + 0.01) + tr_sunDir * tx * 1.2, s = (tr_cas(k) * vec4(q - tr_eye, 1.0)).xyz; if (max(abs(s.x), abs(s.y)) > 0.97) continue;
    vec2 uv = vec2(0.5 + 0.5 * s.x, 0.5 - 0.5 * s.y); float r = 1.25 / 2048.0;
    if (b_clip.z > 0.5) uv.y = 1.0 - uv.y;
    if (!soft) return texture(tr_shadow, vec4(uv, float(k), s.z));
    return (texture(tr_shadow, vec4(uv, float(k), s.z)) * 2.0 + texture(tr_shadow, vec4(uv + vec2(r, 0.4 * r), float(k), s.z)) + texture(tr_shadow, vec4(uv + vec2(-r, -0.4 * r), float(k), s.z)) + texture(tr_shadow, vec4(uv + vec2(-0.4 * r, r), float(k), s.z)) + texture(tr_shadow, vec4(uv + vec2(0.4 * r, -r), float(k), s.z))) / 6.0;
  }
  if (away > 1500.0) return 1.0;
  TrHit h = tr_march(p + n * 0.9 + tr_sunDir * 0.3, tr_sunDir, 700.0);
  if (h.kind == 1 && h.t < TR_HILLSELF) h = tr_march(p + n * 0.9 + tr_sunDir * TR_HILLSELF, tr_sunDir, 700.0);   // the hill's own steps (cells of 4 m, coarse far triangles), not a hill in the way: they drew dark level lines on steep slopes
  return h.kind == 0 || h.kind == 4 ? h.thru : 0.0;
}

// ---- light that has bounced: what a small white board at p, facing n, gets from everywhere but the sun itself ----
float tr_level(float h) { return clamp((-2.2 + sqrt(4.84 + 2.2 * max(h - 0.7, 0.0))) / 1.1, 0.0, 7.0); }
float tr_height(int i) { float f = float(i); return 0.7 + 2.2 * f + 0.55 * f * f; }
vec3 tr_open(vec3 n) { return mix(tr_skyLow, tr_skyUp, n.y * 0.5 + 0.5); }
vec3 tr_probeTile(int w, int face, float lev, vec2 at) {
  float a = floor(lev), f = lev - a; vec2 u = vec2(float(w * 6 + face), a) * 66.0 + 1.0 + at;
  return mix(texture(tr_probe, u / TR_ATLAS).rgb, texture(tr_probe, (u + vec2(0.0, a < 7.0 ? 66.0 : 0.0)) / TR_ATLAS).rgb, f);
}
vec4 tr_probeAt(int w, vec3 p, vec3 n) {
  vec4 W = tr_pwin(w); vec2 u = p.xz / W.z, m = min(u - W.xy, W.xy + 64.0 - u); float k = W.w * clamp(min(m.x, m.y) - 1.0, 0.0, 1.0); if (k <= 0.0) return vec4(0.0);
  float lev = tr_level(p.y - tr_ground(p.xz, p.y - 1.5)); vec2 at = mod(u, 64.0); vec3 q = n * n;
  return vec4(tr_probeTile(w, n.x < 0.0 ? 1 : 0, lev, at) * q.x + tr_probeTile(w, n.y < 0.0 ? 3 : 2, lev, at) * q.y + tr_probeTile(w, n.z < 0.0 ? 5 : 4, lev, at) * q.z, k);
}
const float TR_FILL = 1.55;   // shade is lifted as an eye (or a camera's picture) lifts it
const float TR_LEAST = 0.24;   // of the open sky's light: what gets in under a bridge by way of everything the probes are too coarse to see
// Without bounced light (the lower presets): how much of a street's usual light gets to p. Three looks round, two steps each, at the city's heights: a narrow court or the foot of a wall is darker than a square. 1 = the ordinary street of trace.inl STREET_SKY
const float TR_SHUT = 0.5; const float TR_FREE = 1.35;
vec3 tr_street(vec3 p, vec3 n) {
  if (!tr_on) return vec3(1.0); float l = length(n.xz); vec2 b = l > 0.3 ? n.xz / l : vec2(1.0, 0.0); float a = l > 0.3 ? 0.9 : 2.0944, sum = 0.0;
  for (int i = -1; i <= 1; i++) { float c = cos(a * float(i)), s = sin(a * float(i)), most = 0.0; vec2 d = vec2(b.x * c - b.y * s, b.x * s + b.y * c);
    int K = tr_lean ? 1 : 2; for (int k = 0; k < K; k++) { float r = tr_lean ? 7.0 : k == 0 ? 4.0 : 12.0; uvec4 h, v; ivec3 at; if (tr_at(p.xz + d * r, h, v, at) == 2 || h.y == 0u) continue; float up = max(tr_y(h.y) - p.y, 0.0); most = max(most, up / sqrt(up * up + r * r)); }
    sum += 1.0 - most; }
  sum /= 3.0; return mix(TR_SHUT, TR_FREE, sum) * mix(vec3(1.14, 1.0, 0.8), vec3(1.0), sum);   // (what comes off the houses is warmer than the sky)
}
const vec3 TR_CITYGLOW = vec3(1.15, 1.35, 1.90);   // at full night the glow of the city in the sky, this much more of the open sky's light: squares, parks and quays away from the lamps are dim and blue, not black
vec3 tr_glow() { return TR_FILL * (vec3(1.0) + TR_CITYGLOW * smoothstep(0.6, 1.0, tr_night)); }
vec3 tr_ambient(vec3 p, vec3 n) {
  if (tr_pwin(1).w < 0.5 && tr_pwin(0).w < 0.5) return max(tr_open(n) * tr_street(p, n), tr_open(vec3(0.0, 1.0, 0.0)) * TR_LEAST) * tr_glow();
  vec4 a = tr_probeAt(0, p + n * 1.3, n); vec3 l = a.rgb; if (a.w < 1.0) { vec4 b = tr_probeAt(1, p + n * 3.0, n); vec3 far_ = mix(tr_open(n), b.rgb, b.w); l = mix(far_, a.rgb, a.w); }
  return max(l, tr_open(vec3(0.0, 1.0, 0.0)) * TR_LEAST) * tr_glow();
}

// ---- the lamps of the street after dark (engine: the nearest ones) ----
const float TR_LAMPFALL = 0.018, TR_SHOPGLOW = 1.9, TR_ROOMGLOW = 0.45;   // the fall with distance; what lit shop fronts and rooms give the street
bool tr_roofed(vec3 p) { ivec2 c = ivec2(floor(p.xz / tr_cell(0))); if (!tr_on || !tr_in(0, c)) return false; uvec4 h = texelFetch(tr_H, ivec3(c & 1023, 0), 0); return h.z > 0u && tr_y(h.w) > p.y; }   // under a deck: a covered walk, a bridge
const float TR_LOBBYGLOW = 3.0;    // the foot of a tall building, a lobby lit all night, gives the pavement this much more
const float TR_LAMPSPILL = 0.42;   // a street lamp shines down: what of its light still goes out flat, to the walls and far along the road
const float TR_LAMPIN = 0.2;   // what a lamp out in the street sends into a covered walk, between its piers
vec3 tr_lamps(vec3 p, vec3 n) {
  vec3 s = vec3(0.0); int N = int(tr_lampN); bool in_ = N > 0 && tr_roofed(p + n * 0.6);
  for (int i = 0; i < N; i++) { vec4 L = tr_lamp(i); vec3 v = L.xyz - p; float d2 = dot(v, v); if (d2 > L.w * L.w) continue; float hid = in_ && !tr_roofed(L.xyz) ? TR_LAMPIN : 1.0; float d = sqrt(d2), k = 1.0 - d2 / (L.w * L.w); s += tr_lampC(i).rgb * max(dot(n, v) / d * 0.85 + 0.15, 0.0) * (L.w < 0.0 ? 1.0 : mix(smoothstep(-0.25, 0.35, v.y / d) * mix(TR_LAMPSPILL, 1.0, smoothstep(0.25, 0.85, v.y / d)), 1.0, tr_lampC(i).w)) * k * k * hid / (1.0 + d2 * TR_LAMPFALL); }
  return s;
}

// ---- a place met by a ray, lit as it is ----
vec3 tr_warm(float r) { return r < 0.62 ? vec3(1.0, 0.66, 0.32) : r < 0.85 ? vec3(1.0, 0.80, 0.55) : vec3(0.75, 0.88, 1.0); }
float tr_occ(vec2 xz, int l, float y) {   // how much of a solid is here, smooth between cells
  float s = tr_cell(l); vec2 u = xz / s - 0.5, f = fract(u); ivec2 c = ivec2(floor(u)); float a = 0.0;
  for (int k = 0; k < 4; k++) { ivec2 o = ivec2(k & 1, k >> 1), q = c + o; float w = (o.x == 1 ? f.x : 1.0 - f.x) * (o.y == 1 ? f.y : 1.0 - f.y); a += w * step(y, tr_y(texelFetch(tr_H, ivec3(q & 1023, l), 0).y)); }
  return a;
}
#ifndef TR_WIDE_MAX
#define TR_WIDE_MAX 0.25    // a mirror's rays part by at most this much from one pixel to the next (curved glass, ripples): the windows seen in it blur by it
#endif
vec3 tr_hitLight(vec3 o, vec3 d, TrHit h, bool fineLook, float wide) {
  if (h.kind == 0 || h.kind == 4) return tr_skyAt(d, fineLook ? 0.0 : 5.0);
  uvec4 H = texelFetch(tr_H, h.at, 0); uvec4 C = texelFetch(tr_C, h.at, 0); int l = h.at.z; vec3 q = o + d * h.t, n = vec3(0.0, 1.0, 0.0), alb = tr_565(h.kind == 1 ? C.x : h.kind == 3 ? C.x : C.y), shine_ = vec3(0.0); float s = tr_cell(l), g = tr_y(H.x);
  if (h.kind == 3) { if (d.y > 0.0) n = vec3(0.0, -1.0, 0.0); }
  if (h.kind == 2 && q.y < tr_y(H.y) - 0.05) {   // a wall
    float y = min(q.y, tr_y(H.y) - 0.1), r = s * 1.5;
    if (fineLook) { float a = max(h.t - 1.5 * s, 0.0), b = h.t + s; for (int i = 0; i < 6; i++) { float m = 0.5 * (a + b); if (tr_occ(o.xz + d.xz * m, l, y) > 0.5) b = m; else a = m; } q = o + d * b; }
    vec2 e = vec2(tr_occ(q.xz + vec2(r, 0.0), l, y) - tr_occ(q.xz - vec2(r, 0.0), l, y), tr_occ(q.xz + vec2(0.0, r), l, y) - tr_occ(q.xz - vec2(0.0, r), l, y));
    e = dot(e, e) < 1e-3 ? d.xz : e; n = vec3(-e.x, 0.0, -e.y) / max(length(e), 1e-4); if (dot(n, d) > 0.0) n = -n;
    float tall = tr_y(H.y) - g, v = q.y - g;
    bool own = (C.y & 32u) != 0u && alb.b < alb.r * 1.08;   // a landmark's stone (geo/trace_grid.hpp whose()): its true colour with no windows guessed on it, and at night its floodlights
    if (own) shine_ = alb * vec3(1.0, 0.76, 0.46) * 0.30 * (0.45 + 0.55 * exp(-max(v, 0.0) / 15.0)) * smoothstep(0.6, 1.0, tr_night) * tr_unexpose * (tr_night > 0.6 && tr_roofed(q + n * s * 1.6) ? 0.12 : 1.0);   // (no floodlight in a covered walk)
    if (tall > 5.0 && !own) {   // windows: a guess at what the front looks like, floor by floor
      float u = q.x * -n.z + q.z * n.x, fl = floor((v - 4.2) / 3.1), w = v - 4.2 - fl * 3.1, b = floor(u / 2.5), fu = abs(u - (b + 0.5) * 2.5), sf = 0.03 + h.t * max(0.004, wide), in_, r2 = tr_hash(floor(q.xz * 0.4) + fl * 13.0);
      if (v < 4.0) in_ = smoothstep(sf, -sf, fu - 1.05) * smoothstep(0.4, 0.6, v) * smoothstep(3.3, 3.0, v); else in_ = smoothstep(sf, -sf, fu - 0.55) * smoothstep(0.2 - sf, 0.2 + sf, w) * smoothstep(2.5 + sf, 2.5 - sf, w);
      in_ = mix(in_, v < 4.0 ? 0.45 : 0.3, fineLook ? smoothstep(0.25, 1.1, sf) : 1.0);
      alb = mix(alb, vec3(0.03), in_); shine_ = in_ * (tr_skyAt(vec3(n.x * 0.6, 0.55, n.z * 0.6), 5.0) * 0.08 + step(v < 4.0 ? 0.3 : 0.55, fineLook ? r2 : 0.7) * tr_warm(fract(r2 * 7.0)) * tr_night * (v < 4.0 ? (fineLook ? 0.7 : TR_SHOPGLOW * (tall > 28.0 ? TR_LOBBYGLOW : 1.0)) : (fineLook ? 0.35 : TR_ROOMGLOW * 0.4)));
    }
  }
  q += n * 0.15; float nl = max(dot(n, tr_sunDir), 0.0); if (nl > 0.0 && dot(tr_sun, vec3(1.0)) > 0.02) nl *= tr_sunSeen(q, n, false); else nl = 0.0;
  return alb * (tr_sun * nl + tr_ambient(q, n) + (tr_lampN > 0.5 ? tr_lamps(q, n) : vec3(0.0))) + shine_;
}
vec3 tr_fogOf(vec3 d) { return tr_skyAt(normalize(vec3(d.x, 0.07, d.z)), 5.0); }
bool tr_within(vec3 q) { ivec2 c = ivec2(floor(q.xz / tr_cell(0))); if (!tr_in(0, c)) return false; ivec3 at = ivec3(c & 1023, 0); uvec4 h = texelFetch(tr_H, at, 0); return h.y > 0u && (texelFetch(tr_V, at, 0).w >> 4u) > 7u && q.y < tr_y(h.y); }   // in what the grid holds for a solid wall
// what a mirror at p sees along d
vec3 tr_mirror(vec3 p, vec3 d) {
  float wide = min(0.6 * length(fwidth(d)), TR_WIDE_MAX);
  if (tr_mirrors < 0.5 || !tr_on || length(p - tr_eye) > tr_reach) return d.y > 0.02 ? tr_skyAt(d, 0.0) : tr_skyLow * 0.5;
  float dh = 0.5 / max(length(d.xz), 0.25); if (tr_within(p + d * dh * 1.7)) for (float i = 2.7; i < 15.0; i += 1.0) if (!tr_within(p + d * dh * i)) { p += d * dh * i; break; }   // a pane deep in a wall, or behind a gallery: the grid has no hollow there, so begin at the front (else it mirrors the wall it stands in, in specks)
  TrHit h = tr_march(p, d, 320.0); vec3 c = tr_hitLight(p, d, h, true, wide);
  if (h.thru < 0.99) { vec3 q = p + d * h.leaf; float n = tr_noise(q.xz * 2.2 + q.y * 3.1), T = clamp(h.thru + (n - 0.5) * 0.5 * (1.0 - h.thru), 0.0, 1.0); c = mix((0.5 + n) * vec3(0.055, 0.085, 0.03) * (tr_sun * 0.5 + tr_ambient(q, vec3(0.0, 1.0, 0.0))), c, T); }
  return h.kind == 0 || h.kind == 4 ? c : mix(c, tr_fogOf(d), 1.0 - exp(-h.t * tr_fogD));
}

// ---- a surface, lit ----
struct TrMat { vec3 alb; float rough; float metal; float f0; float mirror; float coat; vec3 shine; float ao; };
TrMat tr_mat(vec3 alb, float rough) { TrMat m; m.alb = alb; m.rough = rough; m.metal = 0.0; m.f0 = 0.04; m.mirror = 0.0; m.coat = 0.0; m.shine = vec3(0.0); m.ao = 1.0; return m; }
float tr_selfSun = 1.0;   // what a relief lets by of the sun (louvre-stone.gdshaderinc: its own shadow on itself)
// no wall is whiter than chalk: the old palettes were picked on a screen and are lighter than any stone. Above TR_PALE the brightness is squeezed, the hue stays
const float TR_PALE = 0.42, TR_PALE_KEEP = 0.42;
vec3 tr_unstone(vec3 a) { float m = max(a.r, max(a.g, a.b)); return m > TR_PALE ? a * ((TR_PALE + (m - TR_PALE) / TR_PALE_KEEP) / m) : a; }   // undoes it: for a surface that squeezed its ground tone itself and drew joints and stains on that
vec3 tr_stone(vec3 a) { float m = max(a.r, max(a.g, a.b)); return m > TR_PALE ? a * ((TR_PALE + (m - TR_PALE) * TR_PALE_KEEP) / m) : a; }
// p, ng: the place and its true side; n: the side with its relief; v: toward the eye
vec3 tr_lit(TrMat m, vec3 p, vec3 ng, vec3 n, vec3 v) {
  float nv = max(dot(n, v), 0.02), nl = dot(n, tr_sunDir); if (dot(ng, tr_sunDir) <= 0.0) nl = 0.0; nl = max(nl, 0.0);
  float sh = nl > 0.0 && dot(tr_sun, vec3(1.0)) > 0.003 ? tr_sunSeen(p, ng, true) * tr_selfSun : 0.0; vec3 dif = tr_stone(m.alb) * (1.0 - m.metal), f0 = mix(vec3(m.f0), m.alb, m.metal), hv = normalize(v + tr_sunDir);
  vec3 na = normalize(mix(n, ng, 0.3)), st = tr_lean ? tr_street(p, na) : vec3(0.0), least = tr_open(vec3(0.0, 1.0, 0.0)) * TR_LEAST;
  vec3 amb = (tr_lean ? max(tr_open(na) * st, least) * tr_glow() : tr_ambient(p, na)) * m.ao; if (tr_lampN > 0.5) amb += tr_lamps(p, n);
  float a = max(m.rough * m.rough, 0.002), a2 = a * a, nh = max(dot(n, hv), 0.0), dd = nh * nh * (a2 - 1.0) + 1.0, D = a2 / (dd * dd), vis = 0.25 / mix(2.0 * nl * nv + 1e-4, nl + nv + 1e-4, a); vec3 F = f0 + (1.0 - f0) * pow(1.0 - max(dot(v, hv), 0.0), 5.0);
  vec3 rad = dif * amb + tr_sun * nl * sh * (dif + min(D * vis, 60.0) * F), r = reflect(-v, n), k = f0 + (max(vec3(1.0 - m.rough), f0) - f0) * pow(1.0 - nv, 5.0);
  if (dot(r, ng) < 0.02) r = normalize(r + ng * (0.04 - dot(r, ng)));
  vec3 env = (tr_lean ? max(tr_open(r) * st, least) * tr_glow() : tr_ambient(p, r)) * m.ao; if (m.mirror > 0.0) env = mix(env, tr_mirror(p + ng * 0.12, r), m.mirror);
  rad += env * k + m.shine;
  if (m.coat > 0.0) { float Fc = m.coat * (0.045 + 0.955 * pow(1.0 - max(dot(ng, v), 0.02), 5.0)); rad = rad * (1.0 - Fc) + tr_mirror(p + ng * 0.12, reflect(-v, ng)) * Fc + tr_sun * m.coat * pow(max(dot(ng, hv), 0.0), 1800.0) * 9.0 * sh; }
  return rad;
}
const float TR_MIST = 2.2, TR_MIST_H = 0.7;
vec3 tr_air(vec3 rad, vec3 p) { vec3 e = p - tr_eye; float d = length(e); return mix(tr_fogOf(e / max(d, 1e-3)), rad, exp(-d * tr_fogD * (tr_pour > 0.5 ? 1.0 + TR_MIST * exp(-max(p.y - tr_eye.y + 1.3, 0.0) / TR_MIST_H) : 1.0))); }   // (a downpour: a mist of burst drops lies on the street)

vec3 tr_show(vec3 c) { return tr_lin(c) * tr_unexpose; }   // a colour that shines: comes out on the screen about as painted
// a pane: what is inside (linear, already lit) behind a coat that mirrors the street. f0: what it throws back square on
vec3 tr_pane(vec3 p, vec3 ng, vec3 n, vec3 v, vec3 inside, vec3 tint, float f0) {
  float F = f0 + (1.0 - f0) * pow(1.0 - max(dot(n, v), 0.0), 5.0); vec3 r = reflect(-v, n); if (dot(r, ng) < 0.02) r = normalize(r + ng * (0.03 - dot(r, ng)));
  vec3 c = inside * (1.0 - F) + tr_mirror(p + ng * 0.15, r) * tint * F; float s = max(dot(r, tr_sunDir), 0.0); if (s > 0.999) c += tr_sun * tr_sunSeen(p, ng, false) * smoothstep(0.9993, 0.9999, s) * 40.0 * F; return c;
}

// ---- rooms behind glass ----
// THE RULE (the owner: "in all cases, the shader shouldn't be full brightness, the glass blocks a lot"): whatever lies behind a building's pane gets its light from tr_room() or tr_sheet()
// and goes to the screen by tr_window() (or tr_behind(), where a shader has its own mirror). Never tr_pane() and never x tr_unexpose, which keeps a room as bright as painted at noon. tools/check-rooms.py finds who breaks it.
const float TR_ROOM_LAMP = 0.48;    // a room's lamps at level 1, in the light of the scene: the same at noon as at night (a sunlit wall is about 1); never more than as painted
const float TR_ROOM_DUSK = 0.80;    // ... and once dusk falls and everybody switches on (at full night the hour's own exposure is the limit)
const float TR_ROOM_SKY = 0.55;     // of the sky's light on the front, and of the sun's, what comes in at the window
const float TR_ROOM_SUN = 0.10;
const float TR_ROOM_DAYNIGHT = 0.25;   // what is left of the two after dark
const float TR_ROOM_MOST = 1.3;    // by day nothing behind glass gets brighter than this share of the wall beside it, lit show windows too
const float TR_ROOM_WALL = 0.40;    // that wall's albedo
const float TR_CLOTH_MOST = 0.75;   // ... a curtain at the glass (an off-white one then comes to about .35 of the light, still under the wall beside it)
const float TR_GLASS = 0.80;        // what a clear pane lets through, and a tinted office pane
const float TR_GLASS_DARK = 0.42;
const float TR_ROOM_DEBUG = 0.0;    // 1: all that comes through the shared glass is magenta; a room in its own colours skips it
vec4 tr_face(vec3 p, vec3 n) { float s = max(dot(n, tr_sunDir), 0.0); if (s > 0.0) s *= tr_sunSeen(p, n, false); return vec4(tr_ambient(p, n), s); }   // the light on a front: the sky's, and how much of the sun
float tr_roomLamp() { return min(tr_unexpose, mix(TR_ROOM_LAMP, TR_ROOM_DUSK, smoothstep(0.0, 0.4, tr_night))); }
vec3 tr_room(vec3 lamp, vec3 day, vec4 face) { return lamp * tr_roomLamp() + day * (face.rgb * TR_ROOM_SKY + tr_sun * face.w * TR_ROOM_SUN) * mix(1.0, TR_ROOM_DAYNIGHT, tr_night); }   // lamp, day: the room as its lamps and as its window light it
vec3 tr_sheet(vec3 alb, vec4 face) { return alb * (face.rgb + tr_sun * face.w) * 0.8; }   // paper, boards, whitewash on the inside of the pane
vec3 tr_behind(vec3 inside, vec4 face, float glass, float cloth) {   // cloth: the share of it that hangs at the pane
  if (TR_ROOM_DEBUG > 0.5) return vec3(1.0, 0.0, 1.0);
  const vec3 Y = vec3(0.2126, 0.7152, 0.0722); float dark = smoothstep(0.0, 0.6, tr_night), most = mix(TR_ROOM_MOST * TR_ROOM_WALL, TR_CLOTH_MOST, cloth) * dot(face.rgb + tr_sun * face.w, Y); vec3 c = inside * mix(glass, 1.0, dark);   // (the levels after dark were set as seen, glass and all)
  return c / (1.0 + dot(c, Y) / max(most, 1e-4) * (1.0 - dark));
}
vec3 tr_behind(vec3 inside, vec4 face, float glass) { return tr_behind(inside, face, glass, 0.0); }
vec3 tr_window(vec3 p, vec3 ng, vec3 n, vec3 v, vec3 inside, vec3 tint, float f0, vec4 face, float glass, float cloth) { return tr_pane(p, ng, n, v, tr_behind(inside, face, glass, cloth), tint, f0); }
vec3 tr_window(vec3 p, vec3 ng, vec3 n, vec3 v, vec3 inside, vec3 tint, float f0, vec4 face, float glass) { return tr_pane(p, ng, n, v, tr_behind(inside, face, glass), tint, f0); }

// ---- scanned materials ----
#include "./materials.gdshaderinc"
#include "./scan.gdshaderinc"
