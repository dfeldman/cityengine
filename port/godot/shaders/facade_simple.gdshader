// PLACEHOLDER for the real facade shader (src/render/facade-material.ts, not ported yet). Mobile-friendly: one texture fetch, no branches
// on loops, no noise textures. Vertex custom data CUSTOM0 = (tint rgb, kind): the integer part of kind is the surface kind
// (buildings.ts KIND_WALL 0, KIND_ATLAS 1, KIND_RAIL 2, roofs 3-6); the fraction is the weathering mark (ignored here).
shader_type spatial;
render_mode cull_back, diffuse_lambert, specular_disabled;

uniform sampler2D atlas : source_color, filter_linear_mipmap, repeat_disable;
varying vec4 tint;

void vertex() { tint = CUSTOM0; }

void fragment() {
	float kind = floor(tint.a + 0.001);
	vec3 t = pow(tint.rgb, vec3(2.2));           // the bake's colours are sRGB
	vec3 c = t;
	if (kind == 1.0) {
		c = texture(atlas, UV).rgb * t;           // KIND_ATLAS: uv is the atlas cell
	} else if (kind == 0.0) {
		// KIND_WALL: uv in metres; a faint ashlar-like brightness wobble from the uv, cheap
		float n = fract(sin(dot(floor(UV * 2.0), vec2(12.9898, 78.233))) * 43758.5453);
		c = t * (0.94 + 0.12 * n);
	}                                              // roofs and the rest: the tint
	ALBEDO = c;
	ROUGHNESS = 1.0;
}
