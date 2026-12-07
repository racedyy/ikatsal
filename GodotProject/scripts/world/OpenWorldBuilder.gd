class_name OpenWorldBuilder
extends Node3D

## Builds a realistic, seamless Open World map using real PBR textures, custom shaders, and 3D .glb/.gltf assets:
## - PolyHaven PBR materials (asphalt, concrete sidewalks, beach sand, grass, cliff rock, concrete facade)
## - Custom animated Fresnel ocean water shader + sculpted noise-displaced rocky mountains
## - Architectural glass-curtain-wall downtown towers with podiums, setbacks, rooftop details & night lights
## - PolyHaven 3D props (concrete highway barriers, modern urban street benches, coastal boulders)
## - Curved sculpted palm trees & modern arched streetlights
## - Enterable Garage Bay, Clothing Boutique, and Gas Station
## - Real 3D .glb ambient traffic cars & rigged walking pedestrians

var road_materials: Array[StandardMaterial3D] = []
var traffic_cars: Array[Dictionary] = []
var pedestrians: Array[Dictionary] = []
var _window_shaders: Array[ShaderMaterial] = []

const GARAGE_POS := Vector3(-28.0, 0.0, -24.0)
const BOUTIQUE_POS := Vector3(28.0, 0.0, -24.0)
const GAS_STATION_POS := Vector3(-28.0, 0.0, 34.0)

const FERRARI_GLB := "res://assets/models/vehicles/ferrari.glb"
const PEDESTRIAN_GLB := "res://assets/models/characters/soldier.glb"
const BARRIER_GLTF := "res://assets/models/props/concrete_road_barrier/concrete_road_barrier.gltf"
const BENCH_GLTF := "res://assets/models/props/modular_street_seating/modular_street_seating.gltf"
const BOULDER_GLTF := "res://assets/models/props/boulder_01/boulder_01.gltf"


func build_world() -> void:
	_build_ground_and_ocean()
	_build_roads_and_crosswalks()
	_build_downtown_buildings()
	_build_enterable_garage(GARAGE_POS)
	_build_enterable_boutique(BOUTIQUE_POS)
	_build_gas_station(GAS_STATION_POS)
	_build_street_props_and_lights()
	_build_palms_and_mountains()
	_spawn_ambient_traffic()
	_spawn_ambient_pedestrians()


func _process(delta: float) -> void:
	# Update building window night glow smoothly with time of day
	var is_night := 1.0 - clampf(sin(deg_to_rad(((TimeWeather.time_of_day - 6.0) / 24.0) * 360.0)) * 2.5, 0.0, 1.0)
	for sm in _window_shaders:
		sm.set_shader_parameter("night_glow", lerpf(0.08, 1.35, is_night))

	# Real 3D ambient traffic cruising along the avenues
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

	# Real 3D rigged pedestrians strolling along sidewalks
	for ped in pedestrians:
		var pnode: Node3D = ped["node"]
		var pdir: float = ped["dir"]
		pnode.position.z += pdir * 1.45 * delta
		if pnode.position.z > 65.0:
			ped["dir"] = -1.0
			pnode.rotation_degrees.y = 0.0
		elif pnode.position.z < -65.0:
			ped["dir"] = 1.0
			pnode.rotation_degrees.y = 180.0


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


func _make_pbr_mat(folder: String, uv_scale: float = 0.25, tint: Color = Color.WHITE, roughness_val: float = 0.85) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = tint
	mat.roughness = roughness_val
	mat.uv1_triplanar = true
	mat.uv1_world_triplanar = true
	mat.uv1_scale = Vector3(uv_scale, uv_scale, uv_scale)

	var base := "res://assets/textures/%s/" % folder
	if ResourceLoader.exists(base + "albedo.jpg"):
		mat.albedo_texture = load(base + "albedo.jpg")
	if ResourceLoader.exists(base + "normal.jpg"):
		mat.normal_enabled = true
		mat.normal_texture = load(base + "normal.jpg")
		mat.normal_scale = 1.0
	if ResourceLoader.exists(base + "roughness.jpg"):
		mat.roughness_texture = load(base + "roughness.jpg")
	return mat


