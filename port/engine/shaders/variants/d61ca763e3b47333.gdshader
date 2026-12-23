#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_back, fog_disabled;
// carkit render/material.ts lighting (a wrapped flat sun, a sky/ground hemisphere, a clear coat, opaque glass reflecting the
// sky), in display colours then converted once (bjs-common.gdshaderinc bjs_lin). Lit in Godot's world frame: the TS look's
// directions are in the TS frame, z flipped at the root (bjs_F), so sunDir is flipped here; everything else is frame-free.
uniform vec3 sunDir = vec3(-0.44, 0.69, -0.33);
uniform vec3 sunColour = vec3(0.72, 0.69, 0.63);
uniform vec3 skyColour = vec3(0.56, 0.6, 0.68);
uniform vec3 groundColour = vec3(0.4, 0.38, 0.35);
uniform vec3 fogColour = vec3(0.8, 0.84, 0.9);
uniform float fogDensity = 0.0015;
varying vec3 vWPos; varying vec3 vWN;
#define LETTERS
uniform float night = 0.0;
#ifdef LETTERS
uniform sampler2D letters : filter_linear;
#endif
varying vec2 vUV2; varying float vLetter;
varying vec3 vBase; varying vec3 vEmit; varying float vGlass; varying float vAO;
varying vec3 vLocal; varying vec3 vLocalN; varying float vBands; varying float vPainted; varying float vChecker; varying vec3 vPaint2;
vec3 unpack(float v) { float r = floor(v / 65536.0); float g = floor((v - r * 65536.0) / 256.0); float b = v - r * 65536.0 - g * 256.0; return vec3(r, g, b) / 255.0; }
float flash(float t, float hz) { return step(0.5, fract(t * hz)); }
bool isr(float r, float k) { return abs(r - k) < 0.5; }
void vertex() {
  float role = UV.x;
  vec3 paint = unpack(INSTANCE_CUSTOM.x);
  vec3 paint2 = unpack(INSTANCE_CUSTOM.y);
  float fl = INSTANCE_CUSTOM.z;
  float brake = mod(fl, 2.0);
  float ind = mod(floor(fl / 2.0), 4.0);
  float head = mod(floor(fl / 8.0), 2.0);
  float reverse = mod(floor(fl / 16.0), 2.0);
  float beacon = mod(floor(fl / 32.0), 2.0);
  float signOn = mod(floor(fl / 64.0), 2.0);
  float w = INSTANCE_CUSTOM.w;
  vBands = floor(w) / 100.0;
  float phase = fract(w);
  vLocal = VERTEX; vLocalN = NORMAL; vPaint2 = paint2;
  vWPos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; vWN = normalize(mat3(MODEL_MATRIX) * NORMAL);
  vPainted = (isr(role, 1.0) || isr(role, 2.0) || isr(role, 3.0)) ? 1.0 : 0.0;
  vChecker = isr(role, 12.0) ? 1.0 : 0.0;
  vUV2 = UV2;
  vLetter = (isr(role, 14.0) || isr(role, 15.0) || isr(role, 16.0)) ? 1.0 : 0.0;   // lettering: letters.ts, the atlas's alpha cuts the letterforms out of the label's quad
  vAO = mix(1.0, mix(0.62, 1.0, smoothstep(0.08, 0.8, VERTEX.y)), COLOR.a);
  vec3 base = COLOR.rgb;
  vec3 emit = vec3(0.0);
  vGlass = 0.0;
  float blink = flash(TIME + phase, 1.5);
  float strobe = flash(TIME + phase, 2.5);
  bool left = abs(ind - 1.0) < 0.5 || abs(ind - 3.0) < 0.5;
  bool right = abs(ind - 2.0) < 0.5 || abs(ind - 3.0) < 0.5;
  if (isr(role, 1.0)) base = paint;
  else if (isr(role, 2.0)) base = vBands > 10.5 ? paint : paint2;
  else if (isr(role, 3.0)) vGlass = 1.0;
  else if (isr(role, 4.0)) emit = vec3(1.0, 0.96, 0.82) * head * 1.3;
  else if (isr(role, 5.0)) emit = vec3(1.0, 0.04, 0.02) * max(brake * 1.5, head * 0.45);
  else if (isr(role, 6.0)) emit = left ? vec3(1.0, 0.42, 0.0) * blink * 1.25 : vec3(0.0);
  else if (isr(role, 7.0)) emit = right ? vec3(1.0, 0.42, 0.0) * blink * 1.25 : vec3(0.0);
  else if (isr(role, 8.0)) emit = vec3(reverse);
  else if (isr(role, 9.0)) emit = normalize(COLOR.rgb) * beacon * strobe * 1.8;
  else if (isr(role, 10.0)) emit = normalize(COLOR.rgb) * beacon * (1.0 - strobe) * 1.8;
  else if (isr(role, 11.0)) emit = COLOR.rgb * max(signOn, night) * 0.9;
  else if (isr(role, 13.0)) emit = vec3(0.15, 1.0, 0.35) * max(signOn, night) * 1.4;
  else if (isr(role, 15.0)) base = paint;
  else if (isr(role, 16.0)) base = paint2;
  vBase = base; vEmit = emit;
}
void fragment() {
  vec3 base = vBase; float glass = vGlass;
#ifdef LETTERS
  if (vLetter > 0.5 && texture(letters, vUV2).a < 0.5) discard;
#endif
  if (vChecker > 0.5) { vec2 c = floor(vec2(vLocal.z, vLocal.y) / 0.06); base = mod(c.x + c.y, 2.0) < 0.5 ? vec3(0.06) : vec3(0.95); }
  if (vBands > 10.5 && vPainted > 0.5 && abs(vLocalN.y) < 0.6) {
    float H = vBands - 10.0, y = vLocal.y;
    float belt = 0.29 * H;
    if (vLocalN.z > 0.7) { if (y < belt - 0.02) base = vPaint2; }
    else if (y > belt + 0.03 && y < H - 0.42) { glass = 1.0; }
    else if (y >= H - 0.42 && glass > 0.5) { glass = 0.0; }
    else if (y > 0.1 && y < 0.24 * H) { base = vPaint2; glass = 0.0; }
    if (vLocalN.z <= 0.7 && glass < 0.5 && y < belt + 0.03 && vLocal.z > 4.6) base = vPaint2;
  } else if (vBands > 0.5 && vPainted > 0.5 && abs(vLocalN.y) < 0.6 && vLocalN.z < 0.7) {
    float H = vBands, y = vLocal.y;
    bool top = y > 0.71 * H && y < 0.87 * H;
    bool skirt = y > 0.1 && y < 0.27 * H;
    if (top || skirt) { base = vec3(0.8, 0.1, 0.09); glass = 0.0; }
    else if (y >= 0.87 * H && glass > 0.5) { base = vec3(0.7, 0.71, 0.72); glass = 0.0; }
  }
  vec3 N = normalize(vWN);
  if (!FRONT_FACING) N = -N;
  vec3 eyeW = CAMERA_POSITION_WORLD;
  vec3 V = normalize(eyeW - vWPos);
  vec3 L = normalize(vec3(sunDir.x, sunDir.y, -sunDir.z));
  float ndv = max(dot(N, V), 0.0);
  float nl = dot(N, L);
  float diffuse = max(nl, 0.0) * 0.8 + (nl * 0.5 + 0.5) * 0.2;   // material.ts: a wrapped sun
  vec3 hemi = mix(groundColour, skyColour, N.y * 0.5 + 0.5);
  vec3 light = sunColour * diffuse + hemi;
  vec3 R = reflect(-V, N);
  float glint = max(dot(R, L), 0.0);
  float fres = pow(1.0 - ndv, 3.0);
  vec3 horizon = mix(skyColour, vec3(1.0), 0.15);
  vec3 envUp = mix(horizon, skyColour * 0.9, smoothstep(0.0, 0.6, R.y));
  vec3 env = mix(groundColour * 0.45, envUp, smoothstep(-0.02, 0.02, R.y));   // material.ts environment()
  vec3 col;
  if (glass > 0.5) {   // (port: more than material.ts, whose glass was one flat blue) the street in the window: a skyline of house fronts, the sky with a few clouds over it, and a dim seat line inside
    vec3 Q = normalize(vec3(R.x, R.y * 0.8 + 0.4, R.z)); vec3 up = mix(horizon, skyColour * 0.9, smoothstep(0.0, 0.6, Q.y));   // (bowed glass: it shows more sky than a flat pane, and the rider looks down on it)
    float az = atan(Q.x, Q.z) * 9.0 + (vWPos.x + vWPos.z) * 0.05, house = floor(az), h1 = fract(sin(house * 12.9898) * 43758.5453), h2 = fract(sin((house + 1.0) * 12.9898) * 43758.5453), k = smoothstep(0.9, 1.0, fract(az));
    float roof = 0.2 + 0.24 * mix(h1, h2, k), aa = 0.02 + fwidth(Q.y);
    vec2 cu = Q.xz / max(Q.y + 0.25, 0.1) * 2.2 + vWPos.xz * 0.02; float cloud = smoothstep(0.35, 0.95, 0.5 + 0.25 * sin(cu.x * 1.7 + sin(cu.y * 1.3)) + 0.25 * sin(cu.y * 2.3 + 1.7 * sin(cu.x * 0.9)));
    vec3 front = mix(groundColour, vec3(0.62, 0.57, 0.5), 0.55 + 0.35 * mix(h1, h2, k)) * (0.5 + 0.5 * dot(skyColour, vec3(0.333))); front *= 0.86 + 0.14 * step(0.45, fract(az * 4.0)) * step(0.4, fract(Q.y * 22.0));
    vec3 sky = mix(up, vec3(1.0) * dot(skyColour, vec3(0.45)) + 0.1, cloud * 0.6);
    vec3 world = mix(groundColour * 0.8, mix(front, sky, smoothstep(roof - aa, roof + aa, Q.y)), smoothstep(-0.03, 0.03, Q.y));
    float mirror = 0.34 + 0.6 * pow(1.0 - ndv, 4.0); vec3 inside = vec3(0.1, 0.115, 0.135) * light;
    col = mix(inside, world, mirror) + sunColour * pow(glint, 220.0) * 1.4;
  }
  else col = base * light + env * (0.03 + 0.22 * fres) + sunColour * pow(glint, 40.0) * 0.28;
  col *= vAO;
  col *= 1.0 - night * 0.68;
  col += vEmit;
  float d = length(eyeW - vWPos) * fogDensity;
  col = mix(fogColour, col, exp(-d * d));
  col = clamp(col, 0.0, 1.0);
  ALBEDO = col * (col * (col * 0.305306011 + 0.682171111) + 0.012522878);   // bjs_lin
}