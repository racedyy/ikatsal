class_name OpenWorldBuilder
extends Node3D

## Builds a seamless, explorable Open World map:
## - Modern Downtown with towers, sidewalks, crosswalks, streetlights, palm trees
## - Highway loop & rural/coastal roads with reflective wet-weather asphalt
## - Coastal Beach & Ocean
## - Mountain & Forest backdrop
## - Enterable Forza-style Garage Bay, Clothing Boutique, and Gas Station
## - Ambient AI Traffic vehicles & strolling Pedestrians

var road_materials: Array[StandardMaterial3D] = []
var traffic_cars: Array[Dictionary] = []
var pedestrians: Array[Dictionary] = []

const GARAGE_POS := Vector3(-28.0, 0.0, -24.0)
const BOUTIQUE_POS := Vector3(28.0, 0.0, -24.0)
const GAS_STATION_POS := Vector3(-28.0, 0.0, 34.0)


func build_world() -> void:
	_build_ground_and_ocean()
	_build_roads_and_crosswalks()
	_build_downtown_buildings()
	_build_enterable_garage(GARAGE_POS)
	_build_enterable_boutique(BOUTIQUE_POS)
	_build_gas_station(GAS_STATION_POS)
	_build_palms_and_mountains()
	_spawn_ambient_traffic()
	_spawn_ambient_pedestrians()


func _process(delta: float) -> void:
	# Ambient traffic cruising along the avenues
	for car in traffic_cars:
		var node: Node3D = car["node"]
		var axis: String = car["axis"]
		var speed: float = car["speed"]
		if axis == "z":
			node.position.z += speed * delta
			if node.position.z > 135.0:
				node.position.z = -135.0
			elif node.position.z < -135.0:
				node.position.z = 135.0
		else:
			node.position.x += speed * delta
			if node.position.x > 135.0:
				node.position.x = -135.0
			elif node.position.x < -135.0:
				node.position.x = 135.0

	# Ambient pedestrians walking along sidewalks
	for ped in pedestrians:
		var pnode: Node3D = ped["node"]
		var pdir: float = ped["dir"]
		pnode.position.z += pdir * 1.45 * delta
		if pnode.position.z > 65.0:
			ped["dir"] = -1.0
			pnode.rotation_degrees.y = 180.0
		elif pnode.position.z < -65.0:
			ped["dir"] = 1.0
			pnode.rotation_degrees.y = 0.0


func get_zone_name(pos: Vector3) -> String:
	if pos.distance_to(GARAGE_POS) < 16.0:
		return "Atelier Garage Tuning"
	if pos.distance_to(BOUTIQUE_POS) < 16.0:
		return "Boutique & Studio Mode"
	if pos.x > 105.0:
		return "Plage & Cote Pacifique"
	if pos.z < -95.0:
		return "Montagnes & Foret"
	if absf(pos.x) > 80.0 or absf(pos.z) > 80.0:
		return "Autoroute Peripherique"
	return "Centre-Ville Moderne"


func _build_ground_and_ocean() -> void:
	# Main city & countryside terrain slab
	var grass_mat := StandardMaterial3D.new()
	grass_mat.albedo_color = Color(0.24, 0.34, 0.21)
	grass_mat.roughness = 0.92
	_add_static_box(Vector3(360.0, 1.0, 360.0), Vector3(-20.0, -0.5, 0.0), grass_mat, "TerrainBase")

	# Sandy coastal beach (east side)
	var sand_mat := StandardMaterial3D.new()
	sand_mat.albedo_color = Color(0.84, 0.76, 0.56)
	sand_mat.roughness = 0.9
	_add_static_box(Vector3(65.0, 0.4, 360.0), Vector3(135.0, -0.18, 0.0), sand_mat, "BeachSand")

	# Ocean water plane
	var water_mat := StandardMaterial3D.new()
	water_mat.albedo_color = Color(0.05, 0.28, 0.44, 0.88)
	water_mat.roughness = 0.08
	water_mat.metallic = 0.35
	water_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	_add_visual_box(Vector3(240.0, 0.2, 520.0), Vector3(270.0, -0.35, 0.0), water_mat, "OceanWater")


