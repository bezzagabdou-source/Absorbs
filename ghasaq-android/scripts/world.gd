class_name World extends Node3D
## Builds the city from the baked plan: streets, signs, 7,464 placed models, and the light things a car can knock over.
const BUILD := "^(atlanta|vertascan|eco|zig|marina|apt\\d|oct|bev|villa\\d|brown\\d+)$"
const TREES := ["palm_a", "palm_b", "beech", "elm"]
const LIGHT := {"can": [0.3, 0.49, 0.27, 14.0], "bin_green": [0.32, 0.55, 0.27, 16.0], "bin_blue": [0.32, 0.55, 0.27, 16.0], "trashbag": [0.36, 0.38, 0.4, 7.0], "cone": [0.14, 0.26, 0.14, 4.0]}
const TRAFFIC_PAINT := ["d9d9d6", "2b2d31", "7c1518", "20385e", "8a8d90", "3b4a3a", "b4a27c", "0f1012"]
const HUGE := AABB(Vector3(-2500, -50, -2500), Vector3(5000, 500, 5000))
var plan: Dictionary; var city: City; var scatter: Scatter; var kinds := {}; var ground := {}; var loose: Array[Dictionary] = []; var lamp_halo: ShaderMaterial; var signal_state := PackedInt32Array(); var _build := RegEx.create_from_string(BUILD)
func read() -> void:
	plan = JSON.parse_string(FileAccess.get_file_as_string("res://data/city.json")); city = City.new(); add_child(city); city.setup(plan)
	city.build_walls(PackedFloat32Array(plan.solids), FileAccess.get_file_as_bytes("res://data/kerbs.bin"), PackedFloat32Array(plan.wall))
	scatter = Scatter.new(); scatter.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; add_child(scatter)
func _mesh(m: Mesh, mat: Material, layers := 1, order := 0) -> MeshInstance3D:
	var n := MeshInstance3D.new(); n.mesh = m; n.material_override = mat; n.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; n.layers = layers; n.sorting_offset = order; n.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; add_child(n); return n
func build_ground(mirror: Texture2D) -> void:
	var bin := FileAccess.get_file_as_bytes("res://data/ground.bin"); const PIC := {"road": "asphalt", "paint": "asphalt", "pavement": "pavement", "plaza": "pavement", "kerb": "concrete", "grass": "grass"}
	for k in plan.ground:
		var m := Look.with_sky("paint_lines" if k == "paint" else k); ground[k] = m
		if PIC.has(k): m.set_shader_parameter("t_map", Look.tex("ground_%s_c" % PIC[k])); m.set_shader_parameter("t_nor", Look.tex("ground_%s_n" % PIC[k])); m.set_shader_parameter("t_refl", mirror)
		_mesh(MeshBin.build(bin, [plan.ground[k]]), m)
func set_mirror(t: Texture2D) -> void:
	for k in ground: if k != "sea": ground[k].set_shader_parameter("t_refl", t)
## flat pictures laid over real frames and walls: x y z ry w h, picture rectangle, advert number
func _sheets(list: Array, mat: Material, order := 0) -> void:
	if list.is_empty(): return
	var p := PackedVector3Array(); var n := PackedVector3Array(); var u := PackedVector2Array(); var u2 := PackedVector2Array(); var ix := PackedInt32Array()
	for q in list:
		var cs := cos(q.ry); var sn := sin(q.ry); var r: Array = q.get("uv", [0, 0, 1, 1]); var b := p.size()
		for c in [[-1, 1], [1, 1], [1, -1], [-1, -1]]:
			p.append(Vector3(q.x + c[0] * q.w * cs / 2, q.y + c[1] * q.h / 2, q.z - c[0] * q.w * sn / 2)); n.append(Vector3(sn, 0, cs)); u.append(Vector2(r[0] if c[0] < 0 else r[2], r[1] if c[1] > 0 else r[3])); u2.append(Vector2(q.get("ad", 0), 0))
		ix.append_array([b, b + 1, b + 2, b, b + 2, b + 3])
	var a := []; a.resize(Mesh.ARRAY_MAX); a[Mesh.ARRAY_VERTEX] = p; a[Mesh.ARRAY_NORMAL] = n; a[Mesh.ARRAY_TEX_UV] = u; a[Mesh.ARRAY_TEX_UV2] = u2; a[Mesh.ARRAY_INDEX] = ix; var m := ArrayMesh.new(); m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a); _mesh(m, mat, 3, order)
