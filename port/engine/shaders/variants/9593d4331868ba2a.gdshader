#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define TRACED_DONE 1
varying vec3 tW; varying vec3 tN; varying vec4 tC;
void vertex() { float t = TIME * (5.0 + 5.0 * INSTANCE_CUSTOM.y) + INSTANCE_CUSTOM.x * 60.0; float a = 0.05 + 0.16 * UV.y * (0.4 + INSTANCE_CUSTOM.y);
  VERTEX += vec3(sin(t + VERTEX.y * 4.0 + VERTEX.z * 3.0), 0.5 * sin(t * 1.3 + VERTEX.x * 5.0), cos(t * 0.9 + VERTEX.x * 4.0 + VERTEX.y * 3.0)) * a;
  tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); tC = INSTANCE_CUSTOM; }
void fragment() {
  vec3 v = normalize(tr_eye - tW), f = normalize(cross(dFdx(tW), dFdy(tW))), n = normalize(tN); if (dot(f, v) < 0.0) f = -f; if (dot(n, v) < 0.0) n = -n; n = normalize(n * 0.45 + f + 0.25 * (tr_noise(UV * vec2(34.0, 17.0)) - 0.5));
  vec3 c = tC.x < 0.6 ? vec3(0.78, 0.79, 0.80) : tC.x < 0.8 ? vec3(0.62, 0.70, 0.80) : vec3(0.75, 0.55, 0.40); TrMat m = tr_mat(c * 0.8, 0.32); vec3 lit = tr_lit(m, tW, n, n, v);
  lit += c * tr_sun * tr_sunSeen(tW, tr_sunDir, true) * 0.30 * max(-dot(n, tr_sunDir), 0.0); ALBEDO = tr_air(lit, tW);   // the sun through the film
}