// Streets, pavements, kerbs, squares and lawns. World-space photos, puddles in the hollows, rain rings and a mirrored city.
#include "common.gdshaderinc"
uniform sampler2D t_map : source_color, filter_linear_mipmap_anisotropic, repeat_enable; uniform sampler2D t_nor : hint_normal, filter_linear_mipmap_anisotropic, repeat_enable; uniform sampler2D t_refl : filter_linear, repeat_disable; global uniform mat4 g_refl_vp;
void vertex() { wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = NORMAL;
#ifdef PAINT
	POSITION = PROJECTION_MATRIX * MODELVIEW_MATRIX * vec4(VERTEX, 1.0); POSITION.z += 0.00002 * POSITION.w;
#endif
}
#ifdef ROAD
const float SC = 0.2;
#endif
#ifdef PAVEMENT
const float SC = 0.29;
#endif
#ifdef GRASS
const float SC = 0.36;
#endif
#ifdef PLAZA
const float SC = 0.2;
#endif
#ifdef KERB
const float SC = 0.32;
#endif
vec2 ripples(vec2 p) { vec2 o = vec2(0.0); for (int i = 0; i < 2; i++) { vec2 q = p * (i == 1 ? 2.3 : 1.55) + float(i) * 7.3, c = floor(q), f = fract(q) - 0.5; float h = hash21(c), h2 = hash21(c + 17.3), t = fract(g_time * 1.15 + h); vec2 v = f - (vec2(h, h2) - 0.5) * 0.5; float d = length(v), ring = smoothstep(0.07, 0.0, abs(d - t * 0.42)) * (1.0 - t) * smoothstep(0.5, 0.42, d); o += v / max(d, 0.02) * ring * sin((d - t * 0.42) * 70.0); } return o; }
/** the mirrored city: sharp in puddles, drawn out towards the viewer on damp asphalt */
vec3 mirror(vec3 cam, vec3 V, vec2 nx, float rough, vec2 frag) { float d = length(cam - wp); vec4 rc = g_refl_vp * vec4(wp, 1.0); vec2 rn = rc.xy / max(rc.w, 0.01); vec2 s = vec2(rn.x * 0.5 + 0.5, 0.5 - rn.y * 0.5) + nx * vec2(0.09, 0.2) * clamp(9.0 / d, 0.12, 1.3); vec3 sk = sky_color(max(normalize(reflect(-V, normalize(vec3(nx.x * 0.3, 1.0, nx.y * 0.3)))), vec3(-1.0, 0.03, -1.0)), rough * 5.0); float j = fract(52.9829189 * fract(dot(floor(frag), vec2(0.06711056, 0.00583715)))) - 0.5; float sp = rough * 0.11; vec3 o = vec3(0.0); 
#ifdef TAPS
	for (int i = 0; i < 6; i++) { float k = (float(i) + 0.5 + j) / 6.0 - 0.42; vec2 q = s + vec2(sin(float(i) * 2.4 + j * 6.0) * sp * 0.16, k * sp); o += min(textureLod(t_refl, clamp(q, vec2(0.002), vec2(0.998)), 0.0).rgb, vec3(6.0)); } o /= 6.0;
#else
	for (int i = 0; i < 3; i++) { float k = (float(i) + 0.5 + j) / 3.0 - 0.42; o += min(textureLod(t_refl, clamp(s + vec2(0.0, k * sp), vec2(0.002), vec2(0.998)), 0.0).rgb, vec3(6.0)); } o /= 3.0;
#endif
	return mix(sk * 0.55, o, g_refl_on); }