func _build_ground_and_ocean() -> void:
	# Textured PBR grass & countryside terrain
	var grass_mat := _make_pbr_mat("grass", 0.14, Color(0.92, 0.96, 0.88), 0.92)
	_add_static_box(Vector3(360.0, 1.0, 360.0), Vector3(-20.0, -0.5, 0.0), grass_mat, "TerrainBase")

	# Textured PBR coastal beach sand
	var sand_mat := _make_pbr_mat("sand", 0.18, Color(1.0, 0.96, 0.90), 0.88)
	_add_static_box(Vector3(68.0, 0.4, 360.0), Vector3(134.0, -0.18, 0.0), sand_mat, "BeachSand")

	# Animated realistic Fresnel ocean water shader on subdivided plane
	var water_mi := MeshInstance3D.new()
	water_mi.name = "OceanWater"
	var plane := PlaneMesh.new()
	plane.size = Vector2(260.0, 520.0)
	plane.subdivide_width = 64
	plane.subdivide_depth = 64
	water_mi.mesh = plane
	water_mi.position = Vector3(275.0, -0.25, 0.0)
	if ResourceLoader.exists("res://shaders/ocean_water.gdshader"):
		var water_sm := ShaderMaterial.new()
		water_sm.shader = load("res://shaders/ocean_water.gdshader")
		water_mi.material_override = water_sm
	add_child(water_mi)


func _build_roads_and_crosswalks() -> void:
	var asphalt := _make_pbr_mat("asphalt", 0.22, Color(0.62, 0.64, 0.68), 0.78)
	road_materials.append(asphalt)

	var line_mat := StandardMaterial3D.new()
	line_mat.albedo_color = Color(0.95, 0.82, 0.30)
	line_mat.roughness = 0.52

	var white_line := StandardMaterial3D.new()
	white_line.albedo_color = Color(0.90, 0.91, 0.93)
	white_line.roughness = 0.55

	var sidewalk_mat := _make_pbr_mat("concrete", 0.30, Color(0.95, 0.95, 0.96), 0.84)

	# Main North-South Boulevard + East-West Avenue + Outer Highway Loop
	_add_static_box(Vector3(16.0, 0.08, 290.0), Vector3(0.0, 0.02, 0.0), asphalt, "BoulevardNS")
	_add_static_box(Vector3(290.0, 0.08, 16.0), Vector3(0.0, 0.02, 0.0), asphalt, "AvenueEW")
	_add_static_box(Vector3(14.0, 0.08, 220.0), Vector3(-95.0, 0.02, 0.0), asphalt, "HighwayWest")
	_add_static_box(Vector3(14.0, 0.08, 220.0), Vector3(95.0, 0.02, 0.0), asphalt, "HighwayCoast")
	_add_static_box(Vector3(204.0, 0.08, 14.0), Vector3(0.0, 0.02, -105.0), asphalt, "HighwayNorth")
	_add_static_box(Vector3(204.0, 0.08, 14.0), Vector3(0.0, 0.02, 105.0), asphalt, "HighwaySouth")

	# Concrete sidewalks with raised curbs along central boulevard
	_add_static_box(Vector3(4.6, 0.16, 175.0), Vector3(-10.3, 0.08, 0.0), sidewalk_mat, "SidewalkL")
	_add_static_box(Vector3(4.6, 0.16, 175.0), Vector3(10.3, 0.08, 0.0), sidewalk_mat, "SidewalkR")

	# Double yellow center lines & dashed lane markings
	for i in range(-13, 14):
		if i == 0:
			continue
		_add_visual_box(Vector3(0.18, 0.015, 4.2), Vector3(-0.14, 0.068, i * 10.0), line_mat, "DashNSL_%d" % i)
		_add_visual_box(Vector3(0.18, 0.015, 4.2), Vector3(0.14, 0.068, i * 10.0), line_mat, "DashNSR_%d" % i)
		_add_visual_box(Vector3(4.2, 0.015, 0.18), Vector3(i * 10.0, 0.068, -0.14), line_mat, "DashEWL_%d" % i)
		_add_visual_box(Vector3(4.2, 0.015, 0.18), Vector3(i * 10.0, 0.068, 0.14), line_mat, "DashEWR_%d" % i)

	# Crosswalk stripes at main intersection
	for s in range(-3, 4):
		_add_visual_box(Vector3(0.75, 0.015, 3.4), Vector3(s * 1.85, 0.068, 10.5), white_line, "CW_N_%d" % s)
		_add_visual_box(Vector3(0.75, 0.015, 3.4), Vector3(s * 1.85, 0.068, -10.5), white_line, "CW_S_%d" % s)


