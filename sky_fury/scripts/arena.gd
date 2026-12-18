extends Node3D
## Continuous 1.2 km x 1.2 km original arena.

signal building_fractured(center: Vector3, size: Vector3, material_name: String)
signal vehicle_exploded(position: Vector3)
signal tree_snapped(position: Vector3)

const BUILDING = preload("res://scripts/building.gd")
const VEHICLE = preload("res://scripts/vehicle.gd")
const TREE = preload("res://scripts/tree.gd")
const WORLD_SIZE := 1200.0

var quality := 1
var height_image: Image
var height_size := 256
var terrain_segments := 48
var height_grid := PackedFloat32Array()
var height_grid_ready := false
var terrain_mesh: MeshInstance3D
var terrain_material: ShaderMaterial
var grass_material: ShaderMaterial
var sun: DirectionalLight3D
var world_environment: WorldEnvironment
var environment: Environment
var sky_material: ProceduralSkyMaterial
var water: MeshInstance3D
var buildings: Array = []
var trees: Array = []
var vehicles: Array = []
var race_rings: Array = []
var weather := "clear"
var time_of_day := "golden"
var shock_time := 0.0
var rng := RandomNumberGenerator.new()
var city_root: Node3D
var nature_root: Node3D
var landmark_root: Node3D
var rain: GPUParticles3D
var lightning_timer := 5.0


func build(level: int = 1) -> void:
	quality = clampi(level, 0, 2)
	terrain_segments = 48 if quality == 0 else (72 if quality == 1 else 96)
	rng.seed = 0x51F0F1
	_load_heightmap()
	_prepare_height_grid()
	_build_terrain()
	_build_environment()
	_build_water()
	city_root = Node3D.new()
	city_root.name = "CityDistrict"
	add_child(city_root)
	nature_root = Node3D.new()
	nature_root.name = "ForestAndCliffs"
	add_child(nature_root)
	landmark_root = Node3D.new()
	landmark_root.name = "Landmarks"
	add_child(landmark_root)
	_build_city()
	_build_nature()
	_build_landmarks()
	_build_grass()
	_build_weather()
	set_time_of_day(time_of_day)
	set_weather(weather)


func _texture(path: String) -> Texture2D:
	if ResourceLoader.exists(path):
		return load(path) as Texture2D
	return null


func _load_heightmap() -> void:
	var path := "res://assets/generated/terrain/height.png"
	if ResourceLoader.exists(path):
		var texture := _texture(path)
		if texture:
			height_image = texture.get_image()
	if height_image == null or height_image.is_empty():
		height_image = Image.load_from_file(path)
	if height_image == null or height_image.is_empty():
		# Deterministic fallback keeps collision/playability alive if imports are unavailable.
		height_image = Image.create(256, 256, false, Image.FORMAT_RGB8)
		for y in range(256):
			for x in range(256):
				var h := .5 + sin(x * .07) * .08 + cos(y * .09) * .06
				height_image.set_pixel(x, y, Color(h,h,h))
	height_image.convert(Image.FORMAT_RGB8)
	height_size = height_image.get_width()


func _sample_height(x: float, z: float) -> float:
	if height_image == null:
		return 0.0
	var u := clampf((x + WORLD_SIZE * .5) / WORLD_SIZE, 0.0, .9999)
	var v := clampf((z + WORLD_SIZE * .5) / WORLD_SIZE, 0.0, .9999)
	var px := int(u * height_size)
	var py := int(v * height_size)
	var h := height_image.get_pixel(px, py).r
	return (h - .5) * 70.0


func _prepare_height_grid() -> void:
	height_grid_ready = false
	height_grid.resize((terrain_segments + 1) * (terrain_segments + 1))
	var step := WORLD_SIZE / terrain_segments
	for z_index in range(terrain_segments + 1):
		for x_index in range(terrain_segments + 1):
			var x := -WORLD_SIZE * .5 + x_index * step
			var z := -WORLD_SIZE * .5 + z_index * step
			height_grid[z_index * (terrain_segments + 1) + x_index] = _sample_height(x, z)
	height_grid_ready = true


