// street-glass.gdshader: the clear panes of the street's furniture (geo/furniture_fine.hpp CLEAR): bus shelters, phone boxes, terrace screens. What stands behind shows.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
#include "./see-through.gdshaderinc"
const float SG_DIM = 0.12;           // the tint, square on
const vec3 SG_TINT = vec3(0.42, 0.52, 0.47);
const float SG_LINE_Y = 1.12;        // the etched dashes that keep people from walking into it, m up
varying vec4 vA; varying vec3 vP; varying vec3 vN; varying vec3 vL;   // local place, the piece's own number
void vertex() { vec3 o = MODEL_MATRIX[3].xyz; vA = vec4(VERTEX, fract(sin(dot(floor(o.xz * 4.0), vec2(12.9898, 78.233))) * 43758.5453)); mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); vP = q.xyz; vN = mat3(w) * NORMAL; vL = NORMAL; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q; }
void fragment() {
  vec3 ng = normalize(vN), v = normalize(tr_eye - vP); if (dot(ng, v) < 0.0) ng = -ng; vec2 g = vec2(abs(vL.x) > 0.7 ? vA.z : vA.x, vA.y); float px = max(max(fwidth(g.x), fwidth(g.y)), 1e-5), near = clamp(1.4 - px * 90.0, 0.0, 1.0);
  float dirt = 0.25 + 0.5 * smoothstep(0.55, 0.05, g.y) * (0.5 + 0.5 * tr_noise(g * 22.0)) + 0.35 * smoothstep(0.60, 0.95, tr_noise(vec2(g.x * 55.0, g.y * 2.2) + vA.w * 30.0)); float veil = 0.0;
  if (vA.y < 2.35 && abs(vL.y) < 0.5) { float d = abs(g.y - SG_LINE_Y), on = clamp((0.012 - d) / px + 0.5, 0.0, 1.0) * clamp((0.030 - abs(fract(g.x / 0.10) - 0.5) * 0.10) / px + 0.5, 0.0, 1.0); veil = mix(0.6 * clamp((0.012 - d) / px + 0.5, 0.0, 1.0), on, near) * min(1.0, 0.024 / px);
    if (near > 0.0) for (int i = 0; i < 3; i++) { float f = float(i) + vA.w * 40.0, t = tr_hash(vec2(f, 3.0)) * 3.0; vec2 o = vec2(tr_hash(vec2(f, 1.0)) * 2.6 - 1.3, 0.7 + 1.1 * tr_hash(vec2(f, 2.0))), q = g - o; vec2 e = vec2(cos(t), sin(t)); float w = abs(dot(q, vec2(-e.y, e.x)) + 0.02 * sin(dot(q, e) * 30.0)); veil = max(veil, 0.5 * near * clamp((0.0009 - w) / px + 0.5, 0.0, 1.0) * step(abs(dot(q, e)), 0.16)); } }   // scratches
  vec4 c = st_pane(vP, ng, v, ST_F0, SG_DIM, SG_TINT, dirt, veil); ALBEDO = c.rgb; ALPHA = c.a;
}
