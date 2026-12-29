// Port of the Babylon skyDome shader (src/render/sky.ts DOME_FRAGMENT): gradient, sun disc + halo, noise cloud layer, stars.
// The box is only an enclosure; direction is eye -> fragment in Godot world space (sunDir already z-flipped, like road.tres).
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never;

uniform vec3 zenith = vec3(0.40, 0.55, 0.82);
uniform vec3 horizon = vec3(0.80, 0.85, 0.92);
uniform vec3 sunDir = vec3(-0.42, -0.72, -0.55);
uniform vec3 sunColour = vec3(1.16, 1.05, 0.87);
uniform float night = 0.0;
uniform float cover = 0.45;                       // clear 0.45, overcast 0.85, night 0.25
uniform vec3 shade = vec3(0.688, 0.731, 0.791);   // horizon * 0.86 (0.62 overcast)

const float SUN_DISC_IN = 0.99935;
const float SUN_DISC_OUT = 0.99975;
const float SUN_HALO_K = 220.0;
const float SUN_HALO_A = 0.55;
const float SUN_WIDE_K = 12.0;
const float SUN_WIDE_A = 0.16;
const float CLOUD_SCALE = 0.0022;
const float CLOUD_H = 900.0;
const float CLOUD_WIND = 6.0;
const float CLOUD_SOFT = 0.16;
const float CLOUD_HORIZ0 = 0.025;
const float CLOUD_HORIZ1 = 0.20;
const float CLOUD_LIT_STEP = 0.045;
const float CLOUD_MAXA = 0.92;
const float CLOUD_TH_EMPTY = 0.74;
const float CLOUD_TH_FULL = 0.30;

varying vec3 vWorld;

void vertex() {
	vWorld = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

float hash2(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 p) {
	vec2 i = floor(p), f = fract(p);
	vec2 u = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash2(i), hash2(i + vec2(1.0, 0.0)), u.x), mix(hash2(i + vec2(0.0, 1.0)), hash2(i + 1.0), u.x), u.y);
}
float fbm(vec2 p) {
	float v = 0.0, a = 0.5;
	for (int k = 0; k < 4; k++) { v += a * vnoise(p); p = p * 2.03 + vec2(17.1, 9.2); a *= 0.5; }
	return v;
}

void fragment() {
	vec3 d = normalize(vWorld - CAMERA_POSITION_WORLD);
	float up = clamp(d.y, 0.0, 1.0);
	vec3 sky = mix(horizon, zenith, pow(up, 0.62));
	vec3 toSun = -normalize(sunDir);
	float cosA = dot(d, toSun);
	float disc = smoothstep(SUN_DISC_IN, SUN_DISC_OUT, cosA);
	float glow = pow(max(cosA, 0.0), SUN_HALO_K) * SUN_HALO_A + pow(max(cosA, 0.0), SUN_WIDE_K) * SUN_WIDE_A;
	vec3 col = sky + sunColour * glow;
	float cloudA = 0.0;
	if (cover > 0.0 && d.y > CLOUD_HORIZ0) {
		// Babylon drifts along +x of its own world; the z flip leaves x alone
		vec2 uv = d.xz / d.y * CLOUD_H * CLOUD_SCALE + vec2(TIME, TIME * 0.3) * CLOUD_WIND * CLOUD_SCALE;
		float n = fbm(uv);
		float th = mix(CLOUD_TH_EMPTY, CLOUD_TH_FULL, cover);
		float dens = smoothstep(th, th + CLOUD_SOFT, n);
		if (dens > 0.0) {
			vec2 sxz = normalize(toSun.xz + vec2(1e-4));
			float n2 = fbm(uv + sxz * CLOUD_LIT_STEP);
			float lit = clamp(0.55 + (n - n2) * 6.0, 0.0, 1.0);
			vec3 cLit = mix(vec3(1.0), sunColour, 0.55) * 1.05;
			vec3 cloud = mix(shade, cLit, lit);
			cloud += sunColour * pow(max(cosA, 0.0), 40.0) * (1.0 - dens) * 0.9;
			cloud = mix(cloud, horizon, smoothstep(0.35, 0.0, d.y) * 0.6);
			cloudA = dens * CLOUD_MAXA * smoothstep(CLOUD_HORIZ0, CLOUD_HORIZ1, d.y);
			col = mix(col, cloud, cloudA);
		}
	}
	if (night > 0.5) {
		vec2 cell = d.xz / max(0.012, abs(d.y) * 0.04 + 0.012);
		vec2 g = floor(cell);
		float r = fract(sin(dot(g, vec2(12.9898, 78.233))) * 43758.5453);
		vec2 at = fract(cell) - 0.5 - (vec2(fract(r * 13.0), fract(r * 29.0)) - 0.5) * 0.6;
		float dot1 = smoothstep(0.16, 0.04, length(at));
		col += vec3(step(0.9965, r) * dot1 * max(0.0, d.y) * (0.7 + 0.6 * fract(r * 91.0))) * (1.0 - cloudA);
	}
	col = mix(col, sunColour * 1.45, disc * (1.0 - cloudA * 0.85));
	ALBEDO = pow(max(col, vec3(0.0)), vec3(2.2));
}
