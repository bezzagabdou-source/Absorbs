shader_type spatial;
render_mode cull_disabled;
#include "common.gdshaderinc"

varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	ALBEDO = vec3(0.028, 0.036, 0.045); ROUGHNESS = 0.07; METALLIC = 0.55; EMISSION = rooms(wp, n, vec2(3.1, 3.2), g_windows * 0.34 + 0.04) * g_windows * 1.5 + city_light(wp, n, 0.03);
	FOG = air(wp, CAMERA_POSITION_WORLD); }
