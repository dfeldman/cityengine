#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
varying flat vec4 what;
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }
void vertex() { what = INSTANCE_CUSTOM; }
float bar(vec2 p, vec2 a, vec2 b, float r) { vec2 d = b - a, q = p - a; return length(q - d * clamp(dot(q, d) / max(dot(d, d), 1e-6), 0.0, 1.0)) - r; }
float man(vec2 p, bool walks) {   // the TS's canvas figure, in its 64 units
  float d = length(p - vec2(32.0, 11.0)) - 6.0;
  if (walks) {
    d = min(d, bar(p, vec2(31.0, 21.0), vec2(29.0, 38.0), 3.5)); d = min(d, bar(p, vec2(20.0, 32.0), vec2(26.0, 22.0), 3.5)); d = min(d, bar(p, vec2(26.0, 22.0), vec2(37.0, 24.0), 3.5));
    d = min(d, bar(p, vec2(37.0, 24.0), vec2(43.0, 33.0), 3.5)); d = min(d, bar(p, vec2(18.0, 58.0), vec2(23.0, 46.0), 3.5)); d = min(d, bar(p, vec2(23.0, 46.0), vec2(29.0, 38.0), 3.5));
    d = min(d, bar(p, vec2(29.0, 38.0), vec2(36.0, 47.0), 3.5)); d = min(d, bar(p, vec2(36.0, 47.0), vec2(44.0, 57.0), 3.5));
  } else {
    d = min(d, bar(p, vec2(32.0, 21.0), vec2(32.0, 38.0), 3.5)); d = min(d, bar(p, vec2(24.5, 24.0), vec2(24.0, 37.0), 3.5)); d = min(d, bar(p, vec2(24.5, 24.0), vec2(39.5, 24.0), 3.5));
    d = min(d, bar(p, vec2(39.5, 24.0), vec2(40.0, 37.0), 3.5)); d = min(d, bar(p, vec2(28.0, 39.0), vec2(27.0, 59.0), 3.5)); d = min(d, bar(p, vec2(36.0, 39.0), vec2(37.0, 59.0), 3.5));
  }
  return d;
}
float hand(vec2 p) {
  float d = bar(p, vec2(25.0, 40.0), vec2(39.0, 40.0), 8.0); d = min(d, bar(p, vec2(21.7, 19.0), vec2(21.7, 34.0), 2.7)); d = min(d, bar(p, vec2(28.5, 15.0), vec2(28.5, 34.0), 2.7));
  d = min(d, bar(p, vec2(35.3, 15.0), vec2(35.3, 34.0), 2.7)); d = min(d, bar(p, vec2(42.1, 19.0), vec2(42.1, 34.0), 2.7)); return min(d, bar(p, vec2(44.0, 44.0), vec2(52.0, 30.0), 2.75));
}
float digit(vec2 p, int n) {   // seven bars, as such a display has
  int s = n == 0 ? 119 : n == 1 ? 36 : n == 2 ? 93 : n == 3 ? 109 : n == 4 ? 46 : n == 5 ? 107 : n == 6 ? 123 : n == 7 ? 37 : n == 8 ? 127 : 111; float d = 99.0; const float W = 7.0, H = 13.0, R = 2.3;
  if ((s & 1) != 0) d = min(d, bar(p, vec2(-W, -H), vec2(W, -H), R)); if ((s & 2) != 0) d = min(d, bar(p, vec2(-W, -H), vec2(-W, 0.0), R)); if ((s & 4) != 0) d = min(d, bar(p, vec2(W, -H), vec2(W, 0.0), R));
  if ((s & 8) != 0) d = min(d, bar(p, vec2(-W, 0.0), vec2(W, 0.0), R)); if ((s & 16) != 0) d = min(d, bar(p, vec2(-W, 0.0), vec2(-W, H), R)); if ((s & 32) != 0) d = min(d, bar(p, vec2(W, 0.0), vec2(W, H), R));
  if ((s & 64) != 0) d = min(d, bar(p, vec2(-W, H), vec2(W, H), R)); return d;
}
void fragment() {
  vec2 p = UV * 64.0; int k = int(what.a + 0.5); float d;
  if (k == 0 || k == 3 || k == 4) { if (length(p - 32.0) > 31.0) discard; }
  if (k == 0) d = -1.0; else if (k == 1) d = hand(p); else if (k == 2 || k == 4) d = man(p, true); else if (k == 3) d = man(p, false);
  else { int n = k - 10; d = n > 9 ? min(digit(p - vec2(18.0, 32.0), n / 10), digit(p - vec2(44.0, 32.0), n % 10)) : digit(p - 32.0, n); }
  float e = max(fwidth(d), 0.001); vec2 q = UV * 2.0 - 1.0; float px = fwidth(q.x);
  if (k == 0) {   // the lens' small prisms, bright in the middle; past where they are a pixel each they fade into their mean. Above 1: the picture's glow comes from it
    vec2 g = fract(vec2(q.x + q.y, q.x - q.y) * 5.5) - 0.5; float prism = mix(0.8, 1.12 - 2.0 * dot(g, g), clamp(1.4 - px * 11.0, 0.0, 1.0)); float r2 = dot(q, q);
    ALBEDO = (lin(what.rgb) * (1.25 - 0.75 * r2) + vec3(0.22) * exp(-r2 * 6.0)) * prism * 2.6;
  } else {        // rows of LEDs
    vec2 g = fract(p / 3.2) - 0.5; float led = mix(0.75, clamp(1.35 - 3.6 * dot(g, g), 0.0, 1.0), clamp(1.5 - px * 32.0 / 2.0, 0.0, 1.0)); float on = clamp(0.5 - d / e, 0.0, 1.0);
    ALBEDO = mix(vec3(0.0025), lin(what.rgb) * led * 1.9, on);
  }
}
