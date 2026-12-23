shader_type spatial;
render_mode unshaded, depth_draw_never, cull_disabled, fog_disabled, shadows_disabled;
#include "common.gdshaderinc"
varying vec4 col; varying vec2 q;
void vertex() { q = VERTEX.xy; vec4 A = vec4(MODEL_MATRIX[3].xyz, MODEL_MATRIX[0].x); col = INSTANCE_CUSTOM; wp = A.xyz; float c = cos(col.w), s = sin(col.w); vec3 mv = (VIEW_MATRIX * vec4(A.xyz, 1.0)).xyz; mv.xy += vec2(q.x * c - q.y * s, q.x * s + q.y * c) * A.w * 0.5; POSITION = PROJECTION_MATRIX * vec4(mv, 1.0); }
void fragment() { float r = length(q), spark = smoothstep(1.5, 2.0, col.x), n = texture(t_noise, (q * 0.5 + 0.5) * 0.3 + col.z).b; vec3 L = texture(t_lamp, wp.xz / 1240.0 + 0.5).rgb, lit = g_amb * 1.25 + g_sun_col * 0.12 + L * L * g_lamp * 0.55 + 0.02; ALBEDO = mix(lit * vec3(0.82, 0.84, 0.88), vec3(9.0, 4.2, 1.2), spark); float soft = smoothstep(1.0, 0.1, r) * smoothstep(0.25, 0.7, n + (1.0 - r) * 0.5); ALPHA = clamp(mix(soft, smoothstep(1.0, 0.3, r), spark) * col.y, 0.0, 1.0); }
