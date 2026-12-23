class_name Ui extends CanvasLayer
## Title, lobby, garage, missions, settings, pause, result and the driving instruments.
const INK := Color("fff8f1"); const DIM := Color("d9c6cf"); const AMBER := Color("ffb25a"); const CORAL := Color("ff6f61"); const NIGHT := Color("1a0f1c"); const DARK := Color("2a1218"); const VEIL := Color(0.078, 0.035, 0.086)
const MEDAL := ["بدون ميدالية", "برونزية", "فضية", "ذهبية"]; const METAL := ["8b7d86", "d08a52", "d5d9e0", "ffc64a"]
const TIPS := ["فرامل اليد مع الانعطاف تبدأ الانجراف", "كل انجراف طويل في القيادة الحرة يضيف عملات إلى رصيدك", "في المرآب، اسحب على الشاشة لتدور حول السيارة", "الوقت والطقس تغيّرهما من الإعدادات متى شئت", "زاوية انجراف أكبر وسرعة أعلى تعني نقاطاً أكثر"]
const ICON := {"cam": '<path d="M4 8h3l2-3h6l2 3h3a1 1 0 0 1 1 1v9a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V9a1 1 0 0 1 1-1z"/><circle cx="12" cy="13" r="3.4"/>', "horn": '<path d="M4 10v4h3l9 5V5L7 10z"/><path d="M19 9c1 1.7 1 4.3 0 6"/>', "reset": '<path d="M4 12a8 8 0 1 0 2.6-5.9"/><path d="M4 4v5h5"/>', "pause": '<path d="M8 5v14M16 5v14"/>', "left": '<path d="M15 5l-8 7 8 7"/>', "right": '<path d="M9 5l8 7-8 7"/>', "gas": '<path d="M8 4h8l2 16H6z"/><path d="M9 9h6M8.6 13h6.8M8.3 17h7.4"/>', "brake": '<rect x="4" y="7" width="16" height="10" rx="2"/><path d="M8 7v10M12 7v10M16 7v10"/>', "gear": '<circle cx="12" cy="12" r="3.2"/><path d="M12 2.8v3M12 18.2v3M2.8 12h3M18.2 12h3M5.5 5.5l2.1 2.1M16.4 16.4l2.1 2.1M18.5 5.5l-2.1 2.1M7.6 16.4l-2.1 2.1"/>', "back": '<path d="M9 5l7 7-7 7"/>', "lock": '<rect x="5" y="11" width="14" height="9" rx="2"/><path d="M8 11V8a4 4 0 0 1 8 0v3"/>', "hand": '<circle cx="12" cy="12" r="6"/><path d="M12 9v3.5M12 15v.1M4 6c-2 4-2 8 0 12M20 6c2 4 2 8 0 12"/>'}
var game: Node; var current := "load"; var browse := "hatch"; var is_in := false; var touch := true; var root := Control.new(); var page: Control; var fonts := {}; var icons := {}; var mark: Texture2D
var W := 844.0; var H := 390.0; var safe := Rect2(); var origin := "menu"; var last_result := {}; var _title: Control; var _bar: ColorRect; var _p := 0.0; var _tip := -1; var _map: Texture2D
func font(w: int) -> Font:
	if fonts.has(w): return fonts[w]
	var tag := TextServerManager.get_primary_interface().name_to_tag("wght"); var o: Array[Font] = []
	for n in ["la", "ar"]: var f := FontVariation.new(); f.base_font = load("res://fonts/changa-%s.woff2" % n); f.variation_opentype = {tag: w}; o.append(f)
	var a: FontVariation = o[1]; a.fallbacks = [o[0]] as Array[Font]; fonts[w] = a; return a
func icon(n: String) -> Texture2D:
	if not icons.has(n): var i := Image.new(); i.load_svg_from_string('<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#ffffff" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">%s</svg>' % ICON[n], 6.0); i.generate_mipmaps(); icons[n] = ImageTexture.create_from_image(i)
	return icons[n]
## the web picture's own way of sizing: a share of the height between two bounds
func vh(p: float, lo: float, hi: float) -> float: return clampf(H * p / 100.0, lo, hi)
static func num(n: float) -> String:
	var s := str(absi(roundi(n))); var o := ""; while s.length() > 3: o = "," + s.right(3) + o; s = s.left(-3)
	return ("-" if n <= -0.5 else "") + s + o
static func clock(s: float) -> String: return "%d:%04.1f" % [int(s / 60), fmod(s, 60)] if is_finite(s) else "—"
static func power(c: Dictionary) -> int: return Data.power(c)
static func medal_of(m: Dictionary) -> int: return Data.medal_for(m, Store.data.best[m.id]) if Store.data.best.has(m.id) else 0
static func score(m: Dictionary, v: float) -> String: return clock(v) if m.kind == "race" else num(v)
func build() -> void:
	layer = 5; touch = DisplayServer.is_touchscreen_available() or OS.has_environment("SHOT"); process_mode = Node.PROCESS_MODE_ALWAYS; root.set_anchors_preset(Control.PRESET_FULL_RECT); root.mouse_filter = Control.MOUSE_FILTER_IGNORE; add_child(root); var i := Image.new(); i.load_svg_from_string(FileAccess.get_file_as_string("res://data/wordmark.txt"), 0.6); i.generate_mipmaps(); mark = ImageTexture.create_from_image(i); _fit(); get_window().size_changed.connect(_resized); _build_title()
func _fit() -> void:
	var w := get_window(); var s := Vector2(w.size); var k := maxf(0.5, minf(s.y / 400.0, s.x / 760.0)); w.content_scale_factor = k; W = s.x / k; H = s.y / k; var a := Rect2(DisplayServer.get_display_safe_area()) if OS.has_feature("mobile") else Rect2(Vector2.ZERO, s); safe = Rect2(a.position / k, a.size / k)
	if safe.size.x < W * 0.6 or safe.size.y < H * 0.6: safe = Rect2(0, 0, W, H)
func _resized() -> void:
	_fit(); if _title: _build_title()
	if current != "load": show_view(current)
func L() -> float: return maxf(0, safe.position.x)
func R() -> float: return maxf(0, W - safe.end.x)
# ---------------------------------------------------------------- pieces
func _style(c: CanvasItem, t: String, at: Rect2, size: float, w := 500, col := INK, al := HORIZONTAL_ALIGNMENT_RIGHT, shade := 0.55) -> void:
	var f := font(w); var s := roundi(size); var y := at.position.y + (at.size.y - f.get_height(s)) / 2 + f.get_ascent(s); if shade > 0: c.draw_string_outline(f, Vector2(at.position.x, y + 1), t, al, at.size.x, s, 6, Color(0.05, 0.02, 0.06, shade * 0.7), TextServer.JUSTIFICATION_NONE)
	c.draw_string(f, Vector2(at.position.x, y), t, al, at.size.x, s, col, TextServer.JUSTIFICATION_NONE)
