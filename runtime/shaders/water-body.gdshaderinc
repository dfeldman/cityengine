// water-body.gdshaderinc: what water looks like beneath its reflections: the Seine a murky grey-green, the Bay a green-grey blue, ponds and canals their own dark green, all paler with silt along the banks.
// Shared by water-material.gdshaderinc (the water) and boat-water.gdshader (the square round a boat): place and uniforms only, so the two always match. Colours as on a display (sRGB), numbers for runtime/tune/shaders.conf (shader.water-body.<NAME>).
// Include after bjs-common.gdshaderinc (tr_*); in fragment() only.
uniform vec2 waterKind;   // 0 the Seine, 1 the Bay; the height of its surface: whatever lies higher is a pond or a canal
const float RIVER_R = 0.290, RIVER_G = 0.302, RIVER_B = 0.240;
const float SILT_R = 0.400, SILT_G = 0.375, SILT_B = 0.275;      // along the quays and banks
const float BAY_R = 0.205, BAY_G = 0.258, BAY_B = 0.238;
const float SHOAL_R = 0.300, SHOAL_G = 0.345, SHOAL_B = 0.295;   // the Bay along the shore
const float POND_R = 0.180, POND_G = 0.215, POND_B = 0.120;
const float SILT_REACH = 11.0;    // m from the bank over which it clears; the Bay three times that
const float SILT_FAR = 450.0;     // m from the eye beyond which no banks are looked for
const float CLOUDS = 0.16;        // how much the drifting patches darken and lighten it
const float RIVER_MIRROR = 0.72, BAY_MIRROR = 0.55, POND_MIRROR = 0.86;   // the most it reflects, seen flat: what waves too small to draw leave of it

bool water_pond(vec3 p) { return p.y > waterKind.y + 0.4; }
float water_most(vec3 p) { return water_pond(p) ? POND_MIRROR : waterKind.x > 0.5 ? BAY_MIRROR : RIVER_MIRROR; }
// past the built tiles the grid has only the coarse ground, which stands over the distant sea's plane: there the water looks at the open sky (else it starts inside that ground and is dark: a seam along the last tile)
bool water_open(vec2 xz) { uvec4 h, v; ivec3 a; return tr_at(xz, h, v, a) == 2 || (v.b & 15u) == 15u; }
bool water_dry(vec2 xz, float y) { uvec4 h, v; ivec3 a; return tr_at(xz, h, v, a) != 2 && (v.b & 15u) != 15u && h.x != 0u && tr_y(h.x) > y + 0.35; }
vec3 water_body(vec3 p, float away) {
  bool pond = water_pond(p), bay = waterKind.x > 0.5; float t = tr_time * 0.02;
  vec3 c = pond ? vec3(POND_R, POND_G, POND_B) : bay ? vec3(BAY_R, BAY_G, BAY_B) : vec3(RIVER_R, RIVER_G, RIVER_B), s = pond ? mix(c, vec3(SILT_R, SILT_G, SILT_B), 0.35) : bay ? vec3(SHOAL_R, SHOAL_G, SHOAL_B) : vec3(SILT_R, SILT_G, SILT_B);
  float cloud = tr_noise(p.xz * 0.021 + t) * 0.6 + tr_noise(p.xz * 0.067 - t * 1.7) * 0.4, bank = 0.0;
  if (away < SILT_FAR) {   // eight looks round for dry land, the nearer ones count more
    float R = SILT_REACH * (pond ? 0.5 : bay ? 3.0 : 1.0) * (0.7 + 0.6 * cloud), a0 = tr_noise(p.xz * 0.11) * 1.5, g = tr_noise(p.xz * 2.3);
    for (int i = 0; i < 8; i++) { float a = a0 + float(i) * 0.7853982, k = 0.12 + 1.1 * fract(g * 3.7 + float(i) * 0.618034 + tr_hash(floor(p.xz * 6.0)) * 0.5); if (water_dry(p.xz + vec2(cos(a), sin(a)) * R * k, p.y)) bank += 0.25; }   // (each at its own distance, so that no edge of a look shows)
    bank = clamp(bank, 0.0, 1.0) * smoothstep(SILT_FAR, SILT_FAR * 0.6, away);
  }
  return tr_lin(mix(c, s, bank * 0.8)) * (1.0 + (cloud - 0.5) * 2.0 * CLOUDS);
}
