extends CanvasLayer
## Responsive original UI, HUD, menus, settings, credits and touch-layout editor.

const TOUCH = preload("res://scripts/touch_controls.gd")

var main
var root: Control
var menu_root: Control
var hud_root: Control
var overlay_root: Control
var settings_root: Control
var touch
var player_bar: ProgressBar
var enemy_bar: ProgressBar
var player_ki: ProgressBar
var player_super: ProgressBar
var player_name: Label
var enemy_name: Label
var objective_label: Label
var combo_label: Label
var message_label: Label
var subtitle_label: Label
var fighter_picker: OptionButton
var mode_picker: OptionButton
var quality_picker: OptionButton
var language_picker: OptionButton
var fps_picker: OptionButton
var sensitivity_slider: HSlider
var subtitles_check: CheckButton
var touch_check: CheckButton
var opacity_slider: HSlider
var scale_slider: HSlider
var current_screen := "menu"
var settings_return_screen := "menu"
var settings_was_paused := false
const MODE_IDS := ["story", "free", "survival", "training", "race", "daily"]
const LANGUAGE_IDS := ["en", "fr", "ar"]

var translations := {
	"en": {"title":"SKY FURY","subtitle":"ORIGINAL FLIGHT + FIGHT ARENA","fighter":"Fighter","mode":"Mode","start":"ENTER THE ARENA","quality":"Graphics","language":"Language","settings":"Settings","credits":"Credits","resume":"Resume","menu":"Main menu","rematch":"Rematch","next":"Next fight","victory":"VICTORY","defeat":"DEFEAT","pause":"PAUSED","credits_title":"CREDITS & LICENSES","back":"Back","layout":"Touch layout editor","opacity":"Button opacity","size":"Button size","training":"TRAINING — frame data","race":"FLIGHT RACE — pass through the rings","survival":"SURVIVAL — defeat each wave","story":"STORY LADDER","free":"FREE BATTLE","daily":"DAILY CHALLENGE"},
	"fr": {"title":"SKY FURY","subtitle":"ARÈNE ORIGINALE DE VOL ET COMBAT","fighter":"Guerrier","mode":"Mode","start":"ENTRER DANS L'ARÈNE","quality":"Graphisme","language":"Langue","settings":"Réglages","credits":"Crédits","resume":"Reprendre","menu":"Menu principal","rematch":"Revanche","next":"Combat suivant","victory":"VICTOIRE","defeat":"DÉFAITE","pause":"EN PAUSE","credits_title":"CRÉDITS ET LICENCES","back":"Retour","layout":"Éditeur de touches","opacity":"Opacité des boutons","size":"Taille des boutons","training":"ENTRAÎNEMENT — données de frames","race":"COURSE DE VOL — traversez les anneaux","survival":"SURVIE — vainquez chaque vague","story":"CHAMPIONNAT","free":"COMBAT LIBRE","daily":"DÉFI QUOTIDIEN"},
	"ar": {"title":"سكاي فيوري","subtitle":"ساحة أصلية للطيران والقتال","fighter":"المقاتل","mode":"الوضع","start":"ادخل الساحة","quality":"الرسومات","language":"اللغة","settings":"الإعدادات","credits":"حقوق ومصادر","resume":"متابعة","menu":"القائمة الرئيسية","rematch":"إعادة","next":"القتال التالي","victory":"فوز","defeat":"خسارة","pause":"إيقاف مؤقت","credits_title":"حقوق ومصادر اللعبة","back":"رجوع","layout":"محرر أزرار اللمس","opacity":"شفافية الأزرار","size":"حجم الأزرار","training":"تدريب — بيانات الإطارات","race":"سباق طيران — مر من خلال الحلقات","survival":"بقاء — هزيمة كل موجة","story":"سلسلة القصة","free":"قتال حر","daily":"تحدي يومي"},
}


func setup(main_ref) -> void:
	main = main_ref
	process_mode = Node.PROCESS_MODE_ALWAYS
	root = Control.new()
	root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(root)
	var theme := Theme.new()
	theme.default_font_size = 20
	root.theme = theme
	root.layout_direction = Control.LAYOUT_DIRECTION_RTL if _language() == "ar" else Control.LAYOUT_DIRECTION_LTR
	show_menu()


func _language() -> String:
	return str(main.save_data.settings.get("language","en")) if main and main.save_data else "en"


func _t(key: String) -> String:
	var lang := _language()
	return translations.get(lang,translations["en"]).get(key,translations["en"].get(key,key))


func _clear(node: Control) -> void:
	if node == root:
		overlay_root = null
		settings_root = null
		touch = null
	for child in node.get_children():
		node.remove_child(child)
		child.queue_free()


