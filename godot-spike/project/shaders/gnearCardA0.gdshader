// Port of grass-near.ts CARD_VS/CARD_FS (gnearCardA0 / gnearCardB0 share this file; B's .tres sets the layer uniforms).
// Per-instance (world0.xyz = cell index i, j, card k): MODEL_MATRIX[0].x, [1].x, -[2].x (xf() mirrors z).
// Per-vertex: position.z (the plane index 0..2) = -VERTEX.z (the loader mirrors z); UV as dumped.
shader_type spatial;
render_mode unshaded, cull_disabled, skip_vertex_transform;
#include "gnear-common.gdshaderinc"
uniform vec4 uLayer = vec4(20.0, 0.5, 0.0, 0.0);   // R, cell size, isB
uniform vec4 uK0 = vec4(0.0, 0.0, 1.0, 0.31);      // kept fraction by type
uniform vec4 uK1 = vec4(1.0, 1.0, 14.0, 10.0);     // fade start by type
uniform vec4 uK2 = vec4(1.0, 1.0, 20.0, 15.0);     // fade end by type
uniform vec2 uInOut = vec2(10.0, 14.0);            // layer B fade-in span
uniform sampler2D bladeTex : filter_linear_mipmap, repeat_disable;
varying vec3 vBase;
varying vec2 vUv;
varying vec3 vW;
varying vec3 vCam;

void vertex() {
  vec3 cam = vec3(CAMERA_POSITION_WORLD.x, CAMERA_POSITION_WORLD.y, -CAMERA_POSITION_WORLD.z);
  vec3 w0 = vec3(MODEL_MATRIX[0].x, MODEL_MATRIX[1].x, -MODEL_MATRIX[2].x);
  float planeK = -VERTEX.z;
  float N = floor(2.0 * uLayer.x / uLayer.y + 0.5);
  vec2 base = floor(cam.xz / uLayer.y) - N * 0.5;
  vec2 cell = base + mod(w0.xy - base, N);
  vec3 s3 = vec3(cell, w0.z);
  vec2 rj = hash22(cell * 1.37 + w0.z * vec2(7.7, 3.1));
  vec4 r = vec4(hash13(s3 + 11.0), hash13(s3 + 23.0), hash13(s3 + 37.0), hash13(s3 + 51.0));
  vec2 pos = (cell + rj) * uLayer.y;
  float d = length(pos - cam.xz);
  float t0 = maskType(pos);
  float keep = 0.0;
  if (t0 > 2.5) {
    float a = smoothstep(pick(uK1, t0), pick(uK2, t0), d);
    keep = pick(uK0, t0) * (1.0 - a);
    keep *= uLayer.z > 0.5 ? smoothstep(uInOut.x, uInOut.y, d) : 1.0;
  }
  float h = pick(uCH, t0) * mix(HMIN, 1.0, pow(r.w, 1.5));
  vec4 fld = grassField(pos, t0);
  h *= fld.a * 1.1;
  vBase = vec3(0.0); vUv = vec2(0.0); vW = vec3(0.0); vCam = cam;
  if (r.x > keep || h < 0.01) {
    VERTEX = (VIEW_MATRIX * vec4(0.0, -10000.0, 0.0, 1.0)).xyz; POSITION = vec4(0.0, 0.0, 2.0, 1.0);
  } else {
    float t = VERTEX.y;
    float a2 = r.y * 3.14159 + planeK * 1.0472;
    vec2 dir = vec2(cos(a2), sin(a2));
    float sz = pick(uCW, t0);
    vec2 wnd = windAt(pos, TIME) * pick(uCWind, t0) * h;
    vec2 off = wnd * t * t + vec2(cos(r.z * 6.28), sin(r.z * 6.28)) * 0.55 * h * 0.3 * t * t;
    vec3 wp = vec3(pos.x + dir.x * VERTEX.x * sz + off.x, groundY(pos, cam) + h * t, pos.y + dir.y * VERTEX.x * sz + off.y);
    vec3 col = fld.rgb * (0.85 + 0.3 * r.x / max(keep, 0.001));
    col = mix(col, vec3(0.78, 0.68, 0.38), 0.6 * step(r.z, pick(uStraw, t0)));
    vBase = col; vUv = UV; vW = wp;
    VERTEX = (VIEW_MATRIX * vec4(wp.x, wp.y, -wp.z, 1.0)).xyz;
  }
}

void fragment() {
  vec4 tx = texture(bladeTex, vec2(vUv.x, 1.0 - vUv.y));   // Babylon texture is invertY
  if (tx.a < 0.45) discard;
  float ao = mix(0.5, 1.25, vUv.y) * (0.75 + 0.5 * tx.r);
  vec3 c = vBase * ao * lightUp(vec3(0.0, 1.0, 0.0)) * expo;
  ALBEDO = pow(applyFog(c, length(vCam - vW)), vec3(2.2));
}
