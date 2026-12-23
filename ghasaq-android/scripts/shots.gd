extends Node
## Test driver: plays the game by itself, saves pictures, checks numbers. Never part of the app.
var g; var dir := ""; var bad := 0
func log_(t: String) -> void: print("[check] ", t)
func check(ok: bool, t: String) -> void:
	log_(("ok   " if ok else "FAIL ") + t); if not ok: bad += 1
func wait(n: int) -> void: for i in n: await get_tree().process_frame
func steps(n: int) -> void:
	RenderingServer.render_loop_enabled = false; for i in n: await get_tree().physics_frame
	RenderingServer.render_loop_enabled = true
func shot(n: String, w := 6) -> void:
	await wait(w); if RenderingServer.get_rendering_device() == null: return
	await RenderingServer.frame_post_draw; var i := get_viewport().get_texture().get_image()
	if i: i.save_jpg(dir + "/" + n + ".jpg", 0.9); log_("shot %s  draws %d  tris %dk  textures %d MB, buffers %d MB" % [n, RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME), RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME) / 1000, RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TEXTURE_MEM_USED) >> 20, RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_BUFFER_MEM_USED) >> 20])
func phys() -> void:
	const WANT := {"hatch": [6.34, 33.9, 205], "coupe": [6.03, 33.4, 235], "suv": [5.87, 38.7, 211], "super": [3.58, 30.3, 313]}
	for id in WANT:
		var c := RaceCar.new(); for p in CarModel.shapes(Data.car(id)): var s := CollisionShape3D.new(); var q := ConvexPolygonShape3D.new(); q.points = p; s.shape = q; c.add_child(s)
		var pm := PhysicsMaterial.new(); pm.friction = 0.22; pm.bounce = 0.08; c.physics_material_override = pm; g.world.add_child(c); c.configure(null, Data.car(id), Models.book[id].meta.wheels); c.reset_pose(4000, 0, 0, 0.1); var dt := 1.0 / 120; var fl := StaticBody3D.new(); fl.collision_layer = 1; var bs := CollisionShape3D.new(); var bx := BoxShape3D.new(); bx.size = Vector3(400, 2, 9000); bs.shape = bx; fl.add_child(bs); fl.position = Vector3(4000, -1, 3000); g.world.add_child(fl)
		for i in 180: await get_tree().physics_frame; c.drive(dt, 0, 0, 0, false)
		var y := c.global_position.y; var t := 0.0; while c.get_speed() < 27.78 and t < 20: await get_tree().physics_frame; c.drive(dt, 1, 0, 0, false); t += dt
		var z := c.global_position.z; while c.get_speed() > 0.3: await get_tree().physics_frame; c.drive(dt, 0, 1, 0, false); if c.global_position.z - z > 100: break
		var b := c.global_position.z - z; c.reset_pose(4000, 0, 0, 0.1); var top := 0.0; for i in 120 * 45: await get_tree().physics_frame; c.drive(dt, 1, 0, 0, false); top = maxf(top, c.get_speed())
		check(absf(t - WANT[id][0]) < WANT[id][0] * 0.12 and absf(b - WANT[id][1]) < WANT[id][1] * 0.15, "%s rest y %.3f  0-100 %.2f s (%.2f)  100-0 %.1f m (%.1f)  top %.0f km/h (%.0f)" % [id, y, t, WANT[id][0], b, WANT[id][1], top * 3.6, WANT[id][2]]); c.queue_free(); fl.queue_free()
func auto(c: Controls, dt: float) -> void:
	var p := Vector2(g.pos.x, g.pos.z); var r: Vector2 = Vector2.ZERO; var best := 1e9; var y: float = g.car.yaw(); var f := Vector2(sin(y), cos(y)); var q: Dictionary = g.world.city.nearest_road(p.x + f.x * 14, p.y + f.y * 14); var t: Vector2 = q.t; if t.dot(f) < 0: t = -t
	r = q.p + Vector2(-t.y, t.x) * 2.4 - p; c.steer = clampf(wrapf(atan2(r.x, r.y) - y, -PI, PI) * 1.6, -1, 1); c.throttle = 0.75 if g.car.get_speed() < 17 else 0.1; c.brake = 0.0; c.hand = false
func has(n: String) -> bool: var o := OS.get_environment("ONLY"); return o == "" or o.split(",").has(n)
func press(i: int, k: String, down: bool) -> void:
	var e := InputEventScreenTouch.new(); e.index = i; e.pressed = down; e.position = (g.ui._pads[k].get_center() if g.ui._pads.has(k) else Vector2.ZERO) * get_window().content_scale_factor; Input.parse_input_event(e); await wait(2)
func click(at: Vector2) -> void:
	for d in [true, false]: var e := InputEventMouseButton.new(); e.button_index = MOUSE_BUTTON_LEFT; e.pressed = d; e.position = at * get_window().content_scale_factor; e.global_position = e.position; Input.parse_input_event(e); await wait(3)
