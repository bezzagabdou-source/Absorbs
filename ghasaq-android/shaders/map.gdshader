shader_type canvas_item;
// the round map in the corner: the drawn city, turned so the car always points up
uniform vec2 at = vec2(0.0); uniform float turn = 0.0; uniform float span = 340.0; uniform float px = 110.0;
void fragment() { vec2 p = (UV - vec2(0.5, 0.62)) * span; float c = cos(turn), s = sin(turn); vec2 w = vec2(p.x * c - p.y * s, p.x * s + p.y * c) + at; vec3 k = texture(TEXTURE, clamp(w / 1240.0 + 0.5, 0.001, 0.999)).rgb; float r = length(UV - 0.5) * px; float a = clamp(px * 0.5 - r, 0.0, 1.0); float rim = smoothstep(2.6, 1.6, abs(r - px * 0.5 + 1.6)); COLOR = vec4(mix(k, vec3(1.0), rim * 0.5), a * mix(0.93, 1.0, rim)); }