func _style(color_value: Color = Color(.055,.10,.18,.92), border: Color = Color(.25,.65,.95,.65)) -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color = color_value
	style.border_color = border
	style.set_border_width_all(2)
	style.set_corner_radius_all(12)
	style.content_margin_left = 18
	style.content_margin_right = 18
	style.content_margin_top = 12
	style.content_margin_bottom = 12
	return style


func _button(text_value: String, callback: Callable) -> Button:
	var button := Button.new()
	button.text = text_value
	button.custom_minimum_size = Vector2(230,48)
	button.add_theme_stylebox_override("normal",_style())
	button.add_theme_stylebox_override("hover",_style(Color(.10,.25,.38,.96),Color(.35,.85,1,.9)))
	button.pressed.connect(callback)
	return button


func _label(text_value: String, size_value: int = 20, color_value: Color = Color(.90,.95,1)) -> Label:
	var label := Label.new()
	label.text = text_value
	label.add_theme_font_size_override("font_size",size_value)
	label.add_theme_color_override("font_color",color_value)
	return label


func _full_rect(control: Control) -> void:
	control.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)


func _center_panel(panel: Control, width_value: float = 620, height_value: float = 620, parent: Control = null) -> void:
	var center := CenterContainer.new()
	_full_rect(center)
	center.add_child(panel)
	panel.custom_minimum_size = Vector2(width_value,height_value)
	(parent if parent else root).add_child(center)


func show_menu() -> void:
	get_tree().paused = false
	current_screen = "menu"
	_clear(root)
	menu_root = Control.new()
	_full_rect(menu_root)
	menu_root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	root.add_child(menu_root)
	var shade := ColorRect.new()
	shade.color = Color(.015,.025,.07,.28)
	_full_rect(shade)
	menu_root.add_child(shade)
	var panel := PanelContainer.new()
	panel.add_theme_stylebox_override("panel",_style(Color(.025,.055,.12,.91),Color(.25,.75,1,.75)))
	var box := VBoxContainer.new()
	box.add_theme_constant_override("separation",12)
	panel.add_child(box)
	box.add_child(_label(_t("title"),54,Color(.35,.85,1)))
	box.add_child(_label(_t("subtitle"),17,Color(.85,.90,1)))
	box.add_child(HSeparator.new())
	fighter_picker = OptionButton.new()
	fighter_picker.custom_minimum_size = Vector2(480,46)
	var fighters: Array = main.fighter_data
	for i in range(fighters.size()):
		fighter_picker.add_item(str(fighters[i].get("name",i)),i)
	fighter_picker.select(clampi(int(main.selected_fighter),0,fighters.size() - 1))
	box.add_child(_label(_t("fighter"),18))
	box.add_child(fighter_picker)
	mode_picker = OptionButton.new()
	mode_picker.custom_minimum_size = Vector2(480,46)
	for item in [["story","STORY LADDER"],["free","FREE BATTLE"],["survival","SURVIVAL"],["training","TRAINING"],["race","FLIGHT RACE"],["daily","DAILY CHALLENGE"]]:
		mode_picker.add_item(_t(item[1].to_lower()), MODE_IDS.find(item[0]))
	mode_picker.select(maxi(0, MODE_IDS.find(main.selected_mode)))
	box.add_child(_label(_t("mode"),18))
	box.add_child(mode_picker)
	quality_picker = OptionButton.new()
	quality_picker.custom_minimum_size = Vector2(480,46)
	for item in ["Low","Medium","High"]:
		quality_picker.add_item(item)
	quality_picker.select(clampi(int(main.save_data.settings.get("quality",1)),0,2))
	box.add_child(_label(_t("quality"),18))
	box.add_child(quality_picker)
	language_picker = OptionButton.new()
	language_picker.custom_minimum_size = Vector2(480,46)
	for item in [["en","English"],["fr","Français"],["ar","العربية"]]:
		language_picker.add_item(item[1], LANGUAGE_IDS.find(item[0]))
	language_picker.select(maxi(0, LANGUAGE_IDS.find(_language())))
	language_picker.item_selected.connect(_on_language_selected)
	box.add_child(_label(_t("language"),18))
	box.add_child(language_picker)
	box.add_child(_button(_t("start"),_on_start))
	var row := HBoxContainer.new()
	row.add_child(_button(_t("settings"),show_settings))
	row.add_child(_button(_t("credits"),show_credits))
	box.add_child(row)
	_center_panel(panel,650,680)


func _on_start() -> void:
	var mode_index := clampi(mode_picker.selected, 0, MODE_IDS.size() - 1)
	main.start_run(fighter_picker.selected,MODE_IDS[mode_index],int(quality_picker.selected))


