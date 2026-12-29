// translated from Babylon (vertex:shadowBlob / fragment:shadowBlob) by godot-spike/tools/bjs2godot.mjs
shader_type spatial;
#ifdef BJS_GROUND
#ifdef BJS_GROUND_DEPTH
render_mode unshaded, cull_disabled, blend_mul, depth_draw_always;
#else
render_mode unshaded, cull_disabled, blend_mul, depth_draw_never;
#endif
#else
render_mode unshaded, cull_disabled, blend_mul, depth_draw_never;
#endif
#define NUM_BONE_INFLUENCERS 0
#define NUM_MORPH_INFLUENCERS 0
global uniform vec3 bjs_eye;
global uniform float bjs_time;
uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)
uniform float layerPush = 0.08;
uniform float fogDensity;
uniform vec3 shade;
varying float vDepth;
varying float vSoft;
varying vec2 vLocal;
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
  vec4 bjs_pos = vec4(0.0);

mat4 W = mat4(world0, world1, world2, world3);
vec4 wp = W * vec4(position, 1.0);
bjs_pos = viewProjection * wp;
vDepth = bjs_pos.w;
vSoft = 1.0;
vLocal = position.xz;

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  vec4 bjs_out = vec4(0.0);

  
float r = clamp(1.0 - length(vLocal) * 2.0, 0.0, 1.0);
float a = smoothstep(0.0, 0.75, r);
float fade = exp(-vDepth * fogDensity * 1.6);
vec3 k = mix(bjs_v3(1.0), shade, a * vSoft * fade);
bjs_out = vec4(k, 1.0);

  ALBEDO = bjs_lin(bjs_out.rgb); ALPHA = clamp(bjs_out.a, 0.0, 1.0);
}