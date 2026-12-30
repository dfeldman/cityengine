shader_type spatial;
render_mode diffuse_lambert, specular_disabled, cull_back;
void fragment() { ALBEDO = vec3(0.30, 0.34, 0.27); ROUGHNESS = 1.0; }
