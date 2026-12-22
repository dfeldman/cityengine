// a picture over the frame (the HUD's pills), placed by the viewport
shader_type canvas_item;
render_mode blend_mix;
uniform sampler2D pic : filter_linear, repeat_disable;
void fragment() { COLOR = texture(pic, UV); }
