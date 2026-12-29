// translated from Babylon (vertex:carkit / fragment:carkit) by godot-spike/tools/bjs2godot.mjs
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
#define NUM_BONE_INFLUENCERS 0
#define NUM_MORPH_INFLUENCERS 0
global uniform vec3 bjs_eye;
global uniform float bjs_time;
uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)
uniform float layerPush = 0.08;
#define eye bjs_eye
#define time (bjs_time + 51.185)
uniform float night;
uniform vec3 sunDir;
uniform vec3 sunColour;
uniform vec3 skyColour;
uniform vec3 groundColour;
uniform vec3 fogColour;
uniform float fogDensity;
uniform sampler2D letters : filter_linear_mipmap_anisotropic, repeat_disable;
varying vec3 vPos;
varying vec3 vNormal;
varying vec3 vBase;
varying vec3 vEmit;
varying float vGlass;
varying float vAO;
varying vec3 vLocal;
varying vec3 vLocalN;
varying float vBands;
varying float vPainted;
varying float vChecker;
varying vec3 vPaint2;
varying vec2 vUV;
varying float vLetter;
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
float flash(float t, float hz) { return step(0.5, fract(t * hz));
}
bool is(float r, float k) { return abs(r - k) < 0.5;
}
vec3 environment(vec3 r) {
vec3 horizon = mix(skyColour, bjs_v3(1.0), 0.15);
vec3 up = mix(horizon, skyColour * 0.9, smoothstep(0.0, 0.6, r.y));
vec3 down = groundColour * 0.45;
return mix(down, up, smoothstep(-0.02, 0.02, r.y));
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
  vec2 uv = UV;
  vec4 color = CUSTOM0;
  float role = CUSTOM1.x;
  vec4 paint = CUSTOM2;
  vec4 paint2 = CUSTOM3;
  vec4 lights = vec4(0.0);
  vec4 bjs_pos = vec4(0.0);

mat4 W = mat4(world0, world1, world2, world3);
vec4 wp = W * vec4(position, 1.0);
vPos = wp.xyz;
vNormal = normalize(transpose(inverse(mat3(W))) * normal);
bjs_pos = viewProjection * wp;
vLocal = position;
vLocalN = normal;
vBands = paint2.a;
vPainted = (is(role, 1.0) || is(role, 2.0) || is(role, 3.0)) ? 1.0 : 0.0;
vChecker = is(role, 12.0) ? 1.0 : 0.0;
vPaint2 = paint2.rgb;
vUV = uv;
vLetter = (is(role, 14.0) || is(role, 15.0) || is(role, 16.0)) ? 1.0 : 0.0;
  
vAO = mix(1.0, mix(0.62, 1.0, smoothstep(0.08, 0.8, position.y)), color.a);
vec3 base = color.rgb;
vec3 emit = bjs_v3(0.0);
vGlass = 0.0;
float brake = lights.x, ind = lights.y, head = lights.z, flags = lights.w;
float reverse = mod(flags, 2.0);
float beacon = mod(floor(flags / 2.0), 2.0);
float signOn = mod(floor(flags / 4.0), 2.0);
float blink = flash(time + paint.w, 1.5);
float strobe = flash(time + paint.w, 2.5);
bool left = abs(ind - 1.0) < 0.5 || abs(ind - 3.0) < 0.5;
bool right = abs(ind - 2.0) < 0.5 || abs(ind - 3.0) < 0.5;
if (is(role, 1.0)) base = paint.rgb;
  
else if (is(role, 2.0)) base = paint2.a > 10.5 ? paint.rgb : paint2.rgb;
else if (is(role, 3.0)) vGlass = 1.0;
else if (is(role, 4.0)) emit = vec3(1.0, 0.96, 0.82) * head * 1.3;
else if (is(role, 5.0)) emit = vec3(1.0, 0.04, 0.02) * max(brake * 1.5, head * 0.45);
else if (is(role, 6.0)) emit = left ? vec3(1.0, 0.42, 0.0) * blink * 1.25 : bjs_v3(0.0);
else if (is(role, 7.0)) emit = right ? vec3(1.0, 0.42, 0.0) * blink * 1.25 : bjs_v3(0.0);
else if (is(role, 8.0)) emit = bjs_v3(1.0) * reverse;
  
else if (is(role, 9.0)) emit = normalize(color.rgb) * beacon * strobe * 1.8;
else if (is(role, 10.0)) emit = normalize(color.rgb) * beacon * (1.0 - strobe) * 1.8;
else if (is(role, 11.0)) emit = color.rgb * max(signOn, night) * 0.9;
else if (is(role, 15.0)) base = paint.rgb;
else if (is(role, 16.0)) base = paint2.rgb;
else if (is(role, 13.0)) emit = vec3(0.15, 1.0, 0.35) * max(signOn, night) * 1.4;
vBase = base;
vEmit = emit;

  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  vec4 bjs_out = vec4(0.0);

vec3 N = normalize(vNormal);
vec3 V = normalize(eye - vPos);
float ndv = max(dot(N, V), 0.0);
float nl = dot(N, sunDir);
  
float diffuse = max(nl, 0.0) * 0.8 + (nl * 0.5 + 0.5) * 0.2;
vec3 hemi = mix(groundColour, skyColour, N.y * 0.5 + 0.5);
vec3 light = sunColour * diffuse + hemi;
vec3 R = reflect(-V, N);
float glint = max(dot(R, sunDir), 0.0);
float fres = pow(1.0 - ndv, 3.0);
vec3 col;
vec3 base = vBase;
float glass = vGlass;
  
if (vLetter > 0.5 && texture(letters, vUV).a < 0.5) discard;
 
if (vChecker > 0.5) {
    
vec2 c = floor(vec2(vLocal.z, vLocal.y) / 0.06);
base = mod(c.x + c.y, 2.0) < 0.5 ? bjs_v3(0.06) : bjs_v3(0.95);
}
if (vBands > 10.5 && vPainted > 0.5 && abs(vLocalN.y) < 0.6) {
 
float H = vBands - 10.0, y = vLocal.y;
float belt = 0.29 * H;
if (vLocalN.z > 0.7) { if (y < belt - 0.02) base = vPaint2;
}
else if (y > belt + 0.03 && y < H - 0.42) { glass = 1.0;
}
else if (y >= H - 0.42 && glass > 0.5) { glass = 0.0;
}
else if (y > 0.1 && y < 0.24 * H) { base = vPaint2;
glass = 0.0;
}
    
if (vLocalN.z <= 0.7 && glass < 0.5 && y < belt + 0.03 && vLocal.z > 4.6) base = vPaint2;

}
else if (vBands > 0.5 && vPainted > 0.5 && abs(vLocalN.y) < 0.6 && vLocalN.z < 0.7) {
float H = vBands, y = vLocal.y;
bool top = y > 0.71 * H && y < 0.87 * H;
bool skirt = y > 0.1 && y < 0.27 * H;
if (top || skirt) { base = vec3(0.8, 0.1, 0.09);
glass = 0.0;
}
    
else if (y >= 0.87 * H && glass > 0.5) { base = vec3(0.7, 0.71, 0.72);
glass = 0.0;
}
}
if (glass > 0.5) {
    
    
vec3 tint = vec3(0.13, 0.16, 0.21);
col = tint * light + environment(R) * (0.05 + 0.3 * fres) + sunColour * pow(glint, 160.0) * 1.0;
} else {
col = base * light;
    
col += environment(R) * (0.03 + 0.22 * fres);
col += sunColour * pow(glint, 40.0) * 0.28;
}
col *= vAO;
col *= 1.0 - night * 0.68;
col += vEmit;
float d = length(eye - vPos) * fogDensity;
col = mix(fogColour, col, exp(-d * d));
bjs_out = vec4(col, 1.0);

  ALBEDO = bjs_lin(bjs_out.rgb);
#ifdef BJS_GROUND
  ALPHA = 1.0;
#endif

}