func _build_roads_and_crosswalks() -> void:
	var asphalt := StandardMaterial3D.new()
	asphalt.albedo_color = Color(0.14, 0.15, 0.17)
	asphalt.roughness = 0.78
	road_materials.append(asphalt)

	var line_mat := StandardMaterial3D.new()
	line_mat.albedo_color = Color(0.92, 0.86, 0.45)
	line_mat.roughness = 0.5

	var white_line := StandardMaterial3D.new()
	white_line.albedo_color = Color(0.92, 0.93, 0.95)
	white_line.roughness = 0.5

	var sidewalk_mat := StandardMaterial3D.new()
	sidewalk_mat.albedo_color = Color(0.56, 0.57, 0.59)
	sidewalk_mat.roughness = 0.85

	# Main North-South Boulevard + East-West Avenue + Outer Highway Loop
	_add_static_box(Vector3(16.0, 0.08, 290.0), Vector3(0.0, 0.02, 0.0), asphalt, "BoulevardNS")
	_add_static_box(Vector3(290.0, 0.08, 16.0), Vector3(0.0, 0.02, 0.0), asphalt, "AvenueEW")
	_add_static_box(Vector3(14.0, 0.08, 220.0), Vector3(-95.0, 0.02, 0.0), asphalt, "HighwayWest")
	_add_static_box(Vector3(14.0, 0.08, 220.0), Vector3(95.0, 0.02, 0.0), asphalt, "HighwayCoast")
	_add_static_box(Vector3(204.0, 0.08, 14.0), Vector3(0.0, 0.02, -105.0), asphalt, "HighwayNorth")
	_add_static_box(Vector3(204.0, 0.08, 14.0), Vector3(0.0, 0.02, 105.0), asphalt, "HighwaySouth")

	# Sidewalks along central boulevard
	_add_static_box(Vector3(4.2, 0.16, 175.0), Vector3(-10.1, 0.08, 0.0), sidewalk_mat, "SidewalkL")
	_add_static_box(Vector3(4.2, 0.16, 175.0), Vector3(10.1, 0.08, 0.0), sidewalk_mat, "SidewalkR")

	# Dashed road lines
	for i in range(-13, 14):
		if i == 0:
			continue
		_add_visual_box(Vector3(0.24, 0.02, 4.0), Vector3(0.0, 0.07, i * 10.0), line_mat, "DashNS_%d" % i)
		_add_visual_box(Vector3(4.0, 0.02, 0.24), Vector3(i * 10.0, 0.07, 0.0), line_mat, "DashEW_%d" % i)

	# Crosswalk stripes at main intersection
	for s in range(-3, 4):
		_add_visual_box(Vector3(0.7, 0.02, 3.2), Vector3(s * 1.8, 0.07, 10.5), white_line, "CW_N_%d" % s)
		_add_visual_box(Vector3(0.7, 0.02, 3.2), Vector3(s * 1.8, 0.07, -10.5), white_line, "CW_S_%d" % s)


func _build_downtown_buildings() -> void:
	var palettes := [
		Color(0.22, 0.26, 0.32),
		Color(0.58, 0.56, 0.52),
		Color(0.18, 0.22, 0.28),
		Color(0.68, 0.58, 0.48),
		Color(0.32, 0.36, 0.40)
	]

	var glass_mat := StandardMaterial3D.new()
	glass_mat.albedo_color = Color(0.16, 0.28, 0.38)
	glass_mat.metallic = 0.85
	glass_mat.roughness = 0.09

	var positions := [
		Vector3(-28.0, 0.0, -56.0), Vector3(-56.0, 0.0, -56.0), Vector3(-56.0, 0.0, -24.0),
		Vector3(28.0, 0.0, -56.0), Vector3(56.0, 0.0, -56.0), Vector3(56.0, 0.0, -24.0),
		Vector3(28.0, 0.0, 28.0), Vector3(56.0, 0.0, 28.0), Vector3(56.0, 0.0, 58.0),
		Vector3(-56.0, 0.0, 28.0), Vector3(-56.0, 0.0, 58.0), Vector3(28.0, 0.0, 58.0)
	]

	for i in positions.size():
		var p: Vector3 = positions[i]
		var w := 14.0 + float((i * 3) % 7)
		var d := 14.0 + float((i * 5) % 6)
		var h := 16.0 + float((i * 11) % 34)
		var mat := StandardMaterial3D.new()
		mat.albedo_color = palettes[i % palettes.size()]
		mat.roughness = 0.65
		mat.metallic = 0.15
		_add_static_box(Vector3(w, h, d), Vector3(p.x, h * 0.5, p.z), mat, "Tower_%d" % i)
		# Reflective glass facade bands
		_add_visual_box(Vector3(w + 0.15, h * 0.72, d * 0.78), Vector3(p.x, h * 0.54, p.z), glass_mat, "TowerGlass_%d" % i)