func get_height(x: float, z: float) -> float:
	if not height_grid_ready or height_grid.is_empty():
		return _sample_height(x, z)
	# Interpolate the same triangles used by the render mesh and collision shape.
	var step := WORLD_SIZE / terrain_segments
	var gx := clampf((x + WORLD_SIZE * .5) / step, 0.0, terrain_segments)
	var gz := clampf((z + WORLD_SIZE * .5) / step, 0.0, terrain_segments)
	var ix := mini(int(floor(gx)), terrain_segments - 1)
	var iz := mini(int(floor(gz)), terrain_segments - 1)
	var tx := gx - ix
	var tz := gz - iz
	var stride := terrain_segments + 1
	var a := height_grid[iz * stride + ix]
	var b := height_grid[iz * stride + ix + 1]
	var c := height_grid[(iz + 1) * stride + ix]
	var d := height_grid[(iz + 1) * stride + ix + 1]
	if tx + tz <= 1.0:
		return a + tx * (b - a) + tz * (c - a)
	return b * (1.0 - tz) + d * (tx + tz - 1.0) + c * (1.0 - tx)


func _build_terrain() -> void:
	var segments := terrain_segments
	var vertices := PackedVector3Array()
	var normals := PackedVector3Array()
	var uvs := PackedVector2Array()
	var colors := PackedColorArray()
	var indices := PackedInt32Array()
	var step := WORLD_SIZE / segments
	for z_index in range(segments + 1):
		for x_index in range(segments + 1):
			var x := -WORLD_SIZE * .5 + x_index * step
			var z := -WORLD_SIZE * .5 + z_index * step
			var y := get_height(x,z)
			vertices.append(Vector3(x,y,z))
			var dx := get_height(x + 1,z) - get_height(x - 1,z)
			var dz := get_height(x,z + 1) - get_height(x,z - 1)
			normals.append(Vector3(-dx,2.0,-dz).normalized())
			uvs.append(Vector2(x / 12.0,z / 12.0))
			var tint := Color(.55,.72,.48).lerp(Color(.55,.50,.42),clampf((y + 20) / 60,0,1))
			colors.append(tint)
	for z_index in range(segments):
		for x_index in range(segments):
			var a := z_index * (segments + 1) + x_index
			var b := a + 1
			var c := a + segments + 1
			var d := c + 1
			# Godot uses clockwise front faces; keep mesh and collision normals upward.
			indices.append_array(PackedInt32Array([a,b,c,b,d,c]))
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = vertices
	arrays[Mesh.ARRAY_NORMAL] = normals
	arrays[Mesh.ARRAY_TEX_UV] = uvs
	arrays[Mesh.ARRAY_COLOR] = colors
	arrays[Mesh.ARRAY_INDEX] = indices
	var mesh := ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,arrays)
	terrain_material = ShaderMaterial.new()
	terrain_material.shader = load("res://shaders/terrain.gdshader")
	for key in ["grass","rock","sand"]:
		var albedo := _texture("res://assets/generated/terrain/%s/albedo.png" % key)
		var normal := _texture("res://assets/generated/terrain/%s/normal.png" % key)
		var roughness := _texture("res://assets/generated/terrain/%s/roughness.png" % key)
		if albedo:
			terrain_material.set_shader_parameter(key + "_albedo",albedo)
		if normal and key != "sand":
			terrain_material.set_shader_parameter(key + "_normal",normal)
		if roughness and key != "sand":
			terrain_material.set_shader_parameter(key + "_roughness",roughness)
	terrain_mesh = MeshInstance3D.new()
	terrain_mesh.name = "SculptedTerrain"
	terrain_mesh.mesh = mesh
	terrain_mesh.material_override = terrain_material
	add_child(terrain_mesh)
	var body := StaticBody3D.new()
	body.name = "TerrainCollision"
	body.collision_layer = 1
	body.collision_mask = 0
	var collision := CollisionShape3D.new()
	var shape := ConcavePolygonShape3D.new()
	var faces := PackedVector3Array()
	for i in range(0,indices.size(),3):
		faces.append(vertices[indices[i]])
		faces.append(vertices[indices[i+1]])
		faces.append(vertices[indices[i+2]])
	shape.set_faces(faces)
	collision.shape = shape
	body.add_child(collision)
	add_child(body)