func wide(t: String, size: float, w := 500) -> float: return font(w).get_string_size(t, HORIZONTAL_ALIGNMENT_LEFT, -1, roundi(size)).x
func _box(c: CanvasItem, r: Rect2, col: Color, rad := 8.0, line := Color.TRANSPARENT, lw := 0.0) -> void: var s := StyleBoxFlat.new(); s.bg_color = col; s.set_corner_radius_all(int(rad)); s.corner_detail = 10; s.border_color = line; s.set_border_width_all(int(lw)); c.draw_style_box(s, r)
func _coin(c: CanvasItem, p: Vector2, r: float, a := AMBER, b := Color("c9782a")) -> void: c.draw_circle(p, r, b, true, -1, true); c.draw_circle(p, r * 0.66, a, true, -1, true)
func _medal(c: CanvasItem, p: Vector2, r: float, k: int) -> void:
	if k: c.draw_circle(p, r, Color(METAL[k]).darkened(0.32), true, -1, true); c.draw_circle(p, r * 0.7, Color(METAL[k]), true, -1, true)
	else: c.draw_arc(p, r - 1, 0, TAU, 28, Color(INK, 0.42), 2, true)
func _icon(c: CanvasItem, n: String, p: Vector2, s: float, col := INK) -> void: c.draw_texture_rect(icon(n), Rect2(p - Vector2(s, s) / 2, Vector2(s, s)), false, col)
func pic(n: String, r: Rect2, host: Control, o := {}) -> TextureRect:
	var t := TextureRect.new(); t.texture = load("res://ui/%s.webp" % n); t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE; t.stretch_mode = TextureRect.STRETCH_SCALE; t.position = r.position; t.size = r.size; t.mouse_filter = Control.MOUSE_FILTER_IGNORE; t.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	if not o.get("raw", false):
		var m := ShaderMaterial.new(); m.shader = load("res://shaders/cover.gdshader"); m.set_shader_parameter("size", r.size); t.material = m
		for k in o: m.set_shader_parameter(k, o[k])
	host.add_child(t); return t
func ink(host: Control, f: Callable) -> Control: var c := Control.new(); c.set_anchors_preset(Control.PRESET_FULL_RECT); c.mouse_filter = Control.MOUSE_FILTER_IGNORE; host.add_child(c); c.draw.connect(f.bind(c)); return c
func tap(r: Rect2, f: Callable, paint: Callable, host: Control = null) -> Tap: var b := Tap.new(); b.position = r.position; b.size = r.size; b.paint = paint; b.pressed.connect(func(): game.sound.play("hit_glass", 0.12, 2.2); f.call()); (host if host else page).add_child(b); return b
func shade(b: Vector4, t: Vector4, r: Vector4) -> void: var c := ColorRect.new(); c.set_anchors_preset(Control.PRESET_FULL_RECT); c.mouse_filter = Control.MOUSE_FILTER_IGNORE; var m := ShaderMaterial.new(); m.shader = load("res://shaders/shade.gdshader"); m.set_shader_parameter("bottom", b); m.set_shader_parameter("top", t); m.set_shader_parameter("right", r); c.material = m; page.add_child(c)
func fill(a: float) -> void: var g := GradientTexture2D.new(); var c := Gradient.new(); c.set_color(0, Color(0.29, 0.11, 0.243, a - 0.02)); c.set_color(1, Color(VEIL, a)); c.set_offset(1, 0.62); g.gradient = c; g.fill_from = Vector2(0.65, 0); g.fill_to = Vector2(0.35, 1); var t := TextureRect.new(); t.texture = g; t.set_anchors_preset(Control.PRESET_FULL_RECT); t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE; t.mouse_filter = Control.MOUSE_FILTER_STOP; page.add_child(t)
func round_btn(p: Vector2, n: String, f: Callable, host: Control = null) -> Tap: return tap(Rect2(p, Vector2(46, 46)), f, func(c: Tap): c.draw_circle(Vector2(23, 23), 23, Color(1, 1, 1, 0.34) if c.button_pressed or c.is_pressed() else Color(0.1, 0.06, 0.11, 0.42), true, -1, true); c.draw_arc(Vector2(23, 23), 22.5, 0, TAU, 48, Color(1, 1, 1, 0.24), 1, true); _icon(c, n, Vector2(23, 23), 23), host)
func word_btn(r: Rect2, t: String, f: Callable, main := false, size := 17.0, al := HORIZONTAL_ALIGNMENT_CENTER, off := false) -> Tap:
	var b := tap(r, f, func(c: Tap): _box(c, Rect2(Vector2.ZERO, c.size), Color(VEIL, 0.78) if off else (Color("ffc684") if c.is_hovered() and not touch else AMBER) if main else Color(INK, 0.24 if c.is_hovered() and not touch else 0.13)); var l := t.split("\n"); var h := size * 1.25; for i in l.size(): _style(c, l[i], Rect2(18, c.size.y / 2 - h * l.size() / 2 + h * i, c.size.x - 36, h), size, 700 if main else 600, DIM if off else DARK if main else INK, al, 0)); b.disabled = off; return b
func wallet(c: Control, x: float, y: float) -> void: _coin(c, Vector2(x, y), 8.5); _style(c, num(Store.data.coins), Rect2(x - 212, y - 23, 200, 46), 19, 700)
func head(t: String, f: Callable, coins := true) -> void:
	var r := W - 30 - R(); var y := _top(); var s := vh(6.6, 23, 36); round_btn(Vector2(r - 46, y), "back", f); ink(page, func(c: Control): _style(c, t, Rect2(r - 460, y, 400, 46), s, 800); if coins: wallet(c, 30 + L() + 14 + wide(num(Store.data.coins), 19, 700) + 6, y + 23))
func _top() -> float: return maxf(12.0 if H <= 460 else 18.0, safe.position.y)
func _bottom() -> float: return H - maxf(10.0 if H <= 460 else 18.0, H - safe.end.y)
# ---------------------------------------------------------------- title
func _build_title() -> void:
	if _title: _title.queue_free()
	_title = Control.new(); _title.set_anchors_preset(Control.PRESET_FULL_RECT); _title.mouse_filter = Control.MOUSE_FILTER_STOP; root.add_child(_title); var h := pic("hero", Rect2(0, 0, W, H), _title, {"focus": Vector2(0.34, 0.62), "radius": 0.0, "foot": 0.58}); h.name = "Hero"; h.create_tween().tween_method(func(z: float): h.material.set_shader_parameter("zoom", z), 1.02, 1.16, 26).set_ease(Tween.EASE_OUT).set_trans(Tween.TRANS_SINE)
	var x := 34 + L(); var w := W - x - 34 - R(); var y := _bottom() - 14; var mh := minf(vh(27, 84, 230), W * 0.3 * 528 / 1272); _bar = ColorRect.new(); var back := ColorRect.new(); back.color = Color(INK, 0.24); back.position = Vector2(x, y - 34); back.size = Vector2(w, 4); _title.add_child(back); _bar.color = AMBER; _bar.position = back.position; _bar.size = back.size; _title.add_child(_bar); _bar.name = "Bar"
	var mine := _title; var t := ink(_title, func(c: Control): var f := vh(4.2, 15, 21); _style(c, mine.get_meta("tip", TIPS[0]), Rect2(x, y - 48 - f * 1.5, w, f * 1.5), f); _style(c, mine.get_meta("text", ""), Rect2(x, y - 26, w, 24), 15); _style(c, "%d%%" % roundi(_p * 100), Rect2(x, y - 26, w, 24), 19, 700, INK, HORIZONTAL_ALIGNMENT_LEFT); c.draw_texture_rect(mark, Rect2(x + w - mh * 1272 / 528, y - 56 - f * 1.5 - mh, mh * 1272 / 528, mh), false)); t.name = "Text"; progress(_p, "")
