// translated from Babylon (vertex:water / fragment:water) by godot-spike/tools/bjs2godot.mjs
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
#define eye bjs_eye
#define time (bjs_time + 100.651)
uniform vec3 sunDir;
uniform vec3 sunColour;
uniform vec3 skyColour;
uniform vec3 groundColour;
uniform vec3 fogColour;
uniform vec3 zenith;
uniform vec3 horizon;
uniform float fogDensity;
uniform vec3 deep;
varying vec3 vWorld;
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
float waves(vec2 p) {
return sin(p.x * 0.7 + time * 0.9) * 0.5
+ sin(p.y * 0.53 - time * 0.7) * 0.35
+ sin((p.x + p.y) * 1.7 + time * 1.6) * 0.15;
}
vec3 skyAt(vec3 dir) {
float up = clamp(dir.y, -1.0, 1.0);
return up > 0.0
? mix(horizon, zenith, pow(max(up, 0.0), 0.55))
: mix(horizon * 0.55, groundColour * 1.4, pow(max(-up, 0.0), 0.6));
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
  vec4 bjs_pos = vec4(0.0);

vec4 wp = world * vec4(position, 1.0);
bjs_pos = worldViewProjection * vec4(position, 1.0);
vWorld = wp.xyz;
vDepth = bjs_pos.w;

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  mat4 view = bjs_S * VIEW_MATRIX * bjs_S; mat4 projection = PROJECTION_MATRIX * bjs_S; mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_S;
  vec4 bjs_out = vec4(0.0);

vec2 p = vWorld.xz * 0.35;
  
float e = 0.35;
float h = waves(p);
vec3 n = normalize(vec3(waves(p + vec2(e, 0.0)) - h, 6.0, waves(p + vec2(0.0, e)) - h));
vec3 view_l = normalize(vWorld - eye);
float cosine = clamp(dot(-view_l, n), 0.0, 1.0);
float fresnel = 0.02 + 0.98 * pow(1.0 - cosine, 5.0);
vec3 reflected = reflect(view_l, n);
vec3 sky = skyAt(reflected);
float glitter = pow(max(dot(reflected, -normalize(sunDir)), 0.0), 400.0);
vec3 lit = mix(deep, sky, clamp(fresnel * 1.2, 0.0, 0.96)) + sunColour * glitter * 2.2;
float fog = 1.0 - exp(-vDepth * fogDensity);
bjs_out = vec4(mix(lit, fogColour, clamp(fog, 0.0, 1.0)), 1.0);

  ALBEDO = bjs_lin(bjs_out.rgb); ALPHA = clamp(bjs_out.a, 0.0, 1.0);
}