func _build_downtown_buildings() -> void:
	var stone_podium := _make_pbr_mat("facade", 0.25, Color(0.82, 0.80, 0.76), 0.78)
	var dark_concrete := _make_pbr_mat("facade", 0.22, Color(0.32, 0.34, 0.38), 0.72)

	var window_shader: Shader = null
	if ResourceLoader.exists("res://shaders/building_windows.gdshader"):
		window_shader = load("res://shaders/building_windows.gdshader")

	var glass_tints := [
		Color(0.08, 0.16, 0.24),
		Color(0.12, 0.18, 0.22),
		Color(0.14, 0.14, 0.18),
		Color(0.07, 0.19, 0.23),
		Color(0.16, 0.17, 0.20),
	]
	var frame_tints := [
		Color(0.18, 0.20, 0.24),
		Color(0.45, 0.44, 0.42),
		Color(0.14, 0.16, 0.19),
		Color(0.55, 0.50, 0.44),
		Color(0.24, 0.26, 0.30),
	]

	var positions := [
		Vector3(-28.0, 0.0, -56.0), Vector3(-56.0, 0.0, -56.0), Vector3(-56.0, 0.0, -24.0),
		Vector3(28.0, 0.0, -56.0), Vector3(56.0, 0.0, -56.0), Vector3(56.0, 0.0, -24.0),
		Vector3(28.0, 0.0, 28.0), Vector3(56.0, 0.0, 28.0), Vector3(56.0, 0.0, 58.0),
		Vector3(-56.0, 0.0, 28.0), Vector3(-56.0, 0.0, 58.0), Vector3(28.0, 0.0, 58.0)
	]

	for i in positions.size():
		var p: Vector3 = positions[i]
		var w := 14.5 + float((i * 3) % 6)
		var d := 14.5 + float((i * 5) % 6)
		var h := 20.0 + float((i * 11) % 38)

		# Street-level architectural podium
		_add_static_box(Vector3(w + 1.2, 4.4, d + 1.2), Vector3(p.x, 2.2, p.z), stone_podium, "Podium_%d" % i)

		# Main glass curtain-wall tower shaft
		var tower_mat: Material = dark_concrete
		if window_shader != null:
			var sm := ShaderMaterial.new()
			sm.shader = window_shader
			sm.set_shader_parameter("glass_tint", glass_tints[i % glass_tints.size()])
			sm.set_shader_parameter("frame_color", frame_tints[i % frame_tints.size()])
			_window_shaders.append(sm)
			tower_mat = sm
		_add_static_box(Vector3(w, h, d), Vector3(p.x, 4.4 + h * 0.5, p.z), tower_mat, "Tower_%d" % i)

		# Upper architectural setback tier for taller skyscrapers
		if h > 30.0:
			var top_h := 8.0 + float(i % 5) * 2.2
			_add_static_box(Vector3(w * 0.72, top_h, d * 0.72), Vector3(p.x, 4.4 + h + top_h * 0.5, p.z), tower_mat, "Setback_%d" % i)
			# Rooftop parapet & mechanical penthouse
			_add_visual_box(Vector3(w * 0.35, 2.4, d * 0.35), Vector3(p.x, 4.4 + h + top_h + 1.2, p.z), dark_concrete, "Penthouse_%d" % i)
		else:
			_add_visual_box(Vector3(w + 0.4, 0.7, d + 0.4), Vector3(p.x, 4.4 + h + 0.35, p.z), dark_concrete, "Parapet_%d" % i)
			_add_visual_box(Vector3(3.2, 1.6, 2.6), Vector3(p.x + 2.0, 4.4 + h + 1.1, p.z - 1.5), dark_concrete, "HVAC_%d" % i)


