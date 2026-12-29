// translated from Babylon (vertex:facade / fragment:facade) by godot-spike/tools/bjs2godot.mjs
shader_type spatial;
#ifdef BJS_GROUND
#ifdef BJS_GROUND_DEPTH
render_mode unshaded, cull_back, depth_draw_always;
#else
render_mode unshaded, cull_back, depth_draw_never;
#endif
#else
render_mode unshaded, cull_back;
#endif
#define FACADE_DETAIL 2
#define GRASS_DETAIL 2
#define GRASS_AREAS 0
#define PLAZA_AREAS 0
#define LITTER 1
#define LITTER_SITE 0
#define LITTER_WALLS 1
#define PAGE_ARRAY 0
#define SHOP_IM 1
#define NUM_BONE_INFLUENCERS 0
#define NUM_MORPH_INFLUENCERS 0
#define W_GRIME_H 1.15
#define W_GRIME_DARK 0.24
#define W_GRIME_DESAT 0.35
#define W_STREAK 0.11
#define W_PATCH 0.07
#define W_TONE 0.075
#define W_WARM 0.035
#define W_BOUNCE 0.20
#define W_BOUNCE_H 4.0
#define LT_ZONES 12
#define F_MOTTLE 0.065
#define F_HUE 0.03
#define F_COURSE 0.045
#define F_BLOCK 0.03
#define F_SOOT 0.14
#define F_SOOT_DESAT 0.3
#define F_SOOT_COVER 0.62
#define F_SOOT_ODDS 0.45
#define F_GRAIN 0.05
#define F_RELIEF 1.3
#define F_RELIEF_M 0.025
#define F_RELIEF_MAX 0.2
#define W_RECESS_STONE 0.20
#define W_RECESS_RENDER 0.10
#define W_RECESS_OTHER 0.10
#define W_REVEAL_SHADE 0.62
#define F_NEAR 40.0
#define SK_FREQ 5.0
#define SK_H0 0.05
#define SK_H1 0.17
#define SK_DARK 0.62
#define SK_COVER 0.85
#define SK_WIN_X 90.0
#define SK_WIN_Y 70.0
#define GLASS_BODY 2.2
#define GLASS_SKY_GAIN 1.5
#define GLASS_SKY_MIX 0.45
#define GLASS_PALE_GAIN 0.32
#define GLASS_PALE_LO 0.55
#define G_SHEER vec3(0.93, 0.91, 0.86)
#define G_SHEER_COVER 0.8
#define G_SUN_IN 0.55
#define G_BEHIND 0.8
#define G_DRAPE_W 0.22
#define G_BLIND vec3(0.86, 0.84, 0.79)
#define G_FOLDS 7.0
#define G_FOLD_AMP 0.1
#define G_SHOP_H 2.6
#define SHOP_LIGHT vec3(1.0, 0.86, 0.68)
#define SHOP_LIGHT_AMT 0.55
#define SHOP_GOODS 0.4
#define SHOP_GOODS_TOP 0.4
#define SHOP_REFL vec3(0.44, 0.40, 0.35)
#define SHOP_FRESNEL_MAX 0.42
#define SHOP_CELL_H 3.35
#define SHOP_SLOPE_H 2.4
#define G_F0 0.05
#define G_F0_COAT 0.14
#define G_F0_BLUE 0.20
#define G_TINT_SAT 0.62
#define G_JITTER 0.07
#define G_JITTER_ATLAS 0.035
#define G_F0_MIRROR 0.38
#define G_ATLAS vec2(8.0, 21.0)
#define G_ART 0.9375
#define ROOF_FINE_NEAR 22.0
#define ROOF_FINE_FAR 100.0
#define ROOF_SLOPE_STRETCH 1.35
#define ROOF_ZINC vec3(0.60, 0.64, 0.69)
#define ROOF_ZINC_SEAM 0.5
#define ROOF_ZINC_SEAM_DARK 0.17
#define ROOF_PATINA 0.12
#define ROOF_SHEEN_POW 26.0
#define ROOF_ZINC_SHEEN 0.16
#define ROOF_SLATE vec3(0.38, 0.41, 0.47)
#define ROOF_SLATE_H 0.24
#define ROOF_SLATE_W 0.32
#define ROOF_TILE vec3(0.68, 0.36, 0.25)
#define ROOF_TILE_KEEP 0.3
#define ROOF_TILE_W 0.26
#define ROOF_TILE_L 0.38
#define ROOF_TILE_VAR 0.2
#define ROOF_TAR vec3(0.56, 0.565, 0.58)
#define ROOF_COAT vec3(0.70, 0.72, 0.76)
#define ROOF_TAN vec3(0.62, 0.59, 0.53)
#define ROOF_COAT_ODDS 0.22
#define ROOF_TAN_ODDS 0.08
#define ROOF_FLAT_KEEP 0.12
#define ROOF_PATCH_AMT 0.32
#define ROOF_GRAIN 0.07
#define ROOF_PATCH_ODDS 0.78
#define ROOF_GUTTER 0.05
#define ROOF_GUTTER_DARK 0.45
#define IM_W 3.0
#define IM_H 3.2
#define IM_D 4.0
#define IM_DEPTH_VAR 3.0
#define IM_AMT 0.9
#define IM_LIGHT_DAY 0.35
#define SHOP_IM_FAR 70.0
#define SHOP_ROOM_H 3.400
#define SHOP_ROOM_D 6.000
#define SHOP_K 1.400
#define SHOP_MID 0.1833
#define SHOP_MID_H 1.0000
#define SHOP_SEG 5.0
#define SHOP_W_MIN 3.2
#define SHOP_W_MAX 8.0
#define SHOP_MIRROR 1.0
#define SHOP_LOD_K 0.11
#define SHOP_GAIN 0.8
#define SHOP_DAY_IN 0.15
#define SHOP_NIGHT 1.15
#define SHOP_LIT_MIN 0.0
#define SHOP_LIT_MAX 0.75
#define SHOP_OPEN_NIGHT 0.55
#define SHOP_CLOSED 0.06
#define SHOP_HOME_ON 0.5
#define SHOP_HOME_NIGHT 0.7
#define SHOP_HOME_SHEER 0.4
#define SHOP_HOME_SHEER_K 0.72
#define SHOP_PAINT_KEEP 0.25
#define SHOP_HALL_W 12.0
#define SHOP_HALL_H 8.5
#define SHOP_HALL_D 15.0
#define SHOP_HALL_CELL 4.5
#define SHOP_MIN_D 3.0
#define SHOP_BACK 0.3
#define SHOP_HALL_MIN_D 11.0
#define SHOP_HALL_BASE 1.5
#define SHOP_UPPER 0.05
#define SHOP_UPPER_OFFICE 0.12
#define SHOP_UPPER_W 4.0
#define SHOP_SILL 0.9
#define SHOP_PAINT_SAT 0.4
#define SHOP_PAINT_DARK 0.6
global uniform vec3 bjs_eye;
global uniform float bjs_time;
uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)
uniform float layerPush = 0.08;
#define camPos bjs_eye
#define eye bjs_eye
uniform sampler2D wallTex : filter_linear_mipmap_anisotropic, repeat_enable;
uniform sampler2D atlasTex : filter_linear_mipmap_anisotropic, repeat_disable;
uniform vec3 sunDir;
uniform vec3 sunColour;
uniform vec3 skyColour;
uniform vec3 groundColour;
uniform vec3 fogColour;
uniform float fogDensity;
uniform vec3 zenith;
uniform vec3 horizon;
uniform float night;
uniform float flatGround;
uniform float weathering;
uniform float stoneKind;
uniform float pageCourses;
uniform vec4 glassMix;
uniform float glassCoat;
uniform vec4 ltZone[LT_ZONES];
uniform vec4 ltAmt[LT_ZONES];
uniform vec4 ltBase;
uniform sampler2D tagTex : filter_linear_mipmap_anisotropic, repeat_disable;
uniform sampler2DArray shopTex : filter_linear_mipmap_anisotropic, repeat_disable;
uniform vec4 shopFronts[24];
uniform float shopMix[24];
uniform float shopTradeN;
uniform float shopHome0;
uniform float shopOffice;
uniform float shopHall0;
varying vec2 vUV;
varying vec3 vNormal;
varying vec3 vTint;
varying float vKind;
varying float vDepth;
varying vec3 vWorld;
varying vec2 vFoot;
varying float vRoomD;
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
float wHash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}
float wNoise(vec2 p) {
vec2 i = floor(p), f = fract(p);
f = f * f * (3.0 - 2.0 * f);
return mix(mix(wHash(i), wHash(i + vec2(1.0, 0.0)), f.x), mix(wHash(i + vec2(0.0, 1.0)), wHash(i + vec2(1.0, 1.0)), f.x), f.y);
}
float ltH(vec2 c) { return fract(sin(dot(mod(c, 811.0), vec2(12.9898, 78.233))) * 43758.5453);
}
float ltN(vec2 p) {
vec2 i = floor(p), f = fract(p);
f = f * f * (3.0 - 2.0 * f);
return mix(mix(ltH(i), ltH(i + vec2(1.0, 0.0)), f.x), mix(ltH(i + vec2(0.0, 1.0)), ltH(i + vec2(1.0, 1.0)), f.x), f.y);
}
vec2 ltRot(vec2 v, float a) { float c = cos(a), s = sin(a);
return vec2(c * v.x - s * v.y, s * v.x + c * v.y);
}
float ltCov(float d, float fw) { return 1.0 - smoothstep(-fw, fw, d);
}
vec3 ltAmount(vec2 p) {
vec3 a = ltBase.xyz;
for (int i = 0;
i < LT_ZONES;
i++) {
if (float(i) >= ltBase.w) break;
float d = length(p - ltZone[i].xy);
a = mix(a, ltAmt[i].xyz, 1.0 - smoothstep(ltZone[i].z - ltZone[i].w, ltZone[i].z, d));
}
return a;
}
float ltBlock(vec2 p) {
float bh = ltH(floor(p / 60.0000) + 3.1);
return bh < 0.3500 ? 1.0 + (1.8000 - 1.0) * (bh / 0.3500) : 0.4500;
}
vec4 ltSiteDens(float site) {
if (site < 1.5) return vec4(0.4200, 0.0000, 0.1000, 0.0000);
if (site < 2.5) return vec4(0.0500, 0.0700, 0.0180, 0.1000);
if (site < 3.5) return vec4(0.0000, 0.0000, 0.0500, 0.3000);
if (site < 4.5) return vec4(0.0700, 0.0000, 0.0350, 0.0800);
if (site < 5.5) return vec4(0.0600, 0.0000, 0.0120, 0.0000);
if (site < 6.5) return vec4(0.0250, 0.0000, 0.0000, 0.0000);
if (site < 7.5) return vec4(0.0000, 0.0000, 0.0300, 0.0000);
return bjs_v4(0.0);
}
vec4 ltSiteJunk(float site) {
if (site < 1.5) return vec4(0.3000, 0.2500, 0.1200, 0.1500);
if (site < 2.5) return vec4(0.1000, 0.3000, 0.1000, 0.1200);
if (site < 3.5) return vec4(0.7500, 0.0500, 0.0200, 0.1000);
if (site < 4.5) return vec4(0.3500, 0.2000, 0.1000, 0.2500);
if (site < 5.5) return vec4(0.5500, 0.1500, 0.0500, 0.0000);
if (site < 6.5) return vec4(1.0000, 0.0000, 0.0000, 0.0000);
if (site < 7.5) return vec4(0.7000, 0.0500, 0.0000, 0.2500);
return bjs_v4(0.0);
}
float ltSiteMud(float site) {
vec4 a = vec4(0.0000, 0.0000, 0.8000, 0.5500);
vec4 b = vec4(0.0000, 0.0000, 0.2000, 0.0000);
return site < 1.5 ? a.x : site < 2.5 ? a.y : site < 3.5 ? a.z : site < 4.5 ? a.w : site < 5.5 ? b.x : site < 6.5 ? b.y : b.z;
}
void ltFine(vec2 p, float cell, float jit, float l0, float l1, float seed, float leafD, float gumD, float fw, inout vec3 base) {
vec2 c = floor(p / cell) + seed;
float h = ltH(c + 7.0);
if (h >= leafD + gumD) return;
vec2 o = (c - seed + 0.5 + jit * (vec2(ltH(c + 1.3), ltH(c + 2.9)) - 0.5)) * cell;
vec2 d0 = p - o;
if (dot(d0, d0) > (l1 + 0.02) * (l1 + 0.02)) return;
if (h >= leafD) {
    
float r = mix(0.007, 0.016, ltH(c + 4.4));
float d = length(d0) - r;
vec3 gum = base * 0.42 + bjs_v3(0.025);
base = mix(base, mix(gum, base * 0.8, smoothstep(-r * 0.4, 0.0, d)), ltCov(d, fw) * 0.85);
return;
}
float L = mix(l0, l1, ltH(c + 4.4));
float W = L * mix(0.38, 0.62, ltH(c + 5.5));
vec2 q = ltRot(d0, ltH(c + 2.2) * 6.2832);
float lw = W * max(1.0 - q.x * q.x / (L * L), 0.0);
float d = max(abs(q.y) - lw, abs(q.x) - L);
  
base *= 1.0 - 0.25 * (1.0 - smoothstep(0.0, 0.012 + fw, d));
float cov = ltCov(d, fw);
if (cov <= 0.0) return;
  
float k = ltH(c + 6.6);
vec3 col = k < 0.35 ? vec3(0.30, 0.19, 0.09) : k < 0.6 ? vec3(0.46, 0.31, 0.11) : k < 0.78 ? vec3(0.52, 0.43, 0.15)
: k < 0.93 ? vec3(0.33, 0.13, 0.06) : vec3(0.24, 0.27, 0.10);
col *= 0.78 + 0.32 * step(0.0, q.y) + 0.1 * (ltH(c + 8.8) - 0.5);

col *= 1.0 - 0.3 * (1.0 - smoothstep(0.0, 0.003 + fw, abs(q.y))) * step(abs(q.x), L * 0.85);

base = mix(base, col, cov * 0.95);
}
float ltJunk(vec2 p, float dens, vec4 share, float fw, inout vec3 base) {
vec2 c = floor(p / 1.2500);
float h = ltH(c + 11.0);
if (h >= dens) return 0.0;
vec2 o = (c + 0.3 + 0.4 * vec2(ltH(c + 12.1), ltH(c + 13.7))) * 1.2500;
vec2 d0 = p - o;
if (dot(d0, d0) > 0.0484) return 0.0;

vec2 q = ltRot(d0, ltH(c + 14.3) * 6.2832);
float r1 = ltH(c + 15.1), r2 = ltH(c + 16.9), r3 = ltH(c + 17.3);
float t = ltH(c + 18.7);
float gloss = 0.0;
if (t < share.x) {
    
float len = mix(0.07, 0.18, r1), w = mix(0.0035, 0.009, r2);
float d = max(abs(q.y) - w * (1.0 - 0.45 * abs(q.x) / len), abs(q.x) - len);
vec2 q2 = ltRot(q - vec2(len * 0.15, 0.0), 0.6);
d = min(d, r3 < 0.5 ? max(abs(q2.y) - w * 0.65, abs(q2.x - len * 0.3) - len * 0.3) : 1.0);
base *= 1.0 - 0.2 * (1.0 - smoothstep(0.0, 0.008 + fw, d));
base = mix(base, vec3(0.17, 0.13, 0.09) * (0.75 + 0.5 * r3), ltCov(d, fw));
} else if (t < share.x + share.y) {
    
vec3 col = r3 < 0.55 ? vec3(0.78, 0.77, 0.73) : r3 < 0.8 ? vec3(0.55, 0.42, 0.28) : vec3(0.62, 0.61, 0.58);
float d;
if (r2 < 0.6) {
vec2 hs = vec2(mix(0.035, 0.07, r1), mix(0.05, 0.10, r2));
d = max(abs(q.x) - hs.x, abs(q.y) - hs.y);
col *= 0.84 + 0.28 * ltN(q * 55.0);
      
col *= 1.0 - 0.22 * step(0.6, fract(q.y * 70.0)) * step(abs(q.x), hs.x * 0.7) * step(r3, 0.4);
} else {
float r = mix(0.025, 0.045, r1);
d = length(q) - r * (0.82 + 0.3 * ltN(q * 90.0 + r2 * 9.0));
col *= 0.62 + 0.5 * clamp(dot(q / r, vec2(0.6, 0.6)) * 0.5 + 0.5, 0.0, 1.0) + 0.15 * (ltN(q * 160.0) - 0.5);
}
base *= 1.0 - 0.22 * (1.0 - smoothstep(0.0, 0.012 + fw, d));
base = mix(base, col, ltCov(d, fw));
} else if (t < share.x + share.y + share.z) {
    
float crush = step(0.7, r3);
float hl = 0.06, rr = mix(0.033, 0.045, crush);
float d = max(abs(q.x) - hl, abs(q.y) - rr * (1.0 - crush * 0.3 * ltN(q * 40.0)));
float k = r1;
vec3 col = k < 0.3 ? vec3(0.62, 0.07, 0.06) : k < 0.5 ? vec3(0.62, 0.63, 0.64) : k < 0.7 ? vec3(0.10, 0.20, 0.52)
: k < 0.85 ? vec3(0.08, 0.34, 0.14) : vec3(0.62, 0.48, 0.16);
col = mix(col, bjs_v3(0.6), step(hl - 0.008, abs(q.x)));
float s = q.y / rr;
col *= 0.45 + 0.6 * (1.0 - s * s);
float cov = ltCov(d, fw);
base *= 1.0 - 0.3 * (1.0 - smoothstep(0.0, 0.015 + fw, d));
base = mix(base, col, cov);
gloss = cov * (1.0 - smoothstep(0.0, 0.3, abs(s + 0.35))) * (1.0 - crush * 0.6);
} else if (t < share.x + share.y + share.z + share.w) {
    
float d = length(q) - 0.018;
for (int i = 0;
i < 5;
i++) {
float a = (float(i) + ltH(c + float(i) * 3.1)) * 1.2566;
float bl = mix(0.04, 0.10, ltH(c + float(i) * 5.7 + 1.0));
vec2 b = ltRot(q, -a);
d = min(d, max(abs(b.y) - 0.006 * (1.0 - b.x / bl), abs(b.x - bl * 0.5) - bl * 0.5));
}
base *= 1.0 - 0.3 * (1.0 - smoothstep(0.0, 0.03, length(q)));
base = mix(base, vec3(0.15, 0.24, 0.07) * (0.8 + 0.45 * r1), ltCov(d, fw));
} else {
    
if (r2 < 0.7) {
float d = max(abs(q.x) - 0.014, abs(q.y) - 0.0038);
base = mix(base, q.x < -0.004 ? vec3(0.62, 0.45, 0.25) : vec3(0.80, 0.79, 0.75), ltCov(d, fw));
} else {
float d = length(q) - 0.014;
float cov = ltCov(d, fw);
base = mix(base, (r3 < 0.5 ? bjs_v3(0.62) : vec3(0.55, 0.10, 0.08)) * (0.7 + 0.4 * smoothstep(0.012, 0.0, length(q))), cov);
gloss = cov * 0.6;
}
}
return gloss;
}
void ltPrints(vec2 p, float dens, float strength, float fw, inout vec3 base) {
vec2 c = floor(p / 3.2000);
float h = ltH(c + 31.0);
if (h >= dens) return;
vec2 q = ltRot(p - (c + 0.5) * 3.2000, -ltH(c + 32.0) * 6.2832);
float run = 1.3440;
if (abs(q.x) > run || abs(q.y) > 0.3) return;
float fade = (1.0 - smoothstep(run * 0.65, run, abs(q.x))) * strength;
if (ltH(c + 33.0) < 0.3000) {
float y = q.y - 0.12 * sin(q.x * 1.3 + h * 20.0);
float d = abs(y) - 0.018;
float tread = 0.85 + 0.15 * step(0.5, fract(q.x * 45.0));
base *= 1.0 - fade * ltCov(d, fw) * tread;
return;
}
float st = 0.3600;
float k = floor(q.x / st + 0.5);
float side = mod(k, 2.0) * 2.0 - 1.0;
vec2 l = q - vec2(k * st + (ltH(c + k) - 0.5) * 0.04, side * 0.09);
l = ltRot(l, side * 0.08);
float d = (length(l / vec2(0.13, 0.045)) - 1.0) * 0.045;
d = max(d, -(0.007 - abs(l.x + 0.055)));

float tread = 0.8 + 0.2 * step(0.5, fract(l.x * 55.0));
float cov = ltCov(d, fw);
base *= 1.0 - fade * cov * tread;
base *= 1.0 + fade * 0.35 * (1.0 - smoothstep(0.0, 0.01 + fw, abs(d))) * (1.0 - cov);

}
float litterGround(vec2 p, float depth, float site, float edge, float fw, float wet, inout vec3 base) {
if (depth > 34.0000 || site < 0.5) return 0.0;
vec3 b0 = base;
vec3 amt = ltAmount(p);
float lit = amt.x * ltBlock(p);
vec4 dens = ltSiteDens(site);
float gloss = 0.0;
float under = 0.0;
  
float place = site < 1.5 ? mix(0.0400, 1.0, edge) : 1.0;
  
float mud = ltSiteMud(site);
if (mud > 0.0) {
float m = smoothstep(0.6600, 0.6600 + 0.16, ltN(p / 3.4000) + 0.15 * ltN(p * 2.1) + edge * 0.12) * min(mud * lit, 1.0);
vec3 mc = mix(vec3(0.33, 0.27, 0.20), vec3(0.17, 0.13, 0.09), wet);
base = mix(base, mc * (0.85 + 0.3 * ltN(p * 7.0)), m * 0.85);
gloss += m * wet * 0.5;
dens.w *= 1.0 + 2.0 * m;

}
if (site < 1.5) {
float s = (1.0 - smoothstep(0.0, 0.22, (1.0 - edge) * 0.5500)) * ltN(p * 1.7);
base = mix(base, vec3(0.30, 0.26, 0.21), s * 0.3200 * min(lit, 1.0));
}
  
  
float drift = 0.68 * ltN(p / 2.6000) + 0.32 * ltN(p / 0.7000 + 17.0);
float u = min(under, 1.0);
float pile = smoothstep(0.52 - 0.14 * u, 0.74 - 0.12 * u, drift);
float leaves = amt.z * dens.x * place * (0.1500 + 4.0000 * under) * (0.0800 + 5.0000 * pile);
if (leaves > 0.5500) {
    
ltFine(p, 0.2400, 0.1667, 0.0350, 0.0800, 211.0,
min(leaves - 1.0500, 0.9), 0.0, fw, base);
ltFine(p, 0.3000, 0.2000, 0.0400, 0.1000, 101.0,
min(leaves - 0.5500, 0.9), 0.0, fw, base);
}
ltFine(p, 0.5000, 0.4400, 0.0500, 0.1200, 0.0,
min(leaves, 0.85), dens.y * lit, fw, base);
gloss += ltJunk(p, dens.z * lit * place, ltSiteJunk(site), fw, base);
  
float prints = dens.w * (site > 2.5 ? 1.0 : wet) * (0.5 + 0.5 * min(lit, 1.0));
ltPrints(p, prints, site > 2.5 ? 0.22 : 0.12, fw, base);
float fade = 1.0 - smoothstep(23.8000, 34.0000, depth);
base = mix(b0, base, fade);
return gloss * fade;
}
vec3 litterWall(vec2 p, vec2 q, float seed, float stone, float depth, vec3 base) {
if (depth > 60.0000 || seed <= 0.0 || q.y > 2.9000 || q.y < 0.0) return base;
vec3 amt = ltAmount(p);
float tags = amt.y * ltBlock(p + 17.0);
  
if (fract(seed * 23.17) > min(tags * 0.7000, 1.0)) return base;
float odds = tags * 0.8000 * mix(1.0, 0.2500, stone);
float fade = 1.0 - smoothstep(45.0000, 60.0000, depth);
float c = floor(q.x / 4.0000);
vec2 cs = vec2(c, seed * 131.0);
  
if (ltH(cs + 5.0) < odds * 0.3500) {
vec2 bo = vec2(c * 4.0000 + ltH(cs + 6.0) * 2.0000, 0.2 + ltH(cs + 7.0) * 0.8);
vec2 bs = vec2(0.9 + ltH(cs + 8.0) * 1.4, 0.6 + ltH(cs + 9.0) * 1.0);
vec2 r = abs(q - bo - bs * 0.5) - bs * 0.5 + 0.03 * ltN(q * 9.0);
float inside = step(max(r.x, r.y), 0.0);
vec3 paint = mix(base, bjs_v3(dot(base, bjs_v3(0.333))), 0.6) * (0.9 + 0.2 * ltH(cs + 10.0)) * vec3(1.02, 1.0, 0.95);
base = mix(base, paint, inside * 0.9 * fade);
}
float h = ltH(cs);
if (h >= odds) return base;
float w = mix(1.0000, 2.3000, ltH(cs + 1.0)), ht = w * 0.5;
float x0 = c * 4.0000 + ltH(cs + 2.0) * (4.0000 - w);
float y0 = mix(0.2500, 2.7000 - ht, ltH(cs + 3.0));
vec2 uv = vec2((q.x - x0) / w, (q.y - y0) / ht);
if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) return base;
float k = floor(ltH(cs + 4.0) * 32.0);
vec2 cell = vec2(mod(k, 4.0), floor(k / 4.0));
vec2 auv = (cell + bjs_v2(0.01) + clamp(uv, 0.0, 1.0) * 0.98) / vec2(4.0, 8.0);
vec4 t = texture(tagTex, vec2(auv.x, 1.0 - auv.y));
  
