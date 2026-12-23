extends Node
## Test driver: plays the game by itself, saves pictures, checks numbers. Never part of the app.
var g; var dir := ""; var bad := 0
func log_(t: String) -> void: print("[check] ", t)
func check(ok: bool, t: String) -> void:
	log_(("ok   " if ok else "FAIL ") + t); if not ok: bad += 1
func wait(n: int) -> void: for i in n: await get_tree().process_frame
func steps(n: int) -> void: for i in n: await get_tree().physics_frame
func shot(n: String, w := 6) -> void:
	await wait(w); await RenderingServer.frame_post_draw; var i := get_viewport().get_texture().get_image()
	if i: i.save_jpg(dir + "/" + n + ".jpg", 0.9); log_("shot %s  draws %d  tris %dk  video %d MB" % [n, RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME), RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME) / 1000, RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_VIDEO_MEM_USED) >> 20])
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
func run(game: Node) -> void:
	g = game; dir = OS.get_environment("SHOT"); DirAccess.make_dir_recursive_absolute(dir); var only := OS.get_environment("ONLY"); if only == "phys": await phys(); done(); return
	g.ui.touch = true; await shot("lobby", 30); if only == "lobby": done(); return
	g.garage(); g._orbit.idle = -99; await shot("garage", 24); g.ui.open("missions"); await shot("missions"); g.ui.back(); g.menu(); g.ui.open("settings"); await shot("settings"); g.menu(); g.drive(); g.input.auto = auto; await steps(120 * 5); await shot("drive_sunset_rain"); g.next_cam(); await steps(60); await shot("hood"); g.next_cam(); await steps(60); await shot("inside"); g.next_cam()
	Store.data.time = "night"; g.weather(); g.skies.change("night", "rain", true); await steps(240); await shot("night_rain"); g.skies.change("day", "clear", true); await steps(360); await shot("day_clear"); g.skies.change("sunset", "clear", true); await steps(240); await shot("sunset_clear")
	g.input.auto = func(c: Controls, _d: float): c.throttle = 1; c.steer = 0.7; c.hand = g.steps % 240 < 80; await steps(420); await shot("drift"); g.pause(); await shot("pause"); g.resume(); g.mission(Data.MISSIONS[0]); await steps(200); await shot("mission"); g.missions._finish(77.0); await shot("result")
	check(g.pos.is_finite() and g.pos.y > -1 and g.pos.y < 3, "car on the ground"); g.drive(); g.input.auto = auto; var m0 := OS.get_static_memory_usage(); var low := 9.0; for i in 40: await steps(120); low = minf(low, g.car.upright())
	check(low > 0.3 and g.pos.y > -0.5, "40 s of driving, lowest upright %.2f" % low); log_("memory %d -> %d MB" % [m0 >> 20, OS.get_static_memory_usage() >> 20]); done()
func done() -> void: log_("DONE bad=%d" % bad); get_tree().quit(1 if bad else 0)
