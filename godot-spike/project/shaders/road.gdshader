// Port of src/render/road-material.ts (Babylon "road" shader) for the perf benchmark.
// Default desktop path: ROAD_DETAIL 2, KERB 2 (Paris carriageway), PAVE 0, TRAIL 0, GRASS_GROUND 0, LITTER 0 (High only, omitted).
// Babylon z is negated vs Godot: sunDir default has z flipped; eye = CAMERA_POSITION_WORLD; vDepth = view-space depth.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque;

uniform sampler2D surfaceTex : filter_linear_mipmap_anisotropic, repeat_enable;
uniform float cliff = 0.0;
uniform vec3 sunDir = vec3(-0.42, -0.72, -0.55);
uniform vec3 sunColour = vec3(1.16, 1.05, 0.87);
uniform vec3 skyColour = vec3(0.42, 0.47, 0.58);
uniform vec3 groundColour = vec3(0.22, 0.21, 0.19);
uniform vec3 fogColour = vec3(0.72, 0.76, 0.82);
uniform float fogDensity = 0.0012;
uniform float pageMetres = 6.0;
uniform float marked = 1.0;
uniform float lanes = 1.0;
uniform float night = 0.0;
uniform float wetness = 0.0;
uniform vec3 zenith = vec3(0.40, 0.55, 0.82);
uniform vec3 horizon = vec3(0.80, 0.85, 0.92);

varying vec3 vNormal;
varying vec3 vWorld;

instance uniform float groundLayer = 3.0;
uniform float layerPush = 0.4;
void vertex() {
	// Babylon draws the ground in rendering groups with the depth cleared between them (pavements 1 under roads and
	// markings 2, whatever their heights). Same order here: a lower group is pushed back along the view ray (same
	// pixel, more depth); group 2 and up are exact. The loader sets groundLayer per mesh from the dump.
	POSITION = PROJECTION_MATRIX * vec4((MODELVIEW_MATRIX * vec4(VERTEX, 1.0)).xyz * (1.0 + (2.0 - min(groundLayer, 2.0)) * layerPush), 1.0);
	vWorld = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	vNormal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
}

float hash21(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }

float vnoise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash21(i), hash21(i + vec2(1.0, 0.0)), f.x),
			mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), f.x), f.y);
}

bool underside(vec3 p, vec3 e) {
	vec3 n = cross(dFdx(p), dFdy(p));
	float len = length(n);
	if (len < 1e-10) return false;
	n /= len;
	if (dot(n, e - p) < 0.0) n = -n;
	return n.y < -0.05;
}

float hashc(vec2 c) { return hash21(mod(c, 509.0)); }

float line(float x, float width, float fw) {
	float w = max(fw, 0.002);
	return (1.0 - smoothstep(width * 0.5, width * 0.5 + w, abs(x))) * min(1.0, width / w);
}