float age = ltH(cs + 11.0);
float a = t.a * (1.0 - 0.55 * age) * (0.85 + 0.15 * ltN(q * 30.0));
return mix(base, t.rgb * 0.82, a * fade);
}
float fHash(vec2 p) {
vec3 p3 = fract(bjs_v3(p.xyx) * 0.1031);
p3 += dot(p3, p3.yzx + 33.33);
return fract((p3.x + p3.y) * p3.z);
}
float fNoise(vec2 p) {
vec2 i = floor(p), f = fract(p);
f = f * f * (3.0 - 2.0 * f);
return mix(mix(fHash(i), fHash(i + vec2(1.0, 0.0)), f.x), mix(fHash(i + vec2(0.0, 1.0)), fHash(i + vec2(1.0, 1.0)), f.x), f.y);
}
vec3 skyAt(vec3 dir) {
float up = clamp(dir.y, -1.0, 1.0);
vec3 above = mix(horizon, zenith, pow(max(up, 0.0), 0.55));
  
  
vec3 below = mix(horizon * 0.55, groundColour * 1.4, pow(max(-up, 0.0), 0.6));
  
  
vec2 sp = normalize(dir.xz + bjs_v2(1e-4)) * SK_FREQ;
float sh = SK_H0 + SK_H1 * (fNoise(sp) * 0.65 + fNoise(sp * 3.1) * 0.35);
float inCity = (1.0 - smoothstep(sh - 0.012, sh, up)) * smoothstep(-0.03, 0.0, up);
vec3 mass = horizon * SK_DARK;
vec2 wc2 = floor(vec2(atan(dir.z, dir.x) * SK_WIN_X, up * SK_WIN_Y));
mass += vec3(1.0, 0.8, 0.5) * step(0.7, fHash(wc2)) * night * 0.9 * step(0.0, up);
above = mix(above, mass, inCity * SK_COVER);
return up > 0.0 ? above : below;
}
bool underside(vec3 p, vec3 e) {
vec3 n = cross(dFdx(p), dFdy(p));
float len = length(n);
if (len < 1e-10) return false;
n /= len;
if (dot(n, e - p) < 0.0) n = -n;
return n.y < -0.05;
}
vec3 coatColour(float k) {
return k < 1.0 ? vec3(0.45, 0.58, 0.57)   
: k < 2.0 ? vec3(0.42, 0.52, 0.64)   
: k < 3.0 ? vec3(0.60, 0.48, 0.36)   
: k < 4.0 ? vec3(0.46, 0.48, 0.52)   
: k < 5.0 ? vec3(0.80, 0.84, 0.88)   
: vec3(0.72, 0.82, 0.80);

}
vec3 roofSurface(float k, vec3 tint, vec3 pos, vec3 n, float depth, float uvv, float seed, out float sheen) {
sheen = 0.0;
float L = dot(tint, vec3(0.299, 0.587, 0.114));
float fine = 1.0 - smoothstep(ROOF_FINE_NEAR, ROOF_FINE_FAR, depth);
float tone = 1.0 + (fract(seed * 5.17) - 0.5) * 0.24;

vec2 dn = n.xz;
float dl = length(dn);
bool pitched = dl > 0.12 && n.y < 0.8;
vec2 dd = pitched ? dn / dl : vec2(1.0, 0.0);

vec2 tg = vec2(-dd.y, dd.x);
vec2 q = vec2(dot(pos.xz, tg), dot(pos.xz, dd) * (pitched ? ROOF_SLOPE_STRETCH : 1.0));
vec3 c;
if (k < 3.5) {
    
float sx = q.x / ROOF_ZINC_SEAM;
float sid = floor(sx);
float fr = fract(sx);
float sd = min(fr, 1.0 - fr) * ROOF_ZINC_SEAM;
c = ROOF_ZINC * (0.48 + 0.6 * L) * tone;
c *= 1.0 + (fHash(vec2(sid, seed * 37.0)) - 0.5) * 0.09 * fine;
float pat = fNoise(pos.xz / 5.0 + seed * 11.0) * 0.6 + fNoise(pos.xz / 1.3 + seed * 3.0) * 0.4 - 0.5;
c = mix(c, bjs_v3(dot(c, bjs_v3(0.333))) * vec3(0.95, 1.03, 0.98), clamp(pat * 2.0, 0.0, 1.0) * ROOF_PATINA * 3.0) * (1.0 + pat * ROOF_PATINA);
float seam = 1.0 - smoothstep(0.012, 0.034, sd);
c *= 1.0 - ROOF_ZINC_SEAM_DARK * seam * fine;
c += 0.05 * smoothstep(0.034, 0.07, sd) * (1.0 - smoothstep(0.07, 0.12, sd)) * fine;

float cj = 1.0 - smoothstep(0.01, 0.025, abs(fract(q.y / 2.2 + fHash(vec2(sid, 1.0))) - 0.5) * 2.2 - 1.05);
c *= 1.0 - 0.07 * cj * fine;
sheen = ROOF_ZINC_SHEEN * (pitched ? 1.0 : 0.5);
} else if (k < 4.5) {
    
float row = floor(q.y / ROOF_SLATE_H);
float cx = q.x / ROOF_SLATE_W + 0.5 * mod(row, 2.0);
vec2 id = vec2(floor(cx), row);
vec2 f = vec2(fract(cx), fract(q.y / ROOF_SLATE_H));
c = ROOF_SLATE * (0.7 + 0.8 * L) * tone;
c *= 1.0 + (fHash(id + seed * 50.0) - 0.5) * 0.3 * (0.4 + 0.6 * fine);
c = mix(c, c * vec3(1.15, 1.05, 0.9), step(0.93, fHash(id + 7.0)) * fine);
float gap = max(1.0 - smoothstep(0.0, 0.05, f.x), 1.0 - smoothstep(0.0, 0.1, f.y)) * fine;
c *= 1.0 - 0.32 * gap;
sheen = 0.04;
} else if (k < 5.5) {
    
float row = floor(q.y / ROOF_TILE_L);
float cx = q.x / ROOF_TILE_W + 0.5 * mod(row, 2.0);
vec2 id = vec2(floor(cx), row);
vec2 f = vec2(fract(cx), fract(q.y / ROOF_TILE_L));
c = mix(ROOF_TILE, tint * 1.15, ROOF_TILE_KEEP) * tone;
float tv = fHash(id + seed * 50.0) - 0.5;
c *= 1.0 + tv * 2.0 * ROOF_TILE_VAR * (0.35 + 0.65 * fine);
c *= 1.0 + vec3(0.12, 0.0, -0.12) * (fHash(id + 3.0) - 0.5) * 2.0;
c *= 1.0 + (0.5 - 0.5 * cos(f.x * 6.2832) - 0.5) * 0.28 * fine;
c *= 1.0 - 0.34 * (1.0 - smoothstep(0.0, 0.14, 1.0 - f.y)) * fine;
sheen = 0.03;
} else {
    
vec2 g = pos.xz;
float rk = fract(seed * 13.71);

vec3 fin = rk < ROOF_COAT_ODDS ? ROOF_COAT : rk < ROOF_COAT_ODDS + ROOF_TAN_ODDS ? ROOF_TAN : ROOF_TAR;
c = mix(fin, tint, ROOF_FLAT_KEEP) * tone;
c *= 1.0 + (fNoise(g * 7.0 + seed * 9.0) - 0.5) * 2.0 * ROOF_GRAIN * fine + (fNoise(g / 3.0 + seed * 13.0) - 0.5) * 0.08;
vec2 cell = floor(g / vec2(3.4, 2.5) + seed * 29.0);
float pr = fHash(cell);
c = mix(c, c * vec3(1.12, 1.11, 1.10) + 0.04, step(ROOF_PATCH_ODDS, pr) * ROOF_PATCH_AMT * (0.4 + 0.6 * fine));
vec2 bc = floor(g / 7.0 + seed * 41.0);
vec2 bf = fract(g / 7.0 + seed * 41.0);
float blk = step(0.84, fHash(bc + 5.0)) * step(0.2, bf.x) * step(bf.x, 0.55) * step(0.25, bf.y) * step(bf.y, 0.6);
c = mix(c, vec3(0.62, 0.63, 0.64), blk * 0.8);
}
if (pitched) c *= 1.0 - ROOF_GUTTER_DARK * (1.0 - smoothstep(0.0, ROOF_GUTTER, uvv)) * (0.3 + 0.7 * fine);
return c;
}
vec3 roomMap(vec3 view, vec3 n, vec3 uAxis, vec2 pf, float r) {
vec3 t = normalize(vec3(uAxis.x, 0.0, uAxis.z) + vec3(1e-5, 0.0, 0.0));
vec3 nh = normalize(vec3(n.x, 0.0, n.z) + vec3(1e-5, 0.0, 0.0));
vec3 v = vec3(dot(view, t), view.y, dot(view, -nh));

v.z = max(v.z, 0.05);
float D = IM_D + IM_DEPTH_VAR * fract(r * 3.7);
vec3 o = vec3((pf.x - 0.5) * IM_W, (pf.y - 0.5) * IM_H, 0.0);
float sz = D / v.z;
float sx = v.x > 0.0 ? (IM_W * 0.5 - o.x) / v.x : v.x < 0.0 ? (-IM_W * 0.5 - o.x) / v.x : 1e9;
float sy = v.y > 0.0 ? (IM_H * 0.5 - o.y) / v.y : v.y < 0.0 ? (-IM_H * 0.5 - o.y) / v.y : 1e9;
float s = min(sz, min(sx, sy));
vec3 h = o + v * s;
float hue = fract(r * 5.31);
vec3 wallC = mix(vec3(0.80, 0.78, 0.72), mix(vec3(0.62, 0.70, 0.74), vec3(0.78, 0.66, 0.55), hue), 0.6 + 0.4 * fract(r * 9.1));
vec3 c;
if (s == sy && v.y > 0.0) {
    
c = bjs_v3(0.86);
float lp = (1.0 - smoothstep(0.28, 0.4, abs(h.x - 0.0))) * (1.0 - smoothstep(0.3, 0.45, abs(h.z - D * 0.5) / D * 2.0 * 0.5));
c = mix(c, vec3(1.0, 0.95, 0.85) * 1.6, lp * (night > 0.01 ? 1.0 : IM_LIGHT_DAY * step(0.6, fract(r * 13.7))));
} else if (s == sy) {
c = vec3(0.30, 0.28, 0.27) * (0.8 + 0.4 * fNoise(h.xz * 2.0 + r * 9.0));

} else if (s == sx) {
c = wallC * 0.78;
} else {
c = wallC * (0.95 - 0.35 * smoothstep(0.0, D, D - h.z * 0.0) * 0.0);
    
float desk = step(0.55, fract(r * 17.3)) * step(abs(h.y + IM_H * 0.5 - 0.75), 0.04 + 0.35 * step(h.y, -IM_H * 0.5 + 1.1));
c = mix(c, c * 0.5, desk * 0.5);
}
c *= 1.0 / (1.0 + 0.1 * s);

return c;
}
vec3 shopRoomRay(vec3 o, vec3 v, float trade, float rid, float lod) {
float sx = v.x > 0.0 ? (1.0 - o.x) / v.x : v.x < 0.0 ? (-1.0 - o.x) / v.x : 1e9;
float sy = v.y > 0.0 ? (1.0 - o.y) / v.y : v.y < 0.0 ? (-1.0 - o.y) / v.y : 1e9;
float sz = 1.0 / v.z;
float sh = min(sz, min(sx, sy));
vec3 p = o + v * sh;
vec2 uv = vec2(0.5 + 0.5 * p.x, 0.5 - 0.5 * p.y) / (1.0 + SHOP_K * p.z) + 0.5 * (1.0 - 1.0 / (1.0 + SHOP_K * p.z));
vec4 rc = textureLod(shopTex, vec3(uv, trade * 2.0), lod);
vec3 c = rc.rgb;
  
float paint = clamp((1.0 - rc.a) * 2.0, 0.0, 1.0);
if (paint > 0.0 && fract(rid * 53.7) > SHOP_PAINT_KEEP) {
vec3 pal = 0.5 + 0.5 * cos(6.2832 * (fract(rid * 17.3) + vec3(0.0, 0.33, 0.67)));
pal = mix(bjs_v3(1.0), min(pal / max(dot(pal, vec3(0.299, 0.587, 0.114)), 0.45), bjs_v3(1.6)), SHOP_PAINT_SAT * (0.4 + 0.6 * fract(rid * 5.1)));
vec3 painted = dot(c, vec3(0.299, 0.587, 0.114)) * pal * (SHOP_PAINT_DARK + (1.0 - SHOP_PAINT_DARK) * fract(rid * 91.1));
c = mix(c, painted, paint);
}
  
float sm = SHOP_MID / v.z;
vec3 pm = o + v * sm;
float fy = (pm.y + 1.0) * 0.5 / SHOP_MID_H;
if (sm < sh && abs(pm.x) < 1.0 && fy > 0.0 && fy < 1.0) {
vec4 fr = textureLod(shopTex, vec3(0.5 + 0.5 * pm.x, 1.0 - fy, trade * 2.0 + 1.0), lod);
c = mix(c, fr.rgb, fr.a);
}
  
float home = step(shopHome0, trade);
float open = step(rid, mix(SHOP_OPEN_NIGHT, SHOP_HOME_ON, home));
float lit = mix(SHOP_LIT_MIN, SHOP_LIT_MAX, fract(rid * 7.7));
c *= mix(lit, mix(SHOP_CLOSED, mix(SHOP_NIGHT, SHOP_HOME_NIGHT, home), open) * (0.9 + 0.2 * fract(rid * 7.7)), night);
  
if (home > 0.5 && fract(rid * 31.3) < SHOP_HOME_SHEER) {
float fold = 0.88 + 0.12 * sin(o.x * 14.0 + rid * 20.0);
vec3 sheer = vec3(0.86, 0.84, 0.8) * fold * mix(1.0, mix(0.04, 0.55, open), night);
c = mix(c, sheer, SHOP_HOME_SHEER_K);
}
return c;
}
void shopFrame(vec3 n, out vec3 nh, out vec3 t) {
nh = normalize(vec3(n.x, 0.0, n.z) + vec3(1e-5, 0.0, 0.0));
t = vec3(-nh.z, 0.0, nh.x) * SHOP_MIRROR;
}
float shopHash(float a, float b) {
uvec2 q = uvec2(ivec2(int(a), int(b)));
uint h = q.x * 1664525u + q.y * 22695477u + 1013904223u;
h ^= h >> 16u;
h *= 2246822519u;
h ^= h >> 13u;
h *= 3266489917u;
h ^= h >> 16u;
return float(h & 0xffffffu) / 16777216.0;
}
float shopFits(float need) { return vRoomD < 0.5 || vRoomD - 1.0 >= need ? 1.0 : 0.0;
}
float shopRoomD() { return vRoomD < 0.5 ? SHOP_ROOM_D : clamp(vRoomD - 1.0 - SHOP_BACK, 0.5 * SHOP_ROOM_D, SHOP_ROOM_D);
}
float shopFade() { return (1.0 - smoothstep(SHOP_IM_FAR * 0.75, SHOP_IM_FAR, vDepth)) * shopFits(SHOP_MIN_D);
}
float shopLod() { return clamp(log2(max(vDepth * SHOP_LOD_K, 1e-3)), 0.0, 8.0);
}
vec4 shopInterior(vec3 view, vec3 n, float footH, vec3 pc) {
float k = shopFade();
if (k <= 0.0) return bjs_v4(0.0);
vec3 nh, t;
shopFrame(n, nh, t);
  
float s = dot(vWorld.xz, t.xz), sc = dot(pc.xz, t.xz);
float wallId = floor(dot(pc.xz, nh.xz) + 0.5);
  
float trade = -1.0, centre = 0.0, width = SHOP_SEG;
for (int i = 0;
i < 24;
i++) {
vec4 f = shopFronts[i];
if (f.z < 0.0) continue;
vec2 d = pc.xz - f.xy;
float off = abs(dot(d, nh.xz)), along = dot(d, t.xz);
float hw = clamp(f.w, SHOP_W_MIN * 0.5, SHOP_W_MAX * 0.5);
if (off < 1.6 && abs(along) < hw) { trade = f.z;
centre = dot(f.xy, t.xz);
width = 2.0 * hw;
}
}
if (trade < 0.0) {
float seg = floor(sc / SHOP_SEG);
centre = (seg + 0.5) * SHOP_SEG;
float r = shopHash(seg, wallId);
trade = 0.0;
for (int i = 0;
i < 24;
i++) { if (float(i) < shopTradeN - 1.0 && r > shopMix[i]) trade = float(i + 1);
}
}
float rid = shopHash(floor(centre * 4.0) + trade * 7919.0, wallId * 31.0 + 17.0);
vec3 o = vec3(clamp((s - centre) / (width * 0.5), -0.99, 0.99), clamp(footH / SHOP_ROOM_H * 2.0 - 1.0, -0.99, 0.99), 0.0);
vec3 v = vec3(dot(view, t) / (width * 0.5), view.y / (SHOP_ROOM_H * 0.5), max(dot(view, -nh), 0.02) / shopRoomD());
return vec4(shopRoomRay(o, v, trade, rid, shopLod()), k);
}
vec4 shopHall(vec3 view, vec3 n, float footH, vec3 pc) {
float k = shopFade();
if (k <= 0.0 || shopHall0 < 0.0 || shopFits(SHOP_HALL_MIN_D) < 0.5) return bjs_v4(0.0);
vec3 nh, t;
shopFrame(n, nh, t);
float s = dot(vWorld.xz, t.xz), sc = dot(pc.xz, t.xz);
float wallId = floor(dot(pc.xz, nh.xz) + 0.5);
float seg = floor(sc / SHOP_HALL_W);
float centre = (seg + 0.5) * SHOP_HALL_W;
float r = shopHash(seg, wallId);
float trade = shopHall0 + step(0.5, r);
float rid = fract(r * 7.13 + 0.21);
vec3 o = vec3(clamp((s - centre) / (SHOP_HALL_W * 0.5), -0.99, 0.99), clamp(footH / SHOP_HALL_H * 2.0 - 1.0, -0.99, 0.99), 0.0);
vec3 v = vec3(dot(view, t) / (SHOP_HALL_W * 0.5), view.y / (SHOP_HALL_H * 0.5), max(dot(view, -nh), 0.02) / SHOP_HALL_D);
return vec4(shopRoomRay(o, v, trade, rid, shopLod()), k);
}
vec4 shopUpper(vec3 view, vec3 n, vec3 pc, float up, float paneM, float winR, bool office) {
if (fract(winR * 61.7) > (office ? SHOP_UPPER_OFFICE : SHOP_UPPER) || (office ? shopOffice < 0.0 : shopHome0 >= shopTradeN)) return bjs_v4(0.0);
float k = shopFade();
if (k <= 0.0) return bjs_v4(0.0);
vec3 nh, t;
shopFrame(n, nh, t);
paneM = clamp(paneM, 0.6, 3.0);
float trade = office ? shopOffice : shopHome0 + min(floor(fract(winR * 17.9) * 3.0), shopTradeN - shopHome0 - 1.0);
float rid = fract(winR * 7.31 + 0.37);
float hw = SHOP_UPPER_W * 0.5;
vec3 o = vec3(clamp((dot(vWorld.xz, t.xz) - dot(pc.xz, t.xz)) / hw, -0.99, 0.99), clamp((SHOP_SILL + up * paneM) / SHOP_ROOM_H * 2.0 - 1.0, -0.99, 0.99), 0.0);
vec3 v = vec3(dot(view, t) / hw, view.y / (SHOP_ROOM_H * 0.5), max(dot(view, -nh), 0.02) / shopRoomD());
return vec4(shopRoomRay(o, v, trade, rid, shopLod()), k);
}
void vertex() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  mat4 bjs_M = bjs_S * MODEL_MATRIX * bjs_S;
  mat4 world = bjs_M;
  mat4 view = bjs_S * VIEW_MATRIX * bjs_S; mat4 projection = PROJECTION_MATRIX * bjs_S;
  mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_S;
  mat4 bjs_R = VIEW_MATRIX; bjs_R[3] = vec4(0.0, 0.0, 0.0, 1.0); mat4 vpRel = PROJECTION_MATRIX * bjs_R * bjs_S;
  mat4 worldViewProjection = viewProjection * world; mat4 worldView = view * world;
  vec3 position = vec3(VERTEX.x, VERTEX.y, -VERTEX.z);
  vec3 normal = vec3(NORMAL.x, NORMAL.y, -NORMAL.z);
  vec2 uv = UV;
  vec2 uv2 = UV2;
  vec4 color = CUSTOM0;
  vec4 bjs_pos = vec4(0.0);