func _build_environment() -> void:
	world_environment = WorldEnvironment.new()
	environment = Environment.new()
	environment.background_mode = Environment.BG_SKY
	sky_material = ProceduralSkyMaterial.new()
	sky_material.sky_top_color = Color(.08,.20,.46)
	sky_material.sky_horizon_color = Color(.72,.48,.30)
	sky_material.ground_bottom_color = Color(.08,.10,.14)
	sky_material.ground_horizon_color = Color(.42,.32,.28)
	sky_material.sun_angle_max = 18.0
	sky_material.sun_curve = .12
	var sky := Sky.new()
	sky.sky_material = sky_material
	environment.sky = sky
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
	environment.ambient_light_energy = .72
	environment.reflected_light_source = Environment.REFLECTION_SOURCE_SKY
	environment.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	environment.tonemap_exposure = 1.05
	environment.glow_enabled = true
	environment.glow_intensity = .65
	environment.glow_bloom = .08
	environment.fog_enabled = true
	environment.fog_light_color = Color(.42,.48,.58)
	environment.fog_density = .0018
	environment.ssao_enabled = quality >= 2
	environment.ssao_radius = 1.4
	environment.adjustment_enabled = true
	environment.adjustment_saturation = 1.08
	environment.adjustment_contrast = 1.06
	world_environment.environment = environment
	add_child(world_environment)
	sun = DirectionalLight3D.new()
	sun.name = "Sun"
	sun.rotation_degrees = Vector3(-52,-35,0)
	sun.light_color = Color(1.0,.78,.52)
	sun.light_energy = 1.25
	sun.shadow_enabled = true
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_4_SPLITS
	sun.directional_shadow_max_distance = 180.0
	add_child(sun)


func configure_camera(camera: Camera3D) -> void:
	# Godot 4.8 stores depth of field on camera attributes, not Environment.
	var attributes := CameraAttributesPractical.new()
	attributes.dof_blur_far_enabled = quality >= 2
	attributes.dof_blur_far_distance = 45.0
	camera.attributes = attributes


func _build_water() -> void:
	var plane := PlaneMesh.new()
	plane.size = Vector2(1700,1700)
	plane.subdivide_width = 24 if quality < 2 else 48
	plane.subdivide_depth = 24 if quality < 2 else 48
	water = MeshInstance3D.new()
	water.name = "LakeAndCoast"
	water.mesh = plane
	water.position.y = -18.0
	var mat := ShaderMaterial.new()
	mat.shader = load("res://shaders/water.gdshader")
	water.material_override = mat
	add_child(water)


func _build_city() -> void:
	var count := 10 if quality == 0 else (18 if quality == 1 else 28)
	var placed := 0
	var attempts := 0
	while placed < count and attempts < 150:
		attempts += 1
		var x := rng.randf_range(-205,205)
		var z := rng.randf_range(-205,205)
		if Vector2(x,z).length() < 30 or (x > 170 and z < -120):
			continue
		var width := rng.randf_range(12,24)
		var depth := rng.randf_range(12,24)
		var height := rng.randf_range(9,36)
		var building = BUILDING.new()
		building.setup(Vector3(width,height,depth),"glass" if placed % 4 == 0 else "concrete",placed + 100)
		building.position = Vector3(x,get_height(x,z) + height * .5,z)
		building.fractured.connect(_on_building_fractured)
		city_root.add_child(building)
		buildings.append(building)
		placed += 1
	# Asphalt roads and lane markings make the district readable from the air.
	for i in range(-2,3):
		_road(Vector3(i * 82,0,0),Vector3(10,.08,440))
		_road(Vector3(0,0,i * 82),Vector3(440,.08,10))
	for i in range(7):
		_spawn_vehicle(Vector3(rng.randf_range(-150,150),0,rng.randf_range(-150,150)),i)
	for i in range(12):
		_spawn_street_lamp(Vector3(-190 + i * 34,0,-210))


