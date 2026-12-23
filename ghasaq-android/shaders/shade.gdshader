shader_type canvas_item;
// dark edges behind the menus, so text stays readable over the live city
uniform vec4 bottom = vec4(0.0); uniform vec4 top = vec4(0.0); uniform vec4 right = vec4(0.0);
float ramp(float t, vec4 r) { return t < r.y ? mix(r.x, r.z, t / max(r.y, 0.001)) : mix(r.z, 0.0, clamp((t - r.y) / max(r.w - r.y, 0.001), 0.0, 1.0)); }
void fragment() { float a = 1.0 - (1.0 - ramp(1.0 - UV.y, bottom)) * (1.0 - ramp(UV.y, top)) * (1.0 - ramp(1.0 - UV.x, right)); COLOR = vec4(0.078, 0.035, 0.086, a); }