func progress(p: float, t: String) -> void:
	if _title == null: return
	_p = maxf(_p, p); var full := W - 68 - L() - R(); _bar.size.x = full * _p; _bar.position.x = 34 + L() + full * (1 - _p); _title.set_meta("tip", TIPS[mini(TIPS.size() - 1, int(_p * TIPS.size()))]); if t != "": _title.set_meta("text", t)
	for c in _title.get_children(): c.queue_redraw()
func loaded() -> void:
	is_in = true; var t := _title; _title = null; t.mouse_filter = Control.MOUSE_FILTER_IGNORE; t.pivot_offset = Vector2(W, H) / 2; var w := t.create_tween().set_parallel(); w.tween_property(t, "modulate:a", 0.0, 0.9); w.tween_property(t, "scale", Vector2(1.07, 1.07), 0.9); w.chain().tween_callback(t.queue_free); if current == "menu": show_view("menu")
# ---------------------------------------------------------------- pages
func show_view(v: String) -> void:
	current = v; if page: page.queue_free()
	page = Control.new(); page.set_anchors_preset(Control.PRESET_FULL_RECT); page.mouse_filter = Control.MOUSE_FILTER_IGNORE; root.add_child(page); if _title: root.move_child(_title, -1)
	var make: Callable = {"menu": _lobby, "garage": _garage, "missions": _missions, "settings": _settings, "pause": _pause, "result": _result, "hud": _hud, "credits": _credits}[v]; make.call()
func open(v: String) -> void:
	if current == "menu" or current == "pause": origin = current
	show_view(v)
func back() -> void:
	if current in ["missions", "settings"]: show_view(origin)
	elif current == "credits": show_view("settings")
	elif current in ["garage", "result"]: game.menu()
	elif current == "menu": get_tree().quit()
func result(r: Dictionary) -> void: last_result = r; show_view("result")
func _lobby() -> void:
	shade(Vector4(0.86, 0.38, 0.3, 0.58), Vector4(0.5, 0, 0.5, 0.26), Vector4.ZERO); var l := 30 + L(); var r := W - 30 - R(); var y := _top(); var b := _bottom(); var c := Data.car(Store.data.car); var mh := vh(16, 52, 124); var dh := vh(31, 104, 250); var g := 10.0; var u := (r - l - g * 3) / 4.95; round_btn(Vector2(l, y), "gear", open.bind("settings"))
	ink(page, func(q: Control): q.draw_texture_rect(mark, Rect2(r - mh * 1272 / 528, y, mh * 1272 / 528, mh), false); wallet(q, l + 64 + wide(num(Store.data.coins), 19, 700) + 21, y + 23); var s := vh(8, 25, 58); var s2 := vh(3.8, 14, 19); var y0 := b - dh - vh(2.6, 8, 22) - s2 * 1.6; _style(q, c.name, Rect2(l, y0 - s * 1.1, r - l, s * 1.05), s, 800); var k := s2 * 1.6; _box(q, Rect2(r - k, y0 + 2, k, s2 * 1.35), INK, 4); _style(q, c.klass, Rect2(r - k, y0 + 2, k, s2 * 1.35), s2, 800, DARK, HORIZONTAL_ALIGNMENT_CENTER, 0); _style(q, "%d حصان" % power(c), Rect2(l, y0, r - l - k - s2 * 0.6, s2 * 1.5), s2))
	var x := [r - u]; var cards: Array[Control] = []; var w := u; cards.append(tap(Rect2(x[0], b - dh, w, dh), game.drive, func(q: Tap): _box(q, Rect2(Vector2.ZERO, q.size), Color("ffc684") if q.is_pressed() else AMBER); var s := minf(vh(11.6, 30, 84), W * 0.05); var p := vh(3.4, 12, 24); var s2 := vh(3.6, 13, 18); _style(q, "قيادة حرة", Rect2(p, dh - vh(2.6, 8, 20) - s2 * 1.4, w - p * 2, s2 * 1.4), s2, 600, DARK, HORIZONTAL_ALIGNMENT_RIGHT, 0); _style(q, "انطلق", Rect2(p, dh - vh(2.6, 8, 20) - s2 * 1.4 - s * 1.12, w - p * 2, s * 1.1), s, 800, DARK, HORIZONTAL_ALIGNMENT_RIGHT, 0)))
	var won := Data.MISSIONS.map(medal_of); var low: int = won.min(); var n: Dictionary = Data.MISSIONS[won.find(low)]; var cap := minf(vh(5.4, 16, 30), W * 0.025); var sm := vh(3.4, 13, 17); var pad := vh(3, 10, 20)
	var card := func(ww: float, f: Callable, pics: Array, focus: float, small: String, name: String, extra: Callable) -> void:
		x[0] -= g + ww; var t := tap(Rect2(x[0], b - dh, ww, dh), f, func(q: Tap): pass); var pw := (ww - 3 * (pics.size() - 1)) / pics.size()
		for i in pics.size(): var o := {"focus": Vector2(0.62 if pics.size() > 1 else 0.5, focus), "foot": 0.62, "foot_hard": 0.18, "radius": 8.0 if pics.size() == 1 else 3.0}; pic(pics[i], Rect2((pw + 3) * (pics.size() - 1 - i), 0, pw, dh), t, o)
		ink(t, func(q: Control): var by := dh - vh(2, 7, 14); _style(q, name, Rect2(pad, by - cap * 1.3, ww - pad * 2, cap * 1.3), cap, 700); _style(q, small, Rect2(pad, by - cap * 1.3 - sm * 1.35, ww - pad * 2, sm * 1.35), sm); extra.call(q, by - cap * 0.62)); cards.append(t)
	card.call(u * 1.6, game.mission.bind(n), [n.id], 0.47, "حطّم رقمك" if low == 3 else "ارفع ميداليتك" if low else "التحدي التالي", n.name, func(q: Control, cy: float): var t := num(n.reward); _style(q, t, Rect2(pad, cy - 12, 120, 24), sm, 700, INK, HORIZONTAL_ALIGNMENT_LEFT); _coin(q, Vector2(pad + wide(t, sm, 700) + 6 + sm * 0.45, cy), sm * 0.44))
	card.call(u * 1.2, open.bind("missions"), Data.MISSIONS.map(func(m): return m.id), 0.5, "", "المهمات", func(q: Control, cy: float): var s := minf(vh(3.6, 12, 18), W * 0.017); for i in 4: _medal(q, Vector2(pad + s / 2 + (3 - i) * (s + 3), cy), s / 2, won[i]))
	card.call(u * 1.15, game.garage, ["garage"], 0.58, "", "المرآب", func(q: Control, cy: float): _style(q, "%d من %d" % [Store.data.owned.size(), Data.CARS.size()], Rect2(pad, cy - 12, 120, 24), sm, 500, INK, HORIZONTAL_ALIGNMENT_LEFT))
	if is_in and not get_meta("seen", false):
		set_meta("seen", true); for i in cards.size(): var t := cards[i]; var to := t.position.y; t.position.y += dh * 0.7; t.modulate.a = 0; var tw := t.create_tween().set_parallel().set_trans(Tween.TRANS_QUART).set_ease(Tween.EASE_OUT); tw.tween_property(t, "position:y", to, 0.7).set_delay(0.25 + i * 0.09); tw.tween_property(t, "modulate:a", 1.0, 0.5).set_delay(0.25 + i * 0.09)