func _on_language_selected(index: int) -> void:
	var lang: String = LANGUAGE_IDS[clampi(index, 0, LANGUAGE_IDS.size() - 1)]
	main.set_language(lang)
	show_menu()


func show_hud() -> void:
	current_screen = "hud"
	_clear(root)
	hud_root = Control.new()
	_full_rect(hud_root)
	hud_root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	root.add_child(hud_root)
	player_name = _label("",22,Color(.45,.90,1))
	player_name.position = Vector2(24,18)
	hud_root.add_child(player_name)
	player_bar = _bar(Vector2(24,52),Vector2(330,22),Color(.15,.75,1))
	hud_root.add_child(player_bar)
	player_ki = _bar(Vector2(24,80),Vector2(260,12),Color(.95,.65,.15))
	hud_root.add_child(player_ki)
	player_super = _bar(Vector2(24,98),Vector2(260,10),Color(1,.30,.65))
	hud_root.add_child(player_super)
	enemy_name = _label("",22,Color(1,.65,.40))
	enemy_name.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	enemy_name.position = Vector2(-370,18)
	hud_root.add_child(enemy_name)
	enemy_bar = _bar(Vector2(-354,52),Vector2(330,22),Color(1,.30,.16))
	enemy_bar.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	hud_root.add_child(enemy_bar)
	objective_label = _label("",20,Color(1,.90,.55))
	objective_label.set_anchors_preset(Control.PRESET_CENTER_TOP)
	objective_label.position = Vector2(-250,18)
	objective_label.custom_minimum_size = Vector2(500,30)
	objective_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	hud_root.add_child(objective_label)
	combo_label = _label("",32,Color(1,.85,.25))
	combo_label.set_anchors_preset(Control.PRESET_CENTER)
	combo_label.position = Vector2(-150,-100)
	hud_root.add_child(combo_label)
	message_label = _label("",22,Color(1,1,1))
	message_label.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	message_label.position = Vector2(-300,-150)
	message_label.custom_minimum_size = Vector2(600,40)
	message_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	hud_root.add_child(message_label)
	subtitle_label = _label("",18,Color(.85,.90,1))
	subtitle_label.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	subtitle_label.position = Vector2(-350,-105)
	subtitle_label.custom_minimum_size = Vector2(700,30)
	subtitle_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	hud_root.add_child(subtitle_label)
	var pause_button := _button("II",show_pause)
	pause_button.custom_minimum_size = Vector2(52,44)
	pause_button.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	pause_button.position = Vector2(-68,18)
	hud_root.add_child(pause_button)
	touch = TOUCH.new()
	hud_root.add_child(touch)
	touch.setup(main)
	touch.set_player(main.player)
	touch.action_requested.connect(_on_touch_action)
	touch.camera_dragged.connect(_on_camera_drag)
	touch.visible = bool(main.save_data.settings.get("touch",true))
	update_hud()


func _bar(position_value: Vector2, size_value: Vector2, color_value: Color) -> ProgressBar:
	var bar := ProgressBar.new()
	bar.position = position_value
	bar.size = size_value
	bar.custom_minimum_size = size_value
	bar.max_value = 100
	bar.value = 100
	bar.show_percentage = false
	var background := StyleBoxFlat.new()
	background.bg_color = Color(.02,.04,.09,.75)
	background.set_corner_radius_all(8)
	bar.add_theme_stylebox_override("background",background)
	var fill := StyleBoxFlat.new()
	fill.bg_color = color_value
	fill.set_corner_radius_all(8)
	bar.add_theme_stylebox_override("fill",fill)
	return bar


func _on_touch_action(action: String) -> void:
	if main.player and is_instance_valid(main.player):
		main.player.request_action(action)


func _on_camera_drag(relative: Vector2) -> void:
	main.camera_yaw -= relative.x * .006 * float(main.save_data.settings.get("sensitivity",1.0))


func update_hud() -> void:
	if current_screen != "hud" or not main.player or not is_instance_valid(main.player):
		return
	var p = main.player
	var e = main.enemy
	player_name.text = str(p.fighter_data.get("name","")) + "  ·  " + str(p.form_names[p.form])
	player_bar.max_value = p.max_health
	player_bar.value = p.health
	player_ki.max_value = p.max_ki
	player_ki.value = p.ki
	player_super.value = p.super_meter
	if e and is_instance_valid(e):
		enemy_name.text = str(e.fighter_data.get("name",""))
		enemy_bar.max_value = e.max_health
		enemy_bar.value = e.health
	objective_label.text = _objective_text()
	combo_label.text = ("COMBO  x%d" % main.combo_count) if main.combo_count > 1 else ""
	if main.mode == "training":
		var frame_text := "STARTUP %.2f  ACTIVE %.2f  RECOVERY %.2f" % [p.hit_at,p.action_duration * .25,maxf(0,p.action_duration - p.hit_at)]
		message_label.text = frame_text
	elif main.mode == "race":
		message_label.text = "RINGS  %d / %d" % [main.rings_passed,main.arena.race_rings.size()]
	else:
		message_label.text = main.status_message


