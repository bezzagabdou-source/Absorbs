extends Control
## Repositionable, resizable multi-touch layout with saved preferences.

signal action_requested(action: String)
signal camera_dragged(relative: Vector2)

const JOYSTICK = preload("res://scripts/touch_joystick.gd")

var main
var player
var joystick
var buttons: Dictionary = {}
var layout_editor := false
var opacity := .62
var button_scale := 1.0
var last_viewport := Vector2.ZERO
var drag_target: Control
var drag_offset := Vector2.ZERO
var positions: Dictionary = {}


func setup(main_ref) -> void:
	main = main_ref
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_load_layout()
	if main_ref and main_ref.save_data:
		opacity = float(main_ref.save_data.settings.get("opacity", opacity))
		button_scale = float(main_ref.save_data.settings.get("button_scale", button_scale))
	joystick = JOYSTICK.new()
	joystick.name = "MoveJoystick"
	joystick.moved.connect(_on_move)
	add_child(joystick)
	var definitions := [
		["light","L","Light"],["heavy","H","Heavy"],["ki","KI","Ki blast"],
		["guard","G","Guard"],["dodge","D","Dodge"],["jump","J","Jump / Fly"],
		["transform","T","Transform"],["special","S","Special"],
	]
	for definition in definitions:
		var action: String = definition[0]
		var button := Button.new()
		button.name = action.capitalize() + "Button"
		button.text = definition[1]
		button.tooltip_text = definition[2]
		button.focus_mode = Control.FOCUS_NONE
		button.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
		button.add_theme_font_size_override("font_size",18)
		button.add_theme_color_override("font_color",Color(1,1,1,.92))
		button.pressed.connect(_on_action.bind(action))
		if action == "guard":
			button.button_down.connect(_on_guard_down)
			button.button_up.connect(_on_guard_up)
		add_child(button)
		buttons[action] = button
		_style_button(button)
	resized.connect(_reposition)
	get_viewport().size_changed.connect(_reposition)
	_reposition()


func set_player(value) -> void:
	player = value


func _on_move(value: Vector2) -> void:
	if player and is_instance_valid(player):
		player.external_move = Vector2.ZERO if main and main.paused else value


func _on_action(action: String) -> void:
	if layout_editor or action == "guard" or (main and main.paused):
		return
	if player and is_instance_valid(player):
		player.request_action(action)
	if main and main.android:
		main.android.haptic(.35)


func _on_guard_down() -> void:
	if layout_editor or (main and main.paused):
		return
	if player and is_instance_valid(player):
		player.request_action("guard")


func _on_guard_up() -> void:
	if layout_editor:
		return
	if main and main.paused:
		if player and is_instance_valid(player):
			player.request_action("release_guard")
		return
	if player and is_instance_valid(player):
		player.request_action("release_guard")


func _event_root_position(event: InputEvent) -> Vector2:
	if event is InputEventScreenTouch or event is InputEventScreenDrag \
			or event is InputEventMouseButton or event is InputEventMouseMotion:
		return get_global_transform().affine_inverse() * event.position
	return get_local_mouse_position()


func _input(event: InputEvent) -> void:
	if not layout_editor:
		return
	if event is InputEventScreenTouch or event is InputEventMouseButton:
		var root_position := _event_root_position(event)
		if event.pressed:
			drag_target = null
			for action in buttons:
				var button: Button = buttons[action]
				if Rect2(button.position,button.size).has_point(root_position):
					drag_target = button
					break
			if not drag_target and joystick and Rect2(joystick.position,joystick.size).has_point(root_position):
				drag_target = joystick
			if drag_target:
				drag_offset = drag_target.position - root_position
				get_viewport().set_input_as_handled()
		elif drag_target:
			drag_target = null
			_save_layout()
			get_viewport().set_input_as_handled()
	elif event is InputEventScreenDrag or event is InputEventMouseMotion:
		if drag_target:
			var target := _event_root_position(event) + drag_offset
			var viewport_size := get_viewport_rect().size
			drag_target.position = Vector2(
				clampf(target.x,0.0,maxf(0.0,viewport_size.x-drag_target.size.x)),
				clampf(target.y,0.0,maxf(0.0,viewport_size.y-drag_target.size.y)))
			if drag_target == joystick:
				positions["joystick"] = drag_target.position
			else:
				for action in buttons:
					if buttons[action] == drag_target:
						positions[action] = drag_target.position
						break
			get_viewport().set_input_as_handled()


