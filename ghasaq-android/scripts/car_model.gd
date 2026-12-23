class_name CarModel extends Node3D
## The player's car as you see it: painted shell, opening doors, turning wheels, brake discs, steering wheel, lamp circuits.
var spec: Dictionary; var meta: Dictionary; var hubs: Array[Node3D] = []; var spins: Array[Node3D] = []; var doors: Array[Node3D] = []; var wheel: Node3D; var tilt := 0.4; var door_open := 0.0; var paint_mat: ShaderMaterial; var circuits: Array[ShaderMaterial] = []; var ind := Vector2.ZERO
func _part(id: String, pivot: Vector3, parent: Node3D, rel: Vector3) -> Node3D:
	var n := Node3D.new(); n.position = rel; parent.add_child(n); _fill(id, pivot, n); return n
func _fill(id: String, pivot: Vector3, n: Node3D) -> void:
	if not Models.book[spec.id].parts.has(id): return
	for glassy in [false, true]:
		var skip := [] if glassy else ["carglass"]
		if glassy: skip = Models.book[spec.id].parts[id].map(func(s): return s.fam).filter(func(f): return f != "carglass"); 
		var m := Models.part(spec.id, id, null, skip); if m == null: continue
		for i in m.get_surface_count():
			var mt: ShaderMaterial = m.surface_get_material(i); var f := mt.shader.resource_path.get_file()
			if f in ["car_paint.gdshader"]: m.surface_set_material(i, paint_mat)
			elif f in ["car_lights.gdshader", "car_head.gdshader", "car_brake.gdshader", "car_signal.gdshader"]: var own: ShaderMaterial = mt.duplicate(); m.surface_set_material(i, own); circuits.append(own)
		var x := MeshInstance3D.new(); x.mesh = m; x.position = -pivot; x.layers = 3; x.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF if glassy else GeometryInstance3D.SHADOW_CASTING_SETTING_ON; n.add_child(x)
func setup(s: Dictionary) -> void:
	spec = s; meta = Models.book[s.id].meta; physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; paint_mat = Look.plain("car_paint"); _part("body", Vector3.ZERO, self, Vector3.ZERO)
	for i in 2:
		var id: String = ["doorL", "doorR"][i]; if not Models.book[s.id].parts.has(id): continue
		var b := Models.box(s.id, id); var at := Vector3(b.position.x + 0.05 if i else b.end.x - 0.05, 0, b.end.z - 0.02); doors.append(_part(id, at, self, at))
	if Models.book[s.id].parts.has("steer") and meta.get("steer"): var at := Vector3(meta.steer[0], meta.steer[1], meta.steer[2]); wheel = _part("steer", at, self, at); tilt = meta.get("steerTilt", 0.4)
	for i in 4:
		var w: Array = meta.wheels[i]; var at := Vector3(w[0], w[1], w[2]); var hub := _part("caliper%d" % i, at, self, at); var spin := _part("wheel%d" % i, at, hub, Vector3.ZERO); _fill("disc%d" % i, at, spin); hubs.append(hub); spins.append(spin)
	Models.done(s.id)
func paint(p: Dictionary, coat: float) -> void: paint_mat.set_shader_parameter("paint", Color(p.hex)); paint_mat.set_shader_parameter("flake", p.metal); paint_mat.set_shader_parameter("coat", coat)
func lights(head: float, brake: float, rev: float) -> void:
	for m in circuits: m.set_shader_parameter("u_head", head); m.set_shader_parameter("u_brake", brake); m.set_shader_parameter("u_rev", rev)
func sync(c: RaceCar) -> void:
	for i in 4: var h := hubs[i]; h.position.y += (c.wheel_lift(i) - h.position.y) * 0.45; h.rotation.y = c.wheel_steer(i); spins[i].rotation.x = c.wheel_spin(i)
	if wheel: wheel.basis = Basis(Vector3(0, sin(tilt), -cos(tilt)), -c.get_steer() * 5.2)
func set_doors(k: float) -> void: door_open = k; var a := k * (0.75 if spec.id == "super" else 1.05); if doors.size() > 0: doors[0].rotation.y = a; if doors.size() > 1: doors[1].rotation.y = -a
## the solid shape: a chamfered hull below the glass and a smaller one for the cabin
static func shapes(s: Dictionary) -> Array:
	var b: Array = s.box; var hx: float = b[0]; var y0: float = b[1]; var y1: float = b[2]; var p := PackedVector3Array(); var q := PackedVector3Array(); var roof: float = {"suv": 1.82, "super": 1.12, "coupe": 1.24}.get(s.id, 1.38)
	for sx in [-1, 1]:
		for f in [b[3], b[4]]: var e := -0.32 if f == b[4] else 0.22; p.append_array([Vector3(sx * (hx - 0.24), y0 + 0.06, f), Vector3(sx * (hx - 0.24), y1 - 0.12, f), Vector3(sx * hx, y0 + 0.06, f + e), Vector3(sx * hx, y1 - 0.08, f + e), Vector3(sx * (hx - 0.05), y0, f + e * 1.2), Vector3(sx * (hx - 0.05), y1, f + e * 1.2)])
		q.append_array([Vector3(sx * (hx - 0.1), y1 - 0.05, b[6] - 0.25), Vector3(sx * (hx - 0.1), y1 - 0.05, b[7] + 0.45), Vector3(sx * b[5], roof, b[6]), Vector3(sx * b[5], roof, b[7] - 0.3)])
	return [p, q]
