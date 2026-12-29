// translated from Babylon (vertex:fountain / fragment:fountain) by godot-spike/tools/bjs2godot.mjs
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
#define time (bjs_time + 87.841)
uniform vec3 fogColour;
uniform float fogDensity;
varying vec2 vUV;
varying float vKind;
varying float vDepth;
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
float h(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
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

vec3 p = position;
  
p.x += sin(time * 7.0 + position.y * 3.1 + position.z * 1.7) * 0.03 * color.g;
p.z += cos(time * 6.0 + position.y * 2.7 + position.x * 1.3) * 0.03 * color.g;
bjs_pos = worldViewProjection * vec4(p, 1.0);
vUV = uv;
vKind = color.r;
vDepth = bjs_pos.w;

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  vec4 bjs_out = vec4(0.0);

  
float along = vUV.y * 6.0 - time * (vKind > 0.5 ? 1.2 : 2.4);
float lane = floor(vUV.x * 14.0);
float s = fract(along + h(vec2(lane, 0.0)) * 3.0);
float streak = smoothstep(0.0, 0.25, s) * (1.0 - smoothstep(0.45, 1.0, s));
float sparkle = step(0.93, h(vec2(lane, floor(along * 3.0))));
vec3 water = mix(vec3(0.55, 0.72, 0.82), vec3(0.95, 0.98, 1.0), 0.45 + 0.55 * streak);
float a = 0.18 + 0.4 * streak + 0.3 * sparkle;
  
if (vKind > 1.5 && vKind < 2.5) { water = vec3(0.93, 0.96, 0.98);
a = 0.35 + 0.45 * h(floor(vUV * 18.0) + floor(time * 8.0));
}
  
if (vKind > 2.5) { water = vec3(0.88, 0.93, 0.96);
a = (0.1 + 0.45 * streak + 0.2 * sparkle) * pow(1.0 - vUV.y, 1.5);
}
  
a *= 1.0 - pow(abs(vUV.x * 2.0 - 1.0), 4.0) * 0.6;
float fog = 1.0 - exp(-vDepth * fogDensity);
bjs_out = vec4(mix(water, fogColour, clamp(fog, 0.0, 1.0)), a * (1.0 - fog * 0.7));

  ALBEDO = bjs_lin(bjs_out.rgb); ALPHA = clamp(bjs_out.a, 0.0, 1.0);
}