func _road(position_value: Vector3, size_value: Vector3) -> void:
	var road := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size_value
	road.mesh = mesh
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(.055,.065,.075)
	mat.roughness = .82
	road.material_override = mat
	road.position = Vector3(position_value.x,get_height(position_value.x,position_value.z) + .06,position_value.z)
	city_root.add_child(road)
	var marking := MeshInstance3D.new()
	var mm := BoxMesh.new()
	mm.size = Vector3(size_value.x * .08,.025,size_value.z * .92) if size_value.z > size_value.x else Vector3(size_value.x * .92,.025,size_value.z * .08)
	marking.mesh = mm
	var mark_mat := StandardMaterial3D.new()
	mark_mat.albedo_color = Color(.85,.72,.30)
	mark_mat.emission_enabled = true
	mark_mat.emission = Color(.35,.25,.08)
	marking.material_override = mark_mat
	marking.position = road.position + Vector3.UP * .07
	city_root.add_child(marking)


func _spawn_vehicle(position_value: Vector3, index: int) -> void:
	var car = VEHICLE.new()
	var colors := [Color(.65,.12,.08),Color(.12,.30,.65),Color(.75,.65,.18),Color(.18,.45,.32)]
	car.setup(colors[index % colors.size()])
	car.position = Vector3(position_value.x,get_height(position_value.x,position_value.z) + 1.0,position_value.z)
	car.rotation.y = rng.randf_range(-PI,PI)
	car.exploded.connect(_on_vehicle_exploded)
	city_root.add_child(car)
	vehicles.append(car)


func _spawn_street_lamp(position_value: Vector3) -> void:
	var root := Node3D.new()
	root.position = Vector3(position_value.x,get_height(position_value.x,position_value.z),position_value.z)
	var pole := MeshInstance3D.new()
	var pm := CylinderMesh.new()
	pm.top_radius = .07
	pm.bottom_radius = .11
	pm.height = 5.0
	pole.mesh = pm
	pole.position.y = 2.5
	root.add_child(pole)
	var lamp := OmniLight3D.new()
	lamp.position.y = 5.0
	lamp.light_color = Color(1.0,.65,.28)
	lamp.light_energy = .65
	lamp.omni_range = 12.0
	root.add_child(lamp)
	city_root.add_child(root)


func _build_nature() -> void:
	var tree_count := 28 if quality == 0 else (55 if quality == 1 else 90)
	for i in range(tree_count):
		var x := rng.randf_range(-550,550)
		var z := rng.randf_range(-550,550)
		if absf(x) < 230 and absf(z) < 230:
			continue
		if get_height(x,z) < -14:
			continue
		var tree = TREE.new()
		tree.setup(rng.randf_range(5,10),i + 500)
		tree.position = Vector3(x,get_height(x,z),z)
		tree.snapped.connect(_on_tree_snapped)
		nature_root.add_child(tree)
		trees.append(tree)
	# Bushes and flowers are small original meshes, with distance LOD.
	for i in range(45 if quality > 0 else 20):
		var x := rng.randf_range(-500,500)
		var z := rng.randf_range(-500,500)
		var bush := MeshInstance3D.new()
		var sphere := SphereMesh.new()
		sphere.radius = rng.randf_range(.35,.8)
		sphere.height = sphere.radius * 1.3
		sphere.radial_segments = 7
		sphere.rings = 4
		bush.mesh = sphere
		var mat := StandardMaterial3D.new()
		mat.albedo_color = Color(.10,.32,.12) if i % 3 else Color(.65,.18,.35)
		bush.material_override = mat
		bush.position = Vector3(x,get_height(x,z) + .35,z)
		nature_root.add_child(bush)


