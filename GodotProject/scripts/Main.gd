extends Node3D

var _world_builder: OpenWorldBuilder
var _player: OWDCharacter
var _car_primary: OWDVehicle
var _car_drift: OWDVehicle
var _hud: MainHUD
var _studio_cam: Camera3D
var _studio_target: Node3D
var _studio_angle: float = 0.65

const HDRI_PATH := "res://assets/hdri/citrus_orchard_road_puresky_2k.hdr"


func _ready() -> void:
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

	# Photorealistic Environment & Lighting (PolyHaven 2K HDRI, ACES Filmic, SSR, SSAO, SDFGI, Glow)
	var world_env := WorldEnvironment.new()
	var env := Environment.new()
	var sky := Sky.new()
	if ResourceLoader.exists(HDRI_PATH):
		var pano := PanoramaSkyMaterial.new()
		pano.panorama = load(HDRI_PATH)
		sky.sky_material = pano
	else:
		var sky_mat := ProceduralSkyMaterial.new()
		sky_mat.sky_top_color = Color(0.18, 0.42, 0.78)
		sky_mat.sky_horizon_color = Color(0.68, 0.78, 0.88)
		sky.sky_material = sky_mat
	env.background_mode = Environment.BG_SKY
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
	env.reflected_light_source = Environment.REFLECTION_SOURCE_SKY
	env.tonemap_mode = Environment.TONE_MAPPER_ACES
	env.tonemap_exposure = 1.05
	env.ssao_enabled = true
	env.ssao_radius = 1.6
	env.ssao_intensity = 1.4
	env.ssr_enabled = true
	env.ssr_max_steps = 48
	env.sdfgi_enabled = true
	env.sdfgi_use_occlusion = true
	env.glow_enabled = true
	env.glow_intensity = 0.35
	env.glow_bloom = 0.12
	env.fog_enabled = true
	env.fog_light_color = Color(0.74, 0.82, 0.92)
	env.fog_density = 0.00055
	env.fog_aerial_perspective = 0.55
	world_env.environment = env
	add_child(world_env)

	var sun := DirectionalLight3D.new()
	sun.shadow_enabled = true
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_4_SPLITS
	sun.directional_shadow_max_distance = 180.0
	sun.shadow_bias = 0.04
	sun.light_energy = 1.85
	sun.rotation_degrees = Vector3(-42.0, -35.0, 0.0)
	add_child(sun)

	# Build Realistic Open World
	_world_builder = OpenWorldBuilder.new()
	_world_builder.name = "OpenWorld"
	add_child(_world_builder)
	_world_builder.build_world()

	# Spawn Primary Ferrari 458 Supercar (Rosso Corsa Red)
	_car_primary = OWDVehicle.new()
	_car_primary.name = "PlayerSupercar"
	_car_primary.position = Vector3(-3.8, 0.38, 6.0)
	add_child(_car_primary)

	# Spawn Second Drift Ferrari (Metallic Cyan, parked in the Garage Bay)
	_car_drift = OWDVehicle.new()
	_car_drift.name = "DriftCoupe"
	_car_drift.position = OpenWorldBuilder.GARAGE_POS + Vector3(0.0, 0.38, 0.0)
	add_child(_car_drift)
	var drift_cfg: Dictionary = SaveManager.data["vehicle"].duplicate()
	drift_cfg["primary_color"] = "#0fa8d6"
	drift_cfg["spoiler"] = "gt_wing"
	drift_cfg["side_skirts"] = "aero"
	drift_cfg["rims"] = "track_gold"
	_car_drift.apply_customization(drift_cfg)

	# Spawn Playable Rigged 3D Character right next to the Ferrari
	_player = OWDCharacter.new()
	_player.name = "PlayerCharacter"
	_player.position = Vector3(-6.8, 0.16, 6.0)
	add_child(_player)
	_player.register_vehicles([_car_primary, _car_drift])

	# Showcase Orbit Camera for Garage & Character Creator
	_studio_cam = Camera3D.new()
	_studio_cam.fov = 48.0
	add_child(_studio_cam)

	# Bind Time & Weather subsystem
	TimeWeather.bind_scene_environment(sun, world_env, _world_builder.road_materials)

	# HUD & Menus
	_hud = MainHUD.new()
	add_child(_hud)
	_hud.setup(_player, _car_primary, _world_builder)
	_hud.garage_opened.connect(_on_garage_toggled)
	_hud.character_creator_opened.connect(_on_creator_toggled)


func _process(delta: float) -> void:
	if _studio_target != null and _studio_cam.current:
		_studio_angle += delta * 0.35
		var dist := 5.2 if _studio_target == _car_primary else 2.4
		var height := 1.45 if _studio_target == _car_primary else 1.20
		var look_y := 0.65 if _studio_target == _car_primary else 1.05
		var offset := Vector3(sin(_studio_angle) * dist, height, cos(_studio_angle) * dist)
		_studio_cam.global_position = _studio_target.global_position + offset
		_studio_cam.look_at(_studio_target.global_position + Vector3(0.0, look_y, 0.0), Vector3.UP)


func _on_garage_toggled(open: bool) -> void:
	if open:
		_studio_target = _car_primary
		_studio_cam.make_current()
	else:
		_studio_target = null
		if _car_primary.is_player_driving:
			_car_primary.activate_camera()
		else:
			_player.activate_camera()


func _on_creator_toggled(open: bool) -> void:
	if open:
		_studio_target = _player
		_studio_cam.make_current()
	else:
		_studio_target = null
		if _car_primary.is_player_driving:
			_car_primary.activate_camera()
		else:
			_player.activate_camera()
