// Port of assetkit/carkit/src/render/material.ts (Babylon "carkit") to Godot 4. Unshaded: its own lighting, DAYLIGHT
// defaults (street-fleet.ts setLook: sun TO the light, fog exp2 at density/sqrt(ln2)), final pow(2.2) like cartoon.gdshader.
// The face role (0 trim, 1 paint, 2 paint2, 3 glass, 4 head ... 16, see geometry/builder.ts) is not in the dump's mesh data;
// traffic.cpp reads it from carkit.roles.bin (rebuilt from carkit's builder) into UV2.x. Per-copy paint = COLOR
// (Babylon's `paint` attribute). Not ported: banded liveries (bus), lettering atlas (letter quads are discarded),
// per-car lamp states (lamps stay at their day values: head/brake/indicator off), paint2 (two-tone roof) is a hash of the paint.
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_opaque;

uniform vec3 sunTo = vec3(0.42, 0.72, 0.55);  // unit vector TOWARDS the sun, Godot frame (cartoon's -sunDir)
uniform vec3 sunColour = vec3(1.16, 1.05, 0.87);
uniform vec3 skyColour = vec3(0.42, 0.47, 0.58);
uniform vec3 groundColour = vec3(0.22, 0.21, 0.19);
uniform vec3 fogColour = vec3(0.72, 0.76, 0.82);
uniform float fogDensity = 0.001442;
uniform float night = 0.0;
uniform vec3 glassTint = vec3(0.13, 0.16, 0.21);
uniform float twoTone = 0.3;   // share of cars with a black roof/pillars (randomSpec's twoTone odds)
uniform vec3 roofBlack = vec3(0.09, 0.09, 0.1);
uniform float lampGlow = 0.0;  // 0 day: head / tail lamps unlit; raise for night or braking cars

varying vec3 vNormal;
varying vec3 vBase;
varying vec3 vEmit;
varying float vGlass;
varying float vAO;
varying vec3 vWorld;
varying float vLetter;

bool is(float r, float k) { return abs(r - k) < 0.5; }

void vertex() {
	vec4 wp = MODEL_MATRIX * vec4(VERTEX, 1.0);
	vWorld = wp.xyz;
	vNormal = normalize(mat3(MODEL_MATRIX) * NORMAL);
	float role = UV2.x;
	vLetter = (is(role, 14.0) || is(role, 15.0) || is(role, 16.0)) ? 1.0 : 0.0;
	vAO = mix(1.0, mix(0.62, 1.0, smoothstep(0.08, 0.8, VERTEX.y)), CUSTOM0.a);
	vec3 paint = INSTANCE_CUSTOM.rgb;   // traffic.cpp writes each car's paint as the instance custom data
	vec3 paint2 = fract(dot(paint, vec3(12.9898, 78.233, 37.719)) * 43.7) < twoTone ? roofBlack : paint;
	vec3 base = CUSTOM0.rgb;
	vec3 emit = vec3(0.0);
	vGlass = 0.0;
	if (is(role, 1.0)) base = paint;
	else if (is(role, 2.0)) base = paint2;
	else if (is(role, 3.0)) vGlass = 1.0;
	else if (is(role, 4.0)) emit = vec3(1.0, 0.96, 0.82) * lampGlow * 1.3;
	else if (is(role, 5.0)) emit = vec3(1.0, 0.04, 0.02) * lampGlow * 0.45;
	else if (is(role, 11.0)) emit = CUSTOM0.rgb * night * 0.9;
	else if (is(role, 13.0)) emit = vec3(0.15, 1.0, 0.35) * night * 1.4;
	else if (is(role, 15.0)) base = paint;
	else if (is(role, 16.0)) base = paint2;
	vBase = base;
	vEmit = emit;
}

vec3 environment(vec3 r) {
	vec3 horizon = mix(skyColour, vec3(1.0), 0.15);
	vec3 up = mix(horizon, skyColour * 0.9, smoothstep(0.0, 0.6, r.y));
	vec3 down = groundColour * 0.45;
	return mix(down, up, smoothstep(-0.02, 0.02, r.y));
}

void fragment() {
	if (vLetter > 0.5) discard;
	vec3 N = normalize(vNormal);
	vec3 V = normalize(CAMERA_POSITION_WORLD - vWorld);
	float ndv = max(dot(N, V), 0.0);
	float nl = dot(N, sunTo);
	float diffuse = max(nl, 0.0) * 0.8 + (nl * 0.5 + 0.5) * 0.2;
	vec3 hemi = mix(groundColour, skyColour, N.y * 0.5 + 0.5);
	vec3 light = sunColour * diffuse + hemi;
	vec3 R = reflect(-V, N);
	float glint = max(dot(R, sunTo), 0.0);
	float fres = pow(1.0 - ndv, 3.0);
	vec3 col;
	if (vGlass > 0.5) {
		col = glassTint * light + environment(R) * (0.05 + 0.3 * fres) + sunColour * pow(glint, 160.0);
	} else {
		col = vBase * light;
		col += environment(R) * (0.03 + 0.22 * fres);
		col += sunColour * pow(glint, 40.0) * 0.28;
	}
	col *= vAO;
	col *= 1.0 - night * 0.68;
	col += vEmit;
	float d = length(CAMERA_POSITION_WORLD - vWorld) * fogDensity;
	col = mix(fogColour, col, exp(-d * d));
	ALBEDO = pow(clamp(col, 0.0, 4.0), vec3(2.2));
}
