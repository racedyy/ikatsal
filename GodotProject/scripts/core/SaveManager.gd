extends Node

const SAVE_PATH := "user://owd_save.json"

signal currency_changed(new_amount: int)
signal save_loaded()

var data: Dictionary = {
	"currency": 75000,
	"time_of_day": 10.5,
	"weather": "clear",
	"best_drift_score": 0,
	"vehicle": {
		"primary_color": "#d91616",
		"secondary_color": "#181a1f",
		"finish": "metallic",
		"spoiler": "gt_wing",
		"front_bumper": "sport",
		"side_skirts": "aero",
		"rims": "multispoke",
		"neon_enabled": false,
		"neon_color": "#00d9ff",
		"window_tint": 0.35,
		"ride_height": 0.0,
		"engine_level": 1,
		"turbo_level": 1,
		"brakes_level": 1,
		"suspension_level": 1,
		"tires_level": 1
	},
	"character": {
		"name": "Claire",
		"height_scale": 1.0,
		"build_scale": 1.0,
		"skin_color": "#e0b394",
		"hair_color": "#261c17",
		"hair_style": "medium",
		"top_style": "jacket",
		"top_color": "#eae6df",
		"bottom_style": "jeans",
		"bottom_color": "#2b4263",
		"shoes_color": "#1a1a1d",
		"has_sunglasses": false,
		"has_cap": false,
		"has_watch": true
	}
}


func _ready() -> void:
	load_game()


func save_game() -> bool:
	var f := FileAccess.open(SAVE_PATH, FileAccess.WRITE)
	if f == null:
		return false
	f.store_string(JSON.stringify(data, "\t"))
	f.close()
	return true


func load_game() -> void:
	if not FileAccess.file_exists(SAVE_PATH):
		save_loaded.emit()
		return
	var f := FileAccess.open(SAVE_PATH, FileAccess.READ)
	if f == null:
		return
	var parsed = JSON.parse_string(f.get_as_text())
	f.close()
	if typeof(parsed) == TYPE_DICTIONARY:
		_merge_dict(data, parsed)
	save_loaded.emit()


func _merge_dict(target: Dictionary, incoming: Dictionary) -> void:
	for k in incoming.keys():
		if target.has(k) and typeof(target[k]) == TYPE_DICTIONARY and typeof(incoming[k]) == TYPE_DICTIONARY:
			_merge_dict(target[k], incoming[k])
		else:
			target[k] = incoming[k]


func get_currency() -> int:
	return int(data.get("currency", 0))


func add_currency(amount: int) -> void:
	if amount <= 0:
		return
	data["currency"] = get_currency() + amount
	currency_changed.emit(data["currency"])
	save_game()


func spend_currency(amount: int) -> bool:
	if amount < 0 or get_currency() < amount:
		return false
	data["currency"] = get_currency() - amount
	currency_changed.emit(data["currency"])
	save_game()
	return true
