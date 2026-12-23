class_name Effects extends Node3D
## Rain, wheel spray, smoke, sparks, tyre marks, lamp glow and contact shadows.
var rain: MeshInstance3D; var rain_mat: ShaderMaterial; var motes: Motes; var halo: MultiMesh; var pools: MultiMesh; var blobs: MultiMesh; var skids: MultiMesh; var halos := PackedFloat32Array(); var shades := PackedFloat32Array()
var _skid := 0; var _last := [null, null, null, null]; var _wind := Vector3.ZERO; const SKIDS := 700
static func quad() -> ArrayMesh:
	var a := []; a.resize(Mesh.ARRAY_MAX); a[Mesh.ARRAY_VERTEX] = PackedVector3Array([Vector3(-1, -1, 0), Vector3(1, -1, 0), Vector3(1, 1, 0), Vector3(-1, 1, 0)]); a[Mesh.ARRAY_TEX_UV] = PackedVector2Array([Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1)]); a[Mesh.ARRAY_INDEX] = PackedInt32Array([0, 1, 2, 0, 2, 3]); var m := ArrayMesh.new(); m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a); return m
func _add(mesh: Mesh, mat: Material, n: int, order: int, layers := 1) -> MultiMesh:
	var m := MultiMesh.new(); m.transform_format = MultiMesh.TRANSFORM_3D; m.use_custom_data = true; m.mesh = mesh; m.instance_count = n; m.visible_instance_count = 0; m.custom_aabb = World.HUGE; var i := MultiMeshInstance3D.new(); i.multimesh = m; i.material_override = mat; i.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; i.sorting_offset = order; i.layers = layers; add_child(i); mat.render_priority = order; return m
func setup() -> void:
	physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; var q := quad(); halo = _add(q, Look.plain("halo"), 400, 4, 3); pools = _add(q, Look.plain("pool"), 80, 1); blobs = _add(q, Look.plain("blob"), 160, 0)
	var s := PlaneMesh.new(); s.size = Vector2.ONE; skids = _add(s, Look.plain("skid"), SKIDS, 0); motes = Motes.new(); add_child(motes); rain = MeshInstance3D.new(); rain_mat = Look.plain("rain"); rain_mat.render_priority = 5; rain.material_override = rain_mat; rain.custom_aabb = World.HUGE; rain.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(rain)
func quality(q: Dictionary) -> void:
	motes.setup(_add(quad(), Look.plain("mote"), q.particles, 3), q.particles); var n: int = q.rain; var v := PackedVector3Array(); var u := PackedVector2Array(); var ix := PackedInt32Array(); v.resize(n * 4); u.resize(n * 4); ix.resize(n * 6)
	for i in n:
		var b := i * 4; v[b] = Vector3(-0.5, 0, 0); v[b + 1] = Vector3(0.5, 0, 0); v[b + 2] = Vector3(0.5, 1, 0); v[b + 3] = Vector3(-0.5, 1, 0); u[b] = Vector2(0, 0); u[b + 1] = Vector2(1, 0); u[b + 2] = Vector2(1, 1); u[b + 3] = Vector2(0, 1)
		var k := i * 6; ix[k] = b; ix[k + 1] = b + 1; ix[k + 2] = b + 2; ix[k + 3] = b; ix[k + 4] = b + 2; ix[k + 5] = b + 3
	var a := []; a.resize(Mesh.ARRAY_MAX); a[Mesh.ARRAY_VERTEX] = v; a[Mesh.ARRAY_TEX_UV] = u; a[Mesh.ARRAY_INDEX] = ix; var m := ArrayMesh.new(); m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a); rain.mesh = m
func update_rain(v: Vector3, on: bool) -> void: _wind = _wind.lerp(v, 0.2); rain_mat.set_shader_parameter("rel", _wind); rain.visible = on
func mark(w: int, at: Vector3, dir: Vector2, a: float) -> void:
	if a < 0.08: _last[w] = null; return
	var p := at + Vector3(0, 0.016, 0); var l = _last[w]
	if l == null: _last[w] = [p, a]; return
	var d: Vector3 = p - l[0]; d.y = 0; var n := d.length_squared()
	if n < 0.05: return
	if n > 9: _last[w] = [p, a]; return
	var len := sqrt(n); var z := d / len; var x := Vector3(z.z, 0, -z.x); var wide := 0.2 * maxf(0.55, absf(z.x * dir.x + z.z * dir.y)); skids.set_instance_transform(_skid, Transform3D(Basis(x * wide, Vector3.UP, z * (len + 0.03)), (p + l[0]) / 2)); skids.set_instance_custom_data(_skid, Color(l[1], a, 0, 0)); _skid = (_skid + 1) % SKIDS; skids.visible_instance_count = maxi(skids.visible_instance_count, _skid if _skid else SKIDS); _last[w] = [p, a]
func clear() -> void: skids.visible_instance_count = 0; _skid = 0; _last = [null, null, null, null]
