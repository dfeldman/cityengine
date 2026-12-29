// Port of src/render/facade-material.ts (Babylon "facade" shader) for the perf benchmark.
// Default desktop path: FACADE_DETAIL 2, PAGE_ARRAY 0 (one wall page + the atlas), GRASS/PLAZA/LITTER off (ground variant / High only),
// SHOP_IM stubbed off (traced shop interiors need a texture array the dump does not carry; shops use the procedural lit-shop path).
// Babylon z is negated vs Godot: sunDir default has z flipped; eye = CAMERA_POSITION_WORLD; vDepth = view-space depth.
// Dump carries no uv2 (building foot height + seed): vFoot is faked per fragment from world y (footY) and a hash of a 24 m cell.
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_opaque;

uniform sampler2D wallTex : filter_linear_mipmap_anisotropic, repeat_enable;
uniform sampler2D atlasTex : filter_linear_mipmap_anisotropic, repeat_disable;
uniform vec3 sunDir = vec3(-0.42, -0.72, -0.55);
uniform vec3 sunColour = vec3(1.16, 1.05, 0.87);
uniform vec3 skyColour = vec3(0.42, 0.47, 0.58);
uniform vec3 groundColour = vec3(0.22, 0.21, 0.19);
uniform vec3 fogColour = vec3(0.72, 0.76, 0.82);
uniform float fogDensity = 0.0012;
uniform vec3 zenith = vec3(0.40, 0.55, 0.82);
uniform vec3 horizon = vec3(0.80, 0.85, 0.92);
uniform float night = 0.0;
uniform float flatGround = 0.0;
uniform float weathering = 1.0;
uniform float stoneKind = 1.0;        // haussmann page: dressed stone
uniform float pageCourses = 9.142857; // 512 / 56
uniform vec4 glassMix = vec4(0.55, 0.15, 0.04, 0.0);
uniform float glassCoat = 0.0;
uniform float fakeFoot = 1.0;         // 1: fake the missing uv2 (weathering + stone detail on); 0: off
uniform float footY = -1.0;           // world y a building's foot is taken to stand at

varying vec3 vNormal;
varying vec3 vTint;
varying float vKind;
varying vec3 vWorld;

instance uniform float groundLayer = 3.0;
uniform float layerPush = 0.08;
void vertex() {
	// Babylon draws the ground in rendering groups with the depth cleared between them (pavements 1 under roads and
	// markings 2, whatever their heights). Same order here: a lower group is pushed back along the view ray (same
	// pixel, more depth); group 2 and up are exact. The loader sets groundLayer per mesh from the dump.
	POSITION = PROJECTION_MATRIX * vec4((MODELVIEW_MATRIX * vec4(VERTEX, 1.0)).xyz * (1.0 + (2.0 - min(groundLayer, 2.0)) * layerPush), 1.0);
	vWorld = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	vNormal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	vTint = COLOR.rgb;
	vKind = COLOR.a;
}

#define W_GRIME_H 1.15
#define W_GRIME_DARK 0.24
#define W_GRIME_DESAT 0.35
#define W_STREAK 0.11
#define W_PATCH 0.07
#define W_TONE 0.075
#define W_WARM 0.035
#define W_BOUNCE 0.20
#define W_BOUNCE_H 4.0

float wHash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float wNoise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(wHash(i), wHash(i + vec2(1.0, 0.0)), f.x), mix(wHash(i + vec2(0.0, 1.0)), wHash(i + vec2(1.0, 1.0)), f.x), f.y);
}

#define F_MOTTLE 0.065
#define F_HUE 0.03
#define F_COURSE 0.045
#define F_BLOCK 0.03
#define F_SOOT 0.14
#define F_SOOT_DESAT 0.3
#define F_SOOT_COVER 0.62
#define F_SOOT_ODDS 0.45
#define F_GRAIN 0.05
#define F_RELIEF 1.3
#define F_RELIEF_M 0.025
#define F_RELIEF_MAX 0.2
#define W_RECESS_STONE 0.20
#define W_RECESS_RENDER 0.10
#define W_RECESS_OTHER 0.10
#define W_REVEAL_SHADE 0.62
#define F_NEAR 40.0

float fHash(vec2 p) {
	vec3 p3 = fract(vec3(p.xyx) * 0.1031);
	p3 += dot(p3, p3.yzx + 33.33);
	return fract((p3.x + p3.y) * p3.z);
}
float fNoise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(fHash(i), fHash(i + vec2(1.0, 0.0)), f.x), mix(fHash(i + vec2(0.0, 1.0)), fHash(i + vec2(1.0, 1.0)), f.x), f.y);
}