func _build_enterable_garage(pos: Vector3) -> void:
	var wall_mat := _make_pbr_mat("facade", 0.30, Color(0.32, 0.35, 0.40), 0.75)
	var floor_mat := _make_pbr_mat("concrete", 0.35, Color(0.55, 0.58, 0.62), 0.28)
	floor_mat.clearcoat_enabled = true
	floor_mat.clearcoat = 0.55

	var sign_mat := StandardMaterial3D.new()
	sign_mat.albedo_color = Color(0.0, 0.85, 1.0)
	sign_mat.emission_enabled = true
	sign_mat.emission = Color(0.0, 0.85, 1.0)
	sign_mat.emission_energy_multiplier = 3.2

	_add_static_box(Vector3(16.0, 0.12, 14.0), pos + Vector3(0.0, 0.06, 0.0), floor_mat, "GarageFloor")
	_add_static_box(Vector3(16.0, 6.0, 0.5), pos + Vector3(0.0, 3.0, -7.0), wall_mat, "GarageBackWall")
	_add_static_box(Vector3(0.5, 6.0, 14.0), pos + Vector3(-8.0, 3.0, 0.0), wall_mat, "GarageLeftWall")
	_add_static_box(Vector3(16.5, 0.5, 14.5), pos + Vector3(0.0, 6.1, 0.0), wall_mat, "GarageRoof")
	_add_visual_box(Vector3(8.0, 0.65, 0.25), pos + Vector3(0.0, 5.2, 7.1), sign_mat, "GarageNeonSign")

	# Overhead studio lighting panels inside the garage
	for lx in [-3.5, 3.5]:
		var bay_light := OmniLight3D.new()
		bay_light.position = pos + Vector3(lx, 5.0, 0.0)
		bay_light.omni_range = 16.0
		bay_light.light_energy = 2.8
		bay_light.light_color = Color(0.95, 0.97, 1.0)
		add_child(bay_light)


func _build_enterable_boutique(pos: Vector3) -> void:
	var wall_mat := _make_pbr_mat("facade", 0.30, Color(0.92, 0.90, 0.87), 0.55)
	var accent := StandardMaterial3D.new()
	accent.albedo_color = Color(0.92, 0.38, 0.55)
	accent.emission_enabled = true
	accent.emission = Color(0.98, 0.42, 0.60)
	accent.emission_energy_multiplier = 2.8

	_add_static_box(Vector3(14.0, 0.12, 12.0), pos + Vector3(0.0, 0.06, 0.0), wall_mat, "BoutiqueFloor")
	_add_static_box(Vector3(14.0, 5.0, 0.4), pos + Vector3(0.0, 2.5, -6.0), wall_mat, "BoutiqueBack")
	_add_static_box(Vector3(0.4, 5.0, 12.0), pos + Vector3(7.0, 2.5, 0.0), wall_mat, "BoutiqueRight")
	_add_static_box(Vector3(14.4, 0.4, 12.4), pos + Vector3(0.0, 5.1, 0.0), wall_mat, "BoutiqueRoof")
	_add_visual_box(Vector3(7.0, 0.55, 0.2), pos + Vector3(0.0, 4.4, 6.1), accent, "BoutiqueSign")


func _build_gas_station(pos: Vector3) -> void:
	var canopy_mat := StandardMaterial3D.new()
	canopy_mat.albedo_color = Color(0.82, 0.14, 0.14)
	canopy_mat.metallic = 0.35
	canopy_mat.roughness = 0.28
	var pillar_mat := _make_pbr_mat("concrete", 0.4, Color(0.90, 0.90, 0.92), 0.65)

	_add_static_box(Vector3(14.0, 0.6, 10.0), pos + Vector3(0.0, 5.2, 0.0), canopy_mat, "GasCanopy")
	for px in [-5.5, 5.5]:
		for pz in [-3.5, 3.5]:
			_add_static_box(Vector3(0.6, 5.0, 0.6), pos + Vector3(px, 2.5, pz), pillar_mat, "GasPillar")


