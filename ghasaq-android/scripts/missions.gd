class_name Missions extends Node3D
## The four challenges: route, checkpoints, clock, medals and pay.
signal ended(result: Dictionary); signal event(kind: String, value: float); signal start_at(p: Vector2, t: Vector2)
var city: City; var plan: Dictionary; var active = null; var points: Array[Dictionary] = []; var idx := 0; var time := 0.0; var count := 0.0; var score := 0.0; var route := PackedVector2Array(); var combo := 0.0; var beams: Array[MeshInstance3D] = []; var prev = null
func setup(w: World) -> void:
	city = w.city; plan = w.plan
	for i in 2:
		var m := ImmediateMesh.new(); m.surface_begin(Mesh.PRIMITIVE_TRIANGLE_STRIP); for k in 41: var a := k / 40.0 * TAU; for y in [0.0, 9.0]: m.surface_set_uv(Vector2(k / 40.0, y / 9)); m.surface_add_vertex(Vector3(cos(a) * 6.6, y, sin(a) * 6.6))
		m.surface_end(); var b := MeshInstance3D.new(); b.mesh = m; var mt := Look.plain("beam"); mt.set_shader_parameter("next", float(i)); mt.render_priority = 3; b.material_override = mt; b.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; b.visible = false; b.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; add_child(b); beams.append(b)
static func line(e: Dictionary, back := false) -> PackedVector2Array:
	var o := PackedVector2Array(); for i in range(0, e.line.size(), 2): o.append(Vector2(e.line[i], e.line[i + 1]))
	if back: o.reverse()
	return o
static func along(l: PackedVector2Array, d: float) -> Dictionary:
	for i in range(1, l.size()):
		var e := l[i] - l[i - 1]; var s := e.length()
		if d <= s or i == l.size() - 1: return {"p": l[i - 1] + e * (d / s if s > 0 else 0.0), "t": e / s if s > 0 else Vector2.RIGHT}
		d -= s
	return {"p": l[0], "t": Vector2.RIGHT}
func _edge(a: int, b: int) -> Dictionary:
	for e in plan.edges: if (int(e.a) == a and int(e.b) == b) or (int(e.a) == b and int(e.b) == a): return e
	return plan.edges[0]
func begin(m: Dictionary) -> void:
	active = m; idx = 0; score = 0; combo = 0; time = 0; count = 3.4; points = []; route = PackedVector2Array(); prev = null; var full := PackedInt32Array()
	for i in m.nodes.size():
		var x1: int = m.nodes[i][0]; var y1: int = m.nodes[i][1]; if i == 0: full.append(y1 * 7 + x1); continue
		var x: int = m.nodes[i - 1][0]; var y: int = m.nodes[i - 1][1]
		while x != x1 or y != y1:
			if x != x1: x += signi(x1 - x)
			else: y += signi(y1 - y)
			full.append(y * 7 + x)
	if m.kind == "drift":
		for e in plan.edges: if int(e.a) == full[0]: var s := along(line(e), 30); start_at.emit(s.p, s.t); break
		_place(); return
	for i in range(1, full.size()):
		var e := _edge(full[i - 1], full[i]); var l := line(e, int(e.a) != full[i - 1]); route.append_array(l)
		if m.kind == "race": points.append(along(l, e.len * 0.62))
		elif i in [2, 3, 5]: points.append(along(l, e.len * 0.5))
	var e0 := _edge(full[0], full[1]); var s := along(line(e0, int(e0.a) != full[0]), 24); start_at.emit(s.p + Vector2(-s.t.y, s.t.x) * 2.6, s.t); _place()
func stop() -> void: active = null; route = PackedVector2Array(); points = []; for b in beams: b.visible = false
func _place() -> void:
	for i in 2: var k := idx + i; beams[i].visible = k < points.size(); if k < points.size(): beams[i].position = Vector3(points[k].p.x, 0.05, points[k].p.y)
func remaining() -> float: return active.get("time", active.bronze) - time if active else 0.0
## false while the start lights are counting: the car holds still
func tick(dt: float, c: RaceCar) -> bool:
	if active == null: return true
	var m: Dictionary = active
	if count > 0:
		var a := ceili(count); count -= dt; var b := ceili(count)
		if a != b: event.emit("tick" if b > 0 else "go", b)
		return count <= 0
	time += dt; var pos := Vector2(c.global_position.x, c.global_position.z); var v := c.get_speed()
	if m.kind == "drift":
		var a := absf(c.get_drift()); if a > 0.2 and v > 6: combo = minf(5, combo + dt * 0.55); score += a * v * 11 * dt * (1 + combo)
		else: combo = maxf(0, combo - dt * 1.6)
		if time >= m.time: _finish(roundf(score))
		return true
	if idx < points.size():
		var p := points[idx]; var d := pos.distance_to(p.p); var crossed: bool = prev != null and d < 13 and (prev - p.p).dot(p.t) < 0 and (pos - p.p).dot(p.t) >= 0
		if crossed or (m.kind == "race" and d < 7.6):
			if m.kind == "speed": score += v * 3.6; event.emit("radar", v * 3.6)
			else: event.emit("check", 0)
			idx += 1; _place(); if idx >= points.size(): _finish(time if m.kind == "race" else roundf(score)); return true
	prev = pos; if remaining() <= 0: _finish(INF if m.kind == "race" else roundf(score))
	return true
func _finish(v: float) -> void:
	var m: Dictionary = active; var medal := Data.medal_for(m, v); var old = Store.data.best.get(m.id); var best: bool = medal > 0 and (old == null or (v < old if m.kind == "race" else v > old)); var coins := roundi(m.reward * [0, 0.45, 0.7, 1][medal] * (1.0 if old == null else 0.6)) if medal else 0
	if best: Store.data.best[m.id] = v
	Store.data.coins += coins; Store.write(); stop(); ended.emit({"mission": m, "medal": medal, "value": v, "coins": coins, "best": best})
