// the finished picture, stretched to the window
shader_type canvas_item;
render_mode blend_mix;
uniform sampler2D pic : filter_linear, repeat_disable;
void fragment() { COLOR = texture(pic, UV); }   // quad.gdshader for a picture the browser has DRAWN: its rows run up like the screen's (web only)
