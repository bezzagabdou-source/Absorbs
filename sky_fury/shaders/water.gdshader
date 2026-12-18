shader_type spatial;
render_mode blend_mix, depth_draw_always, cull_disabled, diffuse_burley, specular_schlick_ggx;

uniform vec4 shallow_color : source_color = vec4(.12, .42, .48, .72);
uniform vec4 deep_color : source_color = vec4(.025, .12, .24, .88);
uniform float wave_strength = .16;
varying vec3 world_position;

void vertex() {
	vec3 world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	VERTEX.y += sin(world.x * .12 + TIME * 1.4) * wave_strength + cos(world.z * .16 + TIME * 1.1) * wave_strength;
	world_position = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	float ripple = sin(world_position.x * .8 + TIME * 2.0) * cos(world_position.z * .7 - TIME * 1.5);
	float depth_mix = clamp(.5 + ripple * .12, 0.0, 1.0);
	ALBEDO = mix(shallow_color, deep_color, depth_mix).rgb;
	ALPHA = mix(shallow_color.a, deep_color.a, depth_mix);
	ROUGHNESS = .16 + ripple * .035;
	METALLIC = .28;
	EMISSION = vec3(.015, .055, .075) * (ripple * .5 + .5);
}