func _garage() -> void:
	shade(Vector4(0.86, 0.34, 0.2, 0.48), Vector4(0.5, 0, 0.5, 0.24), Vector4(0.74, 0, 0.74, 0.44)); head("المرآب", game.menu); var l := 30 + L(); var r := W - 30 - R(); var c := Data.car(browse); var own: bool = Store.data.owned.has(c.id); var pw := power(c) / 1.341; var y := _top() + 46 + vh(2.4, 4, 26); var sw := clampf(W * 0.29, 200, 340)
	ink(page, func(q: Control):
		var s := vh(8, 25, 54); var f := vh(3.6, 13, 17); _style(q, c.name, Rect2(r - 460, y, 460, s * 1.15), s, 800); var y1 := y + s * 1.3; var k := f * 1.6; _box(q, Rect2(r - k, y1 + 1, k, f * 1.35), INK, 4); _style(q, c.klass, Rect2(r - k, y1 + 1, k, f * 1.35), f, 800, DARK, HORIZONTAL_ALIGNMENT_CENTER, 0); _style(q, "%d حصان، %s كغ" % [power(c), num(c.mass)], Rect2(r - 400 - k - 8, y1, 400, f * 1.5), f)
		var a := [["السرعة", pw / 620 + 0.25], ["التسارع", pw / c.mass * 2.3], ["التماسك", (c.mu - 0.95) / 0.5], ["الفرامل", c.brake / c.mass / 6.0]]; var bw := sw - f * 4 - 12
		for i in 4: var yy := y1 + (i + 1) * (f * 1.4 + vh(1.3, 3, 10)) + 4; _style(q, a[i][0], Rect2(r - 200, yy, 200, f * 1.4), f); q.draw_rect(Rect2(r - sw, yy + f * 0.7 - 2, bw, 5), Color(INK, 0.22)); var v := clampf(a[i][1], 0.05, 1) * bw; q.draw_rect(Rect2(r - sw + bw - v, yy + f * 0.7 - 2, v, 5), INK))
	var fh := vh(25, 84, 168); var b := _bottom(); var gy := vh(1.6, 4, 12); var ph := 20 + 6 + 44 * 3 + gy * 2; var py := _top() + 46 + ((b - fh - _top() - 46) - ph) / 2
	ink(page, func(q: Control): _style(q, Data.paint(Store.data.paint[c.id]).name, Rect2(l - 30, py - 2, 158, 20), 14, 600, INK, HORIZONTAL_ALIGNMENT_CENTER))
	for i in Data.PAINTS.size():
		var p: Dictionary = Data.PAINTS[i]; var on: bool = Store.data.paint[c.id] == p.id; tap(Rect2(l + 54 * (1 - i % 2), py + 26 + (i / 2) * (44 + gy), 44, 44), func(): Store.data.paint[c.id] = p.id; Store.write(); game.apply_paint(p.id); show_view("garage"), func(q: Tap): var m := Vector2(22, 22); var col := Color(p.hex); var k := 24.5 if on else 22.0; q.draw_circle(m, k, INK if on else Color(INK, 0.3), true, -1, true); q.draw_circle(m, k - 3, col.darkened(0.3), true, -1, true); q.draw_circle(m - Vector2(0, 1.5), k - 5, col, true, -1, true); q.draw_circle(m - Vector2(0, 7), k - 11, col.lightened(0.18), true, -1, true))
	var bw := minf(220, W * 0.2); var cw := minf(860, r - l - bw - 12); var kw := (cw - 24) / 4
	for i in Data.CARS.size():
		var d: Dictionary = Data.CARS[i]; var o: bool = Store.data.owned.has(d.id); var on: bool = d.id == c.id; var cr := Rect2(r - kw - i * (kw + 8), b - fh, kw, fh); var f1 := vh(3.5, 12, 17); var f2 := vh(3.1, 12, 15); var t := tap(cr, func(): browse = d.id; game.swap(d.id); show_view("garage"), func(q: Tap): _box(q, Rect2(Vector2.ZERO, q.size), Color(0.306, 0.149, 0.243, 0.94) if on else Color(0.14, 0.07, 0.15, 0.82), 8, AMBER if on else Color.TRANSPARENT, 2)); var ih := fh - (f1 + f2) * 1.3 - vh(1.3, 4, 10) - 4; var im := pic("car-" + d.id, Rect2(6, 3, kw - 12, ih), t, {"raw": true}); im.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED; im.modulate = Color.WHITE if o else Color(0.62, 0.62, 0.62)
		ink(t, func(q: Control): _style(q, d.name, Rect2(0, 4 + ih, kw, f1 * 1.3), f1, 700, INK, HORIZONTAL_ALIGNMENT_CENTER, 0); var tx: String = ("سيارتك الحالية" if d.id == Store.data.car else "مملوكة") if o else num(d.price); _style(q, tx, Rect2(0, 4 + ih + f1 * 1.3, kw - (0.0 if o else f2 * 1.3), f2 * 1.3), f2, 500, INK, HORIZONTAL_ALIGNMENT_CENTER, 0); if not o: _icon(q, "lock", Vector2(kw / 2 + wide(tx, f2) / 2 + 4, 4 + ih + f1 * 1.3 + f2 * 0.65), f2 * 1.1))
	var bh := vh(16, 54, 76); var fs := vh(4.4, 15, 21); var poor: bool = not own and Store.data.coins < c.price
	word_btn(Rect2(l, b - bh, bw, bh), "قُد هذه السيارة" if own else "تحتاج %s\nعملة إضافية" % num(c.price - Store.data.coins) if poor else "افتحها مقابل\n%s" % num(c.price), func():
		if not own: Store.data.coins -= int(c.price); Store.data.owned.append(c.id); Store.write(); game.sound.play("hit_glass", 0.5, 1.5); show_view("garage"); return
		Store.data.car = c.id; Store.write(); game.drive(), true, fs, HORIZONTAL_ALIGNMENT_CENTER, poor)