func build_signs() -> void:
	var ads := Look.tex("sheet_ads"); var l := []; var a: Array = plan.wallAds
	for i in range(0, a.size(), 6): l.append({"x": a[i], "y": a[i + 1], "z": a[i + 2], "ry": a[i + 3], "w": a[i + 4], "h": a[i + 4] / 2, "ad": a[i + 5]})
	var m := Look.plain("wall_ad"); m.set_shader_parameter("t_ads", ads); _sheets(l, m); l = []; a = plan.billboards
	for i in range(0, a.size(), 4): l.append({"x": a[i] + sin(a[i + 2]) * 0.99, "y": 8.88, "z": a[i + 1] + cos(a[i + 2]) * 0.99, "ry": a[i + 2], "w": 9.1, "h": 3.95, "ad": a[i + 3]})
	m = Look.plain("screen"); m.set_shader_parameter("t_ads", ads); _sheets(l, m); l = []; var s := []; a = plan.roofSigns
	for i in range(0, a.size(), 6):
		var w: float = a[i + 5]; if w > 0: l.append({"x": a[i], "y": a[i + 1] - w * 0.4, "z": a[i + 2], "ry": a[i + 3], "w": w, "h": w * 0.5, "ad": l.size() % 6})
		var sw := w * 0.9 if w > 0 else 17.0; s.append({"x": a[i], "y": a[i + 1] + 1.4, "z": a[i + 2], "ry": a[i + 3], "w": sw, "h": sw / 8, "uv": [0, a[i + 4] / 8, 1, (a[i + 4] + 1) / 8]})
	m = Look.plain("screen"); m.set_shader_parameter("t_ads", ads); m.set_shader_parameter("moving", 1.0); _sheets(l, m); m = Look.plain("sign"); m.set_shader_parameter("t_map", Look.tex("sheet_signs")); _sheets(s, m, 1); l = []; a = plan.graffiti
	const GR := [[0.505, 0.5, 1, 0.74, 2.05], [0.505, 0.765, 0.955, 1.0, 1.95], [0.01, 0.515, 0.5, 1.0, 1.0], [0.505, 0.5, 1, 0.74, 2.05], [0.505, 0.765, 0.955, 1.0, 1.95]]
	for i in range(0, a.size(), 5): var k: Array = GR[int(a[i + 4]) % 5]; var h: float = 3.4 if k[4] < 1.2 else a[i + 3] / k[4]; l.append({"x": a[i], "y": 0.5 + h / 2, "z": a[i + 1], "ry": a[i + 2], "w": h * k[4], "h": h, "uv": k.slice(0, 4)})
	m = Look.plain("graffiti"); m.set_shader_parameter("t_map", Look.tex("sheet_graffiti")); _sheets(l, m)
func types() -> Array: return ["signal", "billboard", "grass"] + plan.types
func _batch(mesh: Mesh, cap: int, layers: int, cast: int) -> MultiMesh:
	var m := MultiMesh.new(); m.transform_format = MultiMesh.TRANSFORM_3D; m.use_custom_data = true; m.mesh = mesh; m.instance_count = cap; m.visible_instance_count = 0; m.custom_aabb = HUGE
	var n := MultiMeshInstance3D.new(); n.multimesh = m; n.layers = layers; n.cast_shadow = cast; scatter.add_child(n); return m
func build_kind(type: String) -> void:
	var parked := type.begins_with("Pt_"); var model := type.substr(1) if parked else type; var build := _build.search(type) != null; var tree := type in TREES; var lamp := type.begins_with("lamp"); var P: Array = plan.places; var items := PackedFloat32Array(); var id: int = plan.types.find(type); var n := 0
	if type == "signal": 
		for i in range(0, plan.signals.size(), 5): items.append_array([plan.signals[i + 2], 0.14, plan.signals[i + 3], plan.signals[i + 4], 1, 1, 0, 0])
	elif type == "billboard":
		for i in range(0, plan.billboards.size(), 4): items.append_array([plan.billboards[i], 0.14, plan.billboards[i + 1], plan.billboards[i + 2], 1, 1, 1, 1])
	elif type == "grass":
		for i in range(0, plan.tufts.size(), 4): items.append_array([plan.tufts[i], 0.12, plan.tufts[i + 1], plan.tufts[i + 2], plan.tufts[i + 3], 1, 1, 1])
	else:
		var occ: Array = plan.occ.get(type, [])
		for i in range(0, P.size(), 7):
			if int(P[i]) != id: continue
			var c := Color.WHITE; var x: float = P[i + 1]; var y: float = P[i + 2]; var z: float = P[i + 3]; var ry: float = P[i + 4]; var s: float = P[i + 5]
			if parked: c = Color(TRAFFIC_PAINT[int(P[i + 6]) % 8]).srgb_to_linear()
			elif type.begins_with("brown"): var h := absf(sin(x * 12.9 + z * 78.2)); var v := 0.78 + h * 0.3; c = Color(v * (1 + (h - 0.5) * 0.12), v, v * (1 - (h - 0.5) * 0.12))
			items.append_array([x, y, z, ry, s, c.r, c.g, c.b])
			for o in occ: scatter.add_box(PackedFloat32Array([x, z, ry, o[0] * s, o[1] * s, o[2] * s, o[3] * s, y + o[4] * s]))
			if LIGHT.has(type): _loose(type, n, x, y, z, ry)
			n += 1
	if items.is_empty(): return
	var bb := Models.box(model); var rad := bb.size.length() / 2; var tall := bb.end.y > 32; var two: bool = Models.book[model].parts.has("lod1"); var shine := build or tree or lamp or parked or type in ["signal", "billboard"]
	var near := 70 + rad * 0.7 if build else 26.0 if tree else 40.0 if type == "signal" else 22.0 if parked else 16.0
	var far := (2000.0 if tall else 560.0) if build else 420.0 if tree else 330.0 if lamp or type in ["signal", "billboard", "pole"] else 34.0 if type == "grass" else 190.0 if type == "barrier" else 230.0 if parked else 75.0 if rad < 0.7 else 130.0
	var keep := 0.9 if build else 0.45 if tree else 0.25 if lamp or type == "signal" else 0.08
	var k := scatter.add_kind({"near": near, "far": far, "keep": keep, "landmark": build and tall, "colors": true, "center": bb.get_center(), "radius": rad, "top": bb.end.y, "reach": Vector2(bb.size.x, bb.size.z).length() / 2}, items); kinds[type] = k; var cap := scatter.capacity(k)
	var view := []; var cast := []; var meshes := [Models.part(model, "lod0")]; if two: meshes.append(Models.part(model, "lod1"))
	Models.done(model); var shade: bool = type != "manhole" and type != "grass"
	for m in meshes: view.append(_batch(m, cap, 1, GeometryInstance3D.SHADOW_CASTING_SETTING_OFF)); if shade: cast.append(_batch(m, cap, 1, GeometryInstance3D.SHADOW_CASTING_SETTING_SHADOWS_ONLY))
	scatter.connect_lists(k, view, cast, _batch(meshes[-1], cap, 2, GeometryInstance3D.SHADOW_CASTING_SETTING_OFF) if shine else null)
