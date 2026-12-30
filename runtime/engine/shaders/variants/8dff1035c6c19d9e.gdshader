shader_type canvas_item;
render_mode unshaded;
uniform sampler2D screenTex : hint_screen_texture, filter_linear;
uniform float aspect = 1.6;
uniform float clock = 0.0;
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
vec3 pic(vec2 s) { return textureLod(screenTex, vec2(s.x, 1.0 - s.y), 0.0).rgb; }
void fragment() {
  vec2 uv = vec2(SCREEN_UV.x, 1.0 - SCREEN_UV.y);
  vec2 p = uv - vec2(0.5, 0.48);
  vec2 e = vec2(p.x / 0.46, p.y / clamp(0.46 * aspect / 2.4, 0.2, 0.42));
  float r = length(e);
  vec3 c;
  if (r > 1.0) {
    float rim = smoothstep(1.0, 1.015, r) * (1.0 - smoothstep(1.035, 1.06, r));
    float room = 0.012 + 0.02 * (1.0 - smoothstep(1.0, 1.9, r));
    c = vec3(room + 0.05 * rim);
  } else {
    vec2 s = 0.5 + e * 0.5 * (1.0 - 0.07 * r * r);
    s.y += 0.055 * e.x * e.x;
    vec2 d = vec2(0.0016, 0.0016 * aspect);
    c = pic(s) * 0.4 + (pic(s + vec2(d.x, 0.0)) + pic(s - vec2(d.x, 0.0)) + pic(s + vec2(0.0, d.y)) + pic(s - vec2(0.0, d.y))) * 0.15;
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(l), c, 0.75);
    c = clamp((c - 0.5) * 1.12 + 0.47, 0.0, 1.0) * vec3(0.94, 0.97, 1.02);
    c *= mix(0.9, 0.32, smoothstep(0.3, 1.0, r));
    c += (hash(uv * 731.0 + floor(clock * 24.0)) - 0.5) * 0.025;
  }
  COLOR = vec4(c, 1.0);
}