vec4 wp = world * vec4(position, 1.0);
float dq = floor(uv2.y);
vFoot = vec2(position.y - uv2.x, uv2.y - dq);
vRoomD = dq;
  
bjs_pos = vpRel * vec4(wp.xyz - camPos, 1.0);
vUV = uv;
vNormal = normalize(mat3(world) * normal);
vTint = color.rgb;
vKind = color.a;
vWorld = wp.xyz;
vDepth = bjs_pos.w;

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  mat4 view = bjs_S * VIEW_MATRIX * bjs_S; mat4 projection = PROJECTION_MATRIX * bjs_S; mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_S;
  vec4 bjs_out = vec4(0.0);

  
  
if (flatGround > 0.5 && underside(vWorld, eye)) discard;
  
float kindV = vKind;
vec4 w = texture(wallTex, vUV);
vec4 a = texture(atlasTex, vUV);
  
float kindRaw = floor(kindV + 0.0001);
  
float roofK = kindRaw > 2.5 ? kindRaw - 2.0 : 0.0;
float kindInt = kindRaw > 2.5 ? 0.0 : kindRaw;
float gcode = floor((kindV - kindInt) * 8192.0 + 0.5) - 1.0;
vec3 glassTint = gcode < 0.0 ? bjs_v3(1.0)
: vec3(floor(gcode / 256.0), mod(floor(gcode / 16.0), 16.0), mod(gcode, 16.0)) / 15.0;
vec4 albedo = mix(w, a, step(0.5, kindInt));
  