func _build_landmarks() -> void:
	# Ruined temple.
	var temple := Node3D.new()
	temple.position = Vector3(-360,get_height(-360,280),280)
	for i in range(6):
		var pillar := MeshInstance3D.new()
		var pm := CylinderMesh.new()
		pm.top_radius = .65
		pm.bottom_radius = .85
		pm.height = 9.0 - (i % 3) * 1.8
		pillar.mesh = pm
		pillar.material_override = _stone_material()
		pillar.position = Vector3((i - 2.5) * 3.0,pm.height * .5,0)
		temple.add_child(pillar)
	var roof := MeshInstance3D.new()
	var rm := BoxMesh.new()
	rm.size = Vector3(22,1.0,8)
	roof.mesh = rm
	roof.material_override = _stone_material()
	roof.position.y = 8.0
	roof.rotation.z = .08
	temple.add_child(roof)
	landmark_root.add_child(temple)
	# Rooftop arena and floating rock islands for aerial fights.
	for i in range(5 if quality > 0 else 3):
		var x := -260.0 + i * 130.0
		var z := 310.0 + (i % 2) * 90.0
		var island := MeshInstance3D.new()
		var rock := CylinderMesh.new()
		rock.top_radius = 18.0 - i
		rock.bottom_radius = 8.0
		rock.height = 7.0
		rock.radial_segments = 9
		island.mesh = rock
		island.material_override = _stone_material()
		island.position = Vector3(x,55.0 + i * 12.0,z)
		landmark_root.add_child(island)
		var collision := StaticBody3D.new()
		var cs := CollisionShape3D.new()
		var shape := CylinderShape3D.new()
		shape.radius = rock.top_radius
		shape.height = rock.height
		cs.shape = shape
		collision.add_child(cs)
		collision.position = island.position
		landmark_root.add_child(collision)
	# A waterfall mesh at the cliff lake edge.
	var fall := MeshInstance3D.new()
	var fm := BoxMesh.new()
	fm.size = Vector3(5,28,.5)
	fall.mesh = fm
	var water_mat := StandardMaterial3D.new()
	water_mat.albedo_color = Color(.35,.70,.85,.65)
	water_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	water_mat.emission_enabled = true
	water_mat.emission = Color(.08,.25,.35)
	fall.material_override = water_mat
	fall.position = Vector3(265,get_height(265,-240) + 10,-240)
	landmark_root.add_child(fall)


func _stone_material() -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(.36,.37,.38)
	mat.roughness = .9
	if ResourceLoader.exists("res://assets/generated/terrain/rock/albedo.png"):
		mat.albedo_texture = load("res://assets/generated/terrain/rock/albedo.png")
	return mat


func _build_grass() -> void:
	grass_material = ShaderMaterial.new()
	grass_material.shader = load("res://shaders/grass.gdshader")
	var amount := 500 if quality == 0 else (1100 if quality == 1 else 2200)
	var particles := GPUParticles3D.new()
	particles.name = "WindGrass"
	particles.amount = amount
	particles.lifetime = 12.0
	particles.preprocess = 12.0
	particles.local_coords = false
	particles.position = Vector3(0,0,0)
	var pm := ParticleProcessMaterial.new()
	pm.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_BOX
	pm.emission_box_extents = Vector3(420,1,420)
	pm.direction = Vector3.UP
	pm.spread = 10.0
	pm.gravity = Vector3.ZERO
	pm.initial_velocity_min = .01
	pm.initial_velocity_max = .04
	pm.scale_min = .5
	pm.scale_max = 1.4
	particles.process_material = pm
	var blade := QuadMesh.new()
	blade.size = Vector2(.10,.65)
	blade.material = grass_material
	particles.draw_pass_1 = blade
	particles.emitting = true
	add_child(particles)


func _build_weather() -> void:
	rain = GPUParticles3D.new()
	rain.name = "StormRain"
	rain.amount = 900 if quality > 0 else 350
	rain.lifetime = 2.0
	rain.local_coords = false
	rain.position = Vector3(0,80,0)
	var pm := ParticleProcessMaterial.new()
	pm.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_BOX
	pm.emission_box_extents = Vector3(500,5,500)
	pm.direction = Vector3.DOWN
	pm.spread = 3.0
	pm.gravity = Vector3(0,-22,0)
	pm.initial_velocity_min = 15
	pm.initial_velocity_max = 25
	pm.scale_min = .03
	pm.scale_max = .08
	rain.process_material = pm
	var drop := BoxMesh.new()
	drop.size = Vector3(.025,.8,.025)
	var drop_mat := StandardMaterial3D.new()
	drop_mat.albedo_color = Color(.45,.65,.85,.45)
	drop_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	drop_mat.emission_enabled = true
	drop_mat.emission = Color(.10,.20,.35)
	drop.material = drop_mat
	rain.draw_pass_1 = drop
	rain.emitting = false
	add_child(rain)


