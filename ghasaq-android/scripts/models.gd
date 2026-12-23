class_name Models
## Reads the baked models. A model is a set of parts, a part is a mesh with its materials.
static var book: Dictionary; static var files := {}
static func start() -> void: book = JSON.parse_string(FileAccess.get_file_as_string("res://models/models.json"))
static func part(name: String, id: String, tint = null, skip: Array = []) -> ArrayMesh:
	if not files.has(name): files[name] = FileAccess.get_file_as_bytes("res://models/%s.bin" % name)
	var list: Array = book[name].parts[id].filter(func(s): return not skip.has(s.fam))
	if list.is_empty(): return null
	var m := MeshBin.build(files[name], list)
	for i in list.size(): m.surface_set_material(i, Look.of(list[i], tint))
	return m
static func done(name: String) -> void: files.erase(name)
static func box(name: String, id := "lod0") -> AABB:
	var a := AABB(); var first := true
	for s in book[name].parts[id]:
		var b := AABB(Vector3(s.box[0], s.box[1], s.box[2]), Vector3(s.box[3] - s.box[0], s.box[4] - s.box[1], s.box[5] - s.box[2]))
		a = b if first else a.merge(b); first = false
	return a