func _missions() -> void:
	fill(0.95); head("المهمات", back); var l := 30 + L(); var r := W - 30 - R(); var y := _top() + 46 + vh(2.6, 8, 22); var h := minf(_bottom() - y, 760); var w := (r - l - 30) / 4
	for i in 4:
		var m: Dictionary = Data.MISSIONS[i]; var k := medal_of(m); var t := tap(Rect2(r - w - i * (w + 10), y, w, h), game.mission.bind(m), func(q: Tap): _box(q, Rect2(Vector2.ZERO, q.size), NIGHT)); var ph := minf(h, w * 884 / 660); pic(m.id, Rect2(0, 0, w, ph), t, {"focus": Vector2(0.5, 0.0), "foot": 0.6})
		ink(t, func(q: Control):
			var best := score(m, Store.data.best[m.id]) if Store.data.best.has(m.id) else "لم تُلعب بعد"; var bw := wide(best, 13, 600) + (40.0 if k else 18.0); _box(q, Rect2(w - 8 - bw, 8, bw, 24), Color(VEIL, 0.72), 6); _style(q, best, Rect2(w - 8 - bw + 9, 8, bw - 18, 24), 13, 600, INK, HORIZONTAL_ALIGNMENT_LEFT, 0); if k: _medal(q, Vector2(w - 8 - 16, 20), 6.5, k)
			var s := vh(4.5, 16, 20); var ch := s * 1.45 + 8; var yy := h - 12 - ch; _box(q, Rect2(12, yy, w - 24, ch), AMBER, 6); _style(q, "ابدأ", Rect2(24, yy, w - 48, ch), s, 700, DARK, HORIZONTAL_ALIGNMENT_RIGHT, 0); var p := num(m.reward); _style(q, p, Rect2(24, yy, w - 48, ch), s, 700, DARK, HORIZONTAL_ALIGNMENT_LEFT, 0); _coin(q, Vector2(24 + wide(p, s, 700) + 13, yy + ch / 2), s * 0.42, DARK, Color("7d4420"))
			var g := vh(3.2, 12, 15); if w < 185: g = 11.0
			yy -= g * 1.5 + vh(1.3, 4, 10); var x := w - 12.0
			for z in [3, 2, 1]: var v := score(m, [0, m.bronze, m.silver, m.gold][z]).trim_suffix(".0"); var tw := wide(v, g, 600); _style(q, v, Rect2(x - tw - 1, yy, tw + 2, g * 1.4), g, 600); _medal(q, Vector2(x - tw - 5 - g / 2, yy + g * 0.7), g / 2, z); x -= (w - 24) / 3
			var d := vh(3.4, 13, 16); var lines := _wrap(m.desc, d, w - 24); yy -= lines.size() * d * 1.5 + vh(1.3, 4, 10); for j in lines.size(): _style(q, lines[j], Rect2(12, yy + j * d * 1.5, w - 24, d * 1.5), d, 500, Color("efdfe2"))
			var n := vh(5.6, 19, 29); yy -= n * 1.35; _style(q, m.name, Rect2(12, yy, w - 24, n * 1.25), n, 800))
func _wrap(t: String, s: float, w: float) -> PackedStringArray:
	var o := PackedStringArray(); var line := ""
	for x in t.split(" "):
		var n := x if line == "" else line + " " + x
		if wide(n, s) > w and line != "": o.append(line); line = x
		else: line = n
	o.append(line); return o
func _settings() -> void:
	shade(Vector4.ZERO, Vector4.ZERO, Vector4(0.95, 0.3, 0.82, 0.86)); head("الإعدادات", back, false); var r := W - 30 - R(); var w := minf(560, W - 60 - L() - R()); var y := _top() + 52
	var rows := [["time", "الوقت", [["sunset", "غروب"], ["night", "ليل"], ["day", "نهار"]]], ["weather", "الطقس", [["clear", "صافٍ"], ["rain", "مطر"]]], ["tier", "جودة الرسوم", [["auto", "تلقائي"], ["high", "عالية"], ["medium", "متوسطة"], ["low", "منخفضة"]]], ["steer", "التوجيه باللمس", [["arrows", "أسهم"], ["wheel", "عجلة قيادة"]]], ["units", "وحدة السرعة", [["kmh", "كم/س"], ["mph", "ميل/س"]]]]; var h := clampf((_bottom() - y - 40) / 6, 42, 58)
	for i in rows.size():
		var o: Array = rows[i]; var yy := y + i * h; ink(page, func(q: Control): _style(q, o[1], Rect2(r - 260, yy, 260, h), 17)); var ws: Array = o[2].map(func(a): return maxf(52, wide(a[1], 15, 700) + 30)); var tot: float = ws.reduce(func(a, b): return a + b, 0.0) + 6; var x := r - w + tot - 3; var bg := ink(page, func(q: Control): _box(q, Rect2(r - w, yy + (h - 42) / 2, tot, 42), Color(INK, 0.12))); bg.name = "Seg%d" % i
		for j in o[2].size(): var a: Array = o[2][j]; x -= ws[j]; tap(Rect2(x, yy + (h - 36) / 2, ws[j], 36), func(): Store.data[o[0]] = a[0]; Store.write(); _changed(o[0]); show_view("settings"), func(q: Tap): var on: bool = Store.data[o[0]] == a[0]; _box(q, Rect2(Vector2.ZERO, q.size), INK if on else Color.TRANSPARENT, 6); _style(q, a[1], Rect2(Vector2.ZERO, q.size), 15, 700 if on else 500, DARK if on else INK, HORIZONTAL_ALIGNMENT_CENTER, 0))
	word_btn(Rect2(30 + L(), _bottom() - 46, 130, 46), "حقوق الأصول", show_view.bind("credits"), false, 15)
	var yv := y + rows.size() * h; var bar := Control.new(); bar.position = Vector2(r - w, yv); bar.size = Vector2(210, h); page.add_child(bar); ink(page, func(q: Control): _style(q, "مستوى الصوت", Rect2(r - 260, yv, 260, h), 17); _style(q, "التوجيه يساراً، والوقود والفرامل وفرامل اليد يميناً. يد التحكم ولوحة المفاتيح مدعومتان.", Rect2(r - w, yv + h, w, 30), 13, 500, DIM))
	bar.draw.connect(func(): var v: float = 1 - Store.data.sound; bar.draw_line(Vector2(10, h / 2), Vector2(200, h / 2), Color(INK, 0.24), 5, true); bar.draw_line(Vector2(10 + 190 * v, h / 2), Vector2(200, h / 2), AMBER, 5, true); bar.draw_circle(Vector2(10 + 190 * v, h / 2), 11, INK, true, -1, true)); bar.gui_input.connect(func(e: InputEvent): if (e is InputEventMouseButton and e.pressed) or (e is InputEventMouseMotion and e.button_mask & 1): Store.data.sound = snappedf(clampf(1 - (e.position.x - 10) / 190, 0, 1), 0.05); game.sound.volume(Store.data.sound); Store.write(); bar.queue_redraw())
