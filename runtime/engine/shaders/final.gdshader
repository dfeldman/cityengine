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
uniform sampler2D eye : filter_nearest, repeat_disable;   // the exposure the eye has settled on
uniform float lv[7];
uniform float exposure = 1.0;
uniform vec4 fx;   // a pixel's size in uv; w 1 = glow is on; z 1 = FXAA (Lottes' short form, on the colours as shown): what MSAA leaves, the edges of cut-out leaves and of shaded detail
// film: the bright ends roll off, colours keep their hue (Stephen Hill's fit of the ACES curves)
vec3 film(vec3 c) { c = mat3(vec3(0.59719, 0.076, 0.0284), vec3(0.35458, 0.90834, 0.13383), vec3(0.04823, 0.01566, 0.83777)) * c; c = (c * (c + 0.0245786) - 0.000090537) / (c * (0.983729 * c + 0.4329510) + 0.238081); return clamp(mat3(vec3(1.60475, -0.10208, -0.00327), vec3(-0.53108, 1.10813, -0.07276), vec3(-0.07367, -0.00605, 1.07602)) * c, 0.0, 1.0); }
float gain() { return texelFetch(eye, ivec2(0), 0).r * exposure * 1.05; }
vec3 lit(vec2 uv) { return film(max(textureLod(hdr, uv, 0.0).rgb * gain(), vec3(0.0))); }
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
  vec3 g = vec3(0.0); if (fx.w > 0.5) g = texture(g0, SCREEN_UV).rgb * lv[0] + texture(g1, SCREEN_UV).rgb * lv[1] + texture(g2, SCREEN_UV).rgb * lv[2] + texture(g3, SCREEN_UV).rgb * lv[3] + texture(g4, SCREEN_UV).rgb * lv[4] + texture(g5, SCREEN_UV).rgb * lv[5] + texture(g6, SCREEN_UV).rgb * lv[6];
  vec3 c = film((max(texture(hdr, SCREEN_UV).rgb, vec3(0.0)) + g * 0.5) * gain());
  if (fx.z > 0.5) c = max(smoothed(SCREEN_UV, c), vec3(0.0));
  COLOR = vec4(mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)), 1.0);
}
