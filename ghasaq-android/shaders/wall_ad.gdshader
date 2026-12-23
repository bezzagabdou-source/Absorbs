shader_type spatial;
render_mode cull_disabled, depth_draw_never;
#include "common.gdshaderinc"
uniform sampler2D t_ads : source_color, filter_linear_mipmap_anisotropic, repeat_disable; uniform float moving = 0.0;
vec3 ad(float k, vec2 u, float e) { float i = mod(k, 6.0); return texture(t_ads, vec2((u.x * (1.0 - e) + e * 0.5 + mod(i, 2.0)) * 0.5, (u.y * (1.0 - e * 2.0) + e + floor(i / 2.0)) * 0.25)).rgb; }
varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	float wear = smoothstep(0.3, 0.52, texture(t_noise, vec2(wp.x + wp.z, wp.y) * 0.13).b), mortar = smoothstep(0.02, 0.1, abs(fract(wp.y * 3.7) - 0.5)) * 0.14 + 0.86; vec3 a = ad(UV2.x, UV, 0.004) * mortar * 0.72; ALBEDO = a; ROUGHNESS = 0.85; EMISSION = a * city_light(wp, n, 1.1) + a * (g_night * 0.12 + 0.03); ALPHA = wear * 0.55 + 0.4;
	FOG = air(wp, CAMERA_POSITION_WORLD); }