float ltFw = length(fwidth(vWorld.xz));
float ltGloss = 0.0;
  
  
  
float hx = dFdx(vFoot.x), hy = dFdy(vFoot.x);
float dvdh = (dFdx(vUV.y) * hx + dFdy(vUV.y) * hy) / (hx * hx + hy * hy + 1e-8);
vec2 ruv = vUV + vec2(0.0, clamp(dvdh * F_RELIEF_M, -0.01, 0.01));
vec4 above = mix(texture(wallTex, ruv), texture(atlasTex, ruv), step(0.5, kindInt));
  
  
  
  
vec2 gcell = vUV * G_ATLAS;
vec2 wf = kindInt > 0.5 ? clamp((fract(gcell) - 0.5) / G_ART + 0.5, 0.0, 1.0) : fract(vUV);
vec3 wpx = dFdx(vWorld), wpy = dFdy(vWorld);
vec2 wux = dFdx(vUV), wuy = dFdy(vUV);
float wdet = wux.x * wuy.y - wux.y * wuy.x;
vec2 duv = kindInt > 0.5 ? vUV - (floor(gcell) + 0.5) / G_ATLAS : bjs_v2(0.0);
vec3 wc = abs(wdet) > 1e-14
? vWorld - ((wpx * wuy.y - wpy * wux.y) * duv.x + (wpy * wux.x - wpx * wuy.x) * duv.y) / wdet : vWorld;
  
