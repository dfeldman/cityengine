// one step down the glow pyramid: a 5x5 tent of nine bilinear taps; the first step keeps what is brighter than the threshold (Godot's glow by result)
shader_type canvas_item;
uniform sampler2D src : filter_linear, repeat_disable;
uniform vec2 texel;
uniform float first;
uniform float threshold;
uniform float ramp;
uniform float bloom;
uniform float strength;
vec3 tap(vec2 p) { vec3 c = min(texture(src, p).rgb, vec3(12.0)); if (first > 0.5) { float l = max(c.r, max(c.g, c.b)); c *= max(smoothstep(threshold, threshold + ramp, l), bloom); } return c; }
void fragment() {
  vec2 d = texel * 1.5; vec3 c = tap(SCREEN_UV) * 0.25;
  c += (tap(SCREEN_UV + vec2(d.x, 0.0)) + tap(SCREEN_UV - vec2(d.x, 0.0)) + tap(SCREEN_UV + vec2(0.0, d.y)) + tap(SCREEN_UV - vec2(0.0, d.y))) * 0.125;
  c += (tap(SCREEN_UV + d) + tap(SCREEN_UV - d) + tap(SCREEN_UV + vec2(d.x, -d.y)) + tap(SCREEN_UV + vec2(-d.x, d.y))) * 0.0625;
  COLOR = vec4(c * strength, 1.0);
}
