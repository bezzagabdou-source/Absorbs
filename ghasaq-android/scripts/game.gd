extends Node3D
## GHASAQ: the conductor. Loads the city, runs the car, cameras, weather, missions and menus.
var mode := "load"; var world: World; var skies: Skies; var fx: Effects; var missions: Missions; var sound: Sound; var input: Controls; var ui: Ui; var traffic: Traffic; var crowd: Crowd; var car: RaceCar; var model: CarModel; var models := {}; var cam := Camera3D.new(); var mirror := SubViewport.new(); var mirror_cam := Camera3D.new(); var probe := ReflectionProbe.new(); var post: ShaderMaterial; var ao: MeshInstance3D; var _wetlens := 0.0
var tier := "medium"; var q: Dictionary; var view := 0; var ready_ := false; var pos := Vector3.ZERO; var basis_ := Basis(); var spot := Vector2.ZERO; var spot_yaw := 0.0; var held := true; var steps := 0
var _cam_pos := Vector3.ZERO; var _cam_yaw := 0.0; var _orbit := {"yaw": 2.4, "pitch": 0.13, "dist": 6.4, "idle": 0.0}; var _fov := 58.0; var _intro := 0.0; var _sway := -1.0; var _sway_v := 0.0; var _lamps := 0.0; var _brake := 0.0; var _upside := 0.0; var _drift := 0.0; var _bank := 0.0; var _prev_cam := Vector3.ZERO; var _probe_at := Vector3.INF; var _frame := 0; var _drag := -1; var _pinch := {}
func _ready() -> void:
	get_tree().quit_on_go_back = false; process_physics_priority = -1; Engine.max_fps = 60 if OS.has_feature("mobile") else 0; Store.read(); tier = guess() if Store.data.tier == "auto" else String(Store.data.tier); if OS.has_environment("TIER"): tier = OS.get_environment("TIER")
	q = Data.QUALITY[tier]; ui = Ui.new(); ui.game = self; add_child(ui); ui.build(); input = Controls.new(); add_child(input); input.action.connect(_action); await _load(); 
func guess() -> String:
	if not OS.has_feature("mobile"): return "high"
	var gb: float = OS.get_memory_info().get("physical", 4e9) / 1e9; var n := OS.get_processor_count(); return "low" if gb < 3.2 or n < 6 else "high" if gb > 7.0 and n >= 8 else "medium"
func _step(p: float, t: String) -> void:
	if OS.has_environment("SHOT"): print("[load] %.2f %d ms %s" % [p, Time.get_ticks_msec(), t])
	ui.progress(p, t); await get_tree().process_frame
func _load() -> void:
	await _step(0.02, "تشغيل محرك الرسوم"); await get_tree().process_frame; Look.start(); Models.start(); _pipes(); await _step(0.05, "السماء والضوء"); skies = Skies.new(); add_child(skies); skies.setup(); skies.change(Store.data.time, Store.data.weather, true); cam.environment = skies.env; mirror_cam.environment = skies.plain
	await _step(0.08, "رسم خريطة المدينة"); world = World.new(); add_child(world); world.read(); await _step(0.13, "الشوارع"); world.build_ground(mirror.get_texture()); await _step(0.18, "اللوحات والأضواء"); world.build_signs(); world.build_lamps(); var l := world.types(); var at := Time.get_ticks_msec()
	for i in l.size():
		world.build_kind(l[i]); if Time.get_ticks_msec() - at > 30: await _step(0.2 + 0.5 * i / l.size(), "المباني والأشجار"); at = Time.get_ticks_msec()
	await _step(0.72, "سيارتك"); _find_spot(); await swap(String(Store.data.car) if Store.data.owned.has(Store.data.car) else "hatch"); await _step(0.78, "حركة السير"); traffic = Life.traffic(world, 34); traffic.horn.connect(func(x: float, z: float): var d := Vector2(x, z).distance_to(Vector2(pos.x, pos.z)); if d < 60: sound.play("horn", 0.4 * (1 - d / 60), 1.12))
	await _step(0.84, "سكان المدينة"); crowd = Life.crowd(world, 60); await _step(0.9, "الأصوات"); sound = Sound.new(); add_child(sound); sound.setup(); fx = Effects.new(); add_child(fx); fx.setup(); missions = Missions.new(); add_child(missions); missions.setup(world); missions.start_at.connect(func(p: Vector2, t: Vector2): place(p, atan2(t.x, t.y))); missions.event.connect(_mission_event); missions.ended.connect(func(r: Dictionary): mode = "pause"; input.enabled = false; input.release(); ui.result(r)); set_tier(tier); fx.quality(q)
	for id in Data.CARS.map(func(c): return c.id): if not models.has(id): await _step(0.92, "المرآب"); _model(id)
	await _step(0.97, "تجهيز الإضاءة"); traffic.update(0, Vector2(pos.x, pos.z), Vector2(0, 1), 0, density("traffic"), true); crowd.update(0, Vector2(pos.x, pos.z), Vector2(0, 1), 0, Vector2(1, 2), density("people"), true); menu(); ready_ = true
	for i in (3 if OS.has_environment("SHOT") else 12): await get_tree().process_frame; if OS.has_environment("SHOT"): print("[frame] ", Time.get_ticks_msec())
	ui.progress(1, "جاهز"); ui.loaded()
	if OS.has_environment("SHOT") and ResourceLoader.exists("res://scripts/shots.gd"): var t = load("res://scripts/shots.gd").new(); add_child(t); t.run(self)
