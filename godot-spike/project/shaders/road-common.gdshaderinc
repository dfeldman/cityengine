// Shared body for the road shader variants (port of src/render/road-material.ts, ROAD_DETAIL 2).
// A variant file sets: KERB (0 none, 1 SF, 2 Paris), PAVE (0, 1 SF, 2 Paris), TRAIL (0, 1 asphalt path, 2 earth/gravel/sand),
// GRASS_GROUND (0/1; unkempt type 3, GRASS_DETAIL 2), CLIFF (0/1) and then includes this. LITTER omitted.
// Babylon z is negated vs Godot: sunDir default has z flipped; eye = CAMERA_POSITION_WORLD; vDepth = view-space depth.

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
#if TRAIL > 0
// per page look (TRAIL_LOOK): rag, worn shade, smoothing of the worn line, pebble density and cell, leaf density, rill odds, dry sheen
uniform float TR_RAG = 0.36;
uniform float TR_WORN = 0.86;
uniform float TR_SMOOTH = 0.55;
uniform float TR_PEBBLES = 0.12;
uniform float TR_PEBBLE = 0.06;
uniform float TR_LEAVES = 0.16;
uniform float TR_RILLS = 0.35;
uniform float TR_SHEEN = 0.06;
#endif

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

float band(float x, float at, float width) {
	float d = abs(x - at) - width * 0.5;
	return 1.0 - smoothstep(0.0, fwidth(x) + 0.004, d);
}

#if GRASS_GROUND > 0
// grass-glsl.ts grassSurface specialised to type 3 (unkempt), GRASS_DETAIL 2
float gHash(vec2 p) {
	p = mod(p, vec2(997.0));
	vec3 q = fract(vec3(p.xyx) * 0.1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}
float gNoise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(gHash(i), gHash(i + vec2(1.0, 0.0)), f.x), mix(gHash(i + vec2(0.0, 1.0)), gHash(i + vec2(1.0, 1.0)), f.x), f.y);
}
vec3 grassSurface(vec3 wp, float depth, vec3 view, vec3 sd, float fw, float grain, out float sheen) {
	vec2 p = wp.xz;
	float amt = 0.32;
	float m1 = gNoise(p / 57.0);
	float m2 = gNoise(p / 19.0 + 7.3);
	float mm = m1 * 0.6 + m2 * 0.4;
	float dry = smoothstep(0.80 - amt * 0.8, 1.0 - amt * 0.8, mm);
	vec3 greenC = vec3(0.22, 0.26, 0.12);
	vec3 dryC = vec3(0.40, 0.34, 0.19);
	greenC = mix(greenC, vec3(0.28, 0.29, 0.17), smoothstep(0.45, 0.8, m2) * 0.7);
	vec3 c = mix(greenC, dryC, dry);
	float lum = (1.0 + (m1 - 0.5) * 0.40) * (1.0 + (m2 - 0.5) * 0.34);
	float fine = 1.0 - smoothstep(0.10, 0.55, fw);
	float m3 = gNoise(p / 5.5 + 13.1);
	lum *= 1.0 + (m3 - 0.5) * 0.42;
	lum *= 1.0 + (gNoise(p / 1.8 + 29.3) - 0.5) * 0.34 * (1.0 - smoothstep(0.2, 0.9, fw));
	lum *= 1.0 + (gNoise(p / 0.7 + 3.1) - 0.5) * 0.40 * fine + grain * 1.2 * fine;
	float nearG = 1.0 - smoothstep(0.012, 0.09, fw);
	lum *= 1.0 + (gNoise(p / 0.22 + 51.7) - 0.5) * 0.45 * nearG;
	float nearB = 1.0 - smoothstep(0.004, 0.03, fw);
	lum *= 1.0 + (gNoise(vec2(p.x * 2.6, p.y) / 0.07 + 77.3) - 0.5) * 0.35 * nearB;
	float tuft = smoothstep(0.62, 0.86, gNoise(p / 2.4 + 4.7));
	c = mix(c, vec3(0.14, 0.19, 0.06), tuft * 0.55 * (1.0 - 0.45 * dry));
	float wear = smoothstep(0.72, 0.9, gNoise(p / 7.0 + 21.7) * 0.7 + m3 * 0.3);
	float gz = smoothstep(0.55, 0.95, 1.0 - clamp(-view.y, 0.0, 1.0));
	c *= mix(vec3(1.0), vec3(1.08, 1.04, 0.80), gz * 0.08);
	float l = dot(c, vec3(0.333));
	c = mix(vec3(l), c, 1.0 + gz * 0.12);
	lum *= 1.0 + gz * 0.05 * smoothstep(12.0, 160.0, depth);
	c = mix(c, vec3(0.34, 0.28, 0.19), wear * 0.85 * (1.0 - 0.7 * gz));
	c *= lum;
	float nearF = 1.0 - smoothstep(8.4, 24.0, depth);
	if (nearF > 0.0) {
		vec2 fp = p * 5.0;
		vec2 cell = floor(fp);
		float h = gHash(cell);
		float h2 = gHash(cell + 41.7);
		vec2 off = vec2(gHash(cell + 3.3), gHash(cell + 9.1)) * 0.5 + 0.25;
		float spot = (1.0 - smoothstep(0.10, 0.20, length(fract(fp) - off))) * step(h, 0.07) * nearF;
		vec3 fc = h2 < 0.55 ? vec3(0.34, 0.47, 0.15) : h2 < 0.8 ? vec3(0.80, 0.62, 0.07) : vec3(0.80, 0.78, 0.68);
		c = mix(c, fc, spot * 0.9);
	}
	float back = pow(max(dot(view, -normalize(sd)), 0.0), 3.0);
	sheen = back * gz * 0.20 * (1.0 - wear) * (0.5 + 0.5 * (1.0 - dry));
	return c;
}
#endif

