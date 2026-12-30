shader_type canvas_item;
render_mode unshaded;
uniform sampler2D screenTex : hint_screen_texture, filter_nearest;
uniform float exposure = 1.0;
uniform float saturation = 1.0;
uniform float contrast = 1.0;
uniform float vibrance = 0.0;
uniform float curve = 0.0;
uniform float split = 0.0;
uniform float vignette = 0.0;
uniform float grain = 0.0;
float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
void fragment() {
  vec3 c = textureLod(screenTex, SCREEN_UV, 0.0).rgb * exposure;
  float l = dot(c, vec3(0.2126, 0.7152, 0.0722));
  c = mix(vec3(l), c, saturation);
  c = (c - 0.5) * contrast + 0.5;
  if (vibrance > 0.0) {
    float mx = max(c.r, max(c.g, c.b)), mn = min(c.r, min(c.g, c.b));
    float lv = dot(c, vec3(0.2126, 0.7152, 0.0722));
    c = mix(vec3(lv), c, 1.0 + vibrance * (1.0 - clamp((mx - mn) * 2.2, 0.0, 1.0)));
  }
  if (curve > 0.0) {
    float lc = clamp(dot(c, vec3(0.2126, 0.7152, 0.0722)), 0.0, 1.0);
    float ls = lc * lc * (3.0 - 2.0 * lc);
    ls = mix(ls, lc, 1.0 - smoothstep(0.0, 0.22, lc));
    c *= mix(1.0, ls / max(lc, 1e-3), curve);
  }
  if (split > 0.0) {
    float ln = clamp(dot(c, vec3(0.2126, 0.7152, 0.0722)), 0.0, 1.0);
    vec3 cool = vec3(-0.018, -0.004, 0.030), warm = vec3(0.028, 0.012, -0.022);
    c += split * mix(cool * (1.0 - ln), warm * ln, smoothstep(0.25, 0.75, ln));
  }
  vec3 over = max(c - 0.85, 0.0);
  c = min(c, 0.85) + over / (1.0 + over * 4.0);
  if (vignette > 0.0) {
    float aspect = SCREEN_PIXEL_SIZE.y / SCREEN_PIXEL_SIZE.x;
    vec2 v = (SCREEN_UV - 0.5) * vec2(aspect, 1.0) / sqrt(aspect * aspect + 1.0) * 2.0;
    c *= 1.0 - vignette * smoothstep(0.35, 1.05, dot(v, v));
  }
  if (grain > 0.0) {
    float g = hash(FRAGCOORD.xy + fract(TIME) * 917.0) + hash(FRAGCOORD.yx * 1.37 + fract(TIME * 1.7) * 571.0) - 1.0;
    c += g * grain * (0.35 + 0.65 * (1.0 - abs(dot(c, vec3(0.333)) * 2.0 - 1.0)));
  }
  COLOR = vec4(clamp(c, 0.0, 1.0), 1.0);
}