func _changed(k: String) -> void:
	if k == "time" or k == "weather": game.weather()
	elif k == "tier": game.set_tier(game.guess() if Store.data.tier == "auto" else String(Store.data.tier)); game.fx.quality(game.q)
func _credits() -> void:
	fill(0.97); head("حقوق الأصول", back, false); var l := 30 + L(); var r := W - 30 - R(); var y := _top() + 54; var s := ScrollContainer.new(); s.position = Vector2(l, y); s.size = Vector2(r - l, _bottom() - y); s.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED; s.vertical_scroll_mode = ScrollContainer.SCROLL_MODE_SHOW_NEVER; s.scroll_deadzone = 8; page.add_child(s); var c := Control.new(); c.mouse_filter = Control.MOUSE_FILTER_PASS; s.add_child(c); var w := (r - l - 24) / 2; var yy := 0.0; var col := 0
	ink(page, func(q: Control): _style(q, "رخصتا CC BY وCC0. النماذج مبسطة ومعاد طلاؤها، واضغط أي سطر لفتح مصدره.", Rect2(l, _top() + 12, r - l - 250, 24), 13, 500, DIM, HORIZONTAL_ALIGNMENT_LEFT))
	for o in JSON.parse_string(FileAccess.get_file_as_string("res://data/credits.json")):
		if o.has("h"):
			if col: yy += 46
			col = 0; var t: String = o.h; var hd := Control.new(); hd.position = Vector2(0, yy + 6); hd.size = Vector2(r - l, 30); hd.mouse_filter = Control.MOUSE_FILTER_PASS; hd.draw.connect(func(): _style(hd, t, Rect2(Vector2.ZERO, hd.size), 19, 800, AMBER)); c.add_child(hd); yy += 40; continue
		var b := tap(Rect2((r - l) - w if col == 0 else 0.0, yy, w, 42), func(): if o.u != "": OS.shell_open(o.u)
		, func(q: Tap): _style(q, o.t, Rect2(0, 0, w, 22), 14, 600, INK, HORIZONTAL_ALIGNMENT_RIGHT, 0); _style(q, "%s  %s" % [o.a, o.l], Rect2(0, 20, w, 20), 12, 500, DIM, HORIZONTAL_ALIGNMENT_RIGHT, 0), c)
		b.mouse_filter = Control.MOUSE_FILTER_PASS; b.clip_contents = true; if col: yy += 46
		col = 1 - col
	c.custom_minimum_size = Vector2(r - l, yy + 60)
func _pause() -> void:
	shade(Vector4.ZERO, Vector4.ZERO, Vector4(0.95, 0.3, 0.82, 0.86)); var r := W - 30 - R(); var mh := vh(13, 44, 90); var s := vh(7, 24, 40); var y := maxf(_top(), (H - (mh + s * 1.4 + 4 * 54 + 14)) / 2); ink(page, func(q: Control): q.draw_texture_rect(mark, Rect2(r - mh * 1272 / 528, y, mh * 1272 / 528, mh), false); _style(q, "توقّف مؤقت", Rect2(r - 400, y + mh + 4, 400, s * 1.3), s, 800)); y += mh + s * 1.4 + 10
	var a := [["متابعة", game.resume], ["المهمات", open.bind("missions")], ["الإعدادات", open.bind("settings")], ["القائمة الرئيسية", game.menu]]; for i in 4: word_btn(Rect2(r - 290, y + i * 54, 290, 46), a[i][0], a[i][1], i == 0, 17, HORIZONTAL_ALIGNMENT_RIGHT)
func _result() -> void:
	var o := last_result; var m: Dictionary = o.mission; fill(0.97); pic(m.id, Rect2(0, 0, W * 0.46, H), page, {"focus": Vector2(0.5, 0.4), "radius": 0.0, "fade_right": 1.0}); var r := W - 30 - R(); var s1 := vh(4.6, 16, 22); var s2 := vh(8.4, 28, 54); var s3 := vh(15, 44, 104); var g := vh(1.8, 5, 14); var y := (H - (s1 * 1.4 + s2 * 1.25 + s3 * 1.1 + 26 + 46 + g * 4)) / 2; var note := []
	if o.best: note.append("رقم شخصي جديد")
	note.append("ربحت %s عملة" % num(o.coins) if o.coins else "البرونزية عند %s" % (clock(m.bronze) if m.kind == "race" else num(m.bronze) + (" كم/س" if m.kind == "speed" else " نقطة")))
	ink(page, func(q: Control):
		var yy := y; _style(q, m.name, Rect2(W * 0.4, yy, r - W * 0.4, s1 * 1.4), s1, 600); yy += s1 * 1.4 + g; var x := r; if o.medal: _medal(q, Vector2(r - s2 * 0.45, yy + s2 * 0.6), s2 * 0.42, o.medal); x -= s2 * 1.2
		_style(q, "ميدالية " + MEDAL[o.medal] if o.medal else "لم تُحرز ميدالية", Rect2(W * 0.4, yy, x - W * 0.4, s2 * 1.25), s2, 800); yy += s2 * 1.25 + g; _style(q, (clock(o.value) if is_finite(o.value) else "انتهى الوقت") if m.kind == "race" else num(o.value), Rect2(W * 0.4, yy, r - W * 0.4, s3 * 1.1), s3, 800); yy += s3 * 1.1 + g; _style(q, "، ".join(note), Rect2(W * 0.4, yy, r - W * 0.4, 24), 15, 500, DIM))
	var yb := y + s1 * 1.4 + s2 * 1.25 + s3 * 1.1 + 26 + g * 4; var x := r; for a in [["أعد المحاولة", game.mission.bind(m), true], ["قيادة حرة", game.drive, false], ["القائمة الرئيسية", game.menu, false]]: var w := wide(a[0], 17, 700) + 42; x -= w; word_btn(Rect2(x, yb, w, 46), a[0], a[1], a[2]); x -= 10