#define SK_FREQ 5.0
#define SK_H0 0.05
#define SK_H1 0.17
#define SK_DARK 0.62
#define SK_COVER 0.85
#define SK_WIN_X 90.0
#define SK_WIN_Y 70.0
vec3 skyAt(vec3 dir) {
	float up = clamp(dir.y, -1.0, 1.0);
	vec3 above = mix(horizon, zenith, pow(max(up, 0.0), 0.55));
	vec3 below = mix(horizon * 0.55, groundColour * 1.4, pow(max(-up, 0.0), 0.6));
	vec2 sp = normalize(dir.xz + vec2(1e-4)) * SK_FREQ;
	float sh = SK_H0 + SK_H1 * (fNoise(sp) * 0.65 + fNoise(sp * 3.1) * 0.35);
	float inCity = (1.0 - smoothstep(sh - 0.012, sh, up)) * smoothstep(-0.03, 0.0, up);
	vec3 mass = horizon * SK_DARK;
	vec2 wc2 = floor(vec2(atan(dir.z, dir.x) * SK_WIN_X, up * SK_WIN_Y));
	mass += vec3(1.0, 0.8, 0.5) * step(0.7, fHash(wc2)) * night * 0.9 * step(0.0, up);
	above = mix(above, mass, inCity * SK_COVER);
	return up > 0.0 ? above : below;
}

bool underside(vec3 p, vec3 e) {
	vec3 n = cross(dFdx(p), dFdy(p));
	float len = length(n);
	if (len < 1e-10) return false;
	n /= len;
	if (dot(n, e - p) < 0.0) n = -n;
	return n.y < -0.05;
}

#define GLASS_BODY 2.2
#define GLASS_SKY_GAIN 1.5
#define GLASS_SKY_MIX 0.45
#define GLASS_PALE_GAIN 0.32
#define GLASS_PALE_LO 0.55

#define G_SHEER vec3(0.93, 0.91, 0.86)
#define G_SHEER_COVER 0.8
#define G_SUN_IN 0.55
#define G_BEHIND 0.8
#define G_DRAPE_W 0.22
#define G_BLIND vec3(0.86, 0.84, 0.79)
#define G_FOLDS 7.0
#define G_FOLD_AMP 0.1
#define G_SHOP_H 2.6
#define SHOP_LIGHT vec3(1.0, 0.86, 0.68)
#define SHOP_LIGHT_AMT 0.55
#define SHOP_GOODS 0.4
#define SHOP_GOODS_TOP 0.4
#define SHOP_REFL vec3(0.44, 0.40, 0.35)
#define SHOP_FRESNEL_MAX 0.42
#define SHOP_CELL_H 3.35
#define SHOP_SLOPE_H 2.4
#define G_F0 0.05
#define G_F0_COAT 0.14
#define G_F0_BLUE 0.20
#define G_TINT_SAT 0.62
#define G_JITTER 0.07
#define G_JITTER_ATLAS 0.035
#define G_F0_MIRROR 0.38
#define G_ATLAS vec2(8.0, 21.0)
#define G_ART 0.9375

vec3 coatColour(float k) {
	return k < 1.0 ? vec3(0.45, 0.58, 0.57)
		: k < 2.0 ? vec3(0.42, 0.52, 0.64)
		: k < 3.0 ? vec3(0.60, 0.48, 0.36)
		: k < 4.0 ? vec3(0.46, 0.48, 0.52)
		: k < 5.0 ? vec3(0.80, 0.84, 0.88)
		: vec3(0.72, 0.82, 0.80);
}

#define ROOF_FINE_NEAR 22.0
#define ROOF_FINE_FAR 100.0
#define ROOF_SLOPE_STRETCH 1.35
#define ROOF_ZINC vec3(0.46, 0.50, 0.55)
#define ROOF_ZINC_SEAM 0.5
#define ROOF_ZINC_SEAM_DARK 0.17
#define ROOF_PATINA 0.12
#define ROOF_SHEEN_POW 26.0
#define ROOF_ZINC_SHEEN 0.16
#define ROOF_SLATE vec3(0.27, 0.29, 0.33)
#define ROOF_SLATE_H 0.24
#define ROOF_SLATE_W 0.32
#define ROOF_TILE vec3(0.70, 0.33, 0.21)
#define ROOF_TILE_KEEP 0.3
#define ROOF_TILE_W 0.26
#define ROOF_TILE_L 0.38
#define ROOF_TILE_VAR 0.2
#define ROOF_TAR vec3(0.50, 0.48, 0.45)
#define ROOF_COAT vec3(0.74, 0.74, 0.72)
#define ROOF_TAN vec3(0.63, 0.57, 0.48)
#define ROOF_COAT_ODDS 0.22
#define ROOF_TAN_ODDS 0.14
#define ROOF_FLAT_KEEP 0.12
#define ROOF_PATCH_AMT 0.32
#define ROOF_GRAIN 0.07
#define ROOF_PATCH_ODDS 0.78
#define ROOF_GUTTER 0.05
#define ROOF_GUTTER_DARK 0.45