func _objective_text() -> String:
	match main.mode:
		"story": return _t("story") + "  %d / 10" % (int(main.save_data.story_progress) + 1)
		"survival": return _t("survival") + "  ·  WAVE %d" % main.wave
		"training": return _t("training")
		"race": return _t("race")
		"daily": return _t("daily")
		_: return _t("free")


func show_pause() -> void:
	if current_screen != "hud" or (overlay_root and is_instance_valid(overlay_root)):
		return
	main.paused = true
	get_tree().paused = true
	overlay_root = Control.new()
	_full_rect(overlay_root)
	root.add_child(overlay_root)
	var shade := ColorRect.new()
	shade.color = Color(.01,.02,.06,.72)
	_full_rect(shade)
	overlay_root.add_child(shade)
	var panel := PanelContainer.new()
	panel.add_theme_stylebox_override("panel",_style())
	var box := VBoxContainer.new()
	panel.add_child(box)
	box.add_child(_label(_t("pause"),38,Color(.35,.85,1)))
	box.add_child(_button(_t("resume"),resume))
	box.add_child(_button(_t("settings"),show_settings))
	box.add_child(_button(_t("menu"),main.return_to_menu))
	_center_panel(panel,420,360,overlay_root)


func resume() -> void:
	current_screen = "hud"
	main.paused = false
	get_tree().paused = false
	if overlay_root and is_instance_valid(overlay_root):
		overlay_root.queue_free()
	overlay_root = null


func show_results(won: bool, title_text: String = "") -> void:
	current_screen = "results"
	main.paused = true
	get_tree().paused = true
	_clear(root)
	var shade := ColorRect.new()
	shade.color = Color(.01,.02,.06,.60)
	_full_rect(shade)
	root.add_child(shade)
	var panel := PanelContainer.new()
	panel.add_theme_stylebox_override("panel",_style(Color(.025,.055,.12,.96)))
	var box := VBoxContainer.new()
	panel.add_child(box)
	box.add_child(_label(title_text if title_text != "" else (_t("victory") if won else _t("defeat")),46,Color(.35,.85,1) if won else Color(1,.40,.25)))
	box.add_child(_label("XP  +%d     MAX COMBO  %d" % [main.last_xp,main.max_combo],22))
	box.add_child(_label("Level %d  ·  %d XP" % [int(main.save_data.level),int(main.save_data.xp)],18))
	if won and main.mode == "story" and int(main.save_data.story_progress) < 10:
		box.add_child(_button(_t("next"),main.next_fight))
	box.add_child(_button(_t("rematch"),main.rematch))
	box.add_child(_button(_t("menu"),main.return_to_menu))
	_center_panel(panel,540,400)


