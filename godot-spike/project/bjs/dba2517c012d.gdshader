// translated from Babylon (vertex:road / fragment:road) by godot-spike/tools/bjs2godot.mjs
shader_type spatial;
#ifdef BJS_GROUND
#ifdef BJS_GROUND_DEPTH
render_mode unshaded, cull_disabled, depth_draw_always;
#else
render_mode unshaded, cull_disabled, depth_draw_never;
#endif
#else
render_mode unshaded, cull_disabled, depth_draw_never;
#endif
#define ROAD_DETAIL 2
#define GRASS_DETAIL 2
#define GRASS_GROUND 0
#define TRAIL 4
#define TR_RAG 0.1000
#define TR_WORN 0.9300
#define TR_SMOOTH 0.5000
#define TR_PEBBLES 0.2800
#define TR_PEBBLE 0.0350
#define TR_LEAVES 0.0600
#define TR_RILLS 0.4000
#define TR_SHEEN 0.1000
#define LITTER 1
#define LITTER_SITE 3
#define LITTER_WALLS 0
#define PAVE 0
#define KERB 0
#define COBBLE 0
#define NUM_BONE_INFLUENCERS 0
#define NUM_MORPH_INFLUENCERS 0
#define LT_ZONES 12
global uniform vec3 bjs_eye;
global uniform float bjs_time;
uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)
uniform float layerPush = 0.4;
#define eye bjs_eye
uniform sampler2D surfaceTex : filter_linear_mipmap_anisotropic, repeat_enable;
uniform float cliff;
uniform vec3 sunDir;
uniform vec3 sunColour;
uniform vec3 skyColour;
uniform vec3 groundColour;
uniform vec3 fogColour;
uniform float fogDensity;
uniform float pageMetres;
uniform float marked;
uniform float lanes;
uniform float night;
uniform float wetness;
uniform vec3 zenith;
uniform vec3 horizon;
uniform vec4 ltZone[LT_ZONES];
uniform vec4 ltAmt[LT_ZONES];
uniform vec4 ltBase;
uniform sampler2D leafTex : filter_linear_mipmap_anisotropic, repeat_enable;
varying vec2 vAcross;
varying vec3 vNormal;
varying vec3 vTint;
varying float vHalf;
varying float vDepth;
varying vec3 vWorld;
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
float hash21(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}
float vnoise(vec2 p) {
vec2 i = floor(p);
vec2 f = fract(p);
f = f * f * (3.0 - 2.0 * f);
return mix(mix(hash21(i), hash21(i + vec2(1.0, 0.0)), f.x),
mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), f.x), f.y);
}
bool underside(vec3 p, vec3 e) {
vec3 n = cross(dFdx(p), dFdy(p));
float len = length(n);
if (len < 1e-10) return false;
n /= len;
if (dot(n, e - p) < 0.0) n = -n;
return n.y < -0.05;
}
float band(float x, float at, float width) {
float d = abs(x - at) - width * 0.5;
return 1.0 - smoothstep(0.0, fwidth(x) + 0.004, d);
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
under = texture(leafTex, p * 0.0089).r * 2.0000;
  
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
float hashc(vec2 c) { return hash21(mod(c, 509.0));
}
float line(float x, float width, float fw) {
float w = max(fw, 0.002);
return (1.0 - smoothstep(width * 0.5, width * 0.5 + w, abs(x))) * min(1.0, width / w);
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
  vec4 color = CUSTOM0;
  vec4 bjs_pos = vec4(0.0);

bjs_pos = worldViewProjection * vec4(position, 1.0);
vWorld = (world * vec4(position, 1.0)).xyz;
vAcross = uv;
vNormal = normalize(mat3(world) * normal);
vTint = color.rgb;
vHalf = color.a;
vDepth = bjs_pos.w;

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  mat4 view = bjs_S * VIEW_MATRIX * bjs_S; mat4 projection = PROJECTION_MATRIX * bjs_S; mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_S;
  vec4 bjs_out = vec4(0.0);

 
if (underside(vWorld, eye)) discard;
float across = vAcross.x;
float along  = vAcross.y;
vec3 tex = texture(surfaceTex, vec2(across, along) / pageMetres).rgb;
  
float tEdge = 1.0, tRel = 0.0, tWorn = 0.0, tVerge = 0.0;
  
float ltFw = length(fwidth(vWorld.xz));
float ltGloss = 0.0;
float polish = 0.0, gloss = 0.0;
  
float fwA = fwidth(along), fwC = fwidth(across);
  
vec3 mean = texture(surfaceTex, bjs_v2(0.5), 14.0).rgb;
vec3 grain = tex - mean;
  
vec2 ruv = mat2(vec2(0.8, -0.6), vec2( 0.6, 0.8)) * vec2(across, along) / (pageMetres * 1.37) + 0.31;
grain = (grain + texture(surfaceTex, ruv).rgb - mean) * 0.7;
float dist = smoothstep(6.0000, 70.0000, vDepth);
float gk = mix(0.6200, 0.2200, dist);
float tFw = length(fwidth(vWorld.xz));
{
    
float tAl = mod(along, 512.0);
float tAc = abs(across);
float tSide = step(0.0, across);
float tN = vnoise(vec2(tAl * 0.5882, tSide * 7.3)) * 0.7 + vnoise(vec2(tAl * 2.2222, tSide * 5.1 + 13.0)) * 0.3;
tEdge = max(vHalf - TR_RAG * (1.0 - tN), 0.2);
if (vHalf > 0.05 && tAc > tEdge) discard;
tRel = tAc / tEdge;
float tMid = (vnoise(vec2(tAl * 0.0909, 3.0)) - 0.5) * 0.6000 * tEdge;
float tC = abs(across - tMid) / tEdge;
float tOne = 1.0 - smoothstep(0.2, 0.65, tC);
float tTwo = 1.0 - smoothstep(0.07, 0.2, abs(tC - 0.4200));
tWorn = mix(tOne, tTwo, step(1.4000, vHalf)) * (0.6 + 0.4 * vnoise(vec2(tAl * 0.31, 9.0))) * (1.0 - 0.8 * smoothstep(2.5000, 4.5000, vHalf));
tVerge = smoothstep(0.5500, 1.0, tRel);
gk *= 1.0 - TR_SMOOTH * tWorn;
gk *= 1.0 + 0.4 * tVerge;
}
vec3 base = (mean + grain * gk) * vTint * 1.25;
  
float m1 = vnoise(vWorld.xz * 0.0435);
float m2 = vnoise(vWorld.xz * 0.1429 + 17.0);
base *= 1.0 + ((m1 - 0.5) + (m2 - 0.5) * 0.5) * 0.1600;
  
base *= mix(bjs_v3(1.0), vec3(0.8400, 0.8200, 0.7700), 0.8 * smoothstep(0.45, 0.85, m1));
base *= mix(1.0, TR_WORN, tWorn);
base *= mix(bjs_v3(1.0), vec3(0.8000, 0.8400, 0.6600), tVerge * smoothstep(0.3, 0.8, vnoise(vWorld.xz * 1.1111 + 41.0)));
if (vDepth < 30.0000) {
vec3 L = -normalize(sunDir);
    
{
vec2 pc = vWorld.xz / TR_PEBBLE;
float pfw = tFw / TR_PEBBLE;
vec2 ci = floor(pc);
float h = hashc(ci);
float dens = TR_PEBBLES * (0.5 + tVerge + 0.6 * vnoise(vWorld.xz * 0.7)) * (1.0 - 0.6 * tWorn);
if (fract(h * 5.31) < dens && pfw < 0.6) {
vec2 d = fract(pc) - 0.5 - (vec2(fract(h * 7.13), fract(h * 3.71)) - 0.5) * 0.4;
float r = 0.2400 * (0.7 + 0.6 * fract(h * 11.3));
float fade = 1.0 - smoothstep(0.3, 0.6, pfw);
float disc = 1.0 - smoothstep(r - pfw, r + pfw, length(d));
vec2 dn = d / r;
vec3 pn = vec3(dn.x, sqrt(max(0.0, 1.0 - dot(dn, dn))), dn.y);
float lit = clamp(dot(pn, L) / max(L.y, 0.25), 0.0, 1.6);
float shadow = (1.0 - smoothstep(r - pfw, r + pfw, length(d + L.xz * r * 0.6))) * (1.0 - disc);
vec3 stone = base * (0.75 + 0.55 * fract(h * 17.1)) * mix(1.0 - 0.5500, 1.0 + 0.5500 * 0.6, lit);
base = mix(base, stone, disc * fade);
base *= 1.0 - shadow * fade * 0.2800;
}
}
    
{
float rc = floor(along / 3.4000);
float rh = hashc(vec2(rc, 211.0));
float slant = (fract(rh * 7.7) - 0.5) * 1.6;
float rpos = (rc + 0.2 + 0.6 * fract(rh * 3.3)) * 3.4000 + across * slant + 0.15 * sin(across * 3.1 + rh * 20.0);
float on = step(rh, TR_RILLS) * (1.0 - 0.6 * tVerge);
float rw = fwA + fwC * abs(slant);
float rill = line(along - rpos, 0.0700 * (0.6 + 0.8 * fract(rh * 5.1)), rw) * on;
float bank = line(along - rpos - 0.08, 0.07, rw) * on;
base *= (1.0 - rill * 0.3000) * (1.0 + bank * 0.12);
}
    
{
vec2 lp = vWorld.xz / 0.2200;
float lfw = tFw / 0.2200;
vec2 li = floor(lp);
float lh = hashc(li + 101.0);
float dens = TR_LEAVES * (0.4 + 1.6 * tVerge) * smoothstep(0.3, 0.75, vnoise(vWorld.xz * 0.3846 + 3.0)) * 2.0;
if (lh < dens && lfw < 0.5) {
float a = fract(lh * 91.7) * 6.2832;
vec2 cs = vec2(cos(a), sin(a));
vec2 q = fract(lp) - 0.5 - (vec2(fract(lh * 13.7), fract(lh * 29.3)) - 0.5) * 0.3;
q = vec2(dot(q, cs), dot(q, vec2(-cs.y, cs.x))) / vec2(0.2800, 0.1300);
float e = length(q);
float leaf = (1.0 - smoothstep(1.0 - lfw * 4.0, 1.0 + lfw * 4.0, e)) * (1.0 - smoothstep(0.25, 0.5, lfw));
vec3 lc = mix(vec3(0.2700, 0.2200, 0.1400), vec3(0.4300, 0.3700, 0.2400), fract(lh * 53.1)) * (0.85 + 0.3 * step(0.0, q.y));
base = mix(base, lc, leaf);
}
}
}
 
if (cliff > 0.5) {
vec3 gn = normalize(cross(dFdx(vWorld), dFdy(vWorld)));
    
    
bool given = vHalf < -0.5;
float steep = given ? smoothstep(0.15, 0.55, clamp(-vHalf - 1.0, 0.0, 1.0))
: 1.0 - smoothstep(0.420, 0.620, abs(gn.y));
if (steep > 0.0) {
vec3 stone;
if (given) {
 
float v = vWorld.y / 0.450;
float row = floor(v);
float u = dot(vWorld.xz, vec2(0.8, 0.6)) / 0.950 + 0.5 * mod(row, 2.0);
vec2 cell = vec2(floor(u), row);
float fv = fract(v), fu = fract(u);
float wv = fwidth(v) * 1.0 + 0.04, wu = fwidth(u) * 1.0 + 0.03;
float joint = smoothstep(0.0, wv, fv) * (1.0 - smoothstep(1.0 - wv, 1.0, fv)) * smoothstep(0.0, wu, fu) * (1.0 - smoothstep(1.0 - wu, 1.0, fu));
float shade = (0.88 + 0.18 * hash21(cell)) * (0.86 + 0.14 * vnoise(vWorld.xz * 0.35 + vWorld.y * 0.2));
stone = vec3(0.600, 0.575, 0.520) * shade * mix(0.580, 1.0, joint);
} else {
        
float course = fract(vWorld.y / 0.550);
float joint = smoothstep(0.0, 0.07, course) * (1.0 - smoothstep(0.93, 1.0, course));
stone = vec3(0.660, 0.600, 0.500) * (0.8 + 0.2 * joint) * (0.92 + 0.08 * tex.g / max(0.001, dot(tex, bjs_v3(0.333))));
}
base = mix(base, stone, steep);
}
}
if (lanes > 0.5 && vHalf > 0.5) {
float rel = abs(across) / vHalf;
    
float lanes_l = max(1.0, floor(vHalf / 3.4000 + 0.35));
float lx = fract(rel * lanes_l);
polish = 1.0 - smoothstep(0.05, 0.15, min(abs(lx - 0.27), abs(lx - 0.73)));
float oil = (1.0 - smoothstep(0.03, 0.11, abs(lx - 0.5))) * (0.4 + 0.6 * vnoise(vec2(along * 0.4, rel * 3.0 + 5.0))) * marked;
float gutter = smoothstep(0.78, 1.0, rel);
base *= 1.0 + polish * 0.0700 - oil * 0.1400 - gutter * 0.2000;
    
base = mix(base, base * vec3(1.08, 1.0, 0.86), gutter * vnoise(vec2(along * 0.6, 3.0)));
if (marked > 0.5) {
float lc = abs(across);
float side = step(0.0, across);
      
float pc = floor(along / 17.0000);
float ph = hashc(vec2(pc, side * 3.0 + 7.0));
if (ph < 0.3200) {
float la = along - pc * 17.0000;
float a0 = fract(ph * 7.31) * 0.45 * 17.0000;
float a1 = a0 + (0.2 + 0.35 * fract(ph * 3.17)) * 17.0000;
float c0 = fract(ph * 11.7) * 0.55 * vHalf;
float c1 = min(vHalf, c0 + (0.3 + 0.5 * fract(ph * 5.93)) * vHalf);
float d = max(max(a0 - la, la - a1), max(c0 - lc, lc - c1));
float fw = fwA + fwC;
float shade = fract(ph * 23.1) < 0.7 ? 0.6400 : 1.3600;
base *= mix(1.0, shade, 1.0 - smoothstep(-fw, fw, d));
float rim = line(d, 0.07, fw);
base *= 1.0 - rim * 0.4;
gloss += rim * 0.6;
}
      
float tc = floor(along / 6.5000);
float th = hashc(vec2(tc, 31.0));
float tpos = (tc + 0.2 + 0.6 * fract(th * 9.13)) * 6.5000
+ 0.3 * sin(across * 1.3 + th * 40.0) + 0.1 * sin(across * 4.7 + th * 17.0);
float tspan = 1.0 - smoothstep(0.0, 0.3, abs(across - (fract(th * 5.71) - 0.5) * vHalf) - vHalf * (0.25 + 0.5 * fract(th * 3.37)));
float crack = line(along - tpos, 0.0500 * (0.7 + 0.6 * fract(th * 2.9)), fwA + fwC * 0.5) * step(th, 0.4500) * tspan;
float sc = floor(along / 21.0000);
float sh = hashc(vec2(sc, 57.0 + side));
float wob = 0.12 * sin(along * 0.37 + sh * 30.0) + 0.05 * sin(along * 1.9 + sh * 11.0);
float joint = fract(sh * 7.7) < 0.5 ? 0.12 : vHalf - 0.9;
float seam = line(lc - joint - wob, 0.0500, fwC + fwA * 0.2) * step(sh, 0.3500)
* (1.0 - smoothstep(0.3, 0.45, abs(fract(along / 21.0000) - 0.5)));
float sealant = clamp(crack + seam, 0.0, 1.0);
base *= 1.0 - sealant * 0.4500;
gloss += sealant;
      
float hc = floor(along / 31.0000);
float hh = hashc(vec2(hc, 91.0));
if (hh < 0.4200) {
float ha = (hc + 0.3 + 0.4 * fract(hh * 7.7)) * 31.0000;
float hx = (fract(hh * 13.3) < 0.5 ? -1.0 : 1.0) * vHalf * (0.25 + 0.4 * fract(hh * 4.1));
float r = length(vec2(along - ha, across - hx));
float fw = fwA + fwC;
float disc = 1.0 - smoothstep(0.3300 - fw, 0.3300 + fw, r);
float hatch = step(0.5, fract((along + across) * 7.0)) * (1.0 - smoothstep(0.02, 0.06, fw));
vec3 iron = bjs_v3(dot(base, bjs_v3(0.333))) * vec3(0.8, 0.76, 0.72) * (0.85 + 0.25 * hatch);
base = mix(base, iron, disc);
base *= 1.0 - line(r - 0.3300, 0.06, fw) * 0.5;
gloss += disc * 0.8;
}
}
}
 
  
{
float ltEdge = 0.0;
ltEdge = tVerge;
ltGloss = litterGround(vWorld.xz, vDepth, float(LITTER_SITE), ltEdge, ltFw, wetness, base);
}
float puddle = 0.0;
if (wetness > 0.01) {
float gutter = smoothstep(0.55, 1.0, abs(across) / max(vHalf, 0.5)) * marked;
    
puddle = smoothstep(0.52, 0.74, vnoise(vWorld.xz * 0.45) + tWorn * 0.18 - tVerge * 0.25);
base *= mix(1.0, mix(0.52, 0.34, puddle), wetness);
}
vec3 n = normalize(vNormal);
float sun = max(dot(n, -normalize(sunDir)), 0.0);
float up = n.y * 0.5 + 0.5;
vec3 lit = base * (mix(groundColour, skyColour, up) + sunColour * sun);
 
if (night > 0.01) lit += base * vec3(0.26, 0.21, 0.14) * night * (1.0 - wetness * 0.75);
  
if (ltGloss > 0.0) lit += sunColour * pow(max(dot(n, normalize(-normalize(sunDir) - normalize(vWorld - eye))), 0.0), 40.0) * ltGloss * 0.7;
 
{
vec3 view_l = normalize(vWorld - eye);
float fres = pow(1.0 - clamp(-view_l.y, 0.0, 1.0), 5.0);
float dry = (1.0 - wetness) * mix(0.35, 1.0, marked) * (1.0 - 0.8 * cliff);
dry *= TR_SHEEN;
lit = mix(lit, horizon * (1.0 - 0.85 * night), clamp(fres * 0.1200 * (0.7 + polish * 0.6 + gloss * 0.8) * dry, 0.0, 0.3));
vec3 hv = normalize(-normalize(sunDir) - view_l);
lit += sunColour * pow(max(dot(n, hv), 0.0), 28.0) * 0.0500 * (polish + gloss) * dry;
}
 
if (wetness > 0.01) {
vec3 view_l = normalize(vWorld - eye);
float grazing = clamp(-view_l.y, 0.0, 1.0);
float fresnel = 0.06 + 0.94 * pow(1.0 - grazing, 3.6);
vec3 refl = mix(horizon, zenith, smoothstep(0.0, 0.45, grazing));
 
refl += vec3(1.00, 0.78, 0.44) * night * puddle * 1.15;
    
float mirror = mix(0.45, 1.0, marked) * mix(0.58, 1.0, puddle) * wetness;
mirror *= puddle;
lit = mix(lit, refl, clamp(fresnel * mirror, 0.0, 0.92));
    
vec3 h = normalize(-normalize(sunDir) - view_l);
lit += sunColour * pow(max(dot(n, h), 0.0), 190.0) * wetness * (0.35 + 0.65 * puddle) * 1.5;
}
float fog = 1.0 - exp(-vDepth * fogDensity);
bjs_out = vec4(mix(lit, fogColour, clamp(fog, 0.0, 1.0)), 1.0);

  ALBEDO = bjs_lin(bjs_out.rgb);
#ifdef BJS_GROUND
  ALPHA = 1.0;
#endif

}