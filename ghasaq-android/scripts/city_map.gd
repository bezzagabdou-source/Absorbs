class_name CityMap extends Node2D
## Draws the whole city once, as seen from above, for the round map.
var plan: Dictionary
static func picture(p: Dictionary, host: Node) -> Texture2D:
	var v := SubViewport.new(); v.size = Vector2i(1240, 1240); v.disable_3d = true; v.msaa_2d = Viewport.MSAA_4X; v.render_target_update_mode = SubViewport.UPDATE_ONCE; var m := CityMap.new(); m.plan = p; v.add_child(m); host.add_child(v); return v.get_texture()
static func pts(a: Array) -> PackedVector2Array:
	var o := PackedVector2Array(); for i in range(0, a.size() - 1, 2): o.append(Vector2(a[i] + 620, a[i + 1] + 620))
	return o
func _draw() -> void:
	draw_rect(Rect2(0, 0, 1240, 1240), Color("241827")); draw_rect(Rect2(0, 1060, 1240, 180), Color("16324a"))
	for b in plan.blocks:
		var l := pts(b.outer); if l.size() > 2 and not Geometry2D.triangulate_polygon(l).is_empty(): draw_colored_polygon(l, Color(["2f4034", "3a2b3f", "27513a", "3a2b3f", "3a2b3f"][int(b.d)]))
	var s: Array = plan.solids; const n := 7
	for i in range(0, s.size() - n + 1, n):
		if s[i + 3] < 4 or s[i + 4] < 4: continue
		draw_set_transform(Vector2(s[i] + 620, s[i + 1] + 620), -s[i + 2]); draw_rect(Rect2(-s[i + 3], -s[i + 4], s[i + 3] * 2, s[i + 4] * 2), Color("57455c"))
	draw_set_transform(Vector2.ZERO)
	for e in plan.edges: var l := pts(e.line); draw_polyline(l, Color("f3e6e0"), e.hw * 1.5, true); draw_circle(l[0], e.hw * 0.75, Color("f3e6e0")); draw_circle(l[-1], e.hw * 0.75, Color("f3e6e0"))