func _build_street_props_and_lights() -> void:
	# 1. PolyHaven realistic 3D concrete barriers along the coastal highway
	if ResourceLoader.exists(BARRIER_GLTF):
		var barrier_scene := load(BARRIER_GLTF) as PackedScene
		if barrier_scene != null:
			for i in range(-12, 13):
				var b := barrier_scene.instantiate() as Node3D
				b.position = Vector3(103.0, 0.04, i * 6.5)
				b.rotation_degrees.y = 90.0
				add_child(b)

	# 2. PolyHaven realistic 3D modern wooden/steel street benches along sidewalks
	if ResourceLoader.exists(BENCH_GLTF):
		var bench_scene := load(BENCH_GLTF) as PackedScene
		if bench_scene != null:
			for z_pos in [-42.0, -18.0, 22.0, 46.0]:
				for side in [-11.4, 11.4]:
					var bench := bench_scene.instantiate() as Node3D
					bench.position = Vector3(side, 0.16, z_pos)
					bench.rotation_degrees.y = 90.0 if side < 0.0 else -90.0
					add_child(bench)

	# 3. PolyHaven realistic 3D coastal boulders along the beach & mountain foot
	if ResourceLoader.exists(BOULDER_GLTF):
		var boulder_scene := load(BOULDER_GLTF) as PackedScene
		if boulder_scene != null:
			var rock_spots := [
				Vector3(122.0, 0.0, -68.0), Vector3(128.0, 0.0, -22.0), Vector3(119.0, 0.0, 35.0),
				Vector3(132.0, 0.0, 74.0), Vector3(-65.0, 0.0, -125.0), Vector3(42.0, 0.0, -128.0)
			]
			for idx in rock_spots.size():
				var r := boulder_scene.instantiate() as Node3D
				r.position = rock_spots[idx]
				r.rotation_degrees.y = float(idx * 57)
				var sc := 2.4 + float(idx % 3) * 1.1
				r.scale = Vector3(sc, sc * 0.85, sc)
				add_child(r)

	# 4. Modern curved metallic streetlights along the central boulevard
	var pole_mat := StandardMaterial3D.new()
	pole_mat.albedo_color = Color(0.16, 0.18, 0.22)
	pole_mat.metallic = 0.85
	pole_mat.roughness = 0.30
	var bulb_mat := StandardMaterial3D.new()
	bulb_mat.albedo_color = Color(1.0, 0.94, 0.80)
	bulb_mat.emission_enabled = true
	bulb_mat.emission = Color(1.0, 0.90, 0.72)
	bulb_mat.emission_energy_multiplier = 4.5

	for z_pos in [-64.0, -32.0, 32.0, 64.0]:
		for side in [-9.2, 9.2]:
			var dir_in := 1.0 if side < 0.0 else -1.0
			_add_visual_cylinder(0.08, 0.13, 6.8, Vector3(side, 3.4, z_pos), pole_mat)
			_add_visual_box(Vector3(1.8, 0.10, 0.12), Vector3(side + dir_in * 0.9, 6.75, z_pos), pole_mat, "LampArm")
			_add_visual_box(Vector3(0.55, 0.08, 0.24), Vector3(side + dir_in * 1.65, 6.68, z_pos), bulb_mat, "LampHead")