# ---------------------------------------------------------------- instruments
var _map_rect: TextureRect; var _dial: Control; var _over: Control; var _msg := {"t": "", "s": "", "till": 0.0}; var _tips_till := 0.0; var _pads := {}; var _fingers := {}; var _rot := 0.0; var _wheel_id := -1; var _a0 := 0.0; var _now := 0.0; var _pad_draw: Control; var _down := ""
func _hud() -> void:
	if _map == null: _map = CityMap.picture(game.world.plan, self)
	_fingers = {}; _pads = {}; _wheel_id = -1; _rot = 0; var ms := vh(28, 104, 190); _map_rect = TextureRect.new(); _map_rect.texture = _map; _map_rect.expand_mode = TextureRect.EXPAND_IGNORE_SIZE; _map_rect.position = Vector2(14 + L(), _top()); _map_rect.size = Vector2(ms, ms); _map_rect.mouse_filter = Control.MOUSE_FILTER_IGNORE; var m := ShaderMaterial.new(); m.shader = load("res://shaders/map.gdshader"); m.set_shader_parameter("px", ms); _map_rect.material = m; page.add_child(_map_rect); var over := Control.new(); over.mouse_filter = Control.MOUSE_FILTER_IGNORE; _map_rect.add_child(over); over.draw.connect(_draw_map.bind(over)); _over = over
	var x := W - 14 - R(); var i := 0; for n in ["cam", "horn", "reset", "pause"]: _pads[n] = Rect2(x - 46 - i * 54, _top(), 46, 46); i += 1
	var t := vh(22, 74, 112); var b := _bottom() - 6; var s := vh(16.5, 58, 86); var gh := vh(31, 104, 160); var l := 18 + L(); var r := W - 18 - R(); game.input.use_wheel = Store.data.steer == "wheel"
	if touch:
		if Store.data.steer == "wheel": var w := vh(42, 130, 210); _pads.wheel = Rect2(l, b - w, w, w)
		else: _pads.left = Rect2(l, b - t, t, t); _pads.right = Rect2(l + t + 14, b - t, t, t)
		_pads.gas = Rect2(r - t, b - gh, t, gh); _pads.brake = Rect2(r - t * 2 - 14, b - t, t, t); _pads.hand = Rect2(r - t * 2 - s - 28, b - s, s, s)
	_pad_draw = ink(page, _draw_pads); _dial = Control.new(); var d := vh(30, 112, 180) if touch else vh(34, 150, 250); _dial.size = Vector2(d, d * 0.82); _dial.position = Vector2(l + 26 + t * 2 if touch else l + 4, _bottom() + 2 - d * 0.82); _dial.mouse_filter = Control.MOUSE_FILTER_IGNORE; page.add_child(_dial); _dial.draw.connect(_draw_dial.bind(_dial)); ink(page, _draw_text).name = "Text"
func _draw_pads(c: Control) -> void:
	for k in _pads:
		var r: Rect2 = _pads[k]; var on: bool = _fingers.values().has(k)
		if k == "wheel": var m := r.get_center(); var q := r.size.x / 200; var col := Color(1, 1, 1, 0.72); c.draw_arc(m, 88 * q, 0, TAU, 64, col, 15 * q, true); c.draw_circle(m, 24 * q, Color(1, 1, 1, 0.25), true, -1, true); c.draw_arc(m, 24 * q, 0, TAU, 32, col, 5 * q, true); for a in [PI, 0.0, PI / 2]: var d := Vector2.from_angle(a + _rot); c.draw_line(m + d * 26 * q, m + d * 82 * q, col, 13 * q, true)
		elif r.size.x < 50: c.draw_circle(r.get_center(), 23, Color(1, 1, 1, 0.34) if on else Color(0.1, 0.06, 0.11, 0.42), true, -1, true); c.draw_arc(r.get_center(), 22.5, 0, TAU, 48, Color(1, 1, 1, 0.24), 1, true); _icon(c, k, r.get_center(), 23)
		else: _box(c, r, (Color(1, 0.698, 0.353, 0.55) if k == "gas" else Color(1, 0.435, 0.38, 0.55) if k == "brake" else Color(1, 1, 1, 0.4)) if on else Color(1, 1, 1, 0.13), r.size.x / 2 if k == "hand" else 26.0, Color(1, 1, 1, 0.3), 2); _icon(c, k, r.get_center(), r.size.x * 0.44)
func _input(e: InputEvent) -> void:
	if current != "hud" or game.mode != "drive": return
	if e is InputEventScreenTouch:
		var hit := ""
		for k in _pads: var r: Rect2 = _pads[k]; if r.grow(8).has_point(e.position): hit = k
		if e.pressed and hit != "":
			_fingers[e.index] = hit
			match hit:
				"cam": game._action("camera")
				"reset": game._action("reset")
				"horn": game._action("horn")
				"pause": game._action("pause"); return
				"wheel": _wheel_id = e.index; _a0 = (e.position - _pads.wheel.get_center()).angle() - _rot
		elif not e.pressed:
			if _fingers.get(e.index) == "horn": game._action("horn_off")
			_fingers.erase(e.index); if e.index == _wheel_id: _wheel_id = -1
		_feed()
	elif e is InputEventScreenDrag and _fingers.has(e.index):
		if e.index == _wheel_id: _rot = clampf(_rot + wrapf((e.position - _pads.wheel.get_center()).angle() - _a0 - _rot, -PI, PI), -2.2, 2.2); _pad_draw.queue_redraw()
		elif _fingers[e.index] in ["left", "right"]: # the thumb may slide from one arrow to the other
			for k in ["left", "right"]: if _pads[k].grow(12).has_point(e.position) and _fingers[e.index] != k: _fingers[e.index] = k; _feed(); break
func _feed() -> void:
	var v := _fingers.values(); for k in ["left", "right", "gas", "brake", "hand"]: game.input.touch[k] = v.has(k)
	if _pad_draw: _pad_draw.queue_redraw()
func hud(dt: float) -> void:
	if current != "hud": return
	_now += dt; if _wheel_id < 0 and _rot != 0: _rot = 0.0 if absf(_rot) < 0.01 else _rot * pow(0.72, dt * 60); _pad_draw.queue_redraw()
	if _pads.has("wheel"): game.input.wheel = clampf(_rot / 1.55, -1, 1)
	var v: float = game.car.get_speed(); var sp := 340.0 / (1.12 - minf(0.42, v / 110)); var m: ShaderMaterial = _map_rect.material; m.set_shader_parameter("at", Vector2(game.pos.x, game.pos.z)); m.set_shader_parameter("span", sp); m.set_shader_parameter("turn", -(game.car.yaw() + PI)); _over.set_meta("span", sp); _over.queue_redraw(); _dial.queue_redraw(); page.get_node("Text").queue_redraw()
