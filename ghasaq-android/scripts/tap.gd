class_name Tap extends BaseButton
## One button of the game: draws itself, shrinks a little under the thumb.
var paint := Callable(); var shrink := 0.975
func _init() -> void: focus_mode = Control.FOCUS_ALL; button_down.connect(_press.bind(true)); button_up.connect(_press.bind(false)); mouse_entered.connect(queue_redraw); mouse_exited.connect(queue_redraw); focus_entered.connect(queue_redraw); focus_exited.connect(queue_redraw)
func _press(d: bool) -> void: pivot_offset = size / 2; create_tween().tween_property(self, "scale", Vector2.ONE * (shrink if d else 1.0), 0.09); queue_redraw()
func _draw() -> void:
	if paint.is_valid(): paint.call(self)
	if has_focus() and Input.get_connected_joypads().size() > 0: draw_rect(Rect2(-3, -3, size.x + 6, size.y + 6), Color("ffb25a"), false, 3)
