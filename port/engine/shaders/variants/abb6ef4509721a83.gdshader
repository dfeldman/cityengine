shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
void fragment() { ALBEDO = COLOR.rgb; ALPHA = 0.32; }