func show_settings() -> void:
	settings_return_screen = current_screen
	settings_was_paused = main.paused
	current_screen = "settings"
	if settings_root and is_instance_valid(settings_root):
		settings_root.queue_free()
	settings_root = Control.new()
	_full_rect(settings_root)
	settings_root.mouse_filter = Control.MOUSE_FILTER_STOP
	root.add_child(settings_root)
	var shade := ColorRect.new()
	shade.color = Color(.01,.02,.06,.72)
	_full_rect(shade)
	settings_root.add_child(shade)
	var panel := PanelContainer.new()
	panel.add_theme_stylebox_override("panel",_style())
	var box := VBoxContainer.new()
	panel.add_child(box)
	box.add_child(_label(_t("settings"),36,Color(.35,.85,1)))
	quality_picker = OptionButton.new()
	for item in ["Low","Medium","High"]:
		quality_picker.add_item(item)
	quality_picker.select(int(main.save_data.settings.quality))
	quality_picker.item_selected.connect(_on_quality_setting)
	box.add_child(_label(_t("quality"),18))
	box.add_child(quality_picker)
	fps_picker = OptionButton.new()
	fps_picker.add_item("30 FPS")
	fps_picker.add_item("60 FPS")
	fps_picker.select(0 if int(main.save_data.settings.fps_cap) == 30 else 1)
	fps_picker.item_selected.connect(_on_fps_setting)
	box.add_child(_label("FPS cap",18))
	box.add_child(fps_picker)
	sensitivity_slider = HSlider.new()
	sensitivity_slider.min_value = .3
	sensitivity_slider.max_value = 2.5
	sensitivity_slider.step = .05
	sensitivity_slider.value = float(main.save_data.settings.sensitivity)
	sensitivity_slider.value_changed.connect(_on_sensitivity)
	box.add_child(_label("Camera sensitivity",18))
	box.add_child(sensitivity_slider)
	subtitles_check = CheckButton.new()
	subtitles_check.text = "Subtitles"
	subtitles_check.button_pressed = bool(main.save_data.settings.subtitles)
	subtitles_check.toggled.connect(_on_subtitles)
	box.add_child(subtitles_check)
	touch_check = CheckButton.new()
	touch_check.text = "Touch controls"
	touch_check.button_pressed = bool(main.save_data.settings.touch)
	touch_check.toggled.connect(_on_touch_setting)
	box.add_child(touch_check)
	opacity_slider = HSlider.new()
	opacity_slider.min_value = .15
	opacity_slider.max_value = 1.0
	opacity_slider.value = float(main.save_data.settings.opacity)
	opacity_slider.value_changed.connect(_on_opacity)
	box.add_child(_label(_t("opacity"),18))
	box.add_child(opacity_slider)
	scale_slider = HSlider.new()
	scale_slider.min_value = .65
	scale_slider.max_value = 1.55
	scale_slider.value = float(main.save_data.settings.button_scale)
	scale_slider.value_changed.connect(_on_scale)
	box.add_child(_label(_t("size"),18))
	box.add_child(scale_slider)
	var layout_button := _button(_t("layout"),_toggle_layout_editor)
	layout_button.disabled = not (touch and is_instance_valid(touch))
	box.add_child(layout_button)
	box.add_child(_button(_t("back"),_close_settings))
	_center_panel(panel,560,690,settings_root)


func _close_settings() -> void:
	if settings_root and is_instance_valid(settings_root):
		settings_root.queue_free()
	settings_root = null
	if main.state == "menu" or settings_return_screen == "menu":
		show_menu()
		return
	current_screen = "hud"
	if settings_was_paused:
		main.paused = true
		get_tree().paused = true
		if not (overlay_root and is_instance_valid(overlay_root)):
			show_pause()
	else:
		resume()


func _on_quality_setting(index: int) -> void:
	main.set_quality(index)


func _on_fps_setting(index: int) -> void:
	main.set_fps_cap(30 if index == 0 else 60)


func _on_sensitivity(value: float) -> void:
	main.save_data.settings.sensitivity = value
	main.save_data.save()


func _on_subtitles(value: bool) -> void:
	main.save_data.settings.subtitles = value
	main.save_data.save()


func _on_touch_setting(value: bool) -> void:
	main.save_data.settings.touch = value
	main.save_data.save()
	if touch and is_instance_valid(touch):
		touch.visible = value


func _on_opacity(value: float) -> void:
	main.save_data.settings.opacity = value
	main.save_data.save()
	if touch and is_instance_valid(touch):
		touch.set_opacity(value)


func _on_scale(value: float) -> void:
	main.save_data.settings.button_scale = value
	main.save_data.save()
	if touch and is_instance_valid(touch):
		touch.set_button_scale(value)


func _toggle_layout_editor() -> void:
	if not (touch and is_instance_valid(touch)):
		return
	touch.set_layout_editor(not touch.layout_editor)
	if message_label and is_instance_valid(message_label):
		message_label.text = "Touch layout editor: drag buttons and joystick; sliders resize/recolor."


func show_credits() -> void:
	current_screen = "credits"
	_clear(root)
	var panel := PanelContainer.new()
	panel.add_theme_stylebox_override("panel",_style())
	var box := VBoxContainer.new()
	panel.add_child(box)
	box.add_child(_label(_t("credits_title"),32,Color(.35,.85,1)))
	var text := _label("",17)
	text.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	text.custom_minimum_size = Vector2(760,450)
	var csv_path := "res://assets/credits.csv"
	var credits := "Original procedural art, animation, audio and code: Sky Fury project contributors (CC0-1.0).\n\n"
	if FileAccess.file_exists(csv_path):
		credits += FileAccess.get_file_as_string(csv_path)
	else:
		credits += "Godot Engine — MIT — Godot contributors\ngodot-cpp — MIT — Godot contributors\nNo third-party character, music or texture assets."
	text.text = credits
	box.add_child(text)
	box.add_child(_button(_t("back"),show_menu))
	_center_panel(panel,820,600)