#if KERB == 1
vec4 kerbPaint(float along, float side) {
	float cy = floor(along / 9.0);
	float h = hashc(vec2(cy, 401.0 + side));
	vec3 c = vec3(0.0);
	if (h < 0.1) c = vec3(0.62, 0.12, 0.10);
	else if (h < 0.15) c = vec3(0.82, 0.64, 0.14);
	else if (h < 0.175) c = vec3(0.86, 0.86, 0.83);
	else if (h < 0.2) c = vec3(0.16, 0.46, 0.22);
	else if (h < 0.212) c = vec3(0.13, 0.27, 0.62);
	else return vec4(0.0);
	float la = along - cy * 9.0;
	float len = mix(0.35, 0.95, fract(h * 37.3)) * 9.0;
	float a0 = fract(h * 13.7) * (9.0 - len);
	float fw = fwidth(along) + 0.01;
	float on = smoothstep(a0 - fw, a0 + fw, la) * (1.0 - smoothstep(a0 + len - fw, a0 + len + fw, la));
	return vec4(c * (1.0 - 0.3 * vnoise(vec2(along * 1.7, side * 9.0))), on);
}
#endif

void fragment() {
	vec3 eye = CAMERA_POSITION_WORLD;
#if KERB > 0
	vec3 vTint = vec3(COLOR.r);               // KERB>0: vTint = vec3(color.r)
	float vKerb = clamp((COLOR.g - COLOR.r) * 4.0, 0.0, 1.0);
#else
	vec3 vTint = COLOR.rgb;
#endif
	float vHalf = UV2.y > 0.5 ? UV2.x : COLOR.a;  // true signed half-width from the dump (8-bit vertex colour clamps it)
	float vDepth = -VERTEX.z;
	vec3 vW = vWorld;
	if (underside(vW, eye)) discard;
	float across = UV.x;
	float along = UV.y;
	vec3 tex = texture(surfaceTex, vec2(across, along) / pageMetres).rgb;
	float tEdge = 1.0, tRel = 0.0, tWorn = 0.0, tVerge = 0.0;
	float polish = 0.0, gloss = 0.0;
	float fwA = fwidth(along), fwC = fwidth(across);
	vec3 mean = textureLod(surfaceTex, vec2(0.5), 14.0).rgb;
	vec3 grain = tex - mean;
	// second rotated look at the page: GLSL mat2(0.8, -0.6, 0.6, 0.8) * v
	vec2 av = vec2(across, along);
	vec2 ruv = vec2(0.8 * av.x + 0.6 * av.y, -0.6 * av.x + 0.8 * av.y) / (pageMetres * 1.37) + 0.31;
	grain = (grain + texture(surfaceTex, ruv).rgb - mean) * 0.7;
	float dist = smoothstep(6.0, 70.0, vDepth);
	float gk = mix(0.62, 0.22, dist);
#if TRAIL > 0
	float tFw = length(fwidth(vW.xz));
	{
		float tAl = mod(along, 512.0);
		float tAc = abs(across);
		float tSide = step(0.0, across);
		float tN = vnoise(vec2(tAl / 1.7, tSide * 7.3)) * 0.7 + vnoise(vec2(tAl / 0.45, tSide * 5.1 + 13.0)) * 0.3;
		tEdge = max(vHalf - TR_RAG * (1.0 - tN), 0.2);
		if (vHalf > 0.05 && tAc > tEdge) discard;
		tRel = tAc / tEdge;
		float tMid = (vnoise(vec2(tAl / 11.0, 3.0)) - 0.5) * 0.6 * tEdge;
		float tC = abs(across - tMid) / tEdge;
		float tOne = 1.0 - smoothstep(0.2, 0.65, tC);
		float tTwo = 1.0 - smoothstep(0.07, 0.2, abs(tC - 0.42));
		tWorn = mix(tOne, tTwo, step(1.4, vHalf)) * (0.6 + 0.4 * vnoise(vec2(tAl * 0.31, 9.0))) * (1.0 - 0.8 * smoothstep(2.5, 4.5, vHalf));
		tVerge = smoothstep(0.55, 1.0, tRel);
		gk *= 1.0 - TR_SMOOTH * tWorn;
#if TRAIL > 1
		gk *= 1.0 + 0.4 * tVerge;
#endif
	}
#endif
	vec3 base = (mean + grain * gk) * vTint * 1.25;
	float m1 = vnoise(vW.xz * 0.043478);
	float m2 = vnoise(vW.xz * 0.142857 + 17.0);
	base *= 1.0 + ((m1 - 0.5) + (m2 - 0.5) * 0.5) * 0.16;
#if TRAIL > 1
	base *= mix(vec3(1.0), vec3(0.84, 0.82, 0.77), 0.8 * smoothstep(0.45, 0.85, m1));
#else
	base = mix(base, vec3(dot(base, vec3(0.333))) * vec3(1.03, 1.0, 0.96), 0.22 * smoothstep(0.35, 0.9, m1));
#endif
#if TRAIL > 0
	base *= mix(1.0, TR_WORN, tWorn);
	base *= mix(vec3(1.0), vec3(0.8, 0.84, 0.66), tVerge * smoothstep(0.3, 0.8, vnoise(vW.xz * 1.111111 + 41.0)));
#if TRAIL == 1
	base *= 1.0 - 0.12 * tVerge;
#endif
	if (vDepth < 30.0) {
		vec3 L = -normalize(sunDir);
#if TRAIL > 1
		{
			vec2 pc = vW.xz / TR_PEBBLE;
			float pfw = tFw / TR_PEBBLE;
			vec2 ci = floor(pc);
			float h = hashc(ci);
			float dens = TR_PEBBLES * (0.5 + tVerge + 0.6 * vnoise(vW.xz * 0.7)) * (1.0 - 0.6 * tWorn);
			if (fract(h * 5.31) < dens && pfw < 0.6) {
				vec2 d = fract(pc) - 0.5 - (vec2(fract(h * 7.13), fract(h * 3.71)) - 0.5) * 0.4;
				float r = 0.24 * (0.7 + 0.6 * fract(h * 11.3));
				float fade = 1.0 - smoothstep(0.3, 0.6, pfw);
				float disc = 1.0 - smoothstep(r - pfw, r + pfw, length(d));
				vec2 dn = d / r;
				vec3 pn = vec3(dn.x, sqrt(max(0.0, 1.0 - dot(dn, dn))), dn.y);
				float lit = clamp(dot(pn, L) / max(L.y, 0.25), 0.0, 1.6);
				float shadow = (1.0 - smoothstep(r - pfw, r + pfw, length(d + L.xz * r * 0.6))) * (1.0 - disc);
				vec3 stone = base * (0.75 + 0.55 * fract(h * 17.1)) * mix(1.0 - 0.55, 1.0 + 0.55 * 0.6, lit);
				base = mix(base, stone, disc * fade);
				base *= 1.0 - shadow * fade * (1.0 - 0.72);
			}
		}
		{
			float rc = floor(along / 3.4);
			float rh = hashc(vec2(rc, 211.0));
			float slant = (fract(rh * 7.7) - 0.5) * 1.6;
			float rpos = (rc + 0.2 + 0.6 * fract(rh * 3.3)) * 3.4 + across * slant + 0.15 * sin(across * 3.1 + rh * 20.0);
			float rOn = step(rh, TR_RILLS) * (1.0 - 0.6 * tVerge);
			float rw = fwA + fwC * abs(slant);
			float rill = line(along - rpos, 0.07 * (0.6 + 0.8 * fract(rh * 5.1)), rw) * rOn;
			float bank = line(along - rpos - 0.08, 0.07, rw) * rOn;
			base *= (1.0 - rill * 0.3) * (1.0 + bank * 0.12);
		}
#else
		{
			float hc = floor(along / 4.5);
			float hh = hashc(vec2(hc, 307.0));
			float hpos = (hc + 0.3 + 0.4 * fract(hh * 7.1)) * 4.5 + 0.12 * sin(across * 2.3 + hh * 30.0) + 0.04 * sin(across * 9.0 + hh * 11.0);
			float crack = line(along - hpos, 0.025, fwA + fwC * 0.3) * step(hh, 0.5);
			float wob = 0.04 * sin(along * 1.7) + 0.02 * sin(along * 5.3);
			float ecrack = line(abs(across) - tEdge * 0.8 - wob, 0.016, fwC + fwA * 0.2) * smoothstep(0.6, 0.8, vnoise(vec2(along * 0.4, 5.0)));
			base = mix(base, vec3(0.09, 0.10, 0.065), clamp(crack + ecrack, 0.0, 1.0) * 0.6);
		}
#endif
		{
			vec2 lp = vW.xz / 0.22;
			float lfw = tFw / 0.22;
			vec2 li = floor(lp);
			float lh = hashc(li + 101.0);
			float dens = TR_LEAVES * (0.4 + 1.6 * tVerge) * smoothstep(0.3, 0.75, vnoise(vW.xz * 0.384615 + 3.0)) * 2.0;
			if (lh < dens && lfw < 0.5) {
				float a = fract(lh * 91.7) * 6.2832;
				vec2 cs = vec2(cos(a), sin(a));
				vec2 q = fract(lp) - 0.5 - (vec2(fract(lh * 13.7), fract(lh * 29.3)) - 0.5) * 0.3;
				q = vec2(dot(q, cs), dot(q, vec2(-cs.y, cs.x))) / vec2(0.28, 0.13);
				float e = length(q);
				float leaf = (1.0 - smoothstep(1.0 - lfw * 4.0, 1.0 + lfw * 4.0, e)) * (1.0 - smoothstep(0.25, 0.5, lfw));
				vec3 lc = mix(vec3(0.27, 0.22, 0.14), vec3(0.43, 0.37, 0.24), fract(lh * 53.1)) * (0.85 + 0.3 * step(0.0, q.y));
				base = mix(base, lc, leaf);
			}
		}
	}
#endif
#if GRASS_GROUND > 0
	float gSheen = 0.0;
	{
		vec3 gmean = mean;
		float gg = dot(tex - gmean, vec3(0.333));
		gg = (gg + dot(texture(surfaceTex, ruv).rgb - gmean, vec3(0.333))) * 0.7;
		float gfw = length(fwidth(vW.xz));
		vec3 gsurf = grassSurface(vW, vDepth, normalize(vW - eye), sunDir, gfw, gg, gSheen);
		float gOn = 1.0 - step(0.01, vHalf);
		base = mix(base, gsurf, gOn);
		gSheen *= gOn;
	}
#endif

#if CLIFF > 0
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
#endif

#if KERB > 0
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
			float kOn = smoothstep(0.35, 0.65, vKerb);
			float kd = vHalf - abs(across);
			float kfw = fwidth(kd) + 0.002;
			float kside = step(0.0, across);
			float g = dot(base, vec3(0.333)) / max(dot(mean, vec3(0.333)), 0.02);
			vec3 k = base;
#if KERB == 1
			float e1 = 0.16, e2 = 0.26, e3 = 0.71;
			vec3 pan = vec3(0.47, 0.46, 0.43) * mix(1.0, g, 0.5) * (1.0 - 0.35 * smoothstep(0.35, 0.8, vnoise(vec2(along * 0.45, kd * 3.0 + 17.0))));
			pan *= 1.0 - line(kd - e3, 0.02, kfw) * 0.3;
			k = mix(k, pan, 1.0 - smoothstep(e3 - kfw, e3 + kfw, kd));
			vec4 kp = kerbPaint(along, kside);
			vec3 face = mix(vec3(0.47, 0.46, 0.43), kp.rgb, kp.a) * 0.42;
			k = mix(k, face, 1.0 - smoothstep(e2 - kfw, e2 + kfw, kd));
			vec3 top = mix(vec3(0.68, 0.67, 0.64) * mix(1.0, g, 0.4), kp.rgb, kp.a);
			top *= 1.0 - smoothstep(e1 - 0.035 - kfw, e1, kd) * 0.45;
			k = mix(k, top, 1.0 - smoothstep(e1 - kfw, e1 + kfw, kd));
#else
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
#endif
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
#endif

#if PAVE > 0
	{
		float pOn = step(vHalf, -0.6);
		bool pStrip = vHalf < -0.95;
		float pKerb = pStrip ? -vHalf - 1.0 : 0.0;
		float pk = step(0.3, pKerb);
		vec2 pc = pStrip ? vec2(abs(across) - pKerb, along) : vW.xz;
		vec2 pfw = fwidth(pc);
		float pFar = max(pfw.x, pfw.y);
		float pwf = length(fwidth(vW.xz));
		vec3 pv;
#if PAVE == 1
		float pNear = 1.0 - smoothstep(0.2, 0.6, pFar / 1.52);
		vec2 sc = vec2(pc.x - pk * 0.16, pc.y) / 1.52;
		vec2 cell = floor(sc);
		vec2 fr = (fract(sc + 0.5) - 0.5) * 1.52;
		float jt = clamp(line(fr.x, 0.014, pfw.x) + line(fr.y, 0.014, pfw.y), 0.0, 1.0);
		float ex = (fract(sc.y / 4.0 + 0.5) - 0.5) * 6.08;
		float je = line(ex, 0.025, pfw.y);
		pv = base * (1.0 + (hashc(cell + 3.0 * step(0.0, across)) - 0.5) * 0.035 * pNear);
		pv *= 1.0 + (vnoise(pc * 1.9 + cell * 7.3) - 0.5) * 0.07 * pNear;
		float st = smoothstep(0.58, 0.9, vnoise(vW.xz * 0.384615 + 41.0)) * (0.6 + 0.4 * vnoise(vW.xz * 1.3));
		pv *= mix(vec3(1.0), vec3(0.8, 0.78, 0.74), st * 0.4);
		pv *= 1.0 - jt * 0.2 - je * 0.34;
#else
		float pNear = 1.0 - smoothstep(0.15, 0.5, pFar / 1.0);
		float g = dot(base, vec3(0.333)) / max(dot(mean * vTint * 1.25, vec3(0.333)), 0.02);
		pv = vec3(0.36, 0.35, 0.335) * mix(1.0, g, 0.75);
		pv *= 1.0 + (hashc(floor(vW.xz / 0.022)) - 0.5) * 0.22 * (1.0 - smoothstep(0.0088, 0.0264, pwf));
		float pcy = floor(pc.y / 11.0);
		float ph = hashc(vec2(pcy, 13.0 + step(0.0, across)));
		if (ph < 0.35) {
			float la = pc.y - pcy * 11.0;
			float a0 = fract(ph * 7.31) * 0.5 * 11.0;
			float a1 = a0 + (0.12 + 0.3 * fract(ph * 3.17)) * 11.0;
			float c0 = pk * 0.3 + fract(ph * 11.7) * 2.0;
			float c1 = c0 + 0.6 + 1.8 * fract(ph * 5.93);
			float d = max(max(a0 - la, la - a1), max(c0 - pc.x, pc.x - c1));
			float fw = pfw.x + pfw.y;
			float shade = fract(ph * 23.1) < 0.6 ? 0.86 : 1.12;
			pv *= mix(1.0, shade, 1.0 - smoothstep(-fw, fw, d));
			pv *= 1.0 - line(d, 0.04, fw) * 0.25;
		}
#endif
		base = mix(base, pv, pOn);
	}
#endif

	float puddle = 0.0;
	if (wetness > 0.01) {
		float gutter = smoothstep(0.55, 1.0, abs(across) / max(vHalf, 0.5)) * marked;
#if TRAIL > 1
		puddle = smoothstep(0.52, 0.74, vnoise(vW.xz * 0.45) + tWorn * 0.18 - tVerge * 0.25);
		base *= mix(1.0, mix(0.52, 0.34, puddle), wetness);
#else
		puddle = smoothstep(0.48, 0.74, vnoise(vW.xz * 0.22) + gutter * 0.24);
		base *= mix(1.0, mix(0.60, 0.38, puddle), wetness);
#endif
	}

	vec3 n = normalize(vNormal);
	vec3 sd = normalize(sunDir);
	float sun = max(dot(n, -sd), 0.0);
	float up = n.y * 0.5 + 0.5;
	vec3 lit = base * (mix(groundColour, skyColour, up) + sunColour * sun);
	if (night > 0.01) lit += base * vec3(0.26, 0.21, 0.14) * night * (1.0 - wetness * 0.75);
#if GRASS_GROUND > 0
	lit += base * sunColour * gSheen;
#endif
	{
		vec3 view = normalize(vW - eye);
		float fres = pow(1.0 - clamp(-view.y, 0.0, 1.0), 5.0);
		float dry = (1.0 - wetness) * mix(0.35, 1.0, marked) * (1.0 - 0.8 * cliff);
#if TRAIL > 0
		dry *= TR_SHEEN;
#endif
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
#if TRAIL > 1
		mirror *= puddle;
#endif
		lit = mix(lit, refl, clamp(fresnel * mirror, 0.0, 0.92));
		vec3 h = normalize(-sd - view);
		lit += sunColour * pow(max(dot(n, h), 0.0), 190.0) * wetness * (0.35 + 0.65 * puddle) * 1.5;
	}
	float fog = 1.0 - exp(-vDepth * fogDensity);
	vec3 outc = mix(lit, fogColour, clamp(fog, 0.0, 1.0));
	// Babylon writes display values straight to the framebuffer; Godot treats unshaded ALBEDO as linear, so undo its sRGB encode
	ALBEDO = pow(max(outc, vec3(0.0)), vec3(2.2));
}
