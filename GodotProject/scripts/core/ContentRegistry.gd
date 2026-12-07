extends Node

## Modular content registry:
## Discovers built-in parts/outfits PLUS any custom .glb / .gltf / .tscn assets
## placed in res://assets/mods/vehicles, parts, or clothing without code edits.

var mod_vehicles: Array[String] = []
var mod_parts: Array[String] = []
var mod_clothing: Array[String] = []

const PAINT_FINISHES := {
	"gloss": {"label": "Brillant", "metallic": 0.15, "roughness": 0.08, "clearcoat": 1.0},
	"matte": {"label": "Mat", "metallic": 0.05, "roughness": 0.72, "clearcoat": 0.0},
	"metallic": {"label": "Metallise", "metallic": 0.82, "roughness": 0.18, "clearcoat": 1.0},
	"chrome": {"label": "Chrome", "metallic": 1.0, "roughness": 0.03, "clearcoat": 0.6}
}

const SPOILER_OPTIONS := ["none", "lip", "gt_wing", "drift_wing"]
const BUMPER_OPTIONS := ["stock", "sport", "race_splitter"]
const SKIRT_OPTIONS := ["stock", "aero", "widebody"]
const RIM_OPTIONS := ["stock", "multispoke", "deep_dish", "track_gold"]

const HAIR_STYLES := ["short", "medium", "long", "ponytail", "buzz"]
const TOP_STYLES := ["tshirt", "shirt", "jacket", "hoodie"]
const BOTTOM_STYLES := ["jeans", "shorts", "track_pants"]


func _ready() -> void:
	refresh_mods()


func refresh_mods() -> void:
	mod_vehicles = _scan_folder("res://assets/mods/vehicles")
	mod_parts = _scan_folder("res://assets/mods/parts")
	mod_clothing = _scan_folder("res://assets/mods/clothing")


func _scan_folder(path: String) -> Array[String]:
	var found: Array[String] = []
	var dir := DirAccess.open(path)
	if dir == null:
		return found
	dir.list_dir_begin()
	var file_name := dir.get_next()
	while file_name != "":
		if not dir.current_is_dir():
			var lower := file_name.to_lower()
			if lower.ends_with(".glb") or lower.ends_with(".gltf") or lower.ends_with(".tscn"):
				found.append(path.path_join(file_name))
		file_name = dir.get_next()
	dir.list_dir_end()
	return found


func instantiate_mod_asset(res_path: String) -> Node3D:
	if not ResourceLoader.exists(res_path):
		return null
	var packed := load(res_path)
	if packed is PackedScene:
		var inst = packed.instantiate()
		if inst is Node3D:
			return inst
	return null
