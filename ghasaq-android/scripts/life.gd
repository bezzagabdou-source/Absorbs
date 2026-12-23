class_name Life
## Dresses the simulated traffic and pedestrians.
const FLEET := ["t_sedan", "t_kiri", "t_wagon", "t_pickup", "t_taxi", "t_nego", "t_duke", "t_bus", "t_sedan", "t_kiri", "t_wagon", "t_pickup", "t_taxi", "t_nego", "t_duke"]
static func traffic(w: World, n: int) -> Traffic:
	var t := Traffic.new(); w.add_child(t); t.setup(w.city); var cache := {}
	for i in n:
		var id: String = FLEET[i % FLEET.size()]; var c := Color.WHITE if id in ["t_taxi", "t_bus"] else Color(World.TRAFFIC_PAINT[(i * 5 + 3) % 8]).srgb_to_linear(); var key := id + str((i * 5 + 3) % 8)
		if not cache.has(key): cache[key] = [Models.part(id, "lod0", c), Models.part(id, "lod1", c)]
		var v := Node3D.new(); t.add_child(v)
		for k in 3: var m := MeshInstance3D.new(); m.mesh = cache[key][mini(k, 1)]; m.layers = 2 if k == 2 else 1; v.add_child(m); m.visibility_range_end = 26.0 if k == 0 else 0.0; m.visibility_range_begin = 26.0 if k == 1 else 0.0; m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF if k == 2 else GeometryInstance3D.SHADOW_CASTING_SETTING_ON
		var z: Array = Models.book[id].meta.size; t.add_car(v, Vector3(z[0] / 2 - 0.08, minf(z[1], 2.8 if id == "t_bus" else 1.4) / 2, z[2] / 2), id == "t_bus", id in ["t_bus", "t_pickup", "t_nego"])
	for id in FLEET: Models.done(id)
	return t
static func crowd(w: World, n: int) -> Crowd:
	var head: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://models/people.json")); var c := Crowd.new(); c.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; w.add_child(c); var near := []; var far := []; var dur := PackedFloat32Array()
	for id in ["nathan", "sophia", "eric", "idle"]:
		var h: Dictionary = head[id]; var d := MeshBin.person(FileAccess.get_file_as_bytes("res://models/p_%s.bin" % id), FileAccess.get_file_as_bytes("res://models/p_%s.lod" % id), int(h.v), int(h.i), int(h.f), h.ext, 1024); var mt := Look.plain("person"); mt.set_shader_parameter("t_map", Look.tex("p_" + ("sophia" if id == "idle" else id))); mt.set_shader_parameter("t_pos", ImageTexture.create_from_image(Image.create_from_data(1024, d.rows, false, Image.FORMAT_RGBAH, d.pos))); mt.set_shader_parameter("t_dir", ImageTexture.create_from_image(Image.create_from_data(1024, d.rows, false, Image.FORMAT_RGBA8, d.dir))); mt.set_shader_parameter("verts", int(h.v)); mt.set_shader_parameter("frames", int(h.f)); dur.append(h.dur)
		for k in 2: var m := MultiMesh.new(); m.transform_format = MultiMesh.TRANSFORM_3D; m.use_custom_data = true; m.mesh = d["lod" if k else "mesh"]; m.custom_aabb = World.HUGE; var x := MultiMeshInstance3D.new(); x.multimesh = m; x.material_override = mt; x.layers = 3; x.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF if k else GeometryInstance3D.SHADOW_CASTING_SETTING_ON; c.add_child(x); (far if k else near).append(m)
	c.setup(w.city, n, dur, near + far); return c
