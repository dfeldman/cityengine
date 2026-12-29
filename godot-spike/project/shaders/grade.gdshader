// Port of src/render/grade.ts (the game's last pass): exposure, saturation, contrast, then the FILM look (vibrance,
// luminance S-curve, split tone), the soft shoulder and the vignette. Runs as a full-screen canvas item over the
// finished 3D picture, which in 2D is display-encoded like Babylon's. Grain is left out (it is 0.012 and shimmers).
shader_type canvas_item;
uniform sampler2D screen : hint_screen_texture, filter_linear;
uniform float exposure = 1.14;
uniform float saturation = 1.28;
uniform float contrast = 1.06;
uniform float vibrance = 0.32;
uniform float curve = 0.38;
uniform float split = 1.0;
uniform float vignette = 0.26;
void fragment() {
  vec3 c = texture(screen, SCREEN_UV).rgb * exposure;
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
  COLOR = vec4(clamp(c, 0.0, 1.0), 1.0);
}
