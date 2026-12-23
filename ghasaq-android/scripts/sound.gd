class_name Sound extends Node
## Four engine recordings cross-faded by engine speed, tyres, rain, wind, city, horn and impacts.
const ENG := [["idle", 1050.0], ["mid", 2700.0], ["high", 4300.0], ["top", 6100.0]]
var loops := {}; var want := {}; var pitch := {}; var shots := {}; var pool: Array[AudioStreamPlayer] = []; var next := 0; var low: AudioEffectLowPassFilter; var skid: AudioEffectBandPassFilter; var air: AudioEffectLowPassFilter; var last := 0; var horn_on := false; var ready_ := false
func _bus(n: String, fx: Array) -> void: var i := AudioServer.bus_count; AudioServer.add_bus(i); AudioServer.set_bus_name(i, n); AudioServer.set_bus_send(i, "Master"); for e in fx: AudioServer.add_bus_effect(i, e)
func setup() -> void:
	var comp := AudioEffectCompressor.new(); comp.threshold = -14; comp.ratio = 5; AudioServer.add_bus_effect(0, comp); low = AudioEffectLowPassFilter.new(); low.cutoff_hz = 9000; skid = AudioEffectBandPassFilter.new(); skid.cutoff_hz = 1500; air = AudioEffectLowPassFilter.new(); air.cutoff_hz = 700; var hi := AudioEffectHighPassFilter.new(); hi.cutoff_hz = 900
	_bus("Engine", [low]); _bus("Tyres", [skid]); _bus("Wind", [air]); _bus("Drizzle", [hi])
	for n in ["eng_idle", "eng_mid", "eng_high", "eng_top", "eng_heavy", "skid", "rain", "rain_light", "city"]: _loop(n, load("res://audio/%s.wav" % n), "Engine" if n.begins_with("eng") else {"skid": "Tyres", "rain_light": "Drizzle"}.get(n, "Master"))
	for n in ["horn", "start", "hit_metal0", "hit_metal1", "hit_plate", "hit_glass", "thud0", "thud1", "thud2"]: shots[n] = load("res://audio/%s.wav" % n)
	var w := AudioStreamWAV.new(); w.format = AudioStreamWAV.FORMAT_16_BITS; w.mix_rate = 22050; var b := PackedByteArray(); b.resize(22050 * 4); var l := 0.0
	for i in 44100: l = l * 0.97 + randf_range(-0.1, 0.1); b.encode_s16(i * 2, int(clampf(l, -1, 1) * 32000))
	w.data = b; _loop("wind", w, "Wind"); for i in 10: var p := AudioStreamPlayer.new(); add_child(p); pool.append(p)
	volume(Store.data.sound); ready_ = true
func _loop(n: String, s: AudioStreamWAV, bus: String) -> void: s.loop_mode = AudioStreamWAV.LOOP_FORWARD; s.loop_begin = 0; s.loop_end = int(s.get_length() * s.mix_rate); var p := AudioStreamPlayer.new(); p.stream = s; p.bus = bus; p.volume_linear = 0; add_child(p); p.play(randf() * s.get_length()); loops[n] = p; want[n] = 0.0; pitch[n] = 1.0
func volume(v: float) -> void: AudioServer.set_bus_volume_linear(0, v)
func mute(m: bool) -> void: AudioServer.set_bus_mute(0, m)
func play(n: String, gain := 1.0, rate := 1.0) -> void:
	if not ready_: return
	var p := pool[next]; next = (next + 1) % pool.size(); p.stream = shots[n]; p.volume_linear = gain; p.pitch_scale = rate; p.play()
func horn(on: bool) -> void:
	if on and not horn_on: play("horn", 0.8)
	horn_on = on
func impact(f: float) -> void:
	var now := Time.get_ticks_msec(); if now - last < 110: return
	last = now; var k := minf(1, f / 90); play("thud%d" % (randi() % 3), 0.35 + k * 0.7, randf_range(0.8, 1.1)); if k > 0.2: play("hit_plate" if k > 0.55 else "hit_metal%d" % (randi() % 2), 0.25 + k * 0.6, randf_range(0.8, 1.15)); if k > 0.75: play("hit_glass", 0.5)
func update(dt: float, c: RaceCar, spec: Dictionary, rain: float, wet: float, inside: bool, active: bool) -> void:
	if not ready_: return
	for k in want: want[k] = 0.0
	want.city = 0.16 if active else 0.24; want.rain = rain * (0.2 if inside else 0.42); want.rain_light = rain * (0.34 if inside else 0.16)
	if active:
		var thr := c.get_throttle(); var v := c.get_speed(); var rpm: float = c.get_rpm() * spec.eng.base
		for i in 4:
			var ref: float = ENG[i][1]; var g := 1.0; if rpm < ref: g = (rpm - ENG[i - 1][1]) / (ref - ENG[i - 1][1]) if i else 1.0
			elif i < 3: g = 1 - (rpm - ref) / (ENG[i + 1][1] - ref)
			var n: String = "eng_" + ENG[i][0]; want[n] = sqrt(clampf(g, 0, 1)) * (0.13 + 0.2 * thr) * (1.15 if inside else 1.0); pitch[n] = rpm / ref * (0.985 if c.get_limiter() else 1.0)
		want.eng_heavy = spec.eng.growl * (0.05 + 0.13 * thr); pitch.eng_heavy = 0.55 + rpm / 5200; low.cutoff_hz = lerpf(low.cutoff_hz, (1500.0 if inside else 3200.0) + thr * 5200, minf(1, dt * 12)); skid.cutoff_hz = 900.0 if wet > 0.4 else 1700.0
		want.skid = pow(minf(1, c.slip()), 1.3) * (0.22 if wet > 0.4 else 0.5); pitch.skid = 0.85 + minf(0.35, v / 90); want.wind = minf(1, pow(v / 62, 1.6)) * 0.9 + wet * minf(1, v / 25) * 0.42; air.cutoff_hz = 400 + v * 16 + wet * 900
	var k := 1 - exp(-dt * 20); for n in loops: var p: AudioStreamPlayer = loops[n]; p.volume_linear = lerpf(p.volume_linear, want[n], k); p.pitch_scale = clampf(lerpf(p.pitch_scale, pitch[n], 1 - exp(-dt * 28)), 0.05, 4)
