// translated from Babylon (vertex:cartoon / fragment:cartoon) by godot-spike/tools/bjs2godot.mjs
shader_type spatial;
#ifdef BJS_GROUND
#ifdef BJS_GROUND_DEPTH
render_mode unshaded, cull_back, depth_draw_always;
#else
render_mode unshaded, cull_back, depth_draw_never;
#endif
#else
render_mode unshaded, cull_back, depth_draw_never;
#endif
#define FACADE_DETAIL 2
#define NUM_BONE_INFLUENCERS 0
#define NUM_MORPH_INFLUENCERS 0
#define A_BLOCK 0.04
#define A_NEW 0.06
#define A_NEW_ODDS 0.05
#define A_MOTTLE 0.065
#define A_HUE 0.03
#define A_SOOT 0.14
#define A_SOOT_COVER 0.62
#define A_EDGE 0.09
#define H_WRAP 0.4
#define H_RIM 0.35
#define H_SHINE 24.0
#define H_SPEC_WET 0.35
#define H_SPEC_DRY 0.06
#define H_MOTTLE 0.06
#define LV_COURSE 0.42
#define LV_BLOCK 1.3
#define LV_JOINT 0.008
#define LV_JOINT_DARK 0.12
#define LV_DEPTH 0.03
#define LV_CAVITY 0.42
#define LV_FIELD 0.5
#define LV_NEAR 22.0
#define LV_FAR 75.0
#define LV_VERM 0.055
#define LV_SCROLL 0.62
#define LV_EGG 0.22
#define LV_TONE 0.035
#define LV_MOTTLE 0.08
#define LV_WALL_BUMP 0.3
#define LV_SPECK 0.07
#define M_SAT 0.6
#define M_WHITE 0.86
#define M_MOTTLE 0.07
#define M_STREAK 0.12
#define M_RUST vec3(0.78, 0.6, 0.46)
#define M_LINE 0.42
#define M_GRIME vec3(0.2, 0.22, 0.14)
#define M_SCUFF 0.12
#define M_WRAP 0.25
#define M_RIM 0.3
#define M_SPEC 0.32
#define M_SHINE 48.0
#define M_FRES 0.22
#define M_BOUNCE 0.18
#define LACE_PW 2.7
#define LACE_PH 3.6
#define LACE_CELL 0.62
#define LACE_LINE 0.1
#define LACE_FRAME 0.11
#define LACE_GAP 0.38
global uniform vec3 bjs_eye;
global uniform float bjs_time;
uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)
uniform float layerPush = 0.08;
#define camPos bjs_eye
#define eye bjs_eye
uniform vec3 sunDir;
uniform vec3 sunColour;
uniform vec3 skyColour;
uniform vec3 groundColour;
uniform vec3 fogColour;
uniform float fogDensity;
uniform float night;
uniform float stone;
uniform float flood;
uniform float marine;
uniform sampler2D rockTex : filter_linear_mipmap_anisotropic, repeat_enable;
varying vec3 vNormal;
varying vec4 vColour;
varying float vDepth;
varying vec3 vView;
varying vec3 vWorld;
varying float vSurface;
varying vec2 vUV;
vec3 bjs_lin(vec3 c) { c = clamp(c, 0.0, 1.0); return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
vec2 bjs_v2(float a) { return vec2(a); }
vec2 bjs_v2(vec2 a) { return a; }
vec2 bjs_v2(vec3 a) { return a.xy; }
vec2 bjs_v2(vec4 a) { return a.xy; }
vec2 bjs_v2(ivec2 a) { return vec2(a); }
vec2 bjs_v2(uvec2 a) { return vec2(a); }
vec3 bjs_v3(float a) { return vec3(a); }
vec3 bjs_v3(vec3 a) { return a; }
vec3 bjs_v3(vec4 a) { return a.xyz; }
vec3 bjs_v3(ivec3 a) { return vec3(a); }
vec4 bjs_v4(float a) { return vec4(a); }
vec4 bjs_v4(vec4 a) { return a; }
vec4 bjs_v4(ivec4 a) { return vec4(a); }
vec4 bjs_push(vec4 c, float layer, float push, mat4 P, mat4 IP) { if (layer >= 2.5) return c; float s = 1.0 + (2.0 - min(layer, 2.0)) * push; vec4 v = IP * c; return P * vec4(v.xyz / v.w * s, 1.0); }
float hash2(vec2 p) {
vec3 p3 = fract(bjs_v3(p.xyx) * 0.1031);
p3 += dot(p3, p3.yzx + 33.33);
return fract((p3.x + p3.y) * p3.z);
}
float vnoise(vec2 p) {
vec2 i = floor(p);
vec2 f = fract(p);
f = f * f * (3.0 - 2.0 * f);
return mix(mix(hash2(i), hash2(i + vec2(1.0, 0.0)), f.x), mix(hash2(i + vec2(0.0, 1.0)), hash2(i + vec2(1.0, 1.0)), f.x), f.y);
}
vec3 aged(vec3 c, vec2 p, vec2 blk, float fy, float near) {
c *= 1.0 + (hash2(blk + 7.3) - 0.5) * 2.0 * A_BLOCK * near;
c = mix(c, c * vec3(0.99, 1.0, 1.04) * (1.0 + A_NEW), step(1.0 - A_NEW_ODDS, hash2(blk * 1.7 + 3.1)) * near);
float bed = vnoise(p / vec2(2.6, 0.8)) * 0.6 + vnoise(p / vec2(0.9, 0.35)) * 0.4 - 0.5;
c *= 1.0 + 2.0 * A_MOTTLE * bed;
c *= 1.0 + vec3(1.0, 0.2, -1.0) * (2.0 * A_HUE * (vnoise(p / 4.3 + 11.0) - 0.5));
float crust = smoothstep(A_SOOT_COVER, A_SOOT_COVER + 0.2, vnoise(p / vec2(3.0, 5.0) + 23.0)) * (0.35 + 0.65 * vnoise(vec2(p.x / 0.7, p.y / 6.0) + 9.0));
c = mix(c, mix(c, bjs_v3(dot(c, bjs_v3(0.333))), 0.3) * (1.0 - A_SOOT), crust);
c *= 1.0 + A_EDGE * near * (smoothstep(0.86, 0.95, fy) - smoothstep(0.14, 0.05, fy));
return c;
}
vec3 agedRender(vec3 c, vec2 p) {
c *= 1.0 + 1.4 * A_MOTTLE * (vnoise(p / vec2(3.0, 1.4)) - 0.5);
c *= 1.0 + vec3(1.0, 0.2, -1.0) * (2.0 * A_HUE * (vnoise(p / 4.3 + 11.0) - 0.5));
c *= 1.0 - 0.6 * A_SOOT * smoothstep(A_SOOT_COVER, A_SOOT_COVER + 0.25, vnoise(p / vec2(4.0, 7.0) + 31.0));
return c;
}
vec3 dressed(vec3 c, vec3 n) {
float lum = dot(c, vec3(0.3, 0.59, 0.11));
float sat = max(c.r, max(c.g, c.b)) - min(c.r, min(c.g, c.b));
float pale = smoothstep(0.55, 0.75, lum) * (1.0 - smoothstep(0.1, 0.22, sat));
if (pale <= 0.0) return c;
vec3 an = abs(n);
float along = an.x > an.z ? vWorld.z : vWorld.x;
float y = vWorld.y;
vec2 pl = vWorld.xz;
float tone = 1.0;
float joint = 0.0;
vec2 blk = bjs_v2(0.0);
float fy = 0.5;
if (an.y < 0.7) {
float row = floor(y / 0.55);
float u = along / 1.1 + 0.5 * mod(row, 2.0);
    
float dy = abs(fract(y / 0.55) - 0.5) * 0.55;
float du = abs(fract(u) - 0.5) * 1.1;
float edge = max(smoothstep(0.255, 0.268, dy), smoothstep(0.535, 0.548, du));
    
joint = edge * (1.0 - smoothstep(35.0, 70.0, vDepth));
tone = 0.97 + 0.06 * hash2(vec2(row, floor(u)));
pl = vec2(along, y);
blk = vec2(row, floor(u));
fy = fract(y / 0.55);
}
float vein = vnoise(pl * 1.7) * 0.6 + vnoise(pl * 6.0) * 0.4;
  
vec3 lime = c * vec3(1.0, 0.985, 0.955) * tone * (0.975 + 0.05 * vein);
lime *= 1.0 - 0.16 * joint;
lime = aged(lime, pl, blk, fy, (1.0 - smoothstep(35.0, 70.0, vDepth)) * step(an.y, 0.7));
return mix(c, lime, pale);
}
float nearFade(float a, float b) { return 1.0 - smoothstep(a, b, vDepth);
}
vec2 faceCoords(vec3 n) {
if (abs(n.y) > 0.7) return vWorld.xz;
vec2 t = normalize(vec2(-n.z, n.x));
return vec2(dot(vWorld.xz, t), vWorld.y);
}
vec3 skyReflect(vec3 n) {
vec3 r = reflect(normalize(vView), n);
  
vec3 skyTop = skyColour * 1.15;
vec3 skyLow = mix(skyColour, fogColour, 0.6) * 1.1;
vec3 sky = mix(skyLow, skyTop, clamp(r.y * 1.6, 0.0, 1.0));
float city = smoothstep(0.12, -0.02, r.y);
vec3 townband = mix(vec3(0.34, 0.35, 0.37), vec3(0.2, 0.21, 0.23), clamp(-r.y * 3.0, 0.0, 1.0));
vec3 col = mix(sky, townband, city);
  
float g = pow(max(dot(r, -normalize(sunDir)), 0.0), 60.0);
return col + sunColour * g * 1.4;
}
vec3 mirrorTile(vec2 cell, vec3 n, vec3 tt, vec3 bt, vec3 c) {
float r1 = hash2(cell);
float r2 = hash2(cell + 7.0);
float r3 = hash2(cell + 23.0);
vec3 nb = normalize(n + tt * (r1 - 0.5) * 0.8 + bt * (r2 - 0.5) * 0.8);
float polished = step(0.64, r3);
vec3 matt = c * (0.5 + 0.6 * r1);
return mix(matt, skyReflect(nb) * 0.8, polished * 0.92);
}
float lvGroove(float d, float c, float w) { return 1.0 - smoothstep(0.0, w, abs(d - c));
}
float lvBead(float d, float c, float w) { float x = (d - c) / w;
return sqrt(max(0.0, 1.0 - x * x));
}
float lvSpiral(vec2 q, vec2 o, float R, float w, float tw) {
vec2 d = q - o;
float r = length(d);
float k = R / 2.3;
float ph = fract(tw * atan(d.y, d.x) / 6.2832 - r / k);
float s = 1.0 - smoothstep(0.35 * w, 0.6 * w, abs(ph - 0.5) * k);
float eye_l = 1.0 - smoothstep(0.7 * w, 1.1 * w, r);
return max(s * (1.0 - smoothstep(0.85 * R, R, r)), eye_l);
}
float lvRinceau(vec2 q, float P, float hh) {
float x = q.x / P;
float cell = floor(x);
float sd = mod(cell, 2.0) < 0.5 ? 1.0 : -1.0;
float sy = 0.4 * hh * sin(3.1416 * x);
float slope = 0.4 * hh * 3.1416 / P * cos(3.1416 * x);
float w = clamp(0.09 * hh, 0.012, 0.05);
float stem = 1.0 - smoothstep(0.5 * w, w, abs(q.y - sy) / sqrt(1.0 + slope * slope));
float R = min(0.42 * P, 0.62 * hh);
float sc = lvSpiral(q, vec2((cell + 0.55) * P, -sd * 0.38 * hh), R, w, sd);
vec2 lf = (q - vec2((cell + 0.2) * P, sy - sd * 0.25 * hh)) / vec2(0.22 * P, 0.12 * hh + 0.01);
float leaf = sqrt(max(0.0, 1.0 - dot(lf, lf))) * (0.75 + 0.25 * sin(lf.x * 9.0));
return max(max(stem * 0.85, sc), leaf * 0.9);
}
float lvAshlar(vec2 p) {
float row = floor(p.y / LV_COURSE);
float L = LV_BLOCK * (0.7 + 0.6 * hash2(vec2(row, 3.1)));
float u = p.x / L + hash2(vec2(row, 9.7));
float fy = fract(p.y / LV_COURSE);
float dy = min(fy, 1.0 - fy) * LV_COURSE;
float dx = min(fract(u), 1.0 - fract(u)) * L;
return smoothstep(0.0, LV_JOINT, min(dx, dy));
}
float lvHeight(float k, vec2 q, vec2 p, vec2 sz) {
float m = min(min(q.x, sz.x - q.x), min(q.y, sz.y - q.y));
if (k < 0.5) return lvAshlar(p);
if (k < 1.5) {
float L = 1.15;
float u = (q.x + hash2(vec2(floor(p.y / 0.6), 4.0)) * L) / L;
m = min(m, min(fract(u), 1.0 - fract(u)) * L);
vec2 w = q / LV_VERM;
float f = vnoise(w) * 0.65 + vnoise(w * 2.3 + 5.0) * 0.35;
float worms = smoothstep(0.08, 0.2, abs(fract(f * 3.0) - 0.5));
return smoothstep(0.0, 0.015, m) * mix(1.0, 0.3 + 0.7 * worms, smoothstep(0.03, 0.045, m));
}
if (k < 2.5) {
vec2 c = q - 0.5 * sz;
float h = sz.y > sz.x ? lvRinceau(vec2(q.y, c.x), clamp(0.95 * sz.x, 0.35, 0.9), 0.45 * sz.x) : lvRinceau(vec2(q.x, c.y), clamp(0.95 * sz.y, 0.35, 0.9), 0.45 * sz.y);
return mix(LV_FIELD, 1.0, h) * smoothstep(0.0, 0.03, m) + (1.0 - smoothstep(0.0, 0.03, m));
}
if (k < 3.5) {
vec2 c = (q - 0.5 * sz) / (0.5 * max(min(sz.x, sz.y), 0.05));
float r = length(c);
float a = atan(c.y, c.x);
float pet = 0.5 + 0.42 * abs(cos(a * 4.0));
float rose = (1.0 - smoothstep(pet - 0.12, pet, r)) * (0.55 + 0.45 * abs(cos(a * 8.0)) * r);
return max(0.2 + 0.8 * rose, 1.0 - smoothstep(0.16, 0.22, r));
}
  
float h = 0.8 + 0.2 * smoothstep(0.0, 0.02, m) - 0.35 * lvGroove(m, 0.05, 0.012) + 0.25 * lvBead(m, 0.1, 0.028) - 0.3 * lvGroove(m, 0.155, 0.012);
float inner = smoothstep(0.17, 0.2, m);
if (sz.y < 1.3 && sz.x > 2.5 * sz.y && sz.y > 0.3) {
float zh = sz.y - 0.4;
float fr;
if (zh < 0.32) {
vec2 e = vec2(fract(p.x / LV_EGG) - 0.5, (q.y - 0.5 * sz.y) / max(zh, 0.05));
float egg = sqrt(max(0.0, 1.0 - dot(e / vec2(0.3, 0.4), e / vec2(0.3, 0.4))));
float shell = lvGroove(length(e / vec2(0.3, 0.4)), 1.18, 0.12);
float dart = (1.0 - smoothstep(0.02, 0.05, abs(abs(e.x) - 0.5))) * (1.0 - smoothstep(0.2, 0.45, e.y + 0.1));
fr = max(max(egg, shell * 0.8), dart * 0.8);
} else {
fr = lvRinceau(vec2(p.x, q.y - 0.5 * sz.y), LV_SCROLL * max(1.0, zh * 1.4), 0.5 * zh);
}
h = mix(h, mix(0.2, 1.0, fr), inner);
} else if (m > 0.35) {
vec2 g = q / 0.9;
vec2 cl = floor(g);
float tw = mod(cl.x + cl.y, 2.0) < 0.5 ? 1.0 : -1.0;
h = mix(0.25, 1.0, lvSpiral(fract(g), bjs_v2(0.5), 0.47, 0.06, tw)) * smoothstep(0.35, 0.4, m) + h * (1.0 - smoothstep(0.35, 0.4, m));
}
return h;
}
vec3 louvre(vec3 c, vec3 n, vec2 p, inout vec3 gBump) {
float k = ceil(-vUV.x / 10000.0) - 1.0;
float A = vUV.x + (k + 1.0) * 10000.0;
float wd = floor(A / 100.0 + 0.0005);
float hd = floor(vUV.y / 100.0 + 0.0005);
vec2 q = vec2(A - 100.0 * wd, vUV.y - 100.0 * hd);
vec2 sz = vec2(wd, hd) * 0.1;
bool vert = abs(n.y) < 0.7;
  
float row = floor(p.y / LV_COURSE);
vec2 blk = vec2(row, floor(p.x / LV_BLOCK + hash2(vec2(row, 9.7))));
c *= 1.0 - LV_SPECK * step(0.92, hash2(floor(p * 40.0))) * nearFade(5.0, 14.0);
  
c *= 1.0 + LV_TONE * (hash2(blk + 7.3) - 0.5) * nearFade(25.0, 80.0);
c *= 1.0 + LV_MOTTLE * (vnoise(p / vec2(2.4, 0.9)) * 0.6 + vnoise(p / vec2(0.7, 0.3)) * 0.4 - 0.5);
float fd = nearFade(LV_NEAR, LV_FAR);
  
float mean = k < 0.5 ? 1.0 : k < 1.5 ? 0.82 : k < 2.5 ? 0.75 : k < 3.5 ? 0.7 : 0.9;
if (fd <= 0.0 || !vert) return c * (1.0 - LV_CAVITY * (1.0 - mean) * (vert ? 1.0 : 0.0));
const float E_l = 0.006;
float h = lvHeight(k, q, p, sz);
float hu = lvHeight(k, q + vec2(E_l, 0.0), p + vec2(E_l, 0.0), sz);
float hv = lvHeight(k, q + vec2(0.0, E_l), p + vec2(0.0, E_l), sz);
  
float jf = k < 0.5 ? 0.5 * nearFade(8.0, 26.0) : 1.0;
vec2 t2 = normalize(vec2(-n.z, n.x));
vec3 T = vec3(t2.x, 0.0, t2.y);
vec2 sl = (vec2(hu, hv) - h) / E_l * LV_DEPTH * fd * (k < 0.5 ? LV_WALL_BUMP * jf : 1.0);
gBump = normalize(n - sl.x * T - sl.y * vec3(0.0, 1.0, 0.0)) - n;
float cav = mix(1.0 - LV_CAVITY * (1.0 - mean), 1.0 - LV_CAVITY * (1.0 - h) * (k < 0.5 ? LV_JOINT_DARK / LV_CAVITY * 2.0 * jf : 1.0), fd);
return c * cav;
}
vec3 surfaceLook(vec3 c, vec3 n, float sid, inout float gEmit, inout vec3 gBump) {
vec2 p = faceCoords(n);
float vert = abs(n.y) < 0.7 ? 1.0 : 0.0;
if (sid > 23.5) {
    
    
return c * (1.0 + 2.0 * H_MOTTLE * (vnoise(vWorld.xz * 3.0 + vWorld.y * 2.0) - 0.5));
}
if (sid > 22.5) return c;

if (sid > 21.5) {
    
    
    
    
    
const float SETT_W = 0.15, SETT_D = 0.15;
vec2 q = vec2(p.x / SETT_W, p.y / SETT_D);
q.x += 0.5 * mod(floor(q.y), 2.0);
vec2 cell = floor(q);
vec2 f = fract(q) - 0.5;
float joint = smoothstep(0.38, 0.47, max(abs(f.x) * 0.93, abs(f.y)));
float tone = 0.78 + 0.4 * hash2(cell + 3.0);
float dome = 1.0 - 0.18 * dot(f, f);
vec3 col = mix(c * tone * dome, c * 0.42, joint);
return mix(c, col, nearFade(30.0, 90.0));
}
if (sid > 20.5) {
    
    
    
vec2 q = vec2(p.x / 0.05, p.y / 0.042);
q.x += 0.5 * mod(floor(q.y), 2.0);
vec2 cell = floor(q);
vec2 f = fract(q) - 0.5;
vec2 jit = vec2(hash2(cell + 7.0), hash2(cell + 13.0)) - 0.5;
f -= jit * 0.25;
float body = 1.0 - smoothstep(0.36, 0.46, max(abs(f.x) * 1.05, abs(f.y + 0.06) * 1.25));
float r = hash2(cell + 29.0);
float k = hash2(cell + 53.0);
vec3 brass = mix(vec3(0.74, 0.6, 0.32), vec3(0.85, 0.74, 0.46), k);
vec3 steel = vec3(0.64, 0.65, 0.66) * (0.8 + 0.3 * k);
vec3 rust = mix(vec3(0.42, 0.3, 0.2), vec3(0.55, 0.42, 0.3), k);
vec3 bright = k < 0.2 ? vec3(0.78, 0.18, 0.16) : k < 0.4 ? vec3(0.9, 0.5, 0.62) : k < 0.6 ? vec3(0.22, 0.38, 0.72) : k < 0.8 ? vec3(0.26, 0.56, 0.3) : vec3(0.92, 0.88, 0.8);
vec3 lock = r < 0.45 ? brass : r < 0.7 ? steel : r < 0.84 ? rust : bright;
lock *= 0.85 + 0.3 * (0.5 - f.y);
vec3 col = mix(c * 0.35, lock, body);
return mix(c, col, nearFade(25.0, 70.0));
}
if (sid > 19.5) {
    
    
    
    
vec2 q = p / 0.55;
vec2 cell = floor(q);
float best = 9.0;
float second = 9.0;
vec2 pick = bjs_v2(0.0);
for (float dx = -1.0;
dx < 1.5;
dx += 1.0) {
for (float dz = -1.0;
dz < 1.5;
dz += 1.0) {
vec2 o = cell + vec2(dx, dz);
vec2 at = o + vec2(hash2(o), hash2(o + 17.0));
float d = length(q - at);
if (d < best) { second = best;
best = d;
pick = o;
} else if (d < second) { second = d;
}
}
}
float r = hash2(pick + 41.0);
float tone = r < 0.65 ? 0.96 + 0.08 * hash2(pick + 3.0) : r < 0.9 ? 0.72 + 0.1 * hash2(pick + 5.0) : 0.5;
float joint = 1.0 - smoothstep(0.04, 0.1, second - best);
float near = nearFade(40.0, 110.0);
vec3 tile = c * tone * (1.0 - 0.28 * joint);
return mix(c * 0.9, tile, near);
}
if (sid > 18.5) {
    
    
    
    
    
    
vec2 id = floor(vUV + 0.001);
vec2 q = fract(vUV);
vec2 d = abs(q - 0.5);
float sq = max(d.x, d.y);
float open = 0.8 + 0.4 * hash2(id);
float near = nearFade(45.0, 150.0);
float mid = nearFade(110.0, 320.0);
vec3 dark = vec3(0.1, 0.14, 0.19);
float big = 1.0 - smoothstep(0.15 * open, 0.165 * open, length(q - 0.5));
float frameSq = step(abs(sq - 0.214), 0.016) * mid;
vec2 g = q * 7.0;
vec2 cell = floor(g);
vec2 f = fract(g) - 0.5;
vec2 cd = abs(cell - 3.0);
float ring = max(cd.x, cd.y);
float centre = step(ring, 1.5);
float medium = step(1.5, ring) * step(ring, 2.5) * max(step(1.5, min(cd.x, cd.y)), step(min(cd.x, cd.y), 0.5));
float rad = min(mix(0.22, 0.34, medium) * open, 0.35);
float rr = length(f);
float show = (1.0 - centre) * mix(near, mid, medium);
float hole = (1.0 - smoothstep(rad - 0.05, rad + 0.05, rr)) * show;
float lip = (1.0 - smoothstep(rad + 0.04, rad + 0.1, rr)) * show;
float bars = step(0.45, max(abs(f.x), abs(f.y))) * (1.0 - centre) * near;
float frame = step(0.47, sq);
vec3 m = c * (0.96 + 0.08 * hash2(id + 3.0));
m = mix(m, c * 1.12, lip);
m = mix(m, c * 0.82, bars);
m = mix(m, c * 1.2, frameSq);
m = mix(m, c * 0.88, frame);
float aperture = max(hole, big);
m = mix(m, dark, aperture);
    
float facing = max(dot(n, -normalize(vView)), 0.0);
m = mix(m, skyReflect(n), (0.1 + 0.35 * pow(1.0 - facing, 3.0)) * 0.35);
    
gEmit = aperture * night * 0.6;
return m;
}
if (sid > 17.5) {
    
    
    
    
    
vec3 tt = abs(n.y) > 0.7 ? vec3(1.0, 0.0, 0.0) : normalize(vec3(-n.z, 0.0, n.x));
vec3 bt = cross(n, tt);
float near = nearFade(70.0, 180.0);
float mid = nearFade(260.0, 700.0);
vec3 fine = mirrorTile(floor(p / 0.45), n, tt, bt, c);
vec3 coarse = mirrorTile(floor(p / 1.4) + 101.0, n, tt, bt, c);
float facing = max(dot(n, -normalize(vView)), 0.0);
vec3 mean = mix(c * 0.9, skyReflect(n) * 0.6, 0.3 + 0.3 * pow(1.0 - facing, 2.0));
return mix(mean, mix(coarse, fine, near), max(near, mid * 0.85));
}
if (sid > 16.5) {
    
    
vec2 q = p / 0.22;
vec2 cell = floor(q);
float best = 9.0;
float pick = 0.0;
for (float dx = -1.0;
dx < 1.5;
dx += 1.0) {
for (float dz = -1.0;
dz < 1.5;
dz += 1.0) {
vec2 o = cell + vec2(dx, dz);
vec2 at = o + vec2(hash2(o), hash2(o + 17.0));
float d = length(q - at);
if (d < best) { best = d;
pick = hash2(o + 41.0);
}
}
}
vec3 leaf = vec3(0.045, 0.1, 0.035) * (0.7 + 0.7 * vnoise(p * 7.0));
float bloom = (1.0 - smoothstep(0.34, 0.5, best)) * step(0.22, pick);
vec3 near = mix(leaf, c * (0.8 + 0.5 * pick), bloom);
vec3 far = mix(leaf, c, 0.62) * (0.85 + 0.3 * vnoise(p * 0.9));
return mix(far, near, nearFade(25.0, 80.0));
}
if (sid > 15.5) {
    
    
    
vec2 w = vWorld.xz + vWorld.y * vec2(0.83, 0.57);
float clump = vnoise(w * 0.8 + 3.0) * 0.55 + vnoise(w * 2.1) * 0.45;
float cavity = smoothstep(0.58, 0.8, vnoise(w * 4.3 + 11.0));
float small = vnoise(w * 11.0) * 0.55 + vnoise(w * 27.0) * 0.45;
float tip = smoothstep(0.72, 0.86, vnoise(w * 19.0 + 5.0));
float fine = nearFade(30.0, 110.0);
float tone = 0.58 + 0.9 * clump - 0.42 * cavity + fine * (0.6 * (small - 0.5) + 0.3 * tip);
return c * tone;
}
if (sid < 1.5) {
if (vUV.x < -5000.0) return louvre(c, n, p, gBump);
    
float row = floor(p.y / 0.55);
float u = p.x / 1.1 + 0.5 * mod(row, 2.0);
float edge = max(smoothstep(0.455, 0.49, abs(fract(p.y / 0.55) - 0.5)), smoothstep(0.475, 0.498, abs(fract(u) - 0.5))) * vert;
float tone = 0.95 + 0.1 * hash2(vec2(row, floor(u)));
float vein = vnoise(p * 1.7) * 0.6 + vnoise(p * 6.0) * 0.4;
return aged(c * tone * (0.97 + 0.06 * vein) * (1.0 - 0.18 * edge * nearFade(35.0, 70.0)), p, vec2(row, floor(u)), fract(p.y / 0.55), nearFade(35.0, 70.0) * vert);
}
if (sid < 2.5) {
    
float row = floor(p.y / 0.086);
float u = p.x / 0.24 + 0.5 * mod(row, 2.0);
float mortar = max(step(0.4, abs(fract(p.y / 0.086) - 0.5)), step(0.455, abs(fract(u) - 0.5))) * vert;
float tone = 0.84 + 0.28 * hash2(vec2(row, floor(u)));
float near = nearFade(18.0, 40.0);
vec3 b = c * mix(0.97, tone, near);
    
b *= 1.0 - 0.05 * (1.0 - near) * nearFade(40.0, 90.0) * step(0.3, abs(fract(p.y / 0.35) - 0.5));
return mix(b, vec3(0.7, 0.68, 0.63), mortar * 0.8 * near);
}
if (sid < 3.5) {
    
float edge = max(step(0.485, abs(fract(p.y / 0.9) - 0.5)), step(0.49, abs(fract(p.x / 1.5) - 0.5))) * vert * nearFade(30.0, 60.0);
float speck = (hash2(floor(p * 40.0)) - 0.5) * 0.16 * nearFade(8.0, 20.0);
float tone = 0.94 + 0.1 * hash2(floor(vec2(p.x / 1.5, p.y / 0.9)));
vec3 g = c * (tone + speck) * (1.0 - 0.25 * edge);
float fres = pow(1.0 - max(dot(n, -normalize(vView)), 0.0), 3.0) * 0.35;
return mix(g, skyReflect(n) * 0.8, fres);
}
if (sid < 4.5) {
    
float edge = max(step(0.47, abs(fract(p.y / 0.45) - 0.5)), step(0.475, abs(fract(p.x / 0.6 + 0.5 * mod(floor(p.y / 0.45), 2.0)) - 0.5))) * vert * nearFade(20.0, 45.0);
float tone = 0.96 + 0.07 * hash2(floor(vec2(p.x / 0.6, p.y / 0.45)));
vec3 t = c * tone * (1.0 - 0.12 * edge);
float fres = pow(1.0 - max(dot(n, -normalize(vView)), 0.0), 4.0) * 0.22;
return mix(t, skyReflect(n), fres);
}
if (sid < 5.5) {
    
float edge = max(step(0.49, abs(fract(p.y / 1.8) - 0.5)), step(0.492, abs(fract(p.x / 3.0) - 0.5))) * vert * nearFade(40.0, 80.0);
float streak = vnoise(vec2(p.x * 2.5, p.y * 0.15)) * vert;
float blot = vnoise(p * 0.6);
return c * (0.9 + 0.08 * blot) * (1.0 - 0.1 * streak) * (1.0 - 0.2 * edge);
}
if (sid < 6.5) {
    
float facing = max(dot(n, -normalize(vView)), 0.0);
float fres = 0.3 + 0.6 * pow(1.0 - facing, 3.0);
vec3 refl = skyReflect(n);
    
vec2 cell = floor(vec2(p.x / 1.5, p.y / 3.6));
float tilt = 0.9 + 0.2 * hash2(cell);
vec3 g = mix(c, refl * tilt, fres);
    
    
vec2 room = floor(vUV + 0.001) + floor(n.xz * 7.0) * 13.0;
gEmit = step(0.64, hash2(room + 17.0)) * night * vert * 0.9;
return g;
}
if (sid < 7.5) {
    
float seam = step(0.46, abs(fract(p.x / 0.6) - 0.5)) * vert * nearFade(20.0, 45.0);
float facing = max(dot(n, -normalize(vView)), 0.0);
vec3 m = c * (0.92 + 0.12 * facing) * (1.0 - 0.2 * seam);
return mix(m, skyReflect(n), 0.18 * pow(1.0 - facing, 2.0));
}
if (sid < 8.5) {
    
float grain = (vnoise(p * 9.0) - 0.5) * 0.08 * nearFade(15.0, 35.0) + (vnoise(p * 1.3) - 0.5) * 0.06;
return agedRender(c * (1.0 + grain), p);
}
if (sid < 9.5) {
    
float streak = vnoise(vec2(p.x * 4.0, p.y * 0.3));
float blotch = vnoise(p * 2.0);
return mix(c, c * vec3(0.55, 0.62, 0.6), 0.35 * streak) * (0.92 + 0.12 * blotch);
}
if (sid < 10.5) {
    
float row = floor(p.y / 0.3);
float u = p.x / 0.25 + 0.5 * mod(row, 2.0);
float shade = smoothstep(0.0, 0.3, fract(p.y / 0.3)) * 0.2 + 0.8;
return c * shade * (0.9 + 0.2 * hash2(vec2(row, floor(u)))) * mix(1.0, 0.95, nearFade(20.0, 50.0));
}
if (sid > 14.5) {
    
    
    
    
    
vec2 cell = floor(vec2(p.x / 1.5, p.y / 1.65));
vec2 q = vec2(fract(p.x / 1.5), fract(p.y / 1.65));
float near = nearFade(25.0, 60.0);
float joint = max(step(0.97, q.x), step(0.972, q.y)) * vert * near;
vec3 tangent = vec3(-n.z, 0.0, n.x);
vec3 nb = normalize(n + tangent * (hash2(cell) - 0.5) * 0.16 * vert + vec3(0.0, (hash2(cell + 7.0) - 0.5) * 0.14 * vert, 0.0));
float facing = max(dot(n, -normalize(vView)), 0.0);
float fres = 0.42 + 0.4 * pow(1.0 - facing, 3.0);
float lum = max(dot(c, vec3(0.3, 0.59, 0.11)), 0.05);
vec3 refl = skyReflect(nb) * mix(bjs_v3(1.0), c / lum, 0.6) * (0.75 + 0.5 * lum);
    
vec3 m = mix(c * (0.96 + 0.08 * hash2(cell + 3.0)), refl, fres * mix(1.0, 0.22, smoothstep(0.45, 0.8, lum)));
return m * (1.0 - 0.4 * joint);
}
if (sid > 13.5) {
    
    
float row = floor(p.y / 0.22);
float along = p.x + hash2(vec2(row, 3.1)) * 2.4;
float seg = floor(along / 2.4);
float tone = 0.78 + 0.34 * hash2(vec2(row, seg));
float gap = smoothstep(0.0, 0.06, fract(p.y / 0.22)) * smoothstep(0.0, 0.015, fract(along / 2.4));
float grain = 0.94 + 0.06 * sin(along * 9.0 + row * 2.3);
return c * mix(1.0, tone * grain * (0.55 + 0.45 * gap), nearFade(30.0, 90.0));
}
if (sid > 12.5) {
    
    
vec2 q = p + vec2(vnoise(p * 1.1), vnoise(p * 1.1 + 7.3)) * 0.5;
float leaf = vnoise(q * 9.0);
float sheen = vnoise(q * 21.0 + 3.1);
float clump = vnoise(p * 0.8 + 2.7);
float near = nearFade(12.0, 32.0);
float gap = smoothstep(0.34, 0.12, leaf) * near;
vec3 tint = mix(c * vec3(0.84, 1.0, 0.86), c * vec3(1.14, 1.1, 0.82), clump);
return tint * (0.86 + (0.3 * sheen + 0.16 * leaf - 0.23) * near) * (1.0 - 0.5 * gap);
}
if (sid > 11.5) {
    
    
vec3 w = pow(abs(n), bjs_v3(4.0));
w /= (w.x + w.y + w.z);
vec3 q = vWorld / 4.0;
vec3 r = texture(rockTex, q.zy).rgb * w.x + texture(rockTex, q.xz).rgb * w.y + texture(rockTex, q.xy).rgb * w.z;
vec3 q2 = vWorld / 13.0 + 0.37;
vec3 r2 = texture(rockTex, q2.zy).rgb * w.x + texture(rockTex, q2.xz).rgb * w.y + texture(rockTex, q2.xy).rgb * w.z;
vec3 rock = mix(r, r2, 0.4);
rock = mix(bjs_v3(dot(rock, bjs_v3(0.333))), rock, 0.3);
return c * rock * 1.8;
}
  
float board = fract(p.y / 0.15);
return c * (0.93 + 0.07 * smoothstep(0.0, 0.25, board)) * mix(1.0, 0.95 + 0.1 * hash2(vec2(floor(p.y / 0.15), floor(p.x / 4.0))), nearFade(15.0, 40.0));
}
vec3 marineLook(vec3 c, vec3 n, float h) {
float lum = dot(c, vec3(0.3, 0.59, 0.11));
c = mix(bjs_v3(lum), c, M_SAT);
c *= mix(1.0, M_WHITE, smoothstep(0.6, 0.92, lum));
float near = nearFade(40.0, 140.0);
float vert = step(abs(n.y), 0.7);
vec2 p = faceCoords(n);
c *= 1.0 + 2.0 * M_MOTTLE * (vnoise(p * vec2(0.3, 0.6) + n.xz * 5.0) - 0.5);
float streak = smoothstep(0.6, 0.9, vnoise(vec2(p.x * 4.5, p.y * 0.18)) * (0.55 + 0.45 * vnoise(p * 0.4 + 3.7))) * vert * near;
streak *= 0.4 + 0.6 * (1.0 - smoothstep(0.5, 3.5, h));
c = mix(c, c * M_RUST, streak * 0.35) * (1.0 - M_STREAK * streak);
float edge = M_LINE * (0.6 + 0.8 * vnoise(vec2(p.x * 1.3, 5.0)));
float wl = (1.0 - smoothstep(edge * 0.55, edge, h)) * vert;
c = mix(c, mix(c, M_GRIME, 0.55) * 0.75, wl);
if (n.y > 0.7) c *= 1.0 + 2.0 * M_SCUFF * (vnoise(vWorld.xz * 1.4) - 0.5) * near;
return c;
}
float bayer2(vec2 a) { a = floor(a);
return fract(dot(a, vec2(0.5, a.y * 0.75)));
}
float bayer4(vec2 a) { return bayer2(0.5 * a) * 0.25 + bayer2(a);
}
float laceKeep(vec2 uv) {
vec2 m = vec2(uv.x + 2.0, fract(uv.y)) * vec2(LACE_PW, LACE_PH);
float seed = floor(uv.y) * 7.31 + 1.7;
vec2 q = m / LACE_CELL * vec2(1.0, 0.8);
vec2 cell = floor(q);
float best = 9.0, second = 9.0;
for (float dx = -1.0;
dx < 1.5;
dx += 1.0) {
for (float dz = -1.0;
dz < 1.5;
dz += 1.0) {
vec2 o = cell + vec2(dx, dz);
vec2 at = o + 0.1 + 0.8 * vec2(hash2(o + seed), hash2(o + seed + 17.0));
float d = length(q - at);
if (d < best) { second = best;
best = d;
} else if (d < second) { second = d;
}
}
}
float dl = 0.5 * (second - best) * LACE_CELL;
float df = min(min(m.x, LACE_PW - m.x), min(m.y, LACE_PH - m.y));
float px = 0.75 * max(fwidth(m.x), fwidth(m.y));
float wl = 0.5 * LACE_LINE, wf = 0.5 * LACE_FRAME;
float el = max(wl, px), ef = max(wf, px);
float gap = step(LACE_GAP, vnoise(m * 0.9 + seed));
return max(gap * step(dl, el) * wl / el, step(df, ef) * wf / ef);
}
void vertex() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  mat4 bjs_M = bjs_S * MODEL_MATRIX * bjs_S;
  mat4 world = mat4(1.0);
  vec4 world0 = bjs_M[0]; vec4 world1 = bjs_M[1]; vec4 world2 = bjs_M[2]; vec4 world3 = bjs_M[3];
  mat4 view = bjs_S * VIEW_MATRIX * bjs_S; mat4 projection = PROJECTION_MATRIX * bjs_S;
  mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_S;
  mat4 bjs_R = VIEW_MATRIX; bjs_R[3] = vec4(0.0, 0.0, 0.0, 1.0); mat4 vpRel = PROJECTION_MATRIX * bjs_R * bjs_S;
  mat4 worldViewProjection = viewProjection * world; mat4 worldView = view * world;
  vec3 position = vec3(VERTEX.x, VERTEX.y, -VERTEX.z);
  vec3 normal = vec3(NORMAL.x, NORMAL.y, -NORMAL.z);
  vec4 instColor = INSTANCE_CUSTOM;
  vec4 color = CUSTOM0;
  vec4 bjs_pos = vec4(0.0);
  float gEmit = 0.0;
  vec3 gBump = bjs_v3(0.0);

mat4 W = mat4(world0, world1, world2, world3);
vec4 wp = W * vec4(position, 1.0);
vWorld = wp.xyz;
  
bjs_pos = vpRel * vec4(wp.xyz - camPos, 1.0);
vNormal = normalize(mat3(W) * normal);
  
  
  
float body = step(0.9, color.a);
vColour = vec4(mix(color.rgb, instColor.rgb, instColor.a * body), step(0.4, color.a) * (1.0 - body));
vView = normalize(wp.xyz - eye);
vDepth = bjs_pos.w;
vSurface = 0.0;
vUV = bjs_v2(0.0);

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  float gEmit = 0.0;
  vec3 gBump = bjs_v3(0.0);
  vec4 bjs_out = vec4(0.0);

vec3 n = normalize(vNormal);
 
if (vSurface > 22.5 && vSurface < 23.5) {
if (vUV.x < -0.5) {
if (bayer4(FRAGCOORD.xy) >= laceKeep(vUV)) discard;
} else {
float edgeOn = 1.0 - abs(dot(n, vView));
if (bayer4(FRAGCOORD.xy) > mix(0.3, 0.8, edgeOn * edgeOn)) discard;
}
}
  
vec3 base = vSurface > 0.5 ? surfaceLook(vColour.rgb, n, vSurface, gEmit, gBump) : marine > 0.5 ? marineLook(vColour.rgb, n, vUV.y) : stone > 0.5 ? dressed(vColour.rgb, n) : vColour.rgb;
  
  
vec3 nb = normalize(n + gBump);
float sunDot = dot(n, -normalize(sunDir));
float sun = max(sunDot, 0.0);
  
bool hide = vSurface > 23.5 && vSurface < 24.5;
sun = hide ? clamp((sunDot + H_WRAP) / (1.0 + H_WRAP), 0.0, 1.0) : marine > 0.5 ? clamp((sunDot + M_WRAP) / (1.0 + M_WRAP), 0.0, 1.0) : smoothstep(0.0, 0.02, sun - 0.5) * 0.55 + max(dot(nb, -normalize(sunDir)), 0.0) * 0.45;
float up = nb.y * 0.5 + 0.5;
vec3 lit = base * (mix(groundColour, skyColour, up) + sunColour * sun);
  
float rim = pow(1.0 - max(dot(n, -vView), 0.0), 3.0);
  
  
float lum = dot(vColour.rgb, vec3(0.3, 0.59, 0.11));
lit += skyColour * rim * (0.18 + 0.47 * lum) * (hide ? H_RIM : marine > 0.5 ? M_RIM : 1.0);
if (hide) {
    
vec3 V = -normalize(vView);
vec3 H = normalize(V - normalize(sunDir));
lit += sunColour * pow(max(dot(n, H), 0.0), H_SHINE) * mix(H_SPEC_WET, H_SPEC_DRY, smoothstep(0.1, 0.45, lum)) * step(0.0, sunDot);
}
if (marine > 0.5) {
vec3 V = -normalize(vView);
vec3 H = normalize(V - normalize(sunDir));
lit += sunColour * pow(max(dot(n, H), 0.0), M_SHINE) * M_SPEC * step(0.0, sunDot);
if (vSurface < 0.5) lit = mix(lit, skyReflect(n), M_FRES * pow(1.0 - max(dot(n, V), 0.0), 4.0));
lit += base * skyColour * M_BOUNCE * step(abs(n.y), 0.7) * (1.0 - smoothstep(0.0, 2.5, vUV.y));
}
 
if (flood > 0.5 && night > 0.0) {
float wall = 1.0 - abs(n.y);
float facing = 0.45 + 0.55 * max(dot(n, -vView), 0.0);
lit += base * vec3(1.0, 0.86, 0.66) * (0.55 * wall * facing * night);
}
  
lit = mix(lit, vColour.rgb * (1.0 + 1.4 * night), vColour.a * (0.35 + 0.65 * night));
  
if (gEmit > 0.0) {
float k = hash2(floor(vUV + 0.001) + floor(n.xz * 7.0) * 13.0 + 5.0);
vec3 room = k < 0.2 ? vec3(0.85, 0.92, 1.0) : mix(vec3(1.0, 0.78, 0.46), vec3(1.0, 0.9, 0.68), k);
lit = mix(lit, room * 1.1, gEmit);
}
float fog = 1.0 - exp(-vDepth * fogDensity);
bjs_out = vec4(mix(lit, fogColour, clamp(fog, 0.0, 1.0)), 1.0);

  ALBEDO = bjs_lin(bjs_out.rgb);
#ifdef BJS_GROUND
  ALPHA = 1.0;
#endif

}