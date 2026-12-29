// translated from Babylon (vertex:shadowLeaf / fragment:shadowLeaf) by godot-spike/tools/bjs2godot.mjs
shader_type spatial;
#ifdef BJS_GROUND
#ifdef BJS_GROUND_DEPTH
render_mode unshaded, cull_disabled, blend_mul, depth_draw_always;
#else
render_mode unshaded, cull_disabled, blend_mul, depth_draw_never;
#endif
#else
render_mode unshaded, cull_disabled, blend_mul, depth_draw_always;
#endif
#define NUM_BONE_INFLUENCERS 0
#define NUM_MORPH_INFLUENCERS 0
global uniform vec3 bjs_eye;
global uniform float bjs_time;
uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)
uniform float layerPush = 0.08;
#define time (bjs_time + 100.700)
uniform float fogDensity;
uniform vec3 shade;
uniform vec4 leafA;
uniform vec4 leafB;
varying float vDepth;
varying float vSoft;
varying float vEdge;
varying float vSolid;
varying float vSeed;
varying vec2 vWorld;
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
float hash(vec2 p) {
p = fract(p * vec2(123.34, 456.21));
p += dot(p, p + 45.32);
return fract(p.x * p.y);
}
float vnoise(vec2 p) {
vec2 f = fract(p);
  
vec2 i = mod(floor(p), 512.0);
f = f * f * (3.0 - 2.0 * f);
float a = hash(i);
float b = hash(mod(i + vec2(1.0, 0.0), 512.0));
float c = hash(mod(i + vec2(0.0, 1.0), 512.0));
float d = hash(mod(i + vec2(1.0, 1.0), 512.0));
return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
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
  vec4 color = CUSTOM0;
  vec4 bjs_pos = vec4(0.0);

bjs_pos = worldViewProjection * vec4(position, 1.0);
vDepth = bjs_pos.w;
vSoft = color.r;
vEdge = color.g;
vSolid = color.b;
vSeed = color.a;
vWorld = (world * vec4(position, 1.0)).xz;

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  vec4 bjs_out = vec4(0.0);

  
  
  
  
float fade = exp(-vDepth * fogDensity * 1.6);
float mottle = 1.0 - smoothstep(leafB.x, leafB.y, vDepth);
vec2 o = vec2(vSeed * 71.3, vSeed * 37.9);
vec2 sway = vec2(sin(time * 0.9 + vWorld.y * 0.13), cos(time * 0.7 + vWorld.x * 0.11)) * leafB.w;
float big = vnoise((vWorld + o) / leafA.x);
float fine = vnoise((vWorld + o * 1.7 + sway) / leafA.y);
float n = big * 0.55 + fine * 0.45;
n = mix(0.5, n, mottle);
float e = smoothstep(0.0, leafA.w, vEdge);
  
float cover = leafA.z * e;
float thr = 0.5 + (cover - 0.5) * 0.9;
if (vSolid < 0.5 && n > thr + 0.02 * (1.0 - mottle)) discard;
  
float depth = mix(0.82, 1.0, smoothstep(thr, thr - 0.18, n));
float k = vSoft * fade * mix(leafB.z, depth, mottle);
  
if (vSolid > 0.5) {
if (mottle < 0.01) discard;
k = vSoft * fade * mix(0.5, 1.0, mottle);
}
bjs_out = vec4(mix(bjs_v3(1.0), shade, k), 1.0);

  ALBEDO = bjs_lin(bjs_out.rgb); ALPHA = clamp(bjs_out.a, 0.0, 1.0);
}