func set_time_of_day(preset: String) -> void:
	time_of_day = preset
	if not sky_material or not sun:
		return
	match preset:
		"dawn":
			sky_material.sky_top_color = Color(.16,.20,.42)
			sky_material.sky_horizon_color = Color(.95,.48,.30)
			sun.rotation_degrees = Vector3(-18,-70,0)
			sun.light_color = Color(1.0,.52,.32)
		"noon":
			sky_material.sky_top_color = Color(.08,.32,.72)
			sky_material.sky_horizon_color = Color(.65,.78,.90)
			sun.rotation_degrees = Vector3(-82,-20,0)
			sun.light_color = Color(1.0,.95,.82)
		"night":
			sky_material.sky_top_color = Color(.008,.015,.055)
			sky_material.sky_horizon_color = Color(.06,.08,.18)
			sun.rotation_degrees = Vector3(-35,130,0)
			sun.light_color = Color(.35,.48,1.0)
			sun.light_energy = .28
		_:
			sky_material.sky_top_color = Color(.08,.20,.46)
			sky_material.sky_horizon_color = Color(.72,.48,.30)
			sun.rotation_degrees = Vector3(-52,-35,0)
			sun.light_color = Color(1.0,.78,.52)
			sun.light_energy = 1.25


func set_weather(preset: String) -> void:
	weather = preset
	if rain:
		rain.emitting = preset == "storm"
	if environment:
		environment.fog_density = .006 if preset == "storm" else (.003 if preset == "overcast" else .0018)
		environment.fog_light_color = Color(.20,.24,.30) if preset == "storm" else Color(.42,.48,.58)
	if sun:
		sun.light_energy = .35 if preset == "storm" else ( .75 if preset == "overcast" else 1.25)


func apply_shockwave(position_value: Vector3, strength: float) -> void:
	if grass_material:
		grass_material.set_shader_parameter("shock_center",position_value)
		grass_material.set_shader_parameter("shock_strength",clampf(strength,0,3))
	shock_time = 1.0


func _process(delta: float) -> void:
	if shock_time > 0.0:
		shock_time = maxf(0.0,shock_time - delta)
		if grass_material:
			grass_material.set_shader_parameter("shock_strength",shock_time * 1.8)
	if weather == "storm":
		lightning_timer -= delta
		if lightning_timer <= 0.0:
			lightning_timer = rng.randf_range(4,10)
			if sun:
				sun.light_energy = 4.0
				var timer := get_tree().create_timer(.12)
				timer.timeout.connect(_restore_lightning)
	# Distance LOD for vegetation and small city details.
	var camera := get_viewport().get_camera_3d()
	if camera:
		for tree in trees:
			if is_instance_valid(tree):
				tree.visible = tree.global_position.distance_squared_to(camera.global_position) < 260.0 * 260.0


func _restore_lightning() -> void:
	if sun:
		sun.light_energy = .35


func _on_building_fractured(center: Vector3, size: Vector3, material_name: String) -> void:
	building_fractured.emit(center,size,material_name)


func _on_vehicle_exploded(position_value: Vector3) -> void:
	vehicle_exploded.emit(position_value)


func _on_tree_snapped(position_value: Vector3) -> void:
	tree_snapped.emit(position_value)


func create_race_rings() -> void:
	for ring in race_rings:
		if is_instance_valid(ring):
			ring.queue_free()
	race_rings.clear()
	for i in range(12):
		var angle := float(i) * TAU / 12.0
		var ring := MeshInstance3D.new()
		var torus := TorusMesh.new()
		torus.inner_radius = 2.2
		torus.outer_radius = 2.8
		torus.rings = 24
		torus.ring_segments = 8
		ring.mesh = torus
		var mat := StandardMaterial3D.new()
		mat.albedo_color = Color(.15,.85,1.0)
		mat.emission_enabled = true
		mat.emission = mat.albedo_color
		mat.emission_energy_multiplier = 3.0
		ring.material_override = mat
		ring.position = Vector3(sin(angle) * 170,35 + sin(angle * 2) * 18,cos(angle) * 170)
		ring.rotation_degrees.x = 90
		landmark_root.add_child(ring)
		race_rings.append(ring)