func _loose(type: String, i: int, x: float, y: float, z: float, ry: float) -> void:
	var l: Array = LIGHT[type]; var b := RigidBody3D.new(); b.mass = l[3]; b.collision_layer = 8; b.collision_mask = 1 | 2 | 4 | 8 | 16; b.linear_damp = 0.35; b.angular_damp = 0.8; var pm := PhysicsMaterial.new(); pm.friction = 0.6; pm.bounce = 0.2; b.physics_material_override = pm; var s := CollisionShape3D.new(); var q := BoxShape3D.new(); q.size = Vector3(l[0], l[1], l[2]) * 2; s.shape = q; b.add_child(s); b.transform = Transform3D(Basis(Vector3.UP, ry), Vector3(x, y + l[1] + 0.01, z)); b.sleeping = true; add_child(b); loose.append({"b": b, "h": l[1], "type": type, "i": i})
func move_loose() -> void:
	for l in loose: if not l.b.sleeping: var t: Transform3D = l.b.global_transform; scatter.set_pose(kinds[l.type], l.i, Transform3D(t.basis, t.origin - t.basis.y * l.h))
func tick_signals(dt: float) -> void:
	city.tick_signals(dt); var a: Array = plan.signals; const C := [Color(1, 0, 0), Color(0, 1, 0), Color(0, 0, 1)]
	if signal_state.is_empty(): signal_state.resize(a.size() / 5); signal_state.fill(-1)
	for i in signal_state.size(): var s := city.signal_state(int(a[i * 5]), int(a[i * 5 + 1])); if s != signal_state[i]: signal_state[i] = s; scatter.set_color(kinds.signal, i, C[s])
## the glow of every street lamp: one batch that never changes, dimmed by the time of day
func build_lamps() -> void:
	var l := PackedFloat32Array(); var P: Array = plan.places
	for i in range(0, P.size(), 7):
		var t: String = plan.types[int(P[i])]; if not t in ["lamp", "lamp_hwy", "lamp_park"]: continue
		var o: Array = {"lamp": [3.05, 6.82], "lamp_hwy": [5.0, 9.36], "lamp_park": [0.0, 3.33]}[t]; var ry: float = P[i + 4]; var c: Array = [2.1, 1.75, 1.25] if t == "lamp_hwy" else [2.3, 1.45, 0.72]; l.append_array([P[i + 1] + cos(ry) * o[0], o[1] + 0.14, P[i + 3] - sin(ry) * o[0], 0.62, c[0], c[1], c[2], 1])
	var m := MultiMesh.new(); m.transform_format = MultiMesh.TRANSFORM_3D; m.use_custom_data = true; m.mesh = Effects.quad(); m.instance_count = l.size() / 8; m.custom_aabb = HUGE; MeshBin.sprites(m, l); lamp_halo = Look.plain("halo"); lamp_halo.set_shader_parameter("lamps", 1.0)
	var n := MultiMeshInstance3D.new(); n.multimesh = m; n.material_override = lamp_halo; n.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; n.layers = 3; n.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; add_child(n)
