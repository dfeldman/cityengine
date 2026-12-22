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
void fragment() {
  vec3 c = max(texture(hdr, SCREEN_UV).rgb * exposure, vec3(0.0));
  vec3 g = texture(g0, SCREEN_UV).rgb * lv[0] + texture(g1, SCREEN_UV).rgb * lv[1] + texture(g2, SCREEN_UV).rgb * lv[2] + texture(g3, SCREEN_UV).rgb * lv[3] + texture(g4, SCREEN_UV).rgb * lv[4] + texture(g5, SCREEN_UV).rgb * lv[5] + texture(g6, SCREEN_UV).rgb * lv[6];
  g = min(g * exposure, vec3(1.0));
  c = max(c + g - c * g, c);
  COLOR = vec4(mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)), 1.0);
}
