shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#define TRACED_DONE 1
varying vec3 tW; varying vec4 tC;
void vertex() { vec3 d = INV_VIEW_MATRIX[0].xyz * VERTEX.x + INV_VIEW_MATRIX[1].xyz * VERTEX.y; VERTEX = vec3(d.x, d.y, -d.z); tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tC = INSTANCE_CUSTOM; }
void fragment() {
  float r = dot(UV, UV); if (r > 1.0) discard; vec2 q = UV * 2.1 + tC.y * 40.0; float n = tr_noise(q + vec2(0.0, -tC.z * 0.5)) * 0.6 + tr_noise(q * 2.3 - tC.z * 0.3) * 0.4;
  float a = tC.x * smoothstep(1.0, 0.1, r) * clamp(n * 1.9 - 0.25, 0.0, 1.0); vec3 up = vec3(0.0, 1.0, 0.0);
  vec3 lit = tr_ambient(tW, up) * 0.8 + tr_sun * tr_sunSeen(tW, tr_sunDir, true) * (0.35 + 0.35 * dot(vec3(UV.x, UV.y, 0.4), vec3(0.3, 0.6, 0.4))) + tr_lamps(tW, up) * 0.8;
  ALBEDO = tr_air(lit * 0.92, tW); ALPHA = a;
}