func _build_palms_and_mountains() -> void:
	# Sculpted curved palm trees (segmented leaning trunk + 9 arched tapered fronds)
	var trunk_mat := _make_pbr_mat("rock", 0.8, Color(0.55, 0.42, 0.30), 0.92)
	var frond_mat := StandardMaterial3D.new()
	frond_mat.albedo_color = Color(0.16, 0.40, 0.16)
	frond_mat.roughness = 0.62
	frond_mat.cull_mode = BaseMaterial3D.CULL_DISABLED

	var frond_mesh := _build_palm_frond_mesh()

	for i in range(-5, 6):
		for side in [-11.8, 11.8, 114.0]:
			var base := Vector3(side, 0.0, i * 20.0)
			if absf(base.z) < 14.0 and absf(side) < 20.0:
				continue
			var palm := Node3D.new()
			palm.position = base
			palm.rotation_degrees.y = float((i * 47 + int(side)) % 360)
			add_child(palm)

			# Curved 5-segment tapered trunk
			var seg_h := 1.55
			var cur_pos := Vector3.ZERO
			for s in range(5):
				var tilt := float(s) * 0.065
				var r_bot := lerpf(0.28, 0.15, float(s) / 5.0)
				var r_top := lerpf(0.24, 0.12, float(s + 1) / 5.0)
				var seg := MeshInstance3D.new()
				var cm := CylinderMesh.new()
				cm.top_radius = r_top
				cm.bottom_radius = r_bot
				cm.height = seg_h
				cm.radial_segments = 10
				seg.mesh = cm
				seg.material_override = trunk_mat
				seg.position = cur_pos + Vector3(sin(tilt) * seg_h * 0.5, seg_h * 0.5, 0.0)
				seg.rotation.z = -tilt
				palm.add_child(seg)
				cur_pos += Vector3(sin(tilt) * seg_h, cos(tilt) * seg_h, 0.0)

			# Crown of 9 arched palm fronds
			for f in range(9):
				var frond := MeshInstance3D.new()
				frond.mesh = frond_mesh
				frond.material_override = frond_mat
				frond.position = cur_pos
				frond.rotation_degrees = Vector3(-12.0 + float(f % 3) * 14.0, float(f) * 40.0, 0.0)
				palm.add_child(frond)

	# Sculpted Noise-Displaced Rocky Mountain Range (NO cones!)
	_build_sculpted_mountain_range()


func _build_palm_frond_mesh() -> ArrayMesh:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var steps := 7
	var length := 3.1
	for i in range(steps):
		var t0 := float(i) / float(steps)
		var t1 := float(i + 1) / float(steps)
		var w0 := sin(t0 * PI) * 0.42 + 0.06
		var w1 := sin(t1 * PI) * 0.42 + 0.02
		var z0 := t0 * length
		var z1 := t1 * length
		var y0 := sin(t0 * PI * 0.85) * 0.65 - t0 * t0 * 0.95
		var y1 := sin(t1 * PI * 0.85) * 0.65 - t1 * t1 * 0.95
		var p00 := Vector3(-w0, y0, z0)
		var p10 := Vector3(w0, y0, z0)
		var p01 := Vector3(-w1, y1, z1)
		var p11 := Vector3(w1, y1, z1)
		st.add_vertex(p00); st.add_vertex(p10); st.add_vertex(p11)
		st.add_vertex(p00); st.add_vertex(p11); st.add_vertex(p01)
	st.generate_normals()
	return st.commit()


func _build_sculpted_mountain_range() -> void:
	var rock_mat := _make_pbr_mat("rock", 0.08, Color(0.88, 0.86, 0.84), 0.92)
	var noise := FastNoiseLite.new()
	noise.noise_type = FastNoiseLite.TYPE_SIMPLEX_SMOOTH
	noise.frequency = 0.018
	noise.fractal_octaves = 4

	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var cols := 44
	var rows := 16
	var width := 420.0
	var depth := 120.0

	var grid: Array = []
	for r in range(rows + 1):
		var row_arr: Array[Vector3] = []
		var vz := float(r) / float(rows)
		var z := -225.0 + vz * depth
		# Smooth ridge envelope: tall in middle, tapering smoothly to 0 at edges
		var z_env := sin(vz * PI)
		for c in range(cols + 1):
			var vx := float(c) / float(cols)
			var x := -210.0 + vx * width
			var x_env := pow(sin(vx * PI), 0.45)
			var n := (noise.get_noise_2d(x, z) + 1.0) * 0.5
			var ridge := pow(n, 1.35) * 76.0 * z_env * x_env
			row_arr.append(Vector3(x, ridge - 1.5, z))
		grid.append(row_arr)

	for r in range(rows):
		for c in range(cols):
			var p00: Vector3 = grid[r][c]
			var p10: Vector3 = grid[r][c + 1]
			var p01: Vector3 = grid[r + 1][c]
			var p11: Vector3 = grid[r + 1][c + 1]
			st.add_vertex(p00); st.add_vertex(p10); st.add_vertex(p11)
			st.add_vertex(p00); st.add_vertex(p11); st.add_vertex(p01)

	st.generate_normals()
	var mi := MeshInstance3D.new()
	mi.name = "NorthernMountains"
	mi.mesh = st.commit()
	mi.material_override = rock_mat
	add_child(mi)