func _pipes() -> void:
	cam.cull_mask = 1; cam.near = 0.1; cam.far = 2400; cam.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; add_child(cam); cam.current = true; get_viewport().positional_shadow_atlas_size = 0
	mirror.size = Vector2i(512, 288); mirror.use_hdr_2d = true; mirror.render_target_update_mode = SubViewport.UPDATE_DISABLED; mirror.positional_shadow_atlas_size = 0; mirror.msaa_3d = Viewport.MSAA_DISABLED; add_child(mirror); mirror_cam.cull_mask = 2; mirror_cam.near = 0.2; mirror_cam.far = 900; mirror_cam.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; mirror.add_child(mirror_cam); mirror_cam.current = true
	probe.size = Vector3(26, 16, 26); probe.box_projection = false; probe.update_mode = ReflectionProbe.UPDATE_ONCE; probe.cull_mask = 2; probe.max_distance = 260; probe.enable_shadows = false; probe.ambient_mode = ReflectionProbe.AMBIENT_DISABLED; probe.reflection_mask = 4; probe.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; add_child(probe); probe.visible = false
	var l := CanvasLayer.new(); l.layer = 0; add_child(l); var r := ColorRect.new(); r.set_anchors_preset(Control.PRESET_FULL_RECT); r.mouse_filter = Control.MOUSE_FILTER_IGNORE; post = ShaderMaterial.new(); post.shader = load("res://shaders/post.gdshader"); r.material = post; l.add_child(r)
	ao = MeshInstance3D.new(); ao.mesh = Effects.quad(); var am := ShaderMaterial.new(); am.shader = load("res://shaders/ao.gdshader"); am.render_priority = -20; ao.material_override = am; ao.custom_aabb = World.HUGE; ao.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; ao.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF; ao.sorting_offset = 5000; ao.visible = false; add_child(ao)
func set_tier(t: String) -> void:
	tier = t; q = Data.QUALITY[t]; var v := get_viewport(); v.msaa_3d = q.msaa; v.scaling_3d_scale = q.scale; ao.visible = q.get("ao", false); skies.quality(q); world.scatter.set_limits(q.shadow_far, q.lod, q.far / 900.0, true); _gov = {"t": 0.0, "ms": [], "trial": 0.0, "from": q.scale, "wait": 6.0, "calm": 0.0, "stuck": false}; if model: apply_paint(Store.data.paint[model.spec.id])
func _model(id: String) -> CarModel:
	if not models.has(id): var m := CarModel.new(); m.setup(Data.car(id)); m.visible = false; add_child(m); models[id] = m
	return models[id]
