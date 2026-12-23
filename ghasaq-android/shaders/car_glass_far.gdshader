shader_type spatial;
render_mode cull_disabled;
#include "common.gdshaderinc"

varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	ALBEDO = vec3(0.016, 0.02, 0.024); ROUGHNESS = 0.05; METALLIC = 0.4; EMISSION = city_light(wp, n, 0.02);
	FOG = air(wp, CAMERA_POSITION_WORLD); }