vec3 paneU = abs(wdet) > 1e-14 ? (wpx * wuy.y - wpy * wux.y) / wdet : vec3(1.0, 0.0, 0.0);
float winR = kindInt > 0.5 ? fHash(floor(wc.xz * 2.0) + floor(wc.y * 2.0) * vec2(17.0, 31.0))
: fHash(floor(vUV) + vFoot.y * 97.0);
{
 
vec3 rn = normalize(vNormal), rv = normalize(vWorld - eye);
float rcos = max(dot(rv, -rn), 0.2);
float rd = (stoneKind > 1.5 ? W_RECESS_RENDER : stoneKind > 0.5 ? W_RECESS_STONE : W_RECESS_OTHER) * (1.0 - smoothstep(F_NEAR * 0.5, F_NEAR, vDepth));
vec3 dT = rv * (rd / rcos) + rn * rd;
vec3 pV = abs(wdet) > 1e-14 ? (wpy * wux.x - wpx * wuy.x) / wdet : vec3(0.0, 1.0, 0.0);
vec2 roff = vec2(dot(dT, paneU) / (dot(paneU, paneU) + 1e-6), dot(dT, pV) / (dot(pV, pV) + 1e-6));
vec2 cc = (floor(gcell) + 0.5) / G_ATLAS;
vec2 ruv2 = clamp(vUV + roff, cc - 0.5 * G_ART / G_ATLAS, cc + 0.5 * G_ART / G_ATLAS);
vec4 a2 = texture(atlasTex, kindInt > 0.5 && kindInt < 1.5 ? ruv2 : vUV);
bool g0 = a.a > 0.004 && a.a < 0.035, g2 = a2.a > 0.004 && a2.a < 0.035;
if (kindInt > 0.5 && kindInt < 1.5 && g0) albedo = g2 ? a2 : vec4(a2.rgb * W_REVEAL_SHADE, max(a2.a, 0.5));
}
  
  
  
  
if (kindInt > 1.5) {
float fu = max(fwidth(vUV.x), 1e-4);
float fv = max(fwidth(vUV.y), 1e-4);
float rails = max(1.0 - smoothstep(0.07 - fv, 0.07 + fv, vUV.y), smoothstep(0.9 - fv, 0.9 + fv, vUV.y));
float bu = abs(fract(vUV.x / 0.11) - 0.5) * 0.11;
    
float bw = max(0.011, 0.5 * fu);
float bars = (1.0 - smoothstep(bw - fu, bw + fu, bu)) * step(0.62, vUV.y);
vec2 c = vec2((fract(vUV.x / 0.44) - 0.5) * 0.44, (vUV.y - 0.36) * 0.85);
float ring = abs(length(c) - 0.15);
float rings = (1.0 - smoothstep(bw - fu, bw + fu, ring)) * step(0.07, vUV.y) * step(vUV.y, 0.62);
float posts = (1.0 - smoothstep(bw - fu, bw + fu, abs(c.x))) * step(vUV.y, 0.62);
    
    
float fine = 1.0 - smoothstep(0.035, 0.06, fu);
float cover = max(rails, max(max(bars, rings), posts) * fine);
if (cover < 0.5) discard;
albedo = vec4(1.0, 1.0, 1.0, 1.0);
}
vec3 n = normalize(vNormal);
vec3 view_l = normalize(vWorld - eye);
vec3 lit;
  
