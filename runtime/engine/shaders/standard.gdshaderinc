// engine/standard.gdshaderinc — StandardMaterial3D's subset (scene.cpp BaseMaterial3D::build): albedo, vertex colour, texture, cut-out, blend. Lit by the baker's light block.
uniform vec4 albedo = vec4(1.0);   // linear
uniform float rough = 1.0;
uniform float metal = 0.0;
uniform float spec = 0.5;
uniform float scissor = 0.5;
#ifdef TEX
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;
#endif
vec3 toLin(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
void fragment() {
  vec4 a = albedo;
#ifdef VCOL
#if VCOL == 2
  a.rgb *= toLin(COLOR.rgb);
#else
  a.rgb *= COLOR.rgb;
#endif
  a.a *= COLOR.a;
#endif
#ifdef TEX
  a *= texture(tex, UV);
#endif
  ALBEDO = a.rgb; ROUGHNESS = rough; METALLIC = metal; SPECULAR = spec;
#ifdef SCISSOR
  ALPHA = a.a; ALPHA_SCISSOR_THRESHOLD = scissor;
#endif
#ifdef BLEND
  ALPHA = a.a;
#endif
}
