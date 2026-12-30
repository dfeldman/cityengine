// bjs-common.gdshaderinc -- what every translated shader shares. CONVENTIONS:
//  * Meshes carry TS world coordinates (x east, z north, y up; Babylon left-handed). The native port applies ONE flip at the root node
//    (z -> -z), so MODEL_MATRIX = F * M_local and the TS world matrix is  world = F * MODEL_MATRIX  (bjs_F below). Everything a shader
//    computes with positions, normals and light directions is in that TS frame; the runtime sets sunDir, camPos, eye ... in that frame too.
//    Handedness matters only where a shader builds a tangent from a cross product or reads normal.z: these were ported unchanged, in TS frame.
//  * The TS writes display (sRGB) colours; every ported shader keeps its arithmetic in display space and converts once at the end (bjs_lin)
//    into Godot's linear ALBEDO. Textures are therefore sampled WITHOUT source_color (raw texels), exactly as Babylon read them.
//  * Vertex attributes: position->VERTEX, normal->NORMAL, uv->UV, uv2->UV2 (needs 32-bit floats: foot height + seed + room depth), and
//    color -> BJS_COLOR. color.a carries a KIND integer + glass/grass fraction, which an 8-bit COLOR cannot hold: DEFAULT is CUSTOM0
//    (RGBA_FLOAT custom channel). Define BJS_COLOR_IS_COLOR before including to read COLOR instead (only valid if the importer keeps floats).
#ifdef BJS_COLOR_IS_COLOR
#define BJS_COLOR COLOR
#else
#define BJS_COLOR CUSTOM0
#endif

// the one flip at the root node (TS world <-> Godot world), see above
const mat4 bjs_F = mat4(vec4(1.0, 0.0, 0.0, 0.0), vec4(0.0, 1.0, 0.0, 0.0), vec4(0.0, 0.0, -1.0, 0.0), vec4(0.0, 0.0, 0.0, 1.0));

// camera-relative projection (render/camera-relative.ts vpRel): clip = vpRel * vec4(worldTS - camPos, 1)
mat4 bjs_vp_rel(mat4 P, mat4 V) { mat4 R = V; R[3] = vec4(0.0, 0.0, 0.0, 1.0); return P * R * bjs_F; }

// display (sRGB) -> linear for ALBEDO. BJS_SRGB_EXACT picks the standard curve; the default polynomial is ~3x cheaper on a mobile ALU.
// Night emitters go ABOVE 1.0 in the linear buffer so the Environment glow (threshold ~1.0) blooms them and nothing else. Gain applies to the emissive term only
// (bjs_lin clamps to 0..1; the multiplier is applied after it), so the base look is unchanged. One gain per family; 1.0 = no bloom.
const float EMIT_GAIN_WINDOW = 2.5;  // lit windows (facade night windows, surface-library windows)
const float EMIT_GAIN_SIGN = 2.5;    // lit sign quads (signs-port LIT)
const float EMIT_GAIN_BULB = 3.0;    // lamp heads, headlamps, tail lamps, signals (vertex EMIT)
const float EMIT_GAIN_POOL = 2.5;    // lamp-glow halo / pool (additive quads)
vec3 bjs_lin(vec3 c) {
  c = clamp(c, 0.0, 1.0);
#ifdef BJS_SRGB_EXACT
  return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
#else
  return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878);
#endif
}

// GLSL's vecN(v) truncates a longer vector or splats a scalar; Godot's constructors do not truncate
vec2 bjs_v2(float a) { return vec2(a); }
vec2 bjs_v2(vec2 a) { return a; }
vec2 bjs_v2(vec3 a) { return a.xy; }
vec2 bjs_v2(vec4 a) { return a.xy; }
vec3 bjs_v3(float a) { return vec3(a); }
vec3 bjs_v3(vec3 a) { return a; }
vec3 bjs_v3(vec4 a) { return a.xyz; }
vec4 bjs_v4(float a) { return vec4(a); }
vec4 bjs_v4(vec4 a) { return a; }