vec3 roofSurface(float k, vec3 tint, vec3 pos, vec3 n, float depth, float uvv, float seed, out float sheen) {
	sheen = 0.0;
	float L = dot(tint, vec3(0.299, 0.587, 0.114));
	float fine = 1.0 - smoothstep(ROOF_FINE_NEAR, ROOF_FINE_FAR, depth);
	float tone = 1.0 + (fract(seed * 5.17) - 0.5) * 0.24;
	vec2 dn = n.xz;
	float dl = length(dn);
	bool pitched = dl > 0.12 && n.y < 0.8;
	vec2 dd = pitched ? dn / dl : vec2(1.0, 0.0);
	vec2 tg = vec2(-dd.y, dd.x);
	vec2 q = vec2(dot(pos.xz, tg), dot(pos.xz, dd) * (pitched ? ROOF_SLOPE_STRETCH : 1.0));
	vec3 c;
	if (k < 3.5) {
		float sx = q.x / ROOF_ZINC_SEAM;
		float sid = floor(sx);
		float fr = fract(sx);
		float sd = min(fr, 1.0 - fr) * ROOF_ZINC_SEAM;
		c = ROOF_ZINC * (0.48 + 0.6 * L) * tone;
		c *= 1.0 + (fHash(vec2(sid, seed * 37.0)) - 0.5) * 0.09 * fine;
		float pat = fNoise(pos.xz / 5.0 + seed * 11.0) * 0.6 + fNoise(pos.xz / 1.3 + seed * 3.0) * 0.4 - 0.5;
		c = mix(c, vec3(dot(c, vec3(0.333))) * vec3(0.95, 1.03, 0.98), clamp(pat * 2.0, 0.0, 1.0) * ROOF_PATINA * 3.0) * (1.0 + pat * ROOF_PATINA);
		float seam = 1.0 - smoothstep(0.012, 0.034, sd);
		c *= 1.0 - ROOF_ZINC_SEAM_DARK * seam * fine;
		c += 0.05 * smoothstep(0.034, 0.07, sd) * (1.0 - smoothstep(0.07, 0.12, sd)) * fine;
		float cj = 1.0 - smoothstep(0.01, 0.025, abs(fract(q.y / 2.2 + fHash(vec2(sid, 1.0))) - 0.5) * 2.2 - 1.05);
		c *= 1.0 - 0.07 * cj * fine;
		sheen = ROOF_ZINC_SHEEN * (pitched ? 1.0 : 0.5);
	} else if (k < 4.5) {
		float row = floor(q.y / ROOF_SLATE_H);
		float cx = q.x / ROOF_SLATE_W + 0.5 * mod(row, 2.0);
		vec2 id = vec2(floor(cx), row);
		vec2 f = vec2(fract(cx), fract(q.y / ROOF_SLATE_H));
		c = ROOF_SLATE * (0.7 + 0.8 * L) * tone;
		c *= 1.0 + (fHash(id + seed * 50.0) - 0.5) * 0.3 * (0.4 + 0.6 * fine);
		c = mix(c, c * vec3(1.15, 1.05, 0.9), step(0.93, fHash(id + 7.0)) * fine);
		float gap = max(1.0 - smoothstep(0.0, 0.05, f.x), 1.0 - smoothstep(0.0, 0.1, f.y)) * fine;
		c *= 1.0 - 0.32 * gap;
		sheen = 0.04;
	} else if (k < 5.5) {
		float row = floor(q.y / ROOF_TILE_L);
		float cx = q.x / ROOF_TILE_W + 0.5 * mod(row, 2.0);
		vec2 id = vec2(floor(cx), row);
		vec2 f = vec2(fract(cx), fract(q.y / ROOF_TILE_L));
		c = mix(ROOF_TILE, tint * 1.15, ROOF_TILE_KEEP) * tone;
		float tv = fHash(id + seed * 50.0) - 0.5;
		c *= 1.0 + tv * 2.0 * ROOF_TILE_VAR * (0.35 + 0.65 * fine);
		c *= 1.0 + vec3(0.12, 0.0, -0.12) * (fHash(id + 3.0) - 0.5) * 2.0;
		c *= 1.0 + (0.5 - 0.5 * cos(f.x * 6.2832) - 0.5) * 0.28 * fine;
		c *= 1.0 - 0.34 * (1.0 - smoothstep(0.0, 0.14, 1.0 - f.y)) * fine;
		sheen = 0.03;
	} else {
		vec2 g = pos.xz;
		float rk = fract(seed * 13.71);
		vec3 fin = rk < ROOF_COAT_ODDS ? ROOF_COAT : rk < ROOF_COAT_ODDS + ROOF_TAN_ODDS ? ROOF_TAN : ROOF_TAR;
		c = mix(fin, tint, ROOF_FLAT_KEEP) * tone;
		c *= 1.0 + (fNoise(g * 7.0 + seed * 9.0) - 0.5) * 2.0 * ROOF_GRAIN * fine + (fNoise(g / 3.0 + seed * 13.0) - 0.5) * 0.08;
		vec2 cell = floor(g / vec2(3.4, 2.5) + seed * 29.0);
		float pr = fHash(cell);
		c = mix(c, c * vec3(1.12, 1.11, 1.10) + 0.04, step(ROOF_PATCH_ODDS, pr) * ROOF_PATCH_AMT * (0.4 + 0.6 * fine));
		vec2 bc = floor(g / 7.0 + seed * 41.0);
		vec2 bf = fract(g / 7.0 + seed * 41.0);
		float blk = step(0.84, fHash(bc + 5.0)) * step(0.2, bf.x) * step(bf.x, 0.55) * step(0.25, bf.y) * step(bf.y, 0.6);
		c = mix(c, vec3(0.62, 0.63, 0.64), blk * 0.8);
	}
	if (pitched) c *= 1.0 - ROOF_GUTTER_DARK * (1.0 - smoothstep(0.0, ROOF_GUTTER, uvv)) * (0.3 + 0.7 * fine);
	return c;
}