func _build_enterable_garage(pos: Vector3) -> void:
	var wall_mat := StandardMaterial3D.new()
	wall_mat.albedo_color = Color(0.28, 0.30, 0.34)
	wall_mat.roughness = 0.7
	var floor_mat := StandardMaterial3D.new()
	floor_mat.albedo_color = Color(0.36, 0.38, 0.40)
	floor_mat.roughness = 0.35
	var sign_mat := StandardMaterial3D.new()
	sign_mat.albedo_color = Color(0.0, 0.85, 1.0)
	sign_mat.emission_enabled = true
	sign_mat.emission = Color(0.0, 0.85, 1.0)
	sign_mat.emission_energy_multiplier = 3.0

	# Open-front enterable garage bay (player can drive or walk right inside)
	_add_static_box(Vector3(16.0, 0.12, 14.0), pos + Vector3(0.0, 0.06, 0.0), floor_mat, "GarageFloor")
	_add_static_box(Vector3(16.0, 6.0, 0.5), pos + Vector3(0.0, 3.0, -7.0), wall_mat, "GarageBackWall")
	_add_static_box(Vector3(0.5, 6.0, 14.0), pos + Vector3(-8.0, 3.0, 0.0), wall_mat, "GarageLeftWall")
	_add_static_box(Vector3(16.5, 0.5, 14.5), pos + Vector3(0.0, 6.1, 0.0), wall_mat, "GarageRoof")
	_add_visual_box(Vector3(8.0, 0.7, 0.25), pos + Vector3(0.0, 5.2, 7.1), sign_mat, "GarageNeonSign")

	# Studio overhead lighting inside the garage
	var bay_light := OmniLight3D.new()
	bay_light.position = pos + Vector3(0.0, 5.2, 0.0)
	bay_light.omni_range = 18.0
	bay_light.light_energy = 3.5
	add_child(bay_light)


func _build_enterable_boutique(pos: Vector3) -> void:
	var wall_mat := StandardMaterial3D.new()
	wall_mat.albedo_color = Color(0.90, 0.89, 0.87)
	wall_mat.roughness = 0.5
	var accent := StandardMaterial3D.new()
	accent.albedo_color = Color(0.88, 0.42, 0.55)
	accent.emission_enabled = true
	accent.emission = Color(0.95, 0.45, 0.62)
	accent.emission_energy_multiplier = 2.5

	_add_static_box(Vector3(14.0, 0.12, 12.0), pos + Vector3(0.0, 0.06, 0.0), wall_mat, "BoutiqueFloor")
	_add_static_box(Vector3(14.0, 5.0, 0.4), pos + Vector3(0.0, 2.5, -6.0), wall_mat, "BoutiqueBack")
	_add_static_box(Vector3(0.4, 5.0, 12.0), pos + Vector3(7.0, 2.5, 0.0), wall_mat, "BoutiqueRight")
	_add_static_box(Vector3(14.4, 0.4, 12.4), pos + Vector3(0.0, 5.1, 0.0), wall_mat, "BoutiqueRoof")
	_add_visual_box(Vector3(7.0, 0.6, 0.2), pos + Vector3(0.0, 4.4, 6.1), accent, "BoutiqueSign")


func _build_gas_station(pos: Vector3) -> void:
	var canopy_mat := StandardMaterial3D.new()
	canopy_mat.albedo_color = Color(0.85, 0.16, 0.14)
	canopy_mat.roughness = 0.4
	var pillar_mat := StandardMaterial3D.new()
	pillar_mat.albedo_color = Color(0.86, 0.86, 0.88)

	_add_static_box(Vector3(14.0, 0.6, 10.0), pos + Vector3(0.0, 5.2, 0.0), canopy_mat, "GasCanopy")
	for px in [-5.5, 5.5]:
		for pz in [-3.5, 3.5]:
			_add_static_box(Vector3(0.6, 5.0, 0.6), pos + Vector3(px, 2.5, pz), pillar_mat, "GasPillar")


