// a picture over the frame (the HUD's pills), placed by the viewport
shader_type canvas_item;
render_mode blend_mix;
uniform sampler2D pic : filter_linear, repeat_disable;
void fragment() { COLOR = texture(pic, vec2(UV.x, b_clip.z > 0.5 ? 1.0 - UV.y : UV.y)); }   // (GL's rows run up; a rendered picture is stored that way too, an uploaded one is not)