func swap(id: String) -> void:
	var m := _model(id); if model: model.visible = false
	model = m; m.visible = true; apply_paint(Store.data.paint[id]); if car: car.queue_free()
	car = RaceCar.new(); for p in CarModel.shapes(m.spec): var s := CollisionShape3D.new(); var c := ConvexPolygonShape3D.new(); c.points = p; s.shape = c; car.add_child(s)
	var pm := PhysicsMaterial.new(); pm.friction = 0.22; pm.bounce = 0.08; car.physics_material_override = pm; world.add_child(car); car.configure(world.city, m.spec, m.meta.wheels); place(spot, spot_yaw)
func apply_paint(id: String) -> void: model.paint(Data.paint(id), q.coat)
func _find_spot() -> void:
	for e in world.plan.edges: if int(e.a) == 45 and int(e.axis) == 0: var s := Missions.along(Missions.line(e, true), e.len * 0.6); spot = s.p + Vector2(-s.t.y, s.t.x) * 1.9; spot_yaw = atan2(s.t.x, s.t.y)
func place(p: Vector2, yaw: float) -> void:
	if traffic: traffic.clear(p.x, p.y, 4.5)
	car.reset_pose(p.x, p.y, yaw, 0.1); if fx: fx.clear()
	pos = Vector3(p.x, 0.1, p.y); basis_ = Basis(Vector3.UP, yaw); _cam_yaw = yaw; _cam_pos = Vector3(p.x - sin(yaw) * 6.4, 2.2, p.y - cos(yaw) * 6.4); _probe_at = Vector3.INF
func reset() -> void:
	var r := world.city.nearest_road(pos.x, pos.z); var y := car.yaw(); var t: Vector2 = r.t; var s := 1.0 if sin(y) * t.x + cos(y) * t.y >= 0 else -1.0; place(r.p + Vector2(-t.y, t.x) * 2.4 * s, atan2(t.x * s, t.y * s)); _upside = 0
# ---------------------------------------------------------------- modes
func menu() -> void:
	missions.stop(); mode = "menu"; input.enabled = false; input.release(); ui.browse = Store.data.car; if model.spec.id != Store.data.car: swap(Store.data.car)
	place(spot, spot_yaw); _orbit.yaw = 0.62; _orbit.pitch = 0.005; _orbit.dist = 6.3; ui.show_view("menu")
func garage() -> void: mode = "garage"; ui.browse = model.spec.id; _orbit.dist = 6.2; _orbit.yaw = 0.75; _orbit.pitch = 0.16; ui.show_view("garage")
func drive() -> void:
	if model.spec.id != Store.data.car: swap(Store.data.car)
	if mode != "pause": sound.play("start", 0.6)
	missions.stop(); mode = "drive"; input.release(); input.enabled = true; _cam_yaw = car.yaw(); if _cam_pos.distance_to(pos) > 14: _cam_pos = pos - basis_.z * 6.5 + Vector3(0, 2.2, 0)
	ui.show_view("hud"); ui.tips(); model.set_doors(0)
func mission(m: Dictionary) -> void: drive(); missions.begin(m); ui.message(m.name, m.desc, 2.6)
func pause() -> void: if mode == "drive": mode = "pause"; input.enabled = false; input.release(); sound.horn(false); ui.show_view("pause")
func resume() -> void: mode = "drive"; input.release(); input.enabled = true; ui.show_view("hud")
func next_cam() -> void: view = (view + 1) % 3; if view == 0: _cam_pos = pos - basis_.z * 6 + Vector3(0, 2, 0)
func weather() -> void: skies.change(Store.data.time, Store.data.weather); _probe_at = Vector3.INF
func _action(a: String) -> void:
	if not ready_: return
	if a == "pause":
		if mode == "drive": pause()
		elif mode == "pause" and ui.current == "pause": resume()
		else: ui.back()
		return
	if a == "horn_off": sound.horn(false); return
	if mode != "drive": return
	match a:
		"camera": next_cam()
		"reset": reset()
		"horn": sound.horn(true)
		"time": Store.data.time = {"sunset": "night", "night": "day", "day": "sunset"}[Store.data.time]; Store.write(); weather()
		"weather": Store.data.weather = "clear" if Store.data.weather == "rain" else "rain"; Store.write(); weather()
