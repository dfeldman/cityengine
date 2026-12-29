// translated from Babylon (vertex:skyDome / fragment:skyDome) by godot-spike/tools/bjs2godot.mjs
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
#define NUM_BONE_INFLUENCERS 0
#define NUM_MORPH_INFLUENCERS 0
#define SUN_DISC_IN 0.99935
#define SUN_DISC_OUT 0.99975
#define SUN_HALO_K 220.0
#define SUN_HALO_A 0.55
#define SUN_WIDE_K 12.0
#define SUN_WIDE_A 0.16
#define CLOUD_SCALE 0.0022
#define CLOUD_H 900.0
#define CLOUD_WIND 6.0
#define CLOUD_OCT 4
#define CLOUD_SOFT 0.16
#define CLOUD_HORIZ0 0.025
#define CLOUD_HORIZ1 0.20
#define CLOUD_LIT_STEP 0.045
#define CLOUD_MAXA 0.92
#define CLOUD_TH_EMPTY 0.74
#define CLOUD_TH_FULL 0.30
global uniform vec3 bjs_eye;
global uniform float bjs_time;
uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)
uniform float layerPush = 0.08;
#define time (bjs_time + 51.185)
uniform vec3 zenith;
uniform vec3 horizon;
uniform vec3 sunDir;
uniform vec3 sunColour;
uniform float night;
uniform float cover;
uniform vec3 shade;
varying vec3 vDir;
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
float hash2(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}
float vnoise(vec2 p) {
vec2 i = floor(p), f = fract(p);
vec2 u = f * f * (3.0 - 2.0 * f);
return mix(mix(hash2(i), hash2(i + vec2(1.0, 0.0)), u.x), mix(hash2(i + vec2(0.0, 1.0)), hash2(i + 1.0), u.x), u.y);
}
float fbm(vec2 p) {
float v = 0.0, a = 0.5;
for (int k = 0;
k < CLOUD_OCT;
k++) { v += a * vnoise(p);
p = p * 2.03 + vec2(17.1, 9.2);
a *= 0.5;
}
return v;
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
  vec4 bjs_pos = vec4(0.0);

vDir = normalize(position);
bjs_pos = worldViewProjection * vec4(position, 1.0);

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  vec4 bjs_out = vec4(0.0);

vec3 d = normalize(vDir);
float up = clamp(d.y, 0.0, 1.0);
vec3 sky = mix(horizon, zenith, pow(up, 0.62));
vec3 toSun = -normalize(sunDir);
float cosA = dot(d, toSun);
  
float disc = smoothstep(SUN_DISC_IN, SUN_DISC_OUT, cosA);
  
float glow = pow(max(cosA, 0.0), SUN_HALO_K) * SUN_HALO_A + pow(max(cosA, 0.0), SUN_WIDE_K) * SUN_WIDE_A;
vec3 col = sky + sunColour * glow;
  
  
  
float cloudA = 0.0;
if (cover > 0.0 && d.y > CLOUD_HORIZ0) {
vec2 uv = d.xz / d.y * CLOUD_H * CLOUD_SCALE + vec2(time, time * 0.3) * CLOUD_WIND * CLOUD_SCALE;
float n = fbm(uv);
float th = mix(CLOUD_TH_EMPTY, CLOUD_TH_FULL, cover);
float dens = smoothstep(th, th + CLOUD_SOFT, n);
if (dens > 0.0) {
vec2 sxz = normalize(toSun.xz + bjs_v2(1e-4));
float n2 = fbm(uv + sxz * CLOUD_LIT_STEP);
float lit = clamp(0.55 + (n - n2) * 6.0, 0.0, 1.0);
vec3 cLit = mix(bjs_v3(1.0), sunColour, 0.55) * 1.05;
vec3 cloud = mix(shade, cLit, lit);
      
cloud += sunColour * pow(max(cosA, 0.0), 40.0) * (1.0 - dens) * 0.9;
      
cloud = mix(cloud, horizon, smoothstep(0.35, 0.0, d.y) * 0.6);
cloudA = dens * CLOUD_MAXA * smoothstep(CLOUD_HORIZ0, CLOUD_HORIZ1, d.y);
col = mix(col, cloud, cloudA);
}
}
  
if (night > 0.5) {
    
    
vec2 cell = d.xz / max(0.012, abs(d.y) * 0.04 + 0.012);
vec2 g = floor(cell);
float r = fract(sin(dot(g, vec2(12.9898, 78.233))) * 43758.5453);
vec2 at = fract(cell) - 0.5 - (vec2(fract(r * 13.0), fract(r * 29.0)) - 0.5) * 0.6;
float dot1 = smoothstep(0.16, 0.04, length(at));
col += bjs_v3(step(0.9965, r) * dot1 * max(0.0, d.y) * (0.7 + 0.6 * fract(r * 91.0))) * (1.0 - cloudA);
}
col = mix(col, sunColour * 1.45, disc * (1.0 - cloudA * 0.85));
bjs_out = vec4(col, 1.0);

  ALBEDO = bjs_lin(bjs_out.rgb);
#ifdef BJS_GROUND
  ALPHA = 1.0;
#endif

}