void fragment() {
	vec2 p = wp.xz;
#ifdef KERB
	p += wp.yy;
#endif
	vec3 V = normalize(CAMERA_POSITION_WORLD - wp); float far = length(CAMERA_POSITION_WORLD - wp), patch = texture(t_noise, p * 0.012).b, patch2 = texture(t_noise, p * 0.047).b; vec2 q2 = vec2(p.y, -p.x) * (SC * 0.37); vec3 a = texture(t_map, p * SC).rgb;
#ifdef ROAD
	vec3 soft = texture(t_map, p * SC, 4.5).rgb; float grain = a.g; a = clamp(a, soft * 0.5, soft * 1.16); vec3 c = mix(a, texture(t_map, q2, 0.6).rgb, smoothstep(0.35, 0.65, patch2)); c *= mix(0.42, 0.78, smoothstep(0.3, 0.7, patch)); c *= 1.0 - texture(t_noise, p * 0.071).g * 0.62 * smoothstep(60.0, 20.0, far); float relief = smoothstep(45.0, 5.0, far) * 0.26 + 0.08;
#else
	vec3 c = mix(a, texture(t_map, q2).rgb, smoothstep(0.35, 0.65, patch2)); float relief = smoothstep(45.0, 5.0, far) * 0.55 + 0.08;
#ifdef GRASS
	c *= vec3(0.62, 0.92, 0.4) * mix(0.6, 1.1, patch);
#endif
#ifdef PLAZA
	c *= mix(0.62, 0.95, patch) * 1.35;
#endif
#ifdef KERB
	c *= mix(0.62, 0.95, patch) * 1.25;
#endif
#ifdef PAVEMENT
	c *= mix(0.62, 0.95, patch) * 1.12;
#endif
#endif
#ifdef PAINT
	float wear = smoothstep(0.28, 0.5, texture(t_noise, p * 0.31).b * 0.6 + grain); c = mix(c, COLOR.rgb * COLOR.rgb, COLOR.a * (wear * 0.55 + 0.4));
#endif
	// puddles collect in low hollows; lawns only get damp
#ifdef GRASS
	float pud = 0.0, damp = g_wet * 0.35;
#else
	float hollow = texture(t_noise, p * 0.031).r * 0.62 + texture(t_noise, p * 0.113).r * 0.38, damp = g_wet;
#ifdef ROAD
	float pud = smoothstep(0.535, 0.6, hollow) * smoothstep(0.35, 0.95, g_wet);
#else
	float pud = smoothstep(0.6, 0.66, hollow) * smoothstep(0.35, 0.95, g_wet);
#endif
#endif
	vec2 nm = texture(t_nor, p * SC).rg * 2.0 - 1.0; vec2 flat_n = vec2(nm.x, -nm.y) * (1.0 - pud) * relief; ALBEDO = c * mix(1.0, mix(0.52, 0.34, pud), damp); NORMAL = normalize((VIEW_MATRIX * vec4(flat_n.x * 0.9, 1.0, flat_n.y * 0.9, 0.0)).xyz);
#ifdef KERB
	NORMAL = normalize((VIEW_MATRIX * vec4(normalize(wn + vec3(flat_n.x, 0.0, flat_n.y)), 0.0)).xyz);
#endif
	vec3 lit = c * mix(1.0, mix(0.55, 0.36, pud), damp), nn = normalize(vec3(flat_n.x * 0.5, 1.0, flat_n.y * 0.5)), o = lit * (city_light(wp, nn, 1.0) + g_amb);
#ifndef GRASS
	vec2 rp = far < 38.0 && g_rain > 0.01 ? ripples(p) * g_rain * smoothstep(38.0, 8.0, far) : vec2(0.0); vec2 wob = vec2(sin(p.x * 1.7 + g_time), sin(p.y * 1.9 + g_time * 1.3)) * 0.018; vec2 nx = flat_n * mix(0.55, 0.05, pud) + rp * mix(0.16, 0.55, pud) + wob * pud; float cv = clamp(V.y, 0.0, 1.0), F = pow(1.0 - cv, 5.0) * 0.94 + 0.04, rough = mix(0.46, 0.04, pud);
#ifdef ROAD
	float amt = F * mix(0.62, 1.12, pud) * damp;
#else
	float amt = F * mix(0.36, 1.12, pud) * damp;
#endif
	float dry = pow(1.0 - cv, 6.0) * 0.1 * (1.0 - damp), m = clamp(amt + dry, 0.0, 0.93); if (m > 0.004) o = mix(o, mirror(CAMERA_POSITION_WORLD, V, nx, rough, FRAGCOORD.xy), m); ALBEDO *= 1.0 - m; float sp = pow(clamp(dot(normalize(vec3(nx.x, 1.0, nx.y)), normalize(V + g_sun_dir)), 0.0, 1.0), mix(60.0, 700.0, pud)) * damp * mix(0.25, 2.0, pud); o += g_sun_col * sp * 0.35;
#endif
	EMISSION = o; FOG = air(wp, CAMERA_POSITION_WORLD);
}
