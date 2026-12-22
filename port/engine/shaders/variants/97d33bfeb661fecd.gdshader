shader_type spatial;
#define NIGHTCUT 0.9   // tunable: share of the emissive lift removed at full night
render_mode cull_disabled, depth_draw_opaque;
uniform sampler2D bake : filter_nearest, repeat_disable;
uniform sampler2D hair_tex : filter_linear_mipmap, repeat_enable;
uniform float crowd_time = 0.0;          // BakedVertexAnimationManager.time
uniform float total_frames = 33.0;       // settings.y - settings.x + 1 (from 0 to FRAMES)
uniform float haircut = 0.0;             // CROWD_HAIRCUT
uniform float hair_alpha = 0.4;          // MERGE_HAIR_ALPHA
uniform vec3 lift = vec3(0.08, 0.075, 0.07);   // mat.emissiveColor
uniform float two_sided = 1.0;
uniform float night = 0.0;               // the day's lift is display-space grey: at night it is the whole look (pale, glowing), so it fades out
varying vec3 vCol;
varying vec2 vUV;
varying flat float vPart;
vec3 crowdUnpack(float p) { return vec3(mod(p, 256.0), mod(floor(p / 256.0), 256.0), floor(p / 65536.0)) / 255.0; }
mat4 readVAT(float bone, float frame) {   // readMatrixFromRawSamplerVAT
  int o = int(bone + 0.5) * 4;
  int f = int(frame);
  return mat4(texelFetch(bake, ivec2(o, f), 0), texelFetch(bake, ivec2(o + 1, f), 0), texelFetch(bake, ivec2(o + 2, f), 0), texelFetch(bake, ivec2(o + 3, f), 0));
}
void vertex() {
  // bakedVertexAnimation.js: frame from the manager's time, this instance's offset and speed
  float offsetFrame = COLOR.r, speed = COLOR.g;
  float time = crowd_time * speed / total_frames;
  float corr = time < 1.0 ? 0.0 : 1.0;
  float num = total_frames - corr;
  float fr = fract(time) * num;
  fr = mod(fr + offsetFrame, num);
  fr = floor(fr) + corr;
  if (COLOR.b >= 0.0) fr = floor(COLOR.b * 32.0);   // the rider: the crank angle picks the frame
  vec4 B = CUSTOM1, W = CUSTOM2;
  mat4 M = readVAT(B.x, fr) * W.x;
  if (W.y > 0.0) M += readVAT(B.y, fr) * W.y;
  if (W.z > 0.0) M += readVAT(B.z, fr) * W.z;
  if (W.w > 0.0) M += readVAT(B.w, fr) * W.w;
  VERTEX = (M * vec4(VERTEX, 1.0)).xyz;
  NORMAL = normalize(mat3(M) * NORMAL);
  // CrowdTint CUSTOM_VERTEX_MAIN_END: the instance's colour for this vertex's part
  float part = CUSTOM0.a;
  float packed = part < 0.5 ? INSTANCE_CUSTOM.x : part < 1.5 ? INSTANCE_CUSTOM.y : part < 2.5 ? INSTANCE_CUSTOM.z : part < 3.5 ? INSTANCE_CUSTOM.w : 16777215.0;
  vCol = CUSTOM0.rgb * crowdUnpack(packed);
  if (part > 4.5) vCol = CUSTOM0.rgb * (crowdUnpack(INSTANCE_CUSTOM.y) * 0.5 + 0.1);   // crowd-baked.ts:541 a cyclist's frame: the box renderer's colour, a darker take on the shirt
  vPart = part;
  vUV = UV;
}
void fragment() {
  vec3 albedo = vCol;
  if (haircut > 0.5 && abs(vPart - 3.0) < 0.5) {
    vec4 h = texture(hair_tex, vec2(vUV.x, 1.0 - vUV.y));
    if (h.a < hair_alpha) discard;
    albedo *= h.rgb;
  }
  // the kit's colours are display (sRGB) values: Godot's ALBEDO is linear (bjs-common.gdshaderinc bjs_lin), else the crowd reads pale
  vec3 a = clamp(albedo, 0.0, 1.0);
  vec3 lin = a * (a * (a * 0.305306011 + 0.682171111) + 0.012522878);
  ALBEDO = lin;
  ROUGHNESS = 0.85;
  SPECULAR = 0.1;
  // the lift is a display-space grey added to the colour: in linear terms the difference it makes to this colour
  vec3 b = clamp(a + lift, 0.0, 1.0);
  EMISSION = (b * (b * (b * 0.305306011 + 0.682171111) + 0.012522878) - lin) * (1.0 - NIGHTCUT * night);
}