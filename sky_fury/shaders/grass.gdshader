shader_type spatial;
render_mode cull_disabled, diffuse_burley, specular_schlick_ggx;

uniform vec4 blade_color : source_color = vec4(.12, .38, .16, 1.0);
uniform vec3 shock_center = vec3(0.0);
uniform float shock_strength = 0.0;

void vertex() {
	vec3 world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float height_weight = clamp(UV.y, 0.0, 1.0);
	float sway = sin(TIME * 2.4 + world.x * .31 + world.z * .23) * .10 * height_weight;
	VERTEX.x += sway;
	VERTEX.z += cos(TIME * 1.8 + world.x * .17) * .05 * height_weight;
	float distance_to_shock = distance(world.xz, shock_center.xz);
	float ripple = exp(-distance_to_shock * distance_to_shock * .018) * shock_strength;
	VERTEX.y -= ripple * .65 * height_weight;
	VERTEX.x += sin(distance_to_shock * 3.0 - TIME * 8.0) * ripple * .18;
}

void fragment() {
	ALBEDO = blade_color.rgb * (.78 + UV.y * .22);
	ROUGHNESS = .88;
	METALLIC = 0.0;
}