void fragment() {
	vec3 eye = CAMERA_POSITION_WORLD;
	vec3 vTint = vec3(COLOR.r);               // KERB>0: vTint = vec3(color.r)
	float vHalf = UV2.y > 0.5 ? UV2.x : COLOR.a;  // true signed half-width from the dump (8-bit vertex colour clamps it)
	float vKerb = clamp((COLOR.g - COLOR.r) * 4.0, 0.0, 1.0);
	float vDepth = -VERTEX.z;
	vec3 vW = vWorld;
	if (underside(vW, eye)) discard;
	float across = UV.x;
	float along = UV.y;
	vec3 tex = texture(surfaceTex, vec2(across, along) / pageMetres).rgb;
	float polish = 0.0, gloss = 0.0;
	float fwA = fwidth(along), fwC = fwidth(across);
	vec3 mean = textureLod(surfaceTex, vec2(0.5), 14.0).rgb;
	vec3 grain = tex - mean;
	vec2 ruv = mat2(vec2(0.8, -0.6), vec2(0.6, 0.8)) * vec2(across, along) / (pageMetres * 1.37) + 0.31;
	grain = (grain + texture(surfaceTex, ruv).rgb - mean) * 0.7;
	float dist = smoothstep(6.0, 70.0, vDepth);
	float gk = mix(0.62, 0.22, dist);
	vec3 base = (mean + grain * gk) * vTint * 1.25;
	float m1 = vnoise(vW.xz * 0.043478);
	float m2 = vnoise(vW.xz * 0.142857 + 17.0);
	base *= 1.0 + ((m1 - 0.5) + (m2 - 0.5) * 0.5) * 0.16;
	base = mix(base, vec3(dot(base, vec3(0.333))) * vec3(1.03, 1.0, 0.96), 0.22 * smoothstep(0.35, 0.9, m1));

	if (cliff > 0.5) {
		vec3 gn = normalize(cross(dFdx(vW), dFdy(vW)));
		bool given = vHalf < -0.5;
		float steep = given ? smoothstep(0.15, 0.55, clamp(-vHalf - 1.0, 0.0, 1.0))
			: 1.0 - smoothstep(0.42, 0.62, abs(gn.y));
		if (steep > 0.0) {
			vec3 stone;
			if (given) {
				float v = vW.y / 0.45;
				float row = floor(v);
				float u = dot(vW.xz, vec2(0.8, 0.6)) / 0.95 + 0.5 * mod(row, 2.0);
				vec2 cell = vec2(floor(u), row);
				float fv = fract(v), fu = fract(u);
				float wv = fwidth(v) + 0.04, wu = fwidth(u) + 0.03;
				float joint = smoothstep(0.0, wv, fv) * (1.0 - smoothstep(1.0 - wv, 1.0, fv)) * smoothstep(0.0, wu, fu) * (1.0 - smoothstep(1.0 - wu, 1.0, fu));
				float shade = (0.88 + 0.18 * hash21(cell)) * (0.86 + 0.14 * vnoise(vW.xz * 0.35 + vW.y * 0.2));
				stone = vec3(0.6, 0.575, 0.52) * shade * mix(0.58, 1.0, joint);
			} else {
				float course = fract(vW.y / 0.55);
				float joint = smoothstep(0.0, 0.07, course) * (1.0 - smoothstep(0.93, 1.0, course));
				stone = vec3(0.66, 0.6, 0.5) * (0.8 + 0.2 * joint) * (0.92 + 0.08 * tex.g / max(0.001, dot(tex, vec3(0.333))));
			}
			base = mix(base, stone, steep);
		}
	}

	if (lanes > 0.5 && vHalf > 0.5) {
		float rel = abs(across) / vHalf;
		float lanesN = max(1.0, floor(vHalf / 3.4 + 0.35));
		float lx = fract(rel * lanesN);
		polish = 1.0 - smoothstep(0.05, 0.15, min(abs(lx - 0.27), abs(lx - 0.73)));
		float oil = (1.0 - smoothstep(0.03, 0.11, abs(lx - 0.5))) * (0.4 + 0.6 * vnoise(vec2(along * 0.4, rel * 3.0 + 5.0))) * marked;
		float gutter = smoothstep(0.78, 1.0, rel);
		base *= 1.0 + polish * 0.07 - oil * 0.14 - gutter * 0.2;
		base = mix(base, base * vec3(1.08, 1.0, 0.86), gutter * vnoise(vec2(along * 0.6, 3.0)));
		{
			// KERB 2: Paris granite bordure, face and sett caniveau
			float kOn = smoothstep(0.35, 0.65, vKerb);
			float kd = vHalf - abs(across);
			float kfw = fwidth(kd) + 0.002;
			float kside = step(0.0, across);
			float g = dot(base, vec3(0.333)) / max(dot(mean, vec3(0.333)), 0.02);
			vec3 k = base;
			float e1 = 0.3, e2 = 0.36, e3 = 0.78;
			float cu = (kd - e2) / 0.14;
			float row = floor(cu);
			float cv = along / 0.2 + 0.5 * mod(row, 2.0);
			vec3 sett = vec3(0.44, 0.43, 0.41) * mix(1.0, g, 0.35) * (0.85 + 0.3 * hashc(vec2(row, floor(cv)) + 91.0 * kside));
			float sj = clamp(line((fract(cu) - 0.5) * 0.14, 0.012, kfw) + line((fract(cv) - 0.5) * 0.2, 0.012, fwidth(along)), 0.0, 1.0);
			sett *= 1.0 - sj * 0.4;
			sett *= 1.0 - 0.25 * (1.0 - smoothstep(0.0, 0.252, kd - e2)) * (0.5 + 0.5 * vnoise(vec2(along * 0.3, kside * 7.0)));
			k = mix(k, sett, 1.0 - smoothstep(e3 - kfw, e3 + kfw, kd));
			k = mix(k, vec3(0.62, 0.61, 0.59) * 0.45, 1.0 - smoothstep(e2 - kfw, e2 + kfw, kd));
			float bu = along / 1.0;
			vec3 gran = vec3(0.62, 0.61, 0.59) * (0.9 + 0.2 * hashc(vec2(floor(bu), 71.0 + kside)));
			gran *= 1.0 + (hashc(floor(vW.xz / 0.015)) - 0.5) * 0.3 * (1.0 - smoothstep(0.006, 0.018, length(fwidth(vW.xz))));
			gran *= 1.0 - line((fract(bu + 0.5) - 0.5) * 1.0, 0.012, fwidth(along)) * 0.45;
			gran *= 1.0 - smoothstep(e1 - 0.03 - kfw, e1, kd) * 0.35;
			k = mix(k, gran, 1.0 - smoothstep(e1 - kfw, e1 + kfw, kd));
			base = mix(base, k, kOn);
		}
		if (marked > 0.5) {
			float lc = abs(across);
			float side = step(0.0, across);
			float pc = floor(along / 17.0);
			float ph = hashc(vec2(pc, side * 3.0 + 7.0));
			if (ph < 0.32) {
				float la = along - pc * 17.0;
				float a0 = fract(ph * 7.31) * 0.45 * 17.0;
				float a1 = a0 + (0.2 + 0.35 * fract(ph * 3.17)) * 17.0;
				float c0 = fract(ph * 11.7) * 0.55 * vHalf;
				float c1 = min(vHalf, c0 + (0.3 + 0.5 * fract(ph * 5.93)) * vHalf);
				float d = max(max(a0 - la, la - a1), max(c0 - lc, lc - c1));
				float fw = fwA + fwC;
				float shade = fract(ph * 23.1) < 0.7 ? 0.64 : 1.36;
				base *= mix(1.0, shade, 1.0 - smoothstep(-fw, fw, d));
				float rim = line(d, 0.07, fw);
				base *= 1.0 - rim * 0.4;
				gloss += rim * 0.6;
			}
			float tc = floor(along / 6.5);
			float th = hashc(vec2(tc, 31.0));
			float tpos = (tc + 0.2 + 0.6 * fract(th * 9.13)) * 6.5 + 0.3 * sin(across * 1.3 + th * 40.0) + 0.1 * sin(across * 4.7 + th * 17.0);
			float tspan = 1.0 - smoothstep(0.0, 0.3, abs(across - (fract(th * 5.71) - 0.5) * vHalf) - vHalf * (0.25 + 0.5 * fract(th * 3.37)));
			float crack = line(along - tpos, 0.05 * (0.7 + 0.6 * fract(th * 2.9)), fwA + fwC * 0.5) * step(th, 0.45) * tspan;
			float sc = floor(along / 21.0);
			float sh = hashc(vec2(sc, 57.0 + side));
			float wob = 0.12 * sin(along * 0.37 + sh * 30.0) + 0.05 * sin(along * 1.9 + sh * 11.0);
			float joint = fract(sh * 7.7) < 0.5 ? 0.12 : vHalf - 0.9;
			float seam = line(lc - joint - wob, 0.05, fwC + fwA * 0.2) * step(sh, 0.35)
					* (1.0 - smoothstep(0.3, 0.45, abs(fract(along / 21.0) - 0.5)));
			float sealant = clamp(crack + seam, 0.0, 1.0);
			base *= 1.0 - sealant * 0.45;
			gloss += sealant;
			float hc = floor(along / 31.0);
			float hh = hashc(vec2(hc, 91.0));
			if (hh < 0.42) {
				float ha = (hc + 0.3 + 0.4 * fract(hh * 7.7)) * 31.0;
				float hx = (fract(hh * 13.3) < 0.5 ? -1.0 : 1.0) * vHalf * (0.25 + 0.4 * fract(hh * 4.1));
				float r = length(vec2(along - ha, across - hx));
				float fw = fwA + fwC;
				float disc = 1.0 - smoothstep(0.33 - fw, 0.33 + fw, r);
				float hatch = step(0.5, fract((along + across) * 7.0)) * (1.0 - smoothstep(0.02, 0.06, fw));
				vec3 iron = vec3(dot(base, vec3(0.333))) * vec3(0.8, 0.76, 0.72) * (0.85 + 0.25 * hatch);
				base = mix(base, iron, disc);
				base *= 1.0 - line(r - 0.33, 0.06, fw) * 0.5;
				gloss += disc * 0.8;
			}
		}
	}

	float puddle = 0.0;
	if (wetness > 0.01) {
		float gutter = smoothstep(0.55, 1.0, abs(across) / max(vHalf, 0.5)) * marked;
		puddle = smoothstep(0.48, 0.74, vnoise(vW.xz * 0.22) + gutter * 0.24);
		base *= mix(1.0, mix(0.60, 0.38, puddle), wetness);
	}

	vec3 n = normalize(vNormal);
	vec3 sd = normalize(sunDir);
	float sun = max(dot(n, -sd), 0.0);
	float up = n.y * 0.5 + 0.5;
	vec3 lit = base * (mix(groundColour, skyColour, up) + sunColour * sun);
	if (night > 0.01) lit += base * vec3(0.26, 0.21, 0.14) * night * (1.0 - wetness * 0.75);
	{
		vec3 view = normalize(vW - eye);
		float fres = pow(1.0 - clamp(-view.y, 0.0, 1.0), 5.0);
		float dry = (1.0 - wetness) * mix(0.35, 1.0, marked) * (1.0 - 0.8 * cliff);
		lit = mix(lit, horizon * (1.0 - 0.85 * night), clamp(fres * 0.12 * (0.7 + polish * 0.6 + gloss * 0.8) * dry, 0.0, 0.3));
		vec3 hv = normalize(-sd - view);
		lit += sunColour * pow(max(dot(n, hv), 0.0), 28.0) * 0.05 * (polish + gloss) * dry;
	}
	if (wetness > 0.01) {
		vec3 view = normalize(vW - eye);
		float grazing = clamp(-view.y, 0.0, 1.0);
		float fresnel = 0.06 + 0.94 * pow(1.0 - grazing, 3.6);
		vec3 refl = mix(horizon, zenith, smoothstep(0.0, 0.45, grazing));
		refl += vec3(1.00, 0.78, 0.44) * night * puddle * 1.15;
		float mirror = mix(0.45, 1.0, marked) * mix(0.58, 1.0, puddle) * wetness;
		lit = mix(lit, refl, clamp(fresnel * mirror, 0.0, 0.92));
		vec3 h = normalize(-sd - view);
		lit += sunColour * pow(max(dot(n, h), 0.0), 190.0) * wetness * (0.35 + 0.65 * puddle) * 1.5;
	}
	float fog = 1.0 - exp(-vDepth * fogDensity);
	vec3 outc = mix(lit, fogColour, clamp(fog, 0.0, 1.0));
	// Babylon writes display values straight to the framebuffer; Godot treats unshaded ALBEDO as linear, so undo its sRGB encode
	ALBEDO = pow(max(outc, vec3(0.0)), vec3(2.2));
}
