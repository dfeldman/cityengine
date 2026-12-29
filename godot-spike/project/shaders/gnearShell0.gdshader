// Port of grass-near.ts SHELL_VS/SHELL_FS (gnearShell0): L stacked 1 m grid patches, hash-cut, round the camera.
// Per-instance: world0.x (shell level l = (k+1)/L) = MODEL_MATRIX[0].x (xf() puts matrix elem 0 in column 0 row 0).
shader_type spatial;
render_mode unshaded, cull_disabled, skip_vertex_transform;
#include "gnear-common.gdshaderinc"
uniform float shellRadius = 9.0;
uniform vec4 uShH = vec4(0.04, 0.065, 0.07, 0.14);
uniform vec4 uShCell = vec4(180.0, 140.0, 90.0, 50.0);
varying vec3 vW;
varying float vL;
varying float vHt;
varying float vFade;
varying vec3 vCam;

void vertex() {
  vec3 cam = vec3(CAMERA_POSITION_WORLD.x, CAMERA_POSITION_WORLD.y, -CAMERA_POSITION_WORLD.z);
  vec2 p = floor(cam.xz) + vec2(VERTEX.x, -VERTEX.z);
  float t = maskType(p + 0.5);
  float ht = pick(uShH, max(t, 1.0)) * step(0.5, t);
  float l = MODEL_MATRIX[0].x;
  float d = length(p - cam.xz);
  vFade = 1.0 - smoothstep(shellRadius * 0.55, shellRadius * 0.95, d);
  vW = vec3(p.x, groundY(p, cam) + l * ht, p.y); vL = l; vHt = ht; vCam = cam;
  VERTEX = (VIEW_MATRIX * vec4(vW.x, vW.y, -vW.z, 1.0)).xyz;
}

void fragment() {
  float type = maskType(vW.xz);
  if (type < 0.5 || vHt < 0.003) discard;
  vec2 uv = vW.xz * pick(uShCell, type);
  vec2 fw = fwidth(uv);
  float px = max(fw.x, fw.y);
  float detail = 1.0 - smoothstep(0.3, 0.8, px);
  vec2 id = floor(uv);
  if (hash12(id + 13.7) > detail * vFade) discard;
  vec4 fld = grassField(vW.xz, type);
  float hb = mix(HMIN, 1.0, pow(hash12(id + 7.1), 1.2)) * fld.a;
  float l = vL;
  if (l > hb) discard;
  vec2 f = fract(uv) - 0.5 - (hash22(id) - 0.5) * 0.45;
  if (length(f) > 0.62 * (1.0 - 0.8 * l / hb)) discard;
  vec3 col = fld.rgb * (0.8 + 0.4 * hash12(id + 1.7));
  col = mix(col, vec3(0.78, 0.68, 0.38), 0.75 * step(hash12(id + 5.5), pick(uStraw, type)));
  vec3 c = col * mix(0.72, 1.12, l) * lightUp(vec3(0.0, 1.0, 0.0)) * expo;
  ALBEDO = pow(applyFog(c, length(vCam - vW)), vec3(2.2));
}
