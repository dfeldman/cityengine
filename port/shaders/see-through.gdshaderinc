// see-through.gdshaderinc — clear glass one looks through: a mix over the finished picture, no depth written, both sides. One for all: the boats' windows (boat-glass.gdshader), the street's
// shelters, screens and boxes (street-glass.gdshader), whoever else needs a pane. Render with: unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled.
// st_pane: ALBEDO and ALPHA for a pane at p. dim: what it keeps of the light behind it, tint: the hue it gives (linear), dirt: 0 clean .. 1, veil: what is etched or stuck on, 0..1, frosted white
const float ST_F0 = 0.045;       // what it throws back square on
const float ST_FAR = 40.0;       // m: beyond it the sky alone is mirrored and the pane is a plain tint
const vec3 ST_DUST = vec3(0.30, 0.28, 0.24);
vec4 st_pane(vec3 p, vec3 ng, vec3 v, float f0, float dim, vec3 tint, float dirt, float veil) {
  vec3 r = reflect(-v, ng); float F = f0 + (1.0 - f0) * pow(1.0 - max(dot(ng, v), 0.0), 5.0), s = max(dot(r, tr_sunDir), 0.0), far = step(ST_FAR, length(p - tr_eye)), slant = 1.0 / max(dot(ng, v), 0.22);
  vec3 sky = far > 0.5 ? (r.y > 0.0 ? tr_skyAt(r, 2.0) : tr_skyLow * 0.5) : tr_mirror(p + ng * 0.15, r), amb = tr_ambient(p, ng);
  float body = clamp(dim * slant, 0.0, 0.5), film = clamp(dirt * 0.16 + veil * 0.62, 0.0, 0.9); vec3 lit = amb + tr_sun * tr_sunSeen(p, ng, false) * max(abs(dot(ng, tr_sunDir)), 0.0) * 0.35;
  vec3 c = sky * F + amb * tint * body * 0.55 + lit * mix(ST_DUST, vec3(0.62), veil) * film; if (s > 0.998 && far < 0.5) c += tr_sun * tr_sunSeen(p, ng, false) * smoothstep(0.9988, 0.9998, s) * 30.0 * F;
  float a = clamp(1.0 - (1.0 - F) * (1.0 - body) * (1.0 - film), 0.02, 1.0); return vec4(tr_air(c / a, p), a);
}