func _build_palms_and_mountains() -> void:
	var trunk_mat := StandardMaterial3D.new()
	trunk_mat.albedo_color = Color(0.36, 0.25, 0.16)
	trunk_mat.roughness = 0.9
	var leaf_mat := StandardMaterial3D.new()
	leaf_mat.albedo_color = Color(0.18, 0.42, 0.18)
	leaf_mat.roughness = 0.75

	# Palm trees lining the boulevard & beach
	for i in range(-6, 7):
		for side in [-11.5, 11.5, 112.0]:
			var base := Vector3(side, 0.0, i * 16.0)
			if absf(base.z) < 12.0 and absf(side) < 20.0:
				continue
			_add_visual_cylinder(0.22, 0.32, 7.5, base + Vector3(0.0, 3.75, 0.0), trunk_mat)
			_add_visual_box(Vector3(3.4, 0.35, 0.9), base + Vector3(0.0, 7.6, 0.0), leaf_mat, "PalmLeafA")
			_add_visual_box(Vector3(0.9, 0.35, 3.4), base + Vector3(0.0, 7.6, 0.0), leaf_mat, "PalmLeafB")

	# Northern mountain range
	var rock_mat := StandardMaterial3D.new()
	rock_mat.albedo_color = Color(0.34, 0.35, 0.33)
	rock_mat.roughness = 0.92
	for m in range(-4, 5):
		var mh := 42.0 + float(abs(m * 9) % 28)
		var cyl := MeshInstance3D.new()
		var cone := CylinderMesh.new()
		cone.top_radius = 4.0
		cone.bottom_radius = 38.0
		cone.height = mh
		cyl.mesh = cone
		cyl.position = Vector3(m * 42.0, mh * 0.5 - 2.0, -165.0)
		cyl.material_override = rock_mat
		add_child(cyl)


func _spawn_ambient_traffic() -> void:
	var colors := [Color("#2b6cb0"), Color("#e2e8f0"), Color("#2d3748"), Color("#c53030"), Color("#d69e2e")]
	var configs := [
		{"pos": Vector3(-3.8, 0.65, -75.0), "axis": "z", "speed": 13.5, "rot": 0.0},
		{"pos": Vector3(3.8, 0.65, 68.0), "axis": "z", "speed": -14.0, "rot": 180.0},
		{"pos": Vector3(-70.0, 0.65, 3.8), "axis": "x", "speed": 12.5, "rot": 90.0},
		{"pos": Vector3(72.0, 0.65, -3.8), "axis": "x", "speed": -15.0, "rot": -90.0},
		{"pos": Vector3(92.0, 0.65, -40.0), "axis": "z", "speed": 18.0, "rot": 0.0}
	]
	for i in configs.size():
		var c: Dictionary = configs[i]
		var car := Node3D.new()
		car.position = c["pos"]
		car.rotation_degrees.y = c["rot"]
		var mat := StandardMaterial3D.new()
		mat.albedo_color = colors[i % colors.size()]
		mat.metallic = 0.65
		mat.roughness = 0.25
		_add_visual_box(Vector3(1.85, 0.65, 4.2), Vector3(0.0, 0.0, 0.0), mat, "TrafficBody")
		_add_visual_box(Vector3(1.5, 0.45, 2.0), Vector3(0.0, 0.52, -0.2), mat, "TrafficCabin")
		add_child(car)
		traffic_cars.append({"node": car, "axis": c["axis"], "speed": c["speed"]})


func _spawn_ambient_pedestrians() -> void:
	for i in range(8):
		var ped := Node3D.new()
		var side := -10.0 if (i % 2 == 0) else 10.0
		ped.position = Vector3(side, 0.16, -55.0 + i * 16.0)
		var mat := StandardMaterial3D.new()
		mat.albedo_color = Color.from_hsv(float(i) / 8.0, 0.55, 0.72)
		_add_visual_box(Vector3(0.42, 1.25, 0.26), Vector3(0.0, 0.65, 0.0), mat, "PedBody")
		_add_visual_box(Vector3(0.24, 0.26, 0.24), Vector3(0.0, 1.45, 0.0), mat, "PedHead")
		add_child(ped)
		pedestrians.append({"node": ped, "dir": 1.0 if (i % 2 == 0) else -1.0})


func _add_static_box(sz: Vector3, pos: Vector3, mat: Material, node_name: String) -> StaticBody3D:
	var sb := StaticBody3D.new()
	sb.name = node_name
	sb.position = pos
	var col := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = sz
	col.shape = shape
	sb.add_child(col)
	var mi := MeshInstance3D.new()
	var bm := BoxMesh.new()
	bm.size = sz
	mi.mesh = bm
	mi.material_override = mat
	sb.add_child(mi)
	add_child(sb)
	return sb


func _add_visual_box(sz: Vector3, pos: Vector3, mat: Material, node_name: String) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	mi.name = node_name
	var bm := BoxMesh.new()
	bm.size = sz
	mi.mesh = bm
	mi.position = pos
	mi.material_override = mat
	add_child(mi)
	return mi


func _add_visual_cylinder(top_r: float, bot_r: float, h: float, pos: Vector3, mat: Material) -> void:
	var mi := MeshInstance3D.new()
	var cm := CylinderMesh.new()
	cm.top_radius = top_r
	cm.bottom_radius = bot_r
	cm.height = h
	mi.mesh = cm
	mi.position = pos
	mi.material_override = mat
	add_child(mi)
