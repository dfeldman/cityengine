#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, depth_draw_opaque, cull_disabled;
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;
uniform bool has_tex = false;
uniform vec3 col = vec3(1.0);
uniform float metallic = 0.0;
uniform vec3 hemi_sky; uniform vec3 hemi_ground; uniform vec3 sun_col; uniform vec3 sun_to;
void fragment() {
  vec4 t = has_tex ? texture(tex, UV) : vec4(1.0);
  vec3 n = normalize((INV_VIEW_MATRIX * vec4(NORMAL, 0.0)).xyz);
  vec3 light = mix(hemi_ground, hemi_sky, n.y * 0.5 + 0.5) + sun_col * max(dot(n, sun_to), 0.0);
  ALBEDO = t.rgb * col * COLOR.rgb * (1.0 - metallic) * light;
  ALPHA = t.a;
  ALPHA_SCISSOR_THRESHOLD = 0.450000;
}
