#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, depth_draw_opaque, cull_disabled;
#define TRACED_DONE 1
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;
uniform bool has_tex = false;
uniform vec3 col = vec3(1.0);
uniform float gain = 1.0;
uniform float metal = 0.0;
uniform float rough = 0.8;
uniform float mirror = 0.0;
uniform float patina = 0.0;
varying vec3 tW; varying vec3 tN;
void vertex() { tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  vec4 t = has_tex ? texture(tex, UV) : vec4(1.0);
  float mt = metal;
  if (patina > 0.5) { float up = normalize(tN).y, run = tr_noise(vec2((tW.x + tW.z) * 14.0, tW.y * 1.3)) * 0.65 + tr_noise(vec2((tW.x - tW.z) * 37.0, tW.y * 5.0)) * 0.35, cav = clamp(1.0 - t.r * 2.2, 0.0, 1.0);
    if (patina < 1.5) t.rgb *= mix(vec3(0.42, 0.36, 0.33), vec3(1.0), smoothstep(0.25, 0.6, run + max(up, 0.0) * 0.4));
    else if (patina < 2.5) { float g = smoothstep(0.55, 0.8, run + cav * 0.35 + max(up, 0.0) * 0.12); t.rgb *= mix(vec3(1.0), vec3(0.95, 2.0, 2.4), g * 0.7); mt *= 1.0 - g; }
    else t.rgb *= mix(vec3(0.5, 0.49, 0.46), vec3(1.0), smoothstep(0.18, 0.55, run + 0.18 - max(up - 0.5, 0.0) * 0.35)); }
  vec3 n = normalize(tN), v = normalize(tr_eye - tW); if (dot(n, v) < 0.0) n = -n;
  TrMat m = tr_mat(min(t.rgb * col * COLOR.rgb * gain, vec3(0.85)), rough); m.metal = mt; m.mirror = mirror * mt;
  ALBEDO = tr_air(tr_lit(m, tW, n, n, v), tW);
}
