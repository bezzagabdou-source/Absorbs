shader_type spatial;
render_mode cull_disabled;
#include "common.gdshaderinc"
uniform sampler2D t_ads : source_color, filter_linear_mipmap_anisotropic, repeat_disable; uniform float moving = 0.0;
vec3 ad(float k, vec2 u, float e) { float i = mod(k, 6.0); return texture(t_ads, vec2((u.x * (1.0 - e) + e * 0.5 + mod(i, 2.0)) * 0.5, (u.y * (1.0 - e * 2.0) + e + floor(i / 2.0)) * 0.25)).rgb; }
varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	float t = g_time * 0.16 * moving, k = floor(t) + UV2.x, w = smoothstep(0.86, 1.0, fract(t)) * moving; vec3 img = UV.x < w ? ad(k + 1.0, UV, 0.002) : ad(k, UV, 0.002); float led = moving > 0.5 ? sin(UV.x * 420.0) * sin(UV.y * 230.0) * 0.12 + 0.95 : 1.0; ALBEDO = img * 0.25; ROUGHNESS = 0.35; EMISSION = img * led * (g_night * 0.7 + mix(0.5, 0.85, moving));
	FOG = air(wp, CAMERA_POSITION_WORLD); }
