shader_type spatial;
render_mode ambient_light_disabled, specular_disabled, diffuse_lambert;
#include "common.gdshaderinc"
uniform sampler2D t_map : source_color, filter_linear_mipmap; uniform sampler2D t_pos : filter_nearest, repeat_disable; uniform sampler2D t_dir : filter_nearest, repeat_disable; uniform int verts = 3000; uniform int frames = 28; uniform int wide = 1024; varying float tone;
ivec2 at(int v, int f) { int i = v + f * verts; return ivec2(i % wide, i / wide); }
void vertex() { float fr = fract(INSTANCE_CUSTOM.x) * float(frames); int a = int(floor(fr)), b = (a + 1) % frames; VERTEX = mix(texelFetch(t_pos, at(VERTEX_ID, a), 0).xyz, texelFetch(t_pos, at(VERTEX_ID, b), 0).xyz, fract(fr)); NORMAL = normalize(texelFetch(t_dir, at(VERTEX_ID, a), 0).xyz * 2.0 - 1.0); tone = INSTANCE_CUSTOM.y; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(wn), c = texture(t_map, UV).rgb * tone; ALBEDO = c; EMISSION = c * (city_light(wp, n, 1.0) + sky_light(n)); FOG = air(wp, CAMERA_POSITION_WORLD); }
