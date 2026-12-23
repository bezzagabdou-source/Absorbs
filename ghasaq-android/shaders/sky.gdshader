shader_type sky;
#define SKY
#include "common.gdshaderinc"
uniform sampler2D t_light : filter_linear, repeat_enable; uniform float gain = 1.0;
void sky() { vec3 d = EYEDIR;
	if (AT_CUBEMAP_PASS) { COLOR = min(textureLod(t_light, vec2(atan(d.z, d.x) / 6.2831853 + 0.5, 0.5 - asin(clamp(d.y, -1.0, 1.0)) / 3.14159265), 0.0).rgb, vec3(30.0)) * gain; }
	else { vec3 c = sky_color(d, 0.0); float sd = clamp(dot(d, g_sun_dir), 0.0, 1.0); c += g_sun_disc * (smoothstep(0.99965, 0.9999, sd) + pow(sd, 900.0) * 0.05 + pow(sd, 60.0) * 0.006); float az = atan(d.z, d.x), n1 = textureLod(t_noise, vec2(az * 0.95, d.y * 2.2 - g_time * 0.0022), 0.0).b, n2 = textureLod(t_noise, vec2(az * 2.1 + g_time * 0.001, d.y * 4.0), 0.0).b; float smoke = smoothstep(0.42, 0.72, n1 * 0.65 + n2 * 0.35) * smoothstep(0.42, 0.02, abs(d.y)) * 0.14; c = mix(c, g_fog_col * 0.62, smoke); c = mix(c, mix(g_fog_col, g_fog_sun, pow(sd, 5.0)), exp(max(d.y, 0.0) * -20.0) * 0.7); COLOR = mix(c, g_fog_col * 0.8, g_rain * (smoothstep(-0.05, 0.6, d.y) * 0.2 + 0.14)); } }
