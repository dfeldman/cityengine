// a picture over the frame (the HUD's pills), placed by the viewport
shader_type canvas_item;
render_mode blend_mix;
uniform sampler2D pic : filter_linear, repeat_disable;
void fragment() {
  vec2 at = UV;
#ifdef SOKOL_GLSL
  at.y = 1.0 - at.y;   // (GL's rows run up; a rendered picture is stored that way too, an uploaded one is not)
#endif
  COLOR = texture(pic, at);
}