#define IM_W 3.0
#define IM_H 3.2
#define IM_D 4.0
#define IM_DEPTH_VAR 3.0
#define IM_AMT 0.9
#define IM_LIGHT_DAY 0.35
vec3 roomMap(vec3 view, vec3 n, vec3 uAxis, vec2 pf, float r) {
	vec3 t = normalize(vec3(uAxis.x, 0.0, uAxis.z) + vec3(1e-5, 0.0, 0.0));
	vec3 nh = normalize(vec3(n.x, 0.0, n.z) + vec3(1e-5, 0.0, 0.0));
	vec3 v = vec3(dot(view, t), view.y, dot(view, -nh));
	v.z = max(v.z, 0.05);
	float D = IM_D + IM_DEPTH_VAR * fract(r * 3.7);
	vec3 o = vec3((pf.x - 0.5) * IM_W, (pf.y - 0.5) * IM_H, 0.0);
	float sz = D / v.z;
	float sx = v.x > 0.0 ? (IM_W * 0.5 - o.x) / v.x : v.x < 0.0 ? (-IM_W * 0.5 - o.x) / v.x : 1e9;
	float sy = v.y > 0.0 ? (IM_H * 0.5 - o.y) / v.y : v.y < 0.0 ? (-IM_H * 0.5 - o.y) / v.y : 1e9;
	float s = min(sz, min(sx, sy));
	vec3 h = o + v * s;
	float hue = fract(r * 5.31);
	vec3 wallC = mix(vec3(0.80, 0.78, 0.72), mix(vec3(0.62, 0.70, 0.74), vec3(0.78, 0.66, 0.55), hue), 0.6 + 0.4 * fract(r * 9.1));
	vec3 c;
	if (s == sy && v.y > 0.0) {
		c = vec3(0.86);
		float lp = (1.0 - smoothstep(0.28, 0.4, abs(h.x - 0.0))) * (1.0 - smoothstep(0.3, 0.45, abs(h.z - D * 0.5) / D * 2.0 * 0.5));
		c = mix(c, vec3(1.0, 0.95, 0.85) * 1.6, lp * (night > 0.01 ? 1.0 : IM_LIGHT_DAY * step(0.6, fract(r * 13.7))));
	} else if (s == sy) {
		c = vec3(0.30, 0.28, 0.27) * (0.8 + 0.4 * fNoise(h.xz * 2.0 + r * 9.0));
	} else if (s == sx) {
		c = wallC * 0.78;
	} else {
		c = wallC * (0.95 - 0.35 * smoothstep(0.0, D, D - h.z * 0.0) * 0.0);
		float desk = step(0.55, fract(r * 17.3)) * step(abs(h.y + IM_H * 0.5 - 0.75), 0.04 + 0.35 * step(h.y, -IM_H * 0.5 + 1.1));
		c = mix(c, c * 0.5, desk * 0.5);
	}
	c *= 1.0 / (1.0 + 0.1 * s);
	return c;
}

