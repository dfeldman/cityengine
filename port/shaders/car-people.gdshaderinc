// car-people.gdshaderinc — who sits in the cars. A car's panes are painted: car-real.gdshaderinc and carkit's shader (godot/src/cars_port.cpp) follow the eye's ray into the cabin themselves, and here it meets
// a driver with hands on a wheel, somebody beside them, somebody behind. Rounded solids, no mesh: cheap enough for every car in the street. Local metres, +z ahead, the driver at -x.
const float CP_SEAT_X = 0.37;
const float CP_BEHIND = 0.86;      // from one row's heads to the next's
const float CP_LIGHT = 0.80;       // of the light on the pane, what falls on them
float cp_hash(float a) { return fract(sin(a * 12.9898 + 4.1) * 43758.5453); }
// an ellipsoid: how far along the ray, its side in n; < 0: missed
float cp_ball(vec3 o, vec3 d, vec3 c, vec3 r, out vec3 n) { vec3 a = (o - c) / r, b = d / r; float A = dot(b, b), B = dot(a, b), C = dot(a, a) - 1.0, D = B * B - A * C; n = vec3(0.0, 1.0, 0.0); if (D < 0.0) return -1.0; float t = (-B - sqrt(D)) / A; n = normalize((a + b * t) / r); return t; }
float cp_rod(vec3 o, vec3 d, vec3 a, vec3 b, float r, out vec3 n) {
  vec3 ba = b - a, oa = o - a; float bb = dot(ba, ba), bd = dot(ba, d), bo = dot(ba, oa), A = bb - bd * bd, B = bb * dot(d, oa) - bo * bd, C = bb * dot(oa, oa) - bo * bo - r * r * bb, D = B * B - A * C; n = vec3(0.0, 1.0, 0.0); if (D < 0.0) return -1.0;
  float t = (-B - sqrt(D)) / A, y = clamp((bo + t * bd) / bb, 0.0, 1.0); vec3 c = a + ba * y; vec3 oc = o - c; float e = dot(d, oc), f = e * e - dot(oc, oc) + r * r; if (f < 0.0) return -1.0; t = -e - sqrt(f); n = (o + d * t - c) / r; return t;
}
// head: the driver's (its middle); people: 1 a driver, + 2 one beside, + 4 one behind; seed: who they are; amb: the light on the pane; tMax: where the ray leaves the cabin. Lays them over `inside`
void cp_people(vec3 o, vec3 d, vec3 head, float people, float seed, vec3 amb, float tMax, inout vec3 inside) {
  people = floor(people + 0.5); seed = floor(seed * 100.0 + 0.5) / 100.0;   // (they come through varyings, a hair off from pixel to pixel: the hashes below would sparkle)
  float best = tMax; vec3 n, col = vec3(-1.0), N = vec3(0.0, 1.0, 0.0);
  for (int k = 0; k < 3; k++) {
    if (mod(floor(people / (k == 0 ? 1.0 : k == 1 ? 2.0 : 4.0)), 2.0) < 0.5) continue; float s = seed * 97.0 + float(k) * 13.7, r0 = cp_hash(s), r1 = cp_hash(s + 1.0), r2 = cp_hash(s + 2.0), r3 = cp_hash(s + 3.0);
    vec3 h = head + vec3(k == 0 ? 0.0 : k == 1 ? -2.0 * head.x : (r3 < 0.5 ? 0.0 : -2.0 * head.x), (r0 - 0.5) * 0.09, (k == 2 ? -CP_BEHIND : 0.0) + (r1 - 0.5) * 0.07);
    if (dot(cross(h - vec3(0.0, 0.25, -0.1) - o, d), cross(h - vec3(0.0, 0.25, -0.1) - o, d)) > 0.36) continue;
    float yaw = (k == 0 ? 0.35 : 0.8) * (cp_hash(s + 5.0 + floor(TIME * 0.17 + r2 * 9.0)) - 0.5) * smoothstep(0.0, 0.08, fract(TIME * 0.17 + r2 * 9.0)); float cy = cos(yaw), sy = sin(yaw);   // now and then they look aside
    vec3 skin = mix(vec3(0.62, 0.40, 0.29), vec3(0.12, 0.062, 0.036), r2 * r2), hair = r3 < 0.75 ? mix(vec3(0.012, 0.009, 0.007), vec3(0.10, 0.055, 0.025), cp_hash(s + 6.0)) : r3 < 0.9 ? vec3(0.32, 0.31, 0.29) : vec3(0.36, 0.22, 0.09);
    float w = cp_hash(s + 7.0); vec3 top = w < 0.3 ? vec3(0.035, 0.045, 0.075) : w < 0.5 ? vec3(0.50, 0.49, 0.46) : w < 0.65 ? vec3(0.03) : w < 0.75 ? vec3(0.30, 0.05, 0.045) : w < 0.87 ? vec3(0.10, 0.17, 0.24) : vec3(0.21, 0.19, 0.11); bool longHair = cp_hash(s + 8.0) < 0.42;
    float t = cp_ball(o, d, h, vec3(0.077, 0.115, 0.098), n);
    if (t > 0.0 && t < best) {
      vec3 q = o + d * t - h; q = vec3(q.x * cy - q.z * sy, q.y, q.z * cy + q.x * sy); best = t; N = n; col = skin; float up = q.y + 0.35 * abs(q.x);
      if (up > 0.072 || (q.z < 0.012 && q.y > (longHair ? -0.12 : -0.045)) || (q.z < 0.045 && q.y > 0.03)) col = hair;
      else if (q.z > 0.0) { float ex = abs(q.x) - 0.031; col *= 1.0 - 0.45 * smoothstep(0.021, 0.006, length(vec2(ex, (q.y - 0.018) * 1.5))); if (length(vec2(ex, (q.y - 0.016) * 1.9)) < 0.0095) col = vec3(0.03, 0.022, 0.018); col = mix(col, hair, 0.7 * step(abs(q.y - 0.040), 0.004) * step(abs(ex), 0.016)); col = mix(col, vec3(0.30, 0.10, 0.085), 0.75 * step(abs(q.y + 0.050), 0.0055) * step(abs(q.x), 0.022)); if (abs(q.x) < 0.012 && q.y < 0.01 && q.y > -0.030) col *= 1.12; if (abs(q.x) < 0.016 && abs(q.y + 0.033) < 0.004) col *= 0.7; }
    }
    if (longHair) { t = cp_ball(o, d, h + vec3(0.0, -0.05, -0.035), vec3(0.092, 0.155, 0.082), n); if (t > 0.0 && t < best) { best = t; N = n; col = hair; } }
    t = cp_rod(o, d, h - vec3(0.0, 0.08, 0.01), h - vec3(0.0, 0.18, 0.03), 0.052, n); if (t > 0.0 && t < best) { best = t; N = n; col = skin * 0.8; }
    t = cp_ball(o, d, h - vec3(0.0, 0.43, 0.05), vec3(0.205, 0.285, 0.125), n); if (t > 0.0 && t < best) { best = t; N = n; col = top; vec3 q = o + d * t - h; if (q.z > 0.0 && q.y > -0.24 + abs(q.x) * 1.8) col = skin * 0.85; }
    for (int a = 0; a < 2; a++) { float sg = a == 0 ? -1.0 : 1.0; vec3 sh = h + vec3(sg * 0.18, -0.235, -0.03), el = h + vec3(sg * 0.235, -0.45, 0.13), ha = k == 0 ? h + vec3(sg * 0.15, -0.34, 0.40) : h + vec3(sg * 0.08, -0.62, 0.24);
      t = cp_rod(o, d, sh, el, 0.055, n); if (t > 0.0 && t < best) { best = t; N = n; col = top * 0.95; } t = cp_rod(o, d, el, ha, 0.043, n); if (t > 0.0 && t < best) { best = t; N = n; col = cp_hash(s + 9.0) < 0.5 ? top * 0.95 : skin; } if (k == 0) { t = cp_ball(o, d, ha + vec3(0.0, 0.015, 0.02), vec3(0.036, 0.05, 0.045), n); if (t > 0.0 && t < best) { best = t; N = n; col = skin; } } }
  }
  if (mod(people, 2.0) > 0.5) {   // the wheel
    vec3 c = head + vec3(0.0, -0.36, 0.43), a = normalize(vec3(0.0, 0.42, -0.90)); float t = dot(c - o, a) / dot(d, a); vec3 q = o + d * t - c; float r = length(q); if (t > 0.0 && t < best && (abs(r - 0.18) < 0.015 || r < 0.055 || (r < 0.18 && abs(q.y) < 0.016))) { best = t; N = vec3(0.0, 0.6, -0.8); col = vec3(0.018); }
  }
  if (col.x >= 0.0) inside = col * amb * CP_LIGHT * (0.45 + 0.55 * clamp(N.y * 0.5 + 0.5 + 0.35 * N.z, 0.0, 1.2));
}
