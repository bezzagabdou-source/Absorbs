shader_type spatial;
render_mode unshaded, depth_draw_never, cull_disabled, fog_disabled, shadows_disabled, blend_add;
#include "common.gdshaderinc"
uniform float lamps = 0.0;
varying vec4 col; varying vec2 q;
void vertex() { q = VERTEX.xy; col = INSTANCE_CUSTOM; float s = MODEL_MATRIX[0].x; vec3 mv = (VIEW_MATRIX * vec4(MODEL_MATRIX[3].xyz, 1.0)).xyz; mv *= 1.0 - 0.35 / max(-mv.z, 1.0); float grow = clamp(-mv.z * 0.012, 0.6, 3.2); col.rgb *= clamp(exp(mv.z * g_fog_k * 1.1), 0.0, 1.0); if (lamps > 0.5) { col.rgb *= min(g_lamp * 0.5, 1.0); if (g_lamp < 0.05 || -mv.z > 330.0) s = 0.0; } mv.xy += q * s * grow; POSITION = PROJECTION_MATRIX * vec4(mv, 1.0); }
void fragment() { float r = length(q); ALBEDO = col.rgb; float k = smoothstep(1.0, 0.0, r); ALPHA = k * k * k * 0.55 + smoothstep(0.24, 0.08, r) * col.w * 0.45; }