func _notification(what: int) -> void:
	if not ready_: return
	if what == NOTIFICATION_WM_GO_BACK_REQUEST: _action("pause")
	elif what == NOTIFICATION_APPLICATION_PAUSED or what == NOTIFICATION_WM_WINDOW_FOCUS_OUT and OS.has_feature("mobile"): pause(); sound.mute(true)
	elif what == NOTIFICATION_APPLICATION_RESUMED or what == NOTIFICATION_WM_WINDOW_FOCUS_IN: sound.mute(false)
func _mission_event(e: String, v: float) -> void:
	match e:
		"tick": ui.message(str(int(v))); sound.play("hit_metal0", 0.5, 1.2)
		"go": ui.message("انطلق"); sound.play("horn", 0.35, 1.3)
		"check": ui.message("✓", "", 0.45); sound.play("hit_glass", 0.35, 1.7)
		"radar": ui.message(str(roundi(v)) + " كم/س", "رادار"); sound.play("hit_glass", 0.35, 1.5)
func _unhandled_input(e: InputEvent) -> void:
	if mode != "menu" and mode != "garage": return
	if e is InputEventScreenTouch:
		if e.pressed: _pinch[e.index] = e.position
		else: _pinch.erase(e.index)
	if e is InputEventScreenDrag:
		if _pinch.size() == 2: var a: Array = _pinch.values(); var d: float = a[0].distance_to(a[1]); _pinch[e.index] = e.position; a = _pinch.values(); _orbit.dist = clampf(_orbit.dist * d / maxf(a[0].distance_to(a[1]), 1), 4.2, 10)
		else: _orbit.yaw -= e.relative.x * 0.006; _orbit.pitch = clampf(_orbit.pitch + e.relative.y * 0.004, 0.005, 0.7)
		_orbit.idle = 0.0
	elif e is InputEventMouseButton and e.pressed and e.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN]: _orbit.dist = clampf(_orbit.dist + (0.4 if e.button_index == MOUSE_BUTTON_WHEEL_DOWN else -0.4), 4.2, 10)
# ---------------------------------------------------------------- simulation
func density(k: String) -> float: return minf(1, float(q[k]) / (34 if k == "traffic" else 60)) * (0.5 if missions and missions.active else 1.0)
func _physics_process(dt: float) -> void:
	if not ready_ or car == null: return
	car.freeze = mode == "pause"; if mode == "pause": return
	var on := mode == "drive"; var go := on and not held; car.set_wet(skies.wet); if go: car.drive(dt, input.throttle, input.brake, input.steer, input.hand)
	else: car.drive(dt, 0, 0, input.steer if on else 0.0, true)
	traffic.step(dt); steps += 1
func _process(dt: float) -> void:
	if not ready_: return
	dt = clampf(dt, 0.001, 0.1); _frame += 1; input.tick(dt); var on := mode == "drive"; held = on and not missions.tick(dt, car); var t := car.get_global_transform_interpolated(); if mode != "pause": pos = t.origin; basis_ = t.basis.orthonormalized()
	if not pos.is_finite() or pos.y < -3: reset()
	if on and car.upright() < 0.35: _upside += dt; if _upside > 2.2: reset()
	if car.upright() >= 0.35: _upside = 0
	model.transform = Transform3D(basis_, pos); model.sync(car); var f := basis_.z; var lit := 1.0 if skies.night > 0.1 or skies.rain > 0.3 else 0.0; _lamps += (lit - _lamps) * minf(1, dt * 4); _brake += ((1.0 if car.get_braking() or input.hand else 0.0) - _brake) * minf(1, dt * 18); model.lights(_lamps, _brake, 1.0 if car.get_reversing() else 0.0); Skies.put(&"g_hl_pos", pos + f * (model.spec.box[4] - 0.1) + Vector3(0, 0.62, 0)); Skies.put(&"g_hl_dir", Vector3(f.x, f.y - 0.055, f.z).normalized()); Skies.put(&"g_hl", _lamps * (0.25 + 0.75 * maxf(skies.night, 0.35)))
	_wetlens += ((skies.rain if mode == "drive" and view != 2 else 0.0) - _wetlens) * minf(1, dt * 1.5); post.set_shader_parameter("drops", _wetlens * (0.35 if q.splits == 1 else 1.0)); post.set_shader_parameter("clock", skies.time)
	_camera(dt, f); skies.under = 0.35 if view == 2 and on else 0.0; skies.tick(0.0 if mode == "pause" else dt); _mirror(); if mode != "pause": _live(dt, f)
	world.scatter.update(cam.global_position, cam.get_frustum(), skies.dir)
	for h in car.take_hits():
		var k: float = h[0]; if h[2] != 2 and k > 30: for i in mini(14, int(k / 7)): fx.motes.emit_one(2, h[1], Vector3(randf_range(-3.5, 3.5), randf() * 4, randf_range(-3.5, 3.5)), randf_range(0.25, 0.65))
		if on: sound.impact(k * 0.3 if h[2] == 2 else k)
	sound.update(dt, car, model.spec, skies.rain, skies.wet, view == 2 and on, on); if on: _coins(dt); ui.hud(dt)
	_governor(dt)
