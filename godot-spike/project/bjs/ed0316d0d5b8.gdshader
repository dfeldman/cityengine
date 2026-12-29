// translated from Babylon (vertex:fountainWater / fragment:waterFlow) by godot-spike/tools/bjs2godot.mjs
shader_type spatial;
#ifdef BJS_GROUND
#ifdef BJS_GROUND_DEPTH
render_mode unshaded, cull_disabled, blend_mix, depth_draw_always;
#else
render_mode unshaded, cull_disabled, blend_mix, depth_draw_never;
#endif
#else
render_mode unshaded, cull_disabled, blend_mix, depth_draw_never;
#endif
#define NUM_BONE_INFLUENCERS 0
#define NUM_MORPH_INFLUENCERS 0
global uniform vec3 bjs_eye;
global uniform float bjs_time;
uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)
uniform float layerPush = 0.08;
#define time (bjs_time + 179.550)
uniform float light;
uniform vec3 fogColour;
uniform float fogDensity;
varying vec2 vUV;
varying vec4 vData;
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
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}
float noise(vec2 p) {
vec2 i = floor(p), f = fract(p);
f = f * f * (3.0 - 2.0 * f);
return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
float fbm(vec2 p) { return noise(p) * 0.55 + noise(p * 2.13 + 3.1) * 0.3 + noise(p * 4.7 + 7.3) * 0.15;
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
  vec2 uv = UV;
  vec4 color = CUSTOM0;
  vec4 bjs_pos = vec4(0.0);

vec4 w = world * vec4(position, 1.0);
vWorld = w.xyz;
vUV = uv;
vData = color;
bjs_pos = viewProjection * w;
vDepth = bjs_pos.w;

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  vec4 bjs_out = vec4(0.0);

float across = vUV.x, t = vUV.y, seed = vData.r * 97.0, life = max(vData.g, 0.01);
float jet = vData.b;
float f = t / life;

  
float streak = fbm(vec2(across * (jet > 0.5 ? 2.2 : 7.0) + seed, (t - time) * 3.2));
float fine = noise(vec2(across * 18.0 + seed, (t - time) * 11.0));
  
float core = 1.0 - smoothstep(0.0, 0.85, abs(across));
float body = mix(0.55 + 0.45 * core, 0.35 + 0.65 * streak, smoothstep(0.0, 0.35, f));
float drops = step(0.55 - 0.35 * smoothstep(0.55, 1.0, f), fine * 0.6 + streak * 0.5);
float a = body * mix(1.0, drops, smoothstep(0.45, 0.95, f));
  
a *= (1.0 - smoothstep(0.55, 1.0, abs(across))) * (1.0 - smoothstep(0.9, 1.0, f));
a *= jet > 0.5 ? 0.85 : 0.75;
if (a < 0.02) discard;
vec3 water = mix(vec3(0.62, 0.74, 0.8), vec3(0.97, 0.98, 1.0), smoothstep(0.3, 0.8, streak + 0.3 * f));
vec3 c = water * light;
float fog = 1.0 - exp(-vDepth * fogDensity);
bjs_out = vec4(mix(c, fogColour, clamp(fog, 0.0, 1.0)), a);

  ALBEDO = bjs_lin(bjs_out.rgb); ALPHA = clamp(bjs_out.a, 0.0, 1.0);
}