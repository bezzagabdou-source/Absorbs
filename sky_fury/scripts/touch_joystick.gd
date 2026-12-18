extends Control
## Multi-touch analog joystick with independent finger tracking.

signal moved(value: Vector2)

var active_finger := -1
var knob := Vector2.ZERO
var radius := 62.0
var color := Color(.35,.75,1.0,.65)


func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	custom_minimum_size = Vector2(150,150)


func _gui_input(event: InputEvent) -> void:
	if event is InputEventScreenTouch:
		if event.pressed and active_finger == -1:
			active_finger = event.index
			_update_knob(event.position)
		elif not event.pressed and event.index == active_finger:
			active_finger = -1
			knob = Vector2.ZERO
			moved.emit(Vector2.ZERO)
			queue_redraw()
	elif event is InputEventScreenDrag and event.index == active_finger:
		_update_knob(event.position)
	elif event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
		if event.pressed and active_finger == -1:
			active_finger = 1000
			_update_knob(event.position)
		elif not event.pressed and active_finger == 1000:
			active_finger = -1
			knob = Vector2.ZERO
			moved.emit(Vector2.ZERO)
			queue_redraw()
	elif event is InputEventMouseMotion and active_finger == 1000:
		_update_knob(event.position)


func _update_knob(point: Vector2) -> void:
	var center := size * .5
	var delta := point - center
	if delta.length() > radius:
		delta = delta.normalized() * radius
	knob = delta
	moved.emit(delta / radius)
	queue_redraw()


func _draw() -> void:
	var center := size * .5
	draw_circle(center,radius + 8,Color(.02,.04,.10,.28))
	draw_arc(center,radius + 8,0,TAU,48,Color(.45,.75,1.0,.40),2.0,true)
	draw_circle(center + knob,24,Color(color))
	draw_arc(center + knob,24,0,TAU,32,Color(1,1,1,.65),2.0,true)