func tap_text(n: int) -> void: var l: Array = g.ui.page.get_children().filter(func(c): return c is Tap); await click(l[n].get_global_rect().get_center())
## real finger events: hold gas with one thumb, steer with the other, use the round buttons, walk through every menu
func fingers() -> void:
	log_("window %s  factor %.2f  layout %.0f x %.0f" % [get_window().size, get_window().content_scale_factor, g.ui.W, g.ui.H]); g.input.auto = Callable(); g.menu(); await wait(4); await tap_text(1); check(g.mode == "drive", "lobby button starts the drive"); await press(0, "gas", true); await steps(360); var v: float = g.car.get_speed(); var y0: float = g.car.yaw(); await press(1, "left", true); await steps(90); check(v > 8 and wrapf(g.car.yaw() - y0, -PI, PI) > 0.1, "two thumbs: gas %.1f m/s, left turn %.2f rad" % [v, wrapf(g.car.yaw() - y0, -PI, PI)])
	await press(1, "left", false); await press(0, "gas", false); check(not g.input.touch.gas and not g.input.touch.left, "released"); await press(2, "brake", true); await steps(300); check(g.car.get_fwd() < 1.0, "brake"); await press(2, "brake", false); var w: int = g.view; await press(3, "cam", true); await press(3, "cam", false); check(g.view != w, "camera button"); g.view = 0; await press(3, "reset", true); await press(3, "reset", false)
	await press(3, "pause", true); check(g.mode == "pause" and g.ui.current == "pause", "pause"); await tap_text(2); check(g.ui.current == "settings", "settings"); var t: String = Store.data.time; await tap_text(2); check(Store.data.time != t, "time of day changes: " + str(Store.data.time)); g.ui.back(); await wait(3); await tap_text(1); check(g.ui.current == "missions", "missions"); await tap_text(1); check(g.missions.active != null and g.mode == "drive", "mission starts"); await steps(500); g._action("pause"); await wait(3); await tap_text(3); check(g.mode == "menu", "main menu")
	await tap_text(4); check(g.mode == "garage", "garage"); Store.data.coins = 20000; g.ui.show_view("garage"); await wait(2); await tap_text(8); check(g.model.spec.id == "coupe", "car card: " + str(g.model.spec.id)); await tap_text(11); check(Store.data.owned.has("coupe"), "bought"); await tap_text(11); check(g.mode == "drive" and g.model.spec.id == "coupe", "drives the new car"); Store.data = Store.START.duplicate(true); Store.data.help = true; Store.write(); g.menu(); g.input.auto = auto
func sky(t: String, w: String) -> void: Store.data.time = t; Store.data.weather = w; g.skies.change(t, w, true)
func run(game: Node) -> void:
	g = game; dir = OS.get_environment("SHOT"); DirAccess.make_dir_recursive_absolute(dir); g.ui.touch = true; g.input.auto = auto; Store.data.help = true
	if has("phys"): await phys()
	if has("lobby"): await shot("lobby", 25)
	if has("garage"): g.garage(); g._orbit.idle = -99; await shot("garage", 20); g.menu()
	if has("supercar"): g.garage(); g.ui.browse = "super"; g.swap("super"); g.ui.show_view("garage"); await shot("supercar", 20); g.menu()
	if has("missions"): g.ui.open("missions"); await shot("missions"); g.ui.back()
	if has("settings"): g.ui.open("settings"); await shot("settings"); g.ui.show_view("credits"); await shot("credits"); g.ui.back(); g.ui.back()
	if has("drive"): g.drive(); await steps(600); await shot("drive")
	if has("hood"): g.drive(); await steps(300); g.view = 1; await shot("hood")
	if has("inside"): g.drive(); await steps(300); g.view = 2; await shot("inside")
	g.view = 0
	if has("night"): sky("night", "rain"); g.drive(); await steps(700); await shot("night"); sky("sunset", "rain")
	if has("day"): sky("day", "clear"); g.drive(); await steps(1400); await shot("day"); sky("sunset", "rain")
	if has("clear"): sky("sunset", "clear"); g.drive(); await steps(1000); await shot("clear"); sky("sunset", "rain")
	if has("drift"): sky("sunset", "clear"); g.drive(); g.input.auto = func(c: Controls, _d: float): c.throttle = 1; c.steer = 0.7 if g.steps % 1200 > 500 else 0.0; c.hand = g.steps % 1200 > 500 and g.steps % 200 < 70; 
	if has("drift"): await steps(1100); await shot("drift"); g.input.auto = auto; sky("sunset", "rain")
	if has("touch"): RenderingServer.render_loop_enabled = false; await fingers(); RenderingServer.render_loop_enabled = true
	if has("pause"): g.drive(); await steps(200); g.pause(); await shot("pause"); g.resume()
	if has("mission"): g.mission(Data.MISSIONS[0]); await steps(800); await shot("mission"); g.missions._finish(77.0); await shot("result"); g.menu()
	if has("long"):
		g.menu(); g.drive(); var m0 := OS.get_static_memory_usage(); var low := 9.0; var ymax := 0.0; var far := 0.0; var at: Vector3 = g.pos
		for i in 100: await steps(120); low = minf(low, g.car.upright()); ymax = maxf(ymax, absf(g.pos.y)); far += at.distance_to(g.pos); at = g.pos
		check(low > 0.3 and ymax < 1.0 and far > 300, "100 s of driving: %.0f m, lowest upright %.2f, highest |y| %.2f, memory %d -> %d MB" % [far, low, ymax, m0 >> 20, OS.get_static_memory_usage() >> 20])
	done()
func done() -> void: log_("DONE bad=%d" % bad); get_tree().quit(1 if bad else 0)
