// the linear HDR picture to the display: exposure, glow (screen blend), sRGB
shader_type canvas_item;
uniform sampler2D hdr : filter_linear, repeat_disable;
uniform sampler2D g0 : filter_linear, repeat_disable, hint_default_black;
uniform sampler2D g1 : filter_linear, repeat_disable, hint_default_black;
uniform sampler2D g2 : filter_linear, repeat_disable, hint_default_black;
uniform sampler2D g3 : filter_linear, repeat_disable, hint_default_black;
uniform sampler2D g4 : filter_linear, repeat_disable, hint_default_black;
uniform sampler2D g5 : filter_linear, repeat_disable, hint_default_black;
uniform sampler2D g6 : filter_linear, repeat_disable, hint_default_black;
uniform float lv[7];
uniform float exposure = 1.0;
uniform vec4 fx;   // a pixel's size in uv; z 1 = FXAA (Lottes' short form, on the colours as shown): what MSAA leaves, the edges of cut-out leaves and of shaded detail
vec3 lit(vec2 uv) { return max(textureLod(hdr, uv, 0.0).rgb * exposure, vec3(0.0)); }
float lum(vec3 c) { return sqrt(min(dot(c, vec3(0.299, 0.587, 0.114)), 1.0)); }
vec3 smoothed(vec2 uv, vec3 m) {
  float lm = lum(m), a = lum(lit(uv + vec2(-0.5, -0.5) * fx.xy)), b = lum(lit(uv + vec2(0.5, -0.5) * fx.xy)), c = lum(lit(uv + vec2(-0.5, 0.5) * fx.xy)), d = lum(lit(uv + vec2(0.5, 0.5) * fx.xy));
  float lo = min(lm, min(min(a, b), min(c, d))), hi = max(lm, max(max(a, b), max(c, d)));
  if (hi - lo < max(0.06, hi * 0.14)) return m;
  vec2 dir = vec2(-((a + b) - (c + d)), (a + c) - (b + d));
  float cut = max((a + b + c + d) * 0.03125, 0.0078125);
  dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + cut), vec2(-6.0), vec2(6.0)) * fx.xy;
  vec3 near_ = 0.5 * (min(lit(uv - dir / 6.0), vec3(1.0)) + min(lit(uv + dir / 6.0), vec3(1.0)));
  vec3 wide = near_ * 0.5 + 0.25 * (min(lit(uv - dir * 0.5), vec3(1.0)) + min(lit(uv + dir * 0.5), vec3(1.0)));
  float lw = lum(wide);
  return lw < lo || lw > hi ? near_ : wide;
}
void fragment() {
  vec3 c = max(texture(hdr, SCREEN_UV).rgb * exposure, vec3(0.0));
  if (fx.z > 0.5) c = smoothed(SCREEN_UV, c);
  vec3 g = texture(g0, SCREEN_UV).rgb * lv[0] + texture(g1, SCREEN_UV).rgb * lv[1] + texture(g2, SCREEN_UV).rgb * lv[2] + texture(g3, SCREEN_UV).rgb * lv[3] + texture(g4, SCREEN_UV).rgb * lv[4] + texture(g5, SCREEN_UV).rgb * lv[5] + texture(g6, SCREEN_UV).rgb * lv[6];
  g = min(g * exposure, vec3(1.0));
  c = max(c + g - c * g, c);
  COLOR = vec4(mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)), 1.0);
}
