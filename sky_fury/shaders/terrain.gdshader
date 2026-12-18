shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, diffuse_burley, specular_schlick_ggx;

uniform sampler2D grass_albedo : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2D rock_albedo : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2D sand_albedo : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2D grass_normal : filter_linear_mipmap, repeat_enable;
uniform sampler2D rock_normal : filter_linear_mipmap, repeat_enable;
uniform sampler2D grass_roughness : filter_linear_mipmap, repeat_enable;
uniform sampler2D rock_roughness : filter_linear_mipmap, repeat_enable;
uniform float texture_scale = 0.055;

varying vec3 world_position;
varying vec3 world_normal;

void vertex() {
	world_position = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
}

void fragment() {
	vec2 uv = world_position.xz * texture_scale;
	vec3 grass = texture(grass_albedo, uv).rgb;
	vec3 rock = texture(rock_albedo, uv * 1.37).rgb;
	vec3 sand = texture(sand_albedo, uv * .73).rgb;
	float slope = 1.0 - abs(normalize(world_normal).y);
	float rock_mix = smoothstep(.22, .72, slope);
	float sand_mix = (1.0 - smoothstep(-12.0, 2.0, world_position.y)) * .75;
	vec3 color = mix(grass, rock, rock_mix);
	color = mix(color, sand, sand_mix);
	float rough = mix(texture(grass_roughness, uv).r, texture(rock_roughness, uv * 1.37).r, rock_mix);
	vec3 normal_map = mix(texture(grass_normal, uv).rgb, texture(rock_normal, uv * 1.37).rgb, rock_mix) * 2.0 - 1.0;
	ALBEDO = color;
	ROUGHNESS = clamp(rough, .35, 1.0);
	METALLIC = 0.0;
	NORMAL_MAP = normalize(normal_map);
}