func _unhandled_input(event: InputEvent) -> void:
	if layout_editor or drag_target:
		if player and is_instance_valid(player):
			player.external_move = Vector2.ZERO
		return
	if main and main.paused:
		return
	if event is InputEventScreenDrag:
		camera_dragged.emit(event.relative)
	elif event is InputEventMouseMotion and Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT):
		camera_dragged.emit(event.relative)


func _style_button(button: Button) -> void:
	var style := StyleBoxFlat.new()
	style.bg_color = Color(.055,.10,.18,opacity)
	style.border_color = Color(.35,.75,1.0,.72)
	style.set_border_width_all(2)
	style.set_corner_radius_all(40)
	button.add_theme_stylebox_override("normal",style)
	var hover := style.duplicate() as StyleBoxFlat
	hover.bg_color = Color(.10,.22,.34,minf(.9,opacity + .18))
	button.add_theme_stylebox_override("hover",hover)
	var pressed := style.duplicate() as StyleBoxFlat
	pressed.bg_color = Color(.18,.50,.68,.82)
	button.add_theme_stylebox_override("pressed",pressed)


func _reposition() -> void:
	var viewport_size := get_viewport_rect().size
	if viewport_size.x < 1 or viewport_size.y < 1:
		return
	last_viewport = viewport_size
	var scale_value := clampf(minf(viewport_size.x / 1280.0,viewport_size.y / 720.0),.62,1.25) * button_scale
	var button_size := 76.0 * scale_value
	joystick.size = Vector2(154,154) * scale_value
	if not positions.has("joystick"):
		positions["joystick"] = Vector2(28 * scale_value,viewport_size.y - 184 * scale_value)
	joystick.radius = 62.0 * scale_value
	joystick.position = Vector2(clampf(positions["joystick"].x,0.0,viewport_size.x-joystick.size.x),clampf(positions["joystick"].y,0.0,viewport_size.y-joystick.size.y))
	var offsets := {
		"light":Vector2(34,34),"heavy":Vector2(126,34),"ki":Vector2(34,126),
		"guard":Vector2(126,126),"dodge":Vector2(218,34),"jump":Vector2(218,126),
		"transform":Vector2(34,218),"special":Vector2(126,218),
	}
	for action in buttons:
		var button: Button = buttons[action]
		button.size = Vector2.ONE * button_size
		# Offsets are reference pixels; saved positions override the responsive default.
		var offset: Vector2 = offsets[action]
		var default_position: Vector2 = viewport_size - (offset * scale_value + Vector2(button_size,button_size))
		var saved: Vector2 = positions.get(action,default_position)
		button.position = Vector2(clampf(saved.x,0.0,viewport_size.x-button.size.x),clampf(saved.y,0.0,viewport_size.y-button.size.y))
		_style_button(button)


func set_layout_editor(enabled: bool) -> void:
	layout_editor = enabled
	drag_target = null
	if player and is_instance_valid(player):
		player.external_move = Vector2.ZERO
	for button in buttons.values():
		button.mouse_filter = Control.MOUSE_FILTER_STOP
	_reposition()


func set_opacity(value: float) -> void:
	opacity = clampf(value,.15,1.0)
	for button in buttons.values():
		_style_button(button)
	_save_layout()


func set_button_scale(value: float) -> void:
	button_scale = clampf(value,.65,1.55)
	positions.clear()
	_reposition()
	_save_layout()


func _save_layout() -> void:
	var file := FileAccess.open("user://touch_layout.json",FileAccess.WRITE)
	if file:
		file.store_string(JSON.stringify({"opacity":opacity,"scale":button_scale,"positions":positions}))


func _load_layout() -> void:
	if not FileAccess.file_exists("user://touch_layout.json"):
		return
	var parsed = JSON.parse_string(FileAccess.get_file_as_string("user://touch_layout.json"))
	if parsed is Dictionary:
		opacity = float(parsed.get("opacity",opacity))
		button_scale = float(parsed.get("scale",button_scale))
		var saved_positions = parsed.get("positions",{})
		if saved_positions is Dictionary:
			for key in saved_positions:
				var value = saved_positions[key]
				if value is Array and value.size() >= 2:
					positions[key] = Vector2(float(value[0]),float(value[1]))