float isGlass = step(0.004, albedo.a) * step(albedo.a, 0.035);
if (isGlass > 0.5) {
    
    
float cosine = clamp(dot(-view_l, n), 0.0, 1.0);
float f0 = gcode < 0.0 ? G_F0 : G_F0_COAT;
    
if (gcode < 0.0 && vFoot.y > 0.0 && fract(vFoot.y * 5.77) < glassCoat) {
float k = floor(fract(vFoot.y * 11.31) * 6.0);
glassTint = coatColour(k);
gcode = 0.0;
f0 = k > 3.5 && k < 4.5 ? G_F0_MIRROR : k > 0.5 && k < 1.5 ? G_F0_BLUE : G_F0_COAT;
}
float fresnel = f0 + (1.0 - f0) * pow(1.0 - cosine, 5.0);
float shopP = 0.0;
float shopIMk = 0.0;

    
vec3 nj = normalize(n + (vec3(fract(winR * 91.7), fract(winR * 53.3), fract(winR * 17.9)) - 0.5) * 2.0 * (kindInt > 0.5 ? G_JITTER_ATLAS : G_JITTER));
vec3 reflected = reflect(view_l, nj);
vec3 sky = skyAt(reflected);
    
float spec = pow(max(dot(reflected, -normalize(sunDir)), 0.0), 220.0);
    
    
vec3 interior = albedo.rgb * 0.34 + skyColour * 0.06;
    
float glassLum = dot(glassTint, vec3(0.299, 0.587, 0.114));
glassTint = mix(bjs_v3(glassLum), glassTint, G_TINT_SAT);

interior = gcode < 0.0 ? interior : interior * glassTint * GLASS_BODY * (1.0 + GLASS_PALE_GAIN * smoothstep(GLASS_PALE_LO, 0.9, glassLum));
sky = gcode < 0.0 ? sky : sky * mix(bjs_v3(1.0), glassTint * GLASS_SKY_GAIN, GLASS_SKY_MIX);
{
      
float r1 = fract(winR * 7.13), r2 = fract(winR * 13.7), r3 = fract(winR * 31.1);
vec3 behind = (mix(groundColour, skyColour, 0.6) + sunColour * max(dot(n, -normalize(sunDir)), 0.0) * G_SUN_IN) * G_BEHIND;
behind *= gcode < 0.0 ? bjs_v3(1.0) : glassTint * 1.4;
vec3 dress = G_SHEER * (0.94 + 0.12 * r2);
float cover = 0.0;
if (r1 < glassMix.x) {
cover = G_SHEER_COVER;
float fw = fwidth(wf.x) * G_FOLDS;
cover *= 1.0 - G_FOLD_AMP * (0.5 + 0.5 * sin((wf.x + r3) * G_FOLDS * 6.2832)) * (1.0 - smoothstep(0.25, 0.7, fw));
} else if (r1 < glassMix.x + glassMix.y) {
float dw = G_DRAPE_W * (0.6 + 0.8 * r3);
cover = 1.0 - smoothstep(dw - 0.03, dw + 0.03, min(wf.x, 1.0 - wf.x));
dress = r2 < 0.5 ? vec3(0.86, 0.80, 0.70) : r2 < 0.7 ? vec3(0.62, 0.55, 0.48)
: r2 < 0.85 ? vec3(0.55, 0.22, 0.20) : vec3(0.42, 0.48, 0.56);
dress *= 0.85;
} else if (r1 < glassMix.x + glassMix.y + glassMix.z) {
        
float down = kindInt > 0.5 ? wf.y : 1.0 - wf.y;
cover = step(down, 0.2 + 0.6 * r3);
dress = G_BLIND * (0.88 + 0.14 * r2);
}
      
      
float paneH = vFoot.x + wc.y - vWorld.y;
float cellH = abs(wdet) > 1e-14 ? length((wpy * wux.x - wpx * wuy.x) / wdet) / G_ATLAS.y : 0.0;
float shopLow = step(0.5, kindInt) * step(kindInt, 1.5) * max(1.0 - step(G_SHOP_H, paneH), step(SHOP_CELL_H, cellH) * (1.0 - step(G_SHOP_H + SHOP_SLOPE_H, paneH)));
shopLow = max(shopLow, 1.0 - step(G_SHOP_H, paneH));
cover *= 1.0 - shopLow;
vec3 room = interior * (1.0 + glassMix.w);
      
if (gcode >= 0.0 && abs(n.y) < 0.4) {
float pv = kindInt > 0.5 ? 1.0 - wf.y : wf.y;
vec3 rm = roomMap(view_l, n, paneU, vec2(wf.x, pv), winR) * behind * 2.4;
        
rm *= mix(1.0, 0.45, night * (1.0 - step(0.58, fract(winR * 23.7))));
room = mix(room, rm * mix(bjs_v3(1.0), glassTint, 0.5), IM_AMT * (1.0 - shopLow));
}
interior = mix(room, dress * behind, cover);
      
      
if (shopLow < 0.5 && kindInt > 0.5 && kindInt < 1.5 && abs(n.y) < 0.4) {
bool hall = cellH >= SHOP_HALL_CELL && paneH - 0.5 * cellH < SHOP_HALL_BASE;
vec4 su = hall ? shopHall(view_l, n, vFoot.x, wc) : shopUpper(view_l, n, wc, 1.0 - wf.y, cellH * G_ART, winR, gcode >= 0.0);
if (hall) su.rgb *= gcode < 0.0 ? bjs_v3(1.0) : mix(bjs_v3(1.0), glassTint, 0.3);
if (su.w > 0.0) {
interior = mix(interior, su.rgb * mix(SHOP_GAIN + SHOP_DAY_IN * behind, bjs_v3(1.0), night), su.w);
shopIMk = su.w;
}
}
      
shopP = step(0.5, kindInt) * step(kindInt, 1.5) * shopLow * (1.0 - step(0.4, abs(n.y)));
if (shopP > 0.5) {
float sv = 1.0 - wf.y;

vec3 shopRoom = roomMap(view_l, n, paneU, vec2(wf.x, sv), winR) * (SHOP_LIGHT * SHOP_LIGHT_AMT + behind * 0.5);
vec3 gc = 0.5 + 0.28 * cos(6.2832 * (fract(winR * 3.31) + vec3(0.0, 0.33, 0.67)));
float gm = fNoise(vec2(wf.x * 16.0, sv * 7.0) + winR * 40.0);
float band = (1.0 - smoothstep(SHOP_GOODS_TOP - 0.06, SHOP_GOODS_TOP, sv)) * smoothstep(0.2, 0.28, sv);
shopRoom = mix(shopRoom, gc * (0.35 + 0.65 * gm) * SHOP_LIGHT * (SHOP_LIGHT_AMT + 0.25), band * SHOP_GOODS);
interior = shopRoom * (gcode < 0.0 ? bjs_v3(1.0) : mix(bjs_v3(1.0), glassTint, 0.3));
        
vec4 si = cellH >= SHOP_HALL_CELL ? shopHall(view_l, n, vFoot.x, wc) : bjs_v4(0.0);
if (si.w <= 0.0) si = shopInterior(view_l, n, vFoot.x, wc);
vec3 im = si.rgb * mix(SHOP_GAIN + SHOP_DAY_IN * behind, bjs_v3(1.0), night);
interior = mix(interior, im * (gcode < 0.0 ? bjs_v3(1.0) : mix(bjs_v3(1.0), glassTint, 0.3)), si.w);
shopIMk = si.w;
vec3 street = SHOP_REFL * (mix(groundColour, skyColour, 0.5) + sunColour * 0.3);
sky = mix(street, sky, smoothstep(0.15, 0.6, reflected.y));
}
}
lit = mix(interior, sky, clamp(fresnel * 1.35, 0.0, mix(0.94, SHOP_FRESNEL_MAX, shopP))) + sunColour * spec * 1.6;
 
if (night > 0.01) {
 
vec3 cell = floor(vec3(vWorld.x, vWorld.y, vWorld.z) / vec3(2.7, 3.1, 2.7));
float r = fract(sin(dot(cell, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
float on = step(0.58, r) * night * (1.0 - shopIMk);
vec3 warm = vec3(1.0, 0.85, 0.60) * (0.5 + 0.5 * fract(r * 7.3));
lit = mix(lit, warm, on * 0.9);
}
} else {
    
    
    
    
    
    
vec3 base = albedo.rgb * mix(bjs_v3(1.0), vTint, albedo.a) * 0.80;
float roofSheen = 0.0;
    
if (roofK > 0.5) base = roofSurface(roofK + 2.0, vTint, vWorld, n, vDepth, vUV.y, vFoot.y, roofSheen);
float wk = weathering * step(0.0005, vFoot.y) * (1.0 - flatGround);
float h = vFoot.x;
float onWall = (1.0 - smoothstep(0.35, 0.7, abs(n.y))) * wk;
if (wk > 0.0) {
float seed = vFoot.y;
vec2 tng = normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0));
float along = dot(vWorld.xz, tng);

      
float warm = (fract(seed * 7.31) - 0.5) * 2.0 * W_WARM;
base *= (1.0 + W_TONE * (seed * 2.0 - 1.0) * wk) * (1.0 + vec3(warm, 0.0, -warm) * wk);
      
float blot = wNoise(vec2(along, h) / 3.5 + seed * 17.0) * 0.65 + wNoise(vec2(along, h) / 0.9 + seed * 5.0) * 0.35;
base *= 1.0 - W_PATCH * (blot - 0.5) * 2.0 * onWall;
      
float streak = pow(wNoise(vec2(along * 1.6, seed * 31.0)), 4.0) * (0.55 + 0.45 * wNoise(vec2(along * 1.6, h / 5.0 + seed * 3.0)));
base *= 1.0 - W_STREAK * streak * onWall * step(0.3, h);
      
float edge = W_GRIME_H * (0.75 + 0.5 * wNoise(vec2(along * 1.3, seed * 9.0)));
float grime = (1.0 - smoothstep(0.0, edge, h)) * step(-0.5, h) * onWall;
vec3 grey = mix(base, bjs_v3(dot(base, bjs_v3(0.333))), W_GRIME_DESAT) * vec3(0.99, 0.96, 0.91);
base = mix(base, grey * (1.0 - W_GRIME_DARK), grime);
}
    
float fd = step(roofK, 0.5) * step(0.0005, vFoot.y) * (1.0 - flatGround) * (1.0 - smoothstep(0.35, 0.7, abs(n.y))) * step(kindInt, 1.5);
if (fd > 0.0) {
float seed = vFoot.y;
vec2 tg = normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0));
vec2 q = vec2(dot(vWorld.xz, tg), h);

float kStone = step(0.5, stoneKind) * step(stoneKind, 1.5);
float kRender = step(1.5, stoneKind);
float near = 1.0 - smoothstep(F_NEAR * 0.5, F_NEAR, vDepth);
float amt = mix(0.5, 1.0, kStone + kRender);
      
float bed = fNoise(q / vec2(2.6, 0.8) + seed * 19.0) * 0.6 + fNoise(q / vec2(0.9, 0.35) + seed * 7.0) * 0.4 - 0.5;
base *= 1.0 + 2.0 * F_MOTTLE * bed * amt;
base *= 1.0 + vec3(1.0, 0.2, -1.0) * (2.0 * F_HUE * (fNoise(q / 4.3 + seed * 3.0) - 0.5) * amt);
      
if (kindInt < 0.5 && pageCourses > 0.0) {
float row = floor(fract(vUV.y) * pageCourses) + floor(vUV.y) * 17.0;
float t = (fHash(vec2(row, seed * 101.0)) - 0.5) * 2.0 * F_COURSE + (fNoise(vec2(q.x / 1.1, row * 3.1)) - 0.5) * 2.0 * F_BLOCK;
base *= 1.0 + t * kStone * near;
}
      
float crust = smoothstep(F_SOOT_COVER, F_SOOT_COVER + 0.2, fNoise(q / vec2(3.0, 5.0) + seed * 41.0))
* (0.35 + 0.65 * fNoise(vec2(q.x / 0.7, q.y / 6.0) + seed * 23.0))   
* kStone * step(1.0 - F_SOOT_ODDS, fract(seed * 13.7));
base = mix(base, mix(base, bjs_v3(dot(base, bjs_v3(0.333))), F_SOOT_DESAT) * (1.0 - F_SOOT), crust);
base *= 1.0 + (fNoise(q / 0.12 + seed * 5.0) - 0.5) * 2.0 * F_GRAIN * kRender * near;
      
float rel = (dot(above.rgb, vec3(0.3, 0.59, 0.11)) - dot(albedo.rgb, vec3(0.3, 0.59, 0.11))) * F_RELIEF;
base *= 1.0 - clamp(rel, -F_RELIEF_MAX, F_RELIEF_MAX) * near * (1.0 - isGlass);
}
 