void fragment() {
	vec3 eye = CAMERA_POSITION_WORLD;
	vec3 vWorldP = vWorld;
	float vDepth = -VERTEX.z;
	// the missing uv2: height above the building's foot, and a seed per ~24 m cell (0 seed = no weathering)
	vec2 vFoot = fakeFoot > 0.5 ? vec2(vWorldP.y - footY, 0.02 + 0.98 * fHash(floor(vWorldP.xz / 24.0))) : vec2(0.0);
	vec2 vUV = UV;

	if (flatGround > 0.5 && underside(vWorldP, eye)) discard;

	// a page-array mesh (layer * 8 + kind) falls back to this page: keep the kind
	float kindV = vKind - floor(vKind / 8.0 + 0.0001) * 8.0;
	vec4 w = texture(wallTex, vUV);
	vec4 a = texture(atlasTex, vUV);
	float kindRaw = floor(kindV + 0.0001);
	float roofK = kindRaw > 2.5 ? kindRaw - 2.0 : 0.0;
	float kindInt = kindRaw > 2.5 ? 0.0 : kindRaw;
	float gcode = floor((kindV - kindInt) * 8192.0 + 0.5) - 1.0;
	vec3 glassTint = gcode < 0.0 ? vec3(1.0)
		: vec3(floor(gcode / 256.0), mod(floor(gcode / 16.0), 16.0), mod(gcode, 16.0)) / 15.0;
	vec4 albedo = mix(w, a, step(0.5, kindInt));

	// FACADE_DETAIL 2: the relief probe
	float hx = dFdx(vFoot.x);
	float hy = dFdy(vFoot.x);
	float dvdh = (dFdx(vUV.y) * hx + dFdy(vUV.y) * hy) / (hx * hx + hy * hy + 1e-8);
	vec2 ruv = vUV + vec2(0.0, clamp(dvdh * F_RELIEF_M, -0.01, 0.01));
	vec4 above = mix(texture(wallTex, ruv), texture(atlasTex, ruv), step(0.5, kindInt));

	vec2 gcell = vUV * G_ATLAS;
	vec2 wf = kindInt > 0.5 ? clamp((fract(gcell) - 0.5) / G_ART + 0.5, 0.0, 1.0) : fract(vUV);
	vec3 wpx = dFdx(vWorldP);
	vec3 wpy = dFdy(vWorldP);
	vec2 wux = dFdx(vUV);
	vec2 wuy = dFdy(vUV);
	float wdet = wux.x * wuy.y - wux.y * wuy.x;
	vec2 duv = kindInt > 0.5 ? vUV - (floor(gcell) + 0.5) / G_ATLAS : vec2(0.0);
	vec3 wc = abs(wdet) > 1e-14
		? vWorldP - ((wpx * wuy.y - wpy * wux.y) * duv.x + (wpy * wux.x - wpx * wuy.x) * duv.y) / wdet : vWorldP;
	vec3 paneU = abs(wdet) > 1e-14 ? (wpx * wuy.y - wpy * wux.y) / wdet : vec3(1.0, 0.0, 0.0);
	float winR = kindInt > 0.5 ? fHash(floor(wc.xz * 2.0) + floor(wc.y * 2.0) * vec2(17.0, 31.0))
							   : fHash(floor(vUV) + vFoot.y * 97.0);
	{
		// window depth: parallax into the opening
		vec3 rn = normalize(vNormal);
		vec3 rv = normalize(vWorldP - eye);
		float rcos = max(dot(rv, -rn), 0.2);
		float rd = (stoneKind > 1.5 ? W_RECESS_RENDER : stoneKind > 0.5 ? W_RECESS_STONE : W_RECESS_OTHER) * (1.0 - smoothstep(F_NEAR * 0.5, F_NEAR, vDepth));
		vec3 dT = rv * (rd / rcos) + rn * rd;
		vec3 pV = abs(wdet) > 1e-14 ? (wpy * wux.x - wpx * wuy.x) / wdet : vec3(0.0, 1.0, 0.0);
		vec2 roff = vec2(dot(dT, paneU) / (dot(paneU, paneU) + 1e-6), dot(dT, pV) / (dot(pV, pV) + 1e-6));
		vec2 cc = (floor(gcell) + 0.5) / G_ATLAS;
		vec2 ruv2 = clamp(vUV + roff, cc - 0.5 * G_ART / G_ATLAS, cc + 0.5 * G_ART / G_ATLAS);
		vec4 a2 = texture(atlasTex, kindInt > 0.5 && kindInt < 1.5 ? ruv2 : vUV);
		bool g0 = a.a > 0.004 && a.a < 0.035;
		bool g2 = a2.a > 0.004 && a2.a < 0.035;
		if (kindInt > 0.5 && kindInt < 1.5 && g0) albedo = g2 ? a2 : vec4(a2.rgb * W_REVEAL_SHADE, max(a2.a, 0.5));
	}

	// 2 = a wrought-iron rail
	if (kindInt > 1.5) {
		float fu = max(fwidth(vUV.x), 1e-4);
		float fv = max(fwidth(vUV.y), 1e-4);
		float rails = max(1.0 - smoothstep(0.07 - fv, 0.07 + fv, vUV.y), smoothstep(0.9 - fv, 0.9 + fv, vUV.y));
		float bu = abs(fract(vUV.x / 0.11) - 0.5) * 0.11;
		float bw = max(0.011, 0.5 * fu);
		float bars = (1.0 - smoothstep(bw - fu, bw + fu, bu)) * step(0.62, vUV.y);
		vec2 c = vec2((fract(vUV.x / 0.44) - 0.5) * 0.44, (vUV.y - 0.36) * 0.85);
		float ring = abs(length(c) - 0.15);
		float rings = (1.0 - smoothstep(bw - fu, bw + fu, ring)) * step(0.07, vUV.y) * step(vUV.y, 0.62);
		float posts = (1.0 - smoothstep(bw - fu, bw + fu, abs(c.x))) * step(vUV.y, 0.62);
		float fineR = 1.0 - smoothstep(0.035, 0.06, fu);
		float cover = max(rails, max(max(bars, rings), posts) * fineR);
		if (cover < 0.5) discard;
		albedo = vec4(1.0, 1.0, 1.0, 1.0);
	}

	vec3 n = normalize(vNormal);
	vec3 view = normalize(vWorldP - eye);
	vec3 lit;
	float isGlass = step(0.004, albedo.a) * step(albedo.a, 0.035);

	if (isGlass > 0.5) {
		float cosine = clamp(dot(-view, n), 0.0, 1.0);
		float f0 = gcode < 0.0 ? G_F0 : G_F0_COAT;
		if (gcode < 0.0 && vFoot.y > 0.0 && fract(vFoot.y * 5.77) < glassCoat) {
			float k = floor(fract(vFoot.y * 11.31) * 6.0);
			glassTint = coatColour(k);
			gcode = 0.0;
			f0 = k > 3.5 && k < 4.5 ? G_F0_MIRROR : k > 0.5 && k < 1.5 ? G_F0_BLUE : G_F0_COAT;
		}
		float fresnel = f0 + (1.0 - f0) * pow(1.0 - cosine, 5.0);
		float shopP = 0.0;
		float shopIMk = 0.0;
		vec3 nj = normalize(n + (vec3(fract(winR * 91.7), fract(winR * 53.3), fract(winR * 17.9)) - 0.5) * 2.0 * (kindInt > 0.5 ? G_JITTER_ATLAS : G_JITTER));
		vec3 reflected = reflect(view, nj);
		vec3 sky = skyAt(reflected);
		float spec = pow(max(dot(reflected, -normalize(sunDir)), 0.0), 220.0);
		vec3 interior = albedo.rgb * 0.34 + skyColour * 0.06;
		float glassLum = dot(glassTint, vec3(0.299, 0.587, 0.114));
		glassTint = mix(vec3(glassLum), glassTint, G_TINT_SAT);
		interior = gcode < 0.0 ? interior : interior * glassTint * GLASS_BODY * (1.0 + GLASS_PALE_GAIN * smoothstep(GLASS_PALE_LO, 0.9, glassLum));
		sky = gcode < 0.0 ? sky : sky * mix(vec3(1.0), glassTint * GLASS_SKY_GAIN, GLASS_SKY_MIX);
		{
			float r1 = fract(winR * 7.13);
			float r2 = fract(winR * 13.7);
			float r3 = fract(winR * 31.1);
			vec3 behind = (mix(groundColour, skyColour, 0.6) + sunColour * max(dot(n, -normalize(sunDir)), 0.0) * G_SUN_IN) * G_BEHIND;
			behind *= gcode < 0.0 ? vec3(1.0) : glassTint * 1.4;
			vec3 dress = G_SHEER * (0.94 + 0.12 * r2);
			float cover = 0.0;
			if (r1 < glassMix.x) {
				cover = G_SHEER_COVER;
				float fw = fwidth(wf.x) * G_FOLDS;
				cover *= 1.0 - G_FOLD_AMP * (0.5 + 0.5 * sin((wf.x + r3) * G_FOLDS * 6.2832)) * (1.0 - smoothstep(0.25, 0.7, fw));
			} else if (r1 < glassMix.x + glassMix.y) {
				float dw = G_DRAPE_W * (0.6 + 0.8 * r3);
				cover = 1.0 - smoothstep(dw - 0.03, dw + 0.03, min(wf.x, 1.0 - wf.x));
				dress = r2 < 0.5 ? vec3(0.86, 0.80, 0.70) : r2 < 0.7 ? vec3(0.62, 0.55, 0.48)
					: r2 < 0.85 ? vec3(0.55, 0.22, 0.20) : vec3(0.42, 0.48, 0.56);
				dress *= 0.85;
			} else if (r1 < glassMix.x + glassMix.y + glassMix.z) {
				float down = kindInt > 0.5 ? wf.y : 1.0 - wf.y;
				cover = step(down, 0.2 + 0.6 * r3);
				dress = G_BLIND * (0.88 + 0.14 * r2);
			}
			float paneH = vFoot.x + wc.y - vWorldP.y;
			float cellH = abs(wdet) > 1e-14 ? length((wpy * wux.x - wpx * wuy.x) / wdet) / G_ATLAS.y : 0.0;
			float shopLow = step(0.5, kindInt) * step(kindInt, 1.5) * max(1.0 - step(G_SHOP_H, paneH), step(SHOP_CELL_H, cellH) * (1.0 - step(G_SHOP_H + SHOP_SLOPE_H, paneH)));
			shopLow = max(shopLow, 1.0 - step(G_SHOP_H, paneH));
			cover *= 1.0 - shopLow;
			vec3 room = interior * (1.0 + glassMix.w);
			if (gcode >= 0.0 && abs(n.y) < 0.4) {
				float pv = kindInt > 0.5 ? 1.0 - wf.y : wf.y;
				vec3 rm = roomMap(view, n, paneU, vec2(wf.x, pv), winR) * behind * 2.4;
				rm *= mix(1.0, 0.45, night * (1.0 - step(0.58, fract(winR * 23.7))));
				room = mix(room, rm * mix(vec3(1.0), glassTint, 0.5), IM_AMT * (1.0 - shopLow));
			}
			interior = mix(room, dress * behind, cover);
			shopP = step(0.5, kindInt) * step(kindInt, 1.5) * shopLow * (1.0 - step(0.4, abs(n.y)));
			if (shopP > 0.5) {
				float sv = 1.0 - wf.y;
				vec3 shopRoom = roomMap(view, n, paneU, vec2(wf.x, sv), winR) * (SHOP_LIGHT * SHOP_LIGHT_AMT + behind * 0.5);
				vec3 gc = 0.5 + 0.28 * cos(6.2832 * (fract(winR * 3.31) + vec3(0.0, 0.33, 0.67)));
				float gm = fNoise(vec2(wf.x * 16.0, sv * 7.0) + winR * 40.0);
				float band = (1.0 - smoothstep(SHOP_GOODS_TOP - 0.06, SHOP_GOODS_TOP, sv)) * smoothstep(0.2, 0.28, sv);
				shopRoom = mix(shopRoom, gc * (0.35 + 0.65 * gm) * SHOP_LIGHT * (SHOP_LIGHT_AMT + 0.25), band * SHOP_GOODS);
				interior = shopRoom * (gcode < 0.0 ? vec3(1.0) : mix(vec3(1.0), glassTint, 0.3));
				// SHOP_IM (traced shop interiors) stubbed out
				vec3 street = SHOP_REFL * (mix(groundColour, skyColour, 0.5) + sunColour * 0.3);
				sky = mix(street, sky, smoothstep(0.15, 0.6, reflected.y));
			}
		}
		lit = mix(interior, sky, clamp(fresnel * 1.35, 0.0, mix(0.94, SHOP_FRESNEL_MAX, shopP))) + sunColour * spec * 1.6;
		if (night > 0.01) {
			vec3 cell = floor(vWorldP / vec3(2.7, 3.1, 2.7));
			float r = fract(sin(dot(cell, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
			float on = step(0.58, r) * night * (1.0 - shopIMk);
			vec3 warm = vec3(1.0, 0.85, 0.60) * (0.5 + 0.5 * fract(r * 7.3));
			lit = mix(lit, warm, on * 0.9);
		}
	} else {
		vec3 base = albedo.rgb * mix(vec3(1.0), vTint, albedo.a) * 0.80;
		float roofSheen = 0.0;
		if (roofK > 0.5) base = roofSurface(roofK + 2.0, vTint, vWorldP, n, vDepth, vUV.y, vFoot.y, roofSheen);
		float wk = weathering * step(0.0005, vFoot.y) * (1.0 - flatGround);
		float h = vFoot.x;
		float onWall = (1.0 - smoothstep(0.35, 0.7, abs(n.y))) * wk;
		if (wk > 0.0) {
			float seed = vFoot.y;
			vec2 tng = normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0));
			float along = dot(vWorldP.xz, tng);
			float warm = (fract(seed * 7.31) - 0.5) * 2.0 * W_WARM;
			base *= (1.0 + W_TONE * (seed * 2.0 - 1.0) * wk) * (1.0 + vec3(warm, 0.0, -warm) * wk);
			float blot = wNoise(vec2(along, h) / 3.5 + seed * 17.0) * 0.65 + wNoise(vec2(along, h) / 0.9 + seed * 5.0) * 0.35;
			base *= 1.0 - W_PATCH * (blot - 0.5) * 2.0 * onWall;
			float streak = pow(wNoise(vec2(along * 1.6, seed * 31.0)), 4.0) * (0.55 + 0.45 * wNoise(vec2(along * 1.6, h / 5.0 + seed * 3.0)));
			base *= 1.0 - W_STREAK * streak * onWall * step(0.3, h);
			float edge = W_GRIME_H * (0.75 + 0.5 * wNoise(vec2(along * 1.3, seed * 9.0)));
			float grime = (1.0 - smoothstep(0.0, edge, h)) * step(-0.5, h) * onWall;
			vec3 grey = mix(base, vec3(dot(base, vec3(0.333))), W_GRIME_DESAT) * vec3(0.99, 0.96, 0.91);
			base = mix(base, grey * (1.0 - W_GRIME_DARK), grime);
		}
		float fd = step(roofK, 0.5) * step(0.0005, vFoot.y) * (1.0 - flatGround) * (1.0 - smoothstep(0.35, 0.7, abs(n.y))) * step(kindInt, 1.5);
		if (fd > 0.0) {
			float seed = vFoot.y;
			vec2 tg = normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0));
			vec2 q = vec2(dot(vWorldP.xz, tg), h);
			float kStone = step(0.5, stoneKind) * step(stoneKind, 1.5);
			float kRender = step(1.5, stoneKind);
			float nearK = 1.0 - smoothstep(F_NEAR * 0.5, F_NEAR, vDepth);
			float amt = mix(0.5, 1.0, kStone + kRender);
			float bed = fNoise(q / vec2(2.6, 0.8) + seed * 19.0) * 0.6 + fNoise(q / vec2(0.9, 0.35) + seed * 7.0) * 0.4 - 0.5;
			base *= 1.0 + 2.0 * F_MOTTLE * bed * amt;
			base *= 1.0 + vec3(1.0, 0.2, -1.0) * (2.0 * F_HUE * (fNoise(q / 4.3 + seed * 3.0) - 0.5) * amt);
			if (kindInt < 0.5 && pageCourses > 0.0) {
				float row = floor(fract(vUV.y) * pageCourses) + floor(vUV.y) * 17.0;
				float t = (fHash(vec2(row, seed * 101.0)) - 0.5) * 2.0 * F_COURSE + (fNoise(vec2(q.x / 1.1, row * 3.1)) - 0.5) * 2.0 * F_BLOCK;
				base *= 1.0 + t * kStone * nearK;
			}
			float crust = smoothstep(F_SOOT_COVER, F_SOOT_COVER + 0.2, fNoise(q / vec2(3.0, 5.0) + seed * 41.0))
				* (0.35 + 0.65 * fNoise(vec2(q.x / 0.7, q.y / 6.0) + seed * 23.0))
				* kStone * step(1.0 - F_SOOT_ODDS, fract(seed * 13.7));
			base = mix(base, mix(base, vec3(dot(base, vec3(0.333))), F_SOOT_DESAT) * (1.0 - F_SOOT), crust);
			base *= 1.0 + (fNoise(q / 0.12 + seed * 5.0) - 0.5) * 2.0 * F_GRAIN * kRender * nearK;
			float rel = (dot(above.rgb, vec3(0.3, 0.59, 0.11)) - dot(albedo.rgb, vec3(0.3, 0.59, 0.11))) * F_RELIEF;
			base *= 1.0 - clamp(rel, -F_RELIEF_MAX, F_RELIEF_MAX) * nearK * (1.0 - isGlass);
		}
		float sun = max(dot(n, -normalize(sunDir)), 0.0);
		float up = n.y * 0.5 + 0.5;
		lit = base * (mix(groundColour, skyColour, up) + sunColour * sun);
		if (roofSheen > 0.0) lit += sunColour * pow(max(dot(n, normalize(-normalize(sunDir) - view)), 0.0), ROOF_SHEEN_POW) * roofSheen;
		if (wk > 0.0) lit += base * sunColour * groundColour * W_BOUNCE * exp(-max(h, 0.0) / W_BOUNCE_H) * onWall;
		if (night > 0.01) lit += base * vec3(0.16, 0.13, 0.09) * night;
	}

	float fog = 1.0 - exp(-vDepth * fogDensity);
	vec3 outc = mix(lit, fogColour, clamp(fog, 0.0, 1.0));
	// Babylon writes display values straight to the framebuffer; Godot treats unshaded ALBEDO as linear, so undo its sRGB encode
	ALBEDO = pow(max(outc, vec3(0.0)), vec3(2.2));
}
