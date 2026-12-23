shader_type spatial;
render_mode ambient_light_disabled, specular_disabled, diffuse_lambert;
#include "common.gdshaderinc"

varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	vec2 p = wp.xz; vec2 a = texture(t_noise, p * 0.021 + g_time * vec2(0.006, 0.003)).rb, b = texture(t_noise, p * 0.067 - g_time * vec2(0.004, 0.009)).rb, c = texture(t_noise, p * 0.23 + g_time * vec2(-0.012, 0.016)).rb; vec2 q = ((a + b + c * 0.7) / 2.7 - 0.5) * 1.15; vec3 nn = normalize(vec3(q.x, 1.0, q.y)), r = reflect(-V, nn); float F = pow(1.0 - clamp(dot(nn, V), 0.0, 1.0), 4.0) * 0.9 + 0.06, s = pow(clamp(dot(nn, normalize(V + g_sun_dir)), 0.0, 1.0), 260.0) * 3.2; ALBEDO = vec3(0.0006, 0.0024, 0.0037); EMISSION = vec3(0.012, 0.03, 0.04) * g_amb * 2.2 + sky_color(normalize(vec3(r.x, abs(r.y) + 0.02, r.z)), 2.0) * F + g_sun_col * s;
	FOG = air(wp, CAMERA_POSITION_WORLD); }