func _spawn_ambient_traffic() -> void:
	if not ResourceLoader.exists(FERRARI_GLB):
		return
	var car_scene := load(FERRARI_GLB) as PackedScene
	if car_scene == null:
		return

	var colors := [Color("#1e4e8c"), Color("#e8edf2"), Color("#1b1f26"), Color("#d4a017"), Color("#2c5e4f")]
	var configs := [
		{"pos": Vector3(-3.8, 0.08, -75.0), "axis": "z", "speed": 13.5, "rot": 180.0},
		{"pos": Vector3(3.8, 0.08, 68.0), "axis": "z", "speed": -14.0, "rot": 0.0},
		{"pos": Vector3(-70.0, 0.08, 3.8), "axis": "x", "speed": 12.5, "rot": -90.0},
		{"pos": Vector3(72.0, 0.08, -3.8), "axis": "x", "speed": -15.0, "rot": 90.0},
		{"pos": Vector3(92.0, 0.08, -40.0), "axis": "z", "speed": 18.0, "rot": 180.0}
	]
	for i in configs.size():
		var c: Dictionary = configs[i]
		var car := car_scene.instantiate() as Node3D
		car.name = "TrafficCar_%d" % i
		car.position = c["pos"]
		car.rotation_degrees.y = c["rot"]

		# Give each traffic car its own metallic clearcoat paint color
		var paint := StandardMaterial3D.new()
		paint.albedo_color = colors[i % colors.size()]
		paint.metallic = 0.85
		paint.roughness = 0.16
		paint.clearcoat_enabled = true
		paint.clearcoat = 1.0
		_override_named_material(car, "Body_Color", paint)

		add_child(car)
		traffic_cars.append({"node": car, "axis": c["axis"], "speed": c["speed"]})


func _spawn_ambient_pedestrians() -> void:
	if not ResourceLoader.exists(PEDESTRIAN_GLB):
		return
	var ped_scene := load(PEDESTRIAN_GLB) as PackedScene
	if ped_scene == null:
		return

	for i in range(6):
		var ped := ped_scene.instantiate() as Node3D
		ped.name = "Pedestrian_%d" % i
		var side := -10.2 if (i % 2 == 0) else 10.2
		ped.position = Vector3(side, 0.16, -48.0 + i * 19.0)
		ped.rotation_degrees.y = 180.0 if (i % 2 == 0) else 0.0
		add_child(ped)

		# Play Walk animation loop on each ambient pedestrian
		var ap := _find_anim_player(ped)
		if ap != null and ap.has_animation("Walk"):
			ap.get_animation("Walk").loop_mode = Animation.LOOP_LINEAR
			ap.play("Walk")

		pedestrians.append({"node": ped, "dir": 1.0 if (i % 2 == 0) else -1.0})


func _override_named_material(root: Node, target_mat_name: String, replacement: Material) -> void:
	var stack: Array[Node] = [root]
	while not stack.is_empty():
		var n: Node = stack.pop_back()
		for c in n.get_children():
			stack.append(c)
		if n is MeshInstance3D:
			var mi := n as MeshInstance3D
			if mi.mesh == null:
				continue
			for s in range(mi.mesh.get_surface_count()):
				var mat := mi.get_active_material(s)
				if mat != null and mat.resource_name == target_mat_name:
					mi.set_surface_override_material(s, replacement)


func _find_anim_player(root: Node) -> AnimationPlayer:
	if root is AnimationPlayer:
		return root as AnimationPlayer
	for c in root.get_children():
		var found := _find_anim_player(c)
		if found != null:
			return found
	return null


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
