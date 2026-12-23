#define ENGINE_SHADOW
shader_type spatial;
render_mode cull_back;
uniform sampler2D bake : filter_nearest, repeat_disable;
uniform sampler2D tex : source_color, filter_linear_mipmap_anisotropic, repeat_enable;
uniform vec3 tint = vec3(1.0);
uniform vec3 lift = vec3(0.05, 0.047, 0.044);   // the shade's floor, as the street crowd's (display space)
uniform float night = 0.0;
mat4 bone(float b, int f) {
  int o = int(b + 0.5) * 3;
  vec4 x = texelFetch(bake, ivec2(o, f), 0), y = texelFetch(bake, ivec2(o + 1, f), 0), z = texelFetch(bake, ivec2(o + 2, f), 0);
  return mat4(vec4(x.x, y.x, z.x, 0.0), vec4(x.y, y.y, z.y, 0.0), vec4(x.z, y.z, z.z, 0.0), vec4(x.w, y.w, z.w, 1.0));
}
mat4 pose(vec4 B, vec4 W, int f) {
  mat4 M = bone(B.x, f) * W.x;
  if (W.y > 0.0) M += bone(B.y, f) * W.y;
  if (W.z > 0.0) M += bone(B.z, f) * W.z;
  if (W.w > 0.0) M += bone(B.w, f) * W.w;
  return M;
}
void vertex() {
  mat4 M = pose(CUSTOM1, CUSTOM2, int(COLOR.r + 0.5));
  if (COLOR.b < 0.999) M = pose(CUSTOM1, CUSTOM2, int(COLOR.g + 0.5)) * (1.0 - COLOR.b) + M * COLOR.b;
  VERTEX = (M * vec4(VERTEX, 1.0)).xyz;
  NORMAL = normalize(mat3(M) * NORMAL);
}
void fragment() {
  vec3 lin = texture(tex, UV).rgb * tint;
  ALBEDO = lin; ROUGHNESS = 0.85; SPECULAR = 0.15;
  vec3 b = pow(lin, vec3(1.0 / 2.2)) + lift;
  EMISSION = max(pow(b, vec3(2.2)) - lin, vec3(0.0)) * (1.0 - 0.9 * night);
}