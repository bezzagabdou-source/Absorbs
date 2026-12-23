// Everything that is a photographed or painted object: walls, props, trees, cars.
#include "common.gdshaderinc"
#ifdef MAP
uniform sampler2D t_map : source_color, filter_linear_mipmap_anisotropic, repeat_enable;
#endif
#ifdef NOR
uniform sampler2D t_nor : hint_normal, filter_linear_mipmap_anisotropic, repeat_enable;
#endif
#ifdef RM
uniform sampler2D t_rm : filter_linear_mipmap, repeat_enable;
#endif
#ifdef F_MASK
uniform sampler2D t_windows : filter_linear_mipmap, repeat_disable; uniform vec3 cell = vec3(0.0);
#endif
uniform vec3 tint = vec3(1.0); uniform float k_rough = 0.7; uniform float k_metal = 0.0; uniform float small = 0.0;
varying vec3 lp; varying vec3 ln; varying vec4 cus;
void vertex() {
	lp = VERTEX; ln = NORMAL; cus = INSTANCE_CUSTOM;
#if defined(F_LEAF) || defined(F_BARK)
	{ vec3 p = VERTEX; vec3 at = MODEL_MATRIX[3].xyz; float h = clamp(p.y / 9.0, 0.0, 1.4), a = g_time * 1.1 + (p.x + at.x) * 0.21 + (p.z + at.z) * 0.17;
	p += vec3(sin(a) * 0.16, 0.0, cos(a * 0.83) * 0.12) * h * h * g_wind;
#ifdef F_LEAF
	float b = g_time * 4.6 + p.x * 1.9 + p.y * 2.3 + p.z * 1.7 + at.x; p += vec3(sin(b), sin(b * 1.3), cos(b * 0.9)) * 0.035 * mix(1.3, 0.5, small) * g_wind * smoothstep(0.3, 1.5, p.y);
#endif
	VERTEX = p; }
#endif
	wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL);
}
void fragment() {
	vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp), alb = tint; float rough = k_rough, metal = k_metal, alpha = 1.0; vec3 glow = vec3(0.0);
#ifdef MAP
	vec4 tx = texture(t_map, UV); alb *= tx.rgb; alpha = tx.a;
#endif
#ifdef FLAT
	alb = COLOR.rgb * COLOR.rgb; rough = UV.x; metal = UV.y;
#endif
#ifdef INST
	alb *= cus.rgb;
#endif
#ifdef RM
	vec3 r = texture(t_rm, UV).rgb; rough *= r.g; metal *= r.b;
#endif
#ifdef F_LEAF
	NORMAL = normalize(mix(NORMAL, (VIEW_MATRIX * vec4(0.0, 1.0, 0.0, 0.0)).xyz, 0.45)); float wk = 0.6;
#else
	float wk = 1.0;
#endif
#ifdef NOR
	NORMAL = bump(NORMAL, VERTEX, UV, texture(t_nor, UV).rg * 2.0 - 1.0);
#endif
	float up = smoothstep(0.35, 0.95, n.y), w = g_wet * wk, damp = 1.0 - w * (up * 0.3 + 0.12); vec3 base = alb * city_light(wp, n, 1.0) * (1.0 - metal * 0.6);
#ifdef MATT
	float film = w * (up * 0.05 + 0.03) + 0.035; ALBEDO = alb * damp; vec3 sn = n;
#ifdef NOR
	sn = normalize((INV_VIEW_MATRIX * vec4(NORMAL, 0.0)).xyz);
#endif
#ifdef FLAT
	ALBEDO *= 1.0 - metal * 0.85; base += alb * damp * sky_light(n) * (1.0 - metal) + sky_light(reflect(-V, n)) * mix(vec3(film), alb, metal);
#else
	base += sky_light(sn) * (alb * damp + film);
#endif
#else
	ALBEDO = alb * damp; ROUGHNESS = clamp(mix(rough, rough * 0.42, w * (up * 0.65 + 0.35)), 0.05, 1.0); METALLIC = metal;
#endif
#ifdef F_LEAF
	glow = alb * g_sun_col * (pow(clamp(dot(-V, g_sun_dir), 0.0, 1.0), 3.0) * 0.3 + 0.05); ALPHA = alpha; ALPHA_SCISSOR_THRESHOLD = 0.42; ALPHA_ANTIALIASING_EDGE = 0.3; ALPHA_TEXTURE_COORDINATE = UV * vec2(textureSize(t_map, 0));
#endif
#ifdef F_MASK
	{ vec2 q = fract(UV); float mk = texture(t_windows, vec2((q.x + cell.x) * 0.25, (q.y + cell.y) * 0.5)).r; vec2 c = vec2(floor((wp.x + wp.z) / 3.4), floor(wp.y / 3.6)); float h = hash21(c), h2 = hash21(c + 9.1); float on = step(mix(1.0 - (g_windows * 0.4 + 0.05), 0.25, cell.z), h); glow = mix(vec3(1.0, 0.55, 0.23), vec3(1.0, 0.8, 0.52), h2) * mk * on * g_windows * (dot(alb, vec3(0.3, 0.55, 0.15)) * 2.4 + 0.22) * (cell.z * 0.35 + 1.35); }
#endif
#ifdef F_LOBBY
	glow = alb * g_windows * 2.2;
#endif
#ifdef F_ROOMS
	glow = alb * rooms(wp, n, vec2(4.2, 4.0), g_windows * 0.5) * 3.0 * g_windows;
#endif
#ifdef F_LANTERN
	glow = vec3(1.0, 0.62, 0.3) * g_lamp * 2.4;
#endif
#ifdef BLEND
	ALPHA = alpha;
#ifdef F_GRAFFITI
	ALPHA = alpha * 0.92;
#endif
#endif
	// dusk light that falls through the glass onto the dashboard and seats, seen from the driver's eye
	if (g_under > 0.01) glow += (alb * 1.4 + vec3(0.05, 0.032, 0.04)) * (n.y * 0.4 + 0.65) * (g_amb * 0.5 + g_lamp * 0.15 + 0.25) * g_under * smoothstep(1.7, 0.7, length(wp - CAMERA_POSITION_WORLD));
	EMISSION = base + glow; FOG = air(wp, CAMERA_POSITION_WORLD);
}