func _coins(dt: float) -> void:
	var a := absf(car.get_drift()); if a > 0.2 and car.get_speed() > 6: _drift += a * car.get_speed() * 11 * dt; _bank = 0.7
	elif _drift > 0:
		_bank -= dt; if _bank < 0:
			var c := int(_drift / 260); if c > 0 and missions.active == null: Store.data.coins += c; Store.write(); ui.message("+%d" % c, "عملات الانجراف", 0.9)
			_drift = 0
func drift_points() -> float: return _drift
func _live(dt: float, f: Vector3) -> void:
	var at := Vector2(pos.x, pos.z); var dir := Vector2(f.x, f.z).normalized(); var b: Array = model.spec.box; var half := Vector2(b[0], (b[4] - b[3]) / 2); var c := cam.global_position; var night := maxf(skies.night, _lamps * 0.6); var v := car.get_speed(); world.tick_signals(dt); traffic.update(dt, at, dir, car.get_fwd(), density("traffic"), false); crowd.update(dt, at, dir, car.get_fwd(), half, density("people"), false); world.move_loose()
	var shade := PackedFloat32Array([pos.x, 0.02 + (0.14 if pos.y > 0.08 else 0.0), pos.z, car.yaw(), half.x + 0.5, half.y + 0.45, 0.86, 0]); shade.append_array(traffic.shadows(c)); shade.append_array(crowd.shadows()); MeshBin.sprites(fx.blobs, shade); MeshBin.sprites(fx.pools, traffic.pools(c, night)); var glow := traffic.lights(c, night); var col := maxf(skies.night, 0.35) * _lamps
	if col > 0.02 and view != 2 and (pos - c).dot(f) > 0:
		var br := (2.2 if _brake > 0.4 else 0.55) * col; var tl: Array = model.spec.tail
		for s in [-1, 1]: var h := basis_ * Vector3(tl[0] * s, tl[1], tl[2]) + pos; glow.append_array([h.x, h.y, h.z, 0.17, 1.2 * br, 0.04 * br, 0.03 * br, 0])
	MeshBin.sprites(fx.halo, glow); var wet := skies.wet; var spray := wet * minf(1, v / 22)
	for i in 4:
		var h := car.wheel_hit(i); var sl := car.wheel_slip(i); var g := car.wheel_grass(i); fx.mark(i, h, dir, 0.0 if g else maxf(0, sl - 0.18) * 1.1); if not car.wheel_ground(i): continue
		if wet > 0.15 and v > 5 and randf() < spray * (60 if i < 2 else 130) * dt: var side := -0.5 if i % 2 else 0.5; fx.motes.emit_one(0, Vector3(h.x - f.x * 0.2, 0.12, h.z - f.z * 0.2), Vector3(f.x * v * 0.42 + f.z * side + randf_range(-0.8, 0.8), 1 + randf() * 1.6 + v * 0.035, f.z * v * 0.42 - f.x * side + randf_range(-0.8, 0.8)), randf_range(0.5, 1))
		if not g and wet < 0.6 and sl > 0.4 and randf() < sl * 34 * dt: fx.motes.emit_one(1, Vector3(h.x, 0.18, h.z), Vector3(f.x * v * 0.2 + randf_range(-0.5, 0.5), randf_range(0.5, 1.2), f.z * v * 0.2 + randf_range(-0.5, 0.5)), randf_range(0.9, 1.8))
	fx.motes.update(dt); var cv := (c - _prev_cam) / maxf(dt, 0.001); fx.update_rain(cv if cv.length() < 90 else Vector3.ZERO, skies.rain > 0.01); _prev_cam = c
	if q.probe and _frame % 20 == 0 and pos.distance_to(_probe_at) > (9.0 if v < 12 else 24.0): _probe_at = pos; probe.global_position = pos + Vector3(0, 0.9, 0); probe.visible = true
	if not q.probe: probe.visible = false