func _draw_map(c: Control) -> void:
	var s := _map_rect.size.x; var k: float = s / float(c.get_meta("span", 340.0)); var o := Vector2(s * 0.5, s * 0.62); var a: float = game.car.yaw() + PI; var at := Vector2(game.pos.x, game.pos.z); var mid := Vector2(s, s) / 2; var ms: Missions = game.missions; var T := func(p: Vector2) -> Vector2: return o + (p - at).rotated(a) * k
	if ms.route.size() > 1:
		var ring := PackedVector2Array(); for i in 32: ring.append(mid + Vector2.from_angle(i / 32.0 * TAU) * (s / 2 - 3))
		var l := PackedVector2Array(); for p in ms.route: l.append(T.call(p))
		for p in Geometry2D.intersect_polyline_with_polygon(l, ring): if p.size() > 1: c.draw_polyline(p, Color("ff8a4d"), 7 * k, true)
	for q in game.traffic.spots(): var p: Vector2 = T.call(q); if p.distance_to(mid) < s / 2 - 4: c.draw_circle(p, 3.6 * k + 0.6, Color("ffd7a0"), true, -1, true)
	for i in range(ms.idx, ms.points.size()): var p: Vector2 = T.call(ms.points[i].p); if p.distance_to(mid) < s / 2 - 5: c.draw_circle(p, (11.0 if i == ms.idx else 7.0) * k, AMBER if i == ms.idx else Color("8fb8ff"), true, -1, true)
	var z := s / 380 * 1.15; var tri := PackedVector2Array(); for p in [Vector2(0, -19), Vector2(13, 14), Vector2(0, 7), Vector2(-13, 14)]: tri.append(o + p * z)
	c.draw_colored_polygon(tri, CORAL); tri.append(tri[0]); c.draw_polyline(tri, Color.WHITE, 1.4, true)
func _draw_dial(c: Control) -> void:
	var k := c.size.x / 500; var car: RaceCar = game.car; var o := Vector2(250, 238) * k; var rl: float = game.model.spec.redline; var top := ceilf(rl / 1000) * 1000 + 500; var a0 := PI * 0.84; var a1 := PI * 2.16; var rp := car.get_rpm(); var q := minf(1, rp / top); c.draw_arc(o, 192 * k, a0, a1, 56, Color(0.08, 0.04, 0.09, 0.5), 17 * k, true); c.draw_arc(o, 192 * k, a0 + (a1 - a0) * rl / top, a1, 12, Color(CORAL, 0.75), 17 * k, true); if q > 0.01: c.draw_arc(o, 192 * k, a0, a0 + (a1 - a0) * q, 48, CORAL if rp > rl * 0.94 else INK, 17 * k, true)
	for r in int(top / 1000) + 1: var a := a0 + (a1 - a0) * r * 1000 / top; var p := o + Vector2.from_angle(a) * 160 * k; _style(c, str(r), Rect2(p - Vector2(20, 12), Vector2(40, 24)), maxf(8, 23 * k), 600, Color(INK, 0.92), HORIZONTAL_ALIGNMENT_CENTER, 0)
	var mph: bool = Store.data.units == "mph"; var v := car.get_speed(); var g := car.get_gear(); _style(c, str(roundi(v * (2.23694 if mph else 3.6))), Rect2(0, o.y - 75 * k, 500 * k, 130 * k), 124 * k, 800, INK, HORIZONTAL_ALIGNMENT_CENTER); _style(c, "mph" if mph else "km/h", Rect2(0, o.y + 50 * k, 500 * k, 32 * k), maxf(9, 26 * k), 600, INK, HORIZONTAL_ALIGNMENT_CENTER); _style(c, "R" if g == -1 else "N" if v < 0.4 and car.get_throttle() < 0.02 else str(g), Rect2(0, o.y + 90 * k, 500 * k, 60 * k), 54 * k, 800, INK, HORIZONTAL_ALIGNMENT_CENTER)
func message(t: String, sub := "", s := 1.1) -> void: _msg = {"t": t, "s": sub, "till": _now + s}
func tips() -> void: if not Store.data.help: _tips_till = _now + 7.3; Store.data.help = true; Store.write()
func _draw_text(c: Control) -> void:
	var ms: Missions = game.missions; if ms.active != null:
		var m: Dictionary = ms.active; var a := ""; var b := ""
		if m.kind == "race": a = "نقطة %d من %d" % [mini(ms.idx + 1, ms.points.size()), ms.points.size()]; b = clock(ms.time)
		elif m.kind == "speed": a = "المجموع %s كم/س، الباقي %d ث" % [num(ms.score), ceili(ms.remaining())]; b = "%d/%d" % [ms.idx, ms.points.size()]
		else: a = "الباقي %d ث، مضاعف ×%.1f" % [ceili(ms.remaining()), 1 + ms.combo]; b = num(ms.score)
		var s := vh(7.4, 28, 46); _style(c, a, Rect2(W * 0.25, _top(), W * 0.5, 24), 15, 600, INK, HORIZONTAL_ALIGNMENT_CENTER); _style(c, b, Rect2(W * 0.25, _top() + 22, W * 0.5, s * 1.2), s, 800, INK, HORIZONTAL_ALIGNMENT_CENTER)
	var left: float = _msg.till - _now; if left > 0: var s := vh(8, 28, 60); var o := minf(1, left * 4); _style(c, _msg.t, Rect2(0, H * 0.27, W, s * 1.3), s, 800, Color(INK, o), HORIZONTAL_ALIGNMENT_CENTER, o); if _msg.s != "": _style(c, _msg.s, Rect2(0, H * 0.27 + s * 1.3, W, 26), 17, 500, Color(INK, o), HORIZONTAL_ALIGNMENT_CENTER, o)
	if ms.active == null and absf(game.car.get_drift()) > 0.2 and game.car.get_speed() > 6: var s := vh(5, 20, 32); _style(c, num(game.drift_points()), Rect2(W - 334 - R(), H * 0.42, 300, s * 1.3), s, 800); _style(c, "انجراف %d°" % roundi(rad_to_deg(absf(game.car.get_drift()))), Rect2(W - 334 - R(), H * 0.42 + s * 1.3, 300, 20), 14)
	if _tips_till > _now: var t := "اضغط الوقود يميناً ووجّه يساراً. فرامل اليد مع الانعطاف تبدأ الانجراف." if touch else "الأسهم للقيادة، المسافة للانجراف، C للكاميرا"; var o := minf(1, (_tips_till - _now) * 1.4); var w := wide(t, 15) + 40; _box(c, Rect2((W - w) / 2, H * 0.42, w, 46), Color(0.1, 0.06, 0.11, 0.72 * o), 14); _style(c, t, Rect2((W - w) / 2, H * 0.42, w, 46), 15, 500, Color(INK, o), HORIZONTAL_ALIGNMENT_CENTER, 0)
	if OS.has_environment("FPS") or OS.get_cmdline_user_args().has("--fps"): _style(c, "%d fps  %.2f" % [roundi(game.fps), get_viewport().scaling_3d_scale], Rect2(6, H - 18, 200, 16), 11, 500, INK, HORIZONTAL_ALIGNMENT_LEFT)
