shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled, depth_draw_never, blend_mix;
#define TRACED_DONE 1
varying vec3 tW; varying vec2 vP; varying vec3 vC;
void vertex() { vP = COLOR.rg * 2.0 - 1.0; vC = INSTANCE_CUSTOM.xyz; tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  float r = length(vP), ring = sin(r * 26.0 - vC.y * 5.0) * smoothstep(1.0, 0.35, r) * smoothstep(0.10, 0.25, r);
  float arm = abs(vP.x) - max(0.0, 0.15 - vP.y) * 0.42, vee = (smoothstep(0.10, 0.0, abs(arm)) - 0.5 * smoothstep(0.10, 0.0, abs(arm - 0.10))) * smoothstep(1.0, 0.3, r) * step(vP.y, 0.2);
  float s = mix(ring * 0.5, vee, clamp(vC.x * 4.0, 0.0, 1.0)) * vC.z;
  ALBEDO = tr_air(s > 0.0 ? vec3(0.30, 0.36, 0.40) : vec3(0.01, 0.015, 0.015), tW); ALPHA = clamp(abs(s) * 0.38, 0.0, 0.5);
}