## the wet street mirrors the city: a second camera below the ground looks up at it
func _mirror() -> void:
	var on := skies.wet > 0.02; Skies.put(&"g_refl_on", 1.0 if on else 0.0); if not on or (_frame % 2 == 1 and mode != "menu" and mode != "garage"): mirror.render_target_update_mode = SubViewport.UPDATE_DISABLED; return
	var w := Vector2(get_window().size); var s := Vector2i((w * float(q.reflect)).max(Vector2(64, 36))); if mirror.size != s: mirror.size = s
	mirror_cam.fov = cam.fov; var o := cam.global_position; var d := -cam.global_basis.z; var u := cam.global_basis.y; mirror_cam.global_position = Vector3(o.x, -o.y, o.z); mirror_cam.look_at(Vector3(o.x + d.x, -o.y - d.y, o.z + d.z), Vector3(-u.x, u.y, -u.z)); Skies.put(&"g_refl_vp", mirror_cam.get_camera_projection() * Projection(mirror_cam.global_transform.affine_inverse())); mirror.render_target_update_mode = SubViewport.UPDATE_ONCE
func _clear(a: Vector3, b: Vector3) -> float:
	var d := b - a; var l := maxf(d.length(), 0.01); var r := PhysicsRayQueryParameters3D.create(a, a + d / l * (l + 0.4), 2); var h := get_world_3d().direct_space_state.intersect_ray(r); return maxf(0.25, (a.distance_to(h.position) - 0.4) / l) if h else 1.0
