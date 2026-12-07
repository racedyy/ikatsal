extends Node3D

var _world_builder: OpenWorldBuilder
var _player: OWDCharacter
var _car_primary: OWDVehicle
var _car_drift: OWDVehicle
var _hud: MainHUD
var _studio_cam: Camera3D
var _studio_target: Node3D
var _studio_angle: float = 0.65


func _ready() -> void:
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

	# Environment & Lighting (ACES Filmic PBR, Procedural Sky, SSAO, Glow)
	var world_env := WorldEnvironment.new()
	var env := Environment.new()
	var sky := Sky.new()
	var sky_mat := ProceduralSkyMaterial.new()
	sky_mat.sky_top_color = Color(0.18, 0.42, 0.78)
	sky_mat.sky_horizon_color = Color(0.68, 0.78, 0.88)
	sky_mat.ground_bottom_color = Color(0.14, 0.16, 0.18)
	sky.sky_material = sky_mat
	env.background_mode = Environment.BG_SKY
	env.sky = sky
	env.tonemap_mode = Environment.TONE_MAPPER_ACES
	env.ssao_enabled = true
	env.glow_enabled = true
	env.glow_intensity = 0.45
	env.fog_enabled = true
	env.fog_density = 0.0008
	world_env.environment = env
	add_child(world_env)

	var sun := DirectionalLight3D.new()
	sun.shadow_enabled = true
	sun.light_energy = 1.9
	sun.rotation_degrees = Vector3(-42.0, -35.0, 0.0)
	add_child(sun)

	# Build Open World
	_world_builder = OpenWorldBuilder.new()
	_world_builder.name = "OpenWorld"
	add_child(_world_builder)
	_world_builder.build_world()

	# Spawn Primary Supercar (Red)
	_car_primary = OWDVehicle.new()
	_car_primary.name = "PlayerSupercar"
	_car_primary.position = Vector3(-3.8, 0.45, 6.0)
	add_child(_car_primary)

	# Spawn Second Drift Coupe (Cyan, Forza Garage style)
	_car_drift = OWDVehicle.new()
	_car_drift.name = "DriftCoupe"
	_car_drift.position = OpenWorldBuilder.GARAGE_POS + Vector3(0.0, 0.45, 0.0)
	add_child(_car_drift)
	var drift_cfg: Dictionary = SaveManager.data["vehicle"].duplicate()
	drift_cfg["primary_color"] = "#12c9e8"
	drift_cfg["spoiler"] = "drift_wing"
	drift_cfg["side_skirts"] = "widebody"
	drift_cfg["rims"] = "deep_dish"
	_car_drift.apply_customization(drift_cfg)

	# Spawn Playable Character right next to the supercar
	_player = OWDCharacter.new()
	_player.name = "PlayerCharacter"
	_player.position = Vector3(-6.4, 0.2, 6.0)
	add_child(_player)
	_player.register_vehicles([_car_primary, _car_drift])

	# Showcase Orbit Camera for Garage & Character Creator
	_studio_cam = Camera3D.new()
	_studio_cam.fov = 52.0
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
		var dist := 5.6 if _studio_target == _car_primary else 2.6
		var height := 1.75 if _studio_target == _car_primary else 1.25
		var look_y := 0.75 if _studio_target == _car_primary else 1.05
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