if (vFoot.y > 0.0005 && abs(n.y) < 0.35 && isGlass < 0.5 && kindInt < 1.5 && roofK < 0.5) {
vec2 ltT = normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0));
base = litterWall(vWorld.xz, vec2(dot(vWorld.xz, ltT), vFoot.x), vFoot.y, step(0.5, stoneKind) * step(stoneKind, 1.5), vDepth, base);
}
float sun = max(dot(n, -normalize(sunDir)), 0.0);
    
float up = n.y * 0.5 + 0.5;
lit = base * (mix(groundColour, skyColour, up) + sunColour * sun);
if (roofSheen > 0.0) lit += sunColour * pow(max(dot(n, normalize(-normalize(sunDir) - view_l)), 0.0), ROOF_SHEEN_POW) * roofSheen;
if (ltGloss > 0.0) lit += sunColour * pow(max(dot(n, normalize(-normalize(sunDir) - view_l)), 0.0), 40.0) * ltGloss * 0.7;
    
if (wk > 0.0) lit += base * sunColour * groundColour * W_BOUNCE * exp(-max(h, 0.0) / W_BOUNCE_H) * onWall;
    
if (night > 0.01) lit += base * vec3(0.16, 0.13, 0.09) * night;
}
float fog = 1.0 - exp(-vDepth * fogDensity);
bjs_out = vec4(mix(lit, fogColour, clamp(fog, 0.0, 1.0)), 1.0);

  ALBEDO = bjs_lin(bjs_out.rgb);
#ifdef BJS_GROUND
  ALPHA = 1.0;
#endif

}