func _camera(dt: float, f: Vector3) -> void:
	var size := get_viewport().get_visible_rect().size; var fov := 58.0; post.set_shader_parameter("blur", 0.0)
	if mode == "menu" or mode == "garage" or (mode == "pause" and model.door_open > 0):
		var o := _orbit; o.idle += dt; var lobby := mode == "menu"
		if o.idle > 2.5:
			if not lobby: o.yaw += dt * 0.07
			else: _sway = -1.0 if o.yaw > 0.72 else 1.0 if o.yaw < -0.25 else _sway; _sway_v += (_sway * 0.045 - _sway_v) * minf(1, dt * 0.8); o.yaw += _sway_v * dt
		if ui.is_in: _intro = minf(1, _intro + minf(dt, 0.05) / 3.2)
		var open := pow(1 - _intro, 3) if lobby else 0.0; var p: float = o.pitch * (1 - open * 0.6); var d: float = o.dist * (1.25 if size.aspect() < 1.4 else 1.0) * (1 - open * 0.42); var target := pos + Vector3(0, 0.5 if lobby else 0.3, 0); var yaw: float = car.yaw() + o.yaw + open * 1.5; var side := Vector3(cos(yaw), 0, -sin(yaw)) * (0.35 if lobby else 0.1); if lobby: side.y = -0.34
		cam.near = 0.1; cam.look_at_from_position(target + Vector3(sin(yaw) * cos(p), sin(p) + 0.04, cos(yaw) * cos(p)) * d, target + side); _fov = 42; cam.fov = 42; var door := minf(1, model.door_open + dt * 1.4) if mode == "garage" else maxf(0, model.door_open - dt * 2.5); if door != model.door_open: model.set_doors(door)
		return
	if model.door_open > 0: model.set_doors(maxf(0, model.door_open - dt * 3))
	var sp := car.get_speed(); var g := car.get_gforce(); post.set_shader_parameter("blur", clampf((sp - 16) * 0.0011, 0, 0.052) if q.bloom else 0.0)
	if view == 0:
		var vel := car.linear_velocity; var cy := atan2(basis_.z.x, basis_.z.z); var vy := atan2(vel.x, vel.z) if sp > 4 and car.get_fwd() > 0 else cy; var ty := cy + wrapf(vy - cy, -PI, PI) * 0.55; _cam_yaw += wrapf(ty - _cam_yaw, -PI, PI) * (1 - exp(-dt * 5.4)); var big := 0.6 if model.spec.id == "suv" else 0.0; var back := 5.1 + big + minf(1.5, sp * 0.022) - clampf(g.y * 0.03, -0.4, 0.5); var h := 1.62 + big * 0.7 + minf(0.3, sp * 0.004); var head := Vector3(pos.x, pos.y + 1.15 + big * 0.5, pos.z); var want := Vector3(pos.x - sin(_cam_yaw) * back, pos.y * 0.5 + h, pos.z - cos(_cam_yaw) * back)
		want = head.lerp(want, _clear(head, want)); _cam_pos = Vector3(want.x, _cam_pos.y + (want.y - _cam_pos.y) * (1 - exp(-dt * 9)), want.z); cam.near = 0.12; cam.look_at_from_position(_cam_pos, Vector3(pos.x + sin(_cam_yaw) * 4.5, pos.y + 1.0 + big * 0.5, pos.z + cos(_cam_yaw) * 4.5)); fov = 57 + minf(17, sp * 0.27)
	else:
		var inside := view == 2; var e: Array = model.spec.eye if inside else model.spec.hood; var o := basis_ * Vector3(e[0] + (g.x * 0.0018 if inside else 0.0), e[1], e[2] - (g.y * 0.0022 if inside else 0.0)) + pos; var yaw := input.steer * 0.16 if inside else 0.0; var d := basis_ * Vector3(sin(yaw), -0.055 if inside else -0.03, cos(yaw)); cam.near = 0.06; cam.look_at_from_position(o, o + d * 10, basis_.y.lerp(Vector3.UP, 0.35).normalized()); fov = 66 + minf(7, sp * 0.1) if inside else 64 + minf(12, sp * 0.2)
	_fov += (fov - _fov) * minf(1, dt * 6); cam.fov = _fov
# ---------------------------------------------------------------- frame rate
var _gov := {"t": 0.0, "ms": [], "trial": 0.0, "from": 1.0, "wait": 6.0, "calm": 0.0, "stuck": false}; var fps := 60.0
## keeps 60 pictures a second by the resolution of the 3D picture alone; text and buttons always stay sharp
func _governor(dt: float) -> void:
	fps += (1 / dt - fps) * 0.05; if Store.data.tier != "auto" or _frame < 120 or OS.has_environment("SHOT"): return
	var g := _gov; g.t += dt; g.ms.append(dt * 1000); if g.t < 0.7 or g.ms.size() < 9: return
	g.ms.sort(); var avg: float = g.ms[g.ms.size() / 2]; g.t = 0.0; g.ms = []; var v := get_viewport(); var s := v.scaling_3d_scale
	if g.trial > 0:
		var was: float = g.trial; g.trial = 0.0; if avg > was * 0.95: v.scaling_3d_scale = g.from; g.stuck = true; g.calm = 0.0; world.scatter.set_limits(minf(q.shadow_far, 70), q.lod * 0.75, q.far / 900.0 * 0.8, true); return
	if avg > 19:
		g.calm = 0.0; if g.stuck or s <= 0.5: return
		g.from = s; g.trial = avg; v.scaling_3d_scale = maxf(0.5, snappedf(s * clampf(sqrt(16 / avg), 0.72, 0.94), 0.02)); g.wait = minf(60, g.wait * 1.5)
	elif avg < 17.6: g.calm += 0.7; if g.calm > g.wait and s < q.scale: g.calm = 0.0; v.scaling_3d_scale = minf(q.scale, s + 0.06)
