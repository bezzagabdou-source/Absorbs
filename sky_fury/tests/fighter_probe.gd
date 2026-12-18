extends "res://scripts/fighter.gd"
## Test double: record ki selection without constructing scene resources.

var requested_ki_kind := ""


func _fire_ki(kind: String) -> void:
	requested_ki_kind = kind
