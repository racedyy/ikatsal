class_name MainHUD
extends CanvasLayer

## Minimalist AAA HUD + Live 2D Minimap + Forza-style 3D Garage UI + inZOI-style Character Creator UI

signal garage_opened(open: bool)
signal character_creator_opened(open: bool)

var player_char: OWDCharacter
var primary_vehicle: OWDVehicle
var world_builder: OpenWorldBuilder

var _top_info_label: Label
var _controls_label: Label
var _prompt_label: Label
var _speed_panel: PanelContainer
var _speed_label: Label
var _gear_label: Label
var _rpm_bar: ProgressBar
var _drift_label: Label
var _stamina_bar: ProgressBar
var _minimap: Control

var _garage_panel: PanelContainer
var _creator_panel: PanelContainer


func setup(character: OWDCharacter, vehicle: OWDVehicle, builder: OpenWorldBuilder) -> void:
	player_char = character
	primary_vehicle = vehicle
	world_builder = builder

	player_char.prompt_changed.connect(func(txt: String): _prompt_label.text = txt)
	primary_vehicle.drift_score_changed.connect(_on_drift_changed)

	_build_hud()
	_build_garage_ui()
	_build_character_creator_ui()


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("open_garage"):
		toggle_garage()
	elif event.is_action_pressed("open_character_creator"):
		toggle_character_creator()
	elif event.is_action_pressed("cycle_weather"):
		TimeWeather.cycle_weather()
	elif event is InputEventKey and event.pressed and event.keycode == KEY_ESCAPE:
		if _garage_panel.visible:
			toggle_garage()
		elif _creator_panel.visible:
			toggle_character_creator()
		else:
			if Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
				Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
			else:
				Input.mouse_mode = Input.MOUSE_MODE_CAPTURED


func toggle_garage() -> void:
	if _creator_panel.visible:
		_creator_panel.visible = false
		character_creator_opened.emit(false)
	_garage_panel.visible = not _garage_panel.visible
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if _garage_panel.visible else Input.MOUSE_MODE_CAPTURED
	garage_opened.emit(_garage_panel.visible)


func toggle_character_creator() -> void:
	if _garage_panel.visible:
		_garage_panel.visible = false
		garage_opened.emit(false)
	_creator_panel.visible = not _creator_panel.visible
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if _creator_panel.visible else Input.MOUSE_MODE_CAPTURED
	character_creator_opened.emit(_creator_panel.visible)


func _process(_delta: float) -> void:
	if player_char == null or primary_vehicle == null:
		return

	var pos := primary_vehicle.global_position if primary_vehicle.is_player_driving else player_char.global_position
	var zone := world_builder.get_zone_name(pos)
	var hrs := int(TimeWeather.time_of_day)
	var mins := int((TimeWeather.time_of_day - float(hrs)) * 60.0)
	_top_info_label.text = "%s  |  %02d:%02d  |  %s  |  $%d" % [zone, hrs, mins, TimeWeather.get_weather_label(), SaveManager.get_currency()]

	_speed_panel.visible = primary_vehicle.is_player_driving
	_stamina_bar.visible = not primary_vehicle.is_player_driving

	if primary_vehicle.is_player_driving:
		_speed_label.text = "%d KM/H" % int(primary_vehicle.speed_kmh)
		var g_str := "R" if primary_vehicle.current_gear == -1 else str(primary_vehicle.current_gear)
		var mode_str := "MANUEL" if primary_vehicle.manual_transmission else "AUTO"
		_gear_label.text = "Rapport %s (%s)  |  %d RPM" % [g_str, mode_str, int(primary_vehicle.current_rpm)]
		_rpm_bar.value = (primary_vehicle.current_rpm / primary_vehicle.max_rpm) * 100.0
	else:
		_stamina_bar.value = player_char.stamina

	_minimap.queue_redraw()


func _on_drift_changed(combo: float, total: float) -> void:
	if combo > 5.0:
		_drift_label.text = "DRIFT +%d  (Total: %d)" % [int(combo), int(total)]
		_drift_label.visible = true
	else:
		_drift_label.visible = false


func _build_hud() -> void:
	# Top-left status bar
	var top_panel := _make_panel(Vector2(18, 18), Vector2(560, 62))
	add_child(top_panel)
	var top_vb := VBoxContainer.new()
	top_panel.add_child(top_vb)
	_top_info_label = Label.new()
	_top_info_label.add_theme_font_size_override("font_size", 16)
	top_vb.add_child(_top_info_label)

	_controls_label = Label.new()
	_controls_label.text = "[WASD] Bouger/Conduire | [E/F] Voiture | [C] Cam | [G] Garage | [P] Perso | [T] Meteo | [Espace] Saut/Frein main"
	_controls_label.add_theme_font_size_override("font_size", 12)
	_controls_label.modulate = Color(0.82, 0.85, 0.90)
	top_vb.add_child(_controls_label)

	# Bottom-center interaction prompt
	_prompt_label = Label.new()
	_prompt_label.anchor_left = 0.25
	_prompt_label.anchor_right = 0.75
	_prompt_label.anchor_top = 0.88
	_prompt_label.anchor_bottom = 0.95
	_prompt_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_prompt_label.add_theme_font_size_override("font_size", 18)
	add_child(_prompt_label)

	# Bottom-left stamina bar
	_stamina_bar = ProgressBar.new()
	_stamina_bar.position = Vector2(20, 845)
	_stamina_bar.size = Vector2(220, 18)
	_stamina_bar.max_value = 100.0
	_stamina_bar.show_percentage = false
	add_child(_stamina_bar)

	# Bottom-right speedometer
	_speed_panel = _make_panel(Vector2(1300, 740), Vector2(275, 130))
	_speed_panel.visible = false
	add_child(_speed_panel)
	var sp_vb := VBoxContainer.new()
	_speed_panel.add_child(sp_vb)
	_speed_label = Label.new()
	_speed_label.add_theme_font_size_override("font_size", 32)
	sp_vb.add_child(_speed_label)
	_gear_label = Label.new()
	_gear_label.add_theme_font_size_override("font_size", 14)
	sp_vb.add_child(_gear_label)
	_rpm_bar = ProgressBar.new()
	_rpm_bar.max_value = 100.0
	_rpm_bar.show_percentage = false
	sp_vb.add_child(_rpm_bar)
	_drift_label = Label.new()
	_drift_label.modulate = Color(0.2, 0.95, 1.0)
	_drift_label.visible = false
	sp_vb.add_child(_drift_label)

	# Top-right live 2D Minimap
	var map_bg := _make_panel(Vector2(1400, 18), Vector2(180, 180))
	add_child(map_bg)
	_minimap = Control.new()
	_minimap.custom_minimum_size = Vector2(168, 168)
	_minimap.draw.connect(_draw_minimap)
	map_bg.add_child(_minimap)


func _draw_minimap() -> void:
	var c := Vector2(84, 84)
	var scale_f := 0.55
	_minimap.draw_rect(Rect2(Vector2.ZERO, Vector2(168, 168)), Color(0.08, 0.11, 0.14, 0.92))
	# Ocean strip on east
	_minimap.draw_rect(Rect2(Vector2(142, 0), Vector2(26, 168)), Color(0.07, 0.28, 0.48))
	# Main roads
	_minimap.draw_line(Vector2(c.x, 4), Vector2(c.x, 164), Color(0.35, 0.38, 0.42), 5.0)
	_minimap.draw_line(Vector2(4, c.y), Vector2(142, c.y), Color(0.35, 0.38, 0.42), 5.0)
	# Garage & Boutique markers
	var gp := c + Vector2(OpenWorldBuilder.GARAGE_POS.x, OpenWorldBuilder.GARAGE_POS.z) * scale_f
	var bp := c + Vector2(OpenWorldBuilder.BOUTIQUE_POS.x, OpenWorldBuilder.BOUTIQUE_POS.z) * scale_f
	_minimap.draw_circle(gp, 4.5, Color(0.0, 0.85, 1.0))
	_minimap.draw_circle(bp, 4.5, Color(0.95, 0.45, 0.62))

	# Vehicle dot
	var vp := c + Vector2(primary_vehicle.global_position.x, primary_vehicle.global_position.z) * scale_f
	_minimap.draw_circle(vp.clamp(Vector2(6, 6), Vector2(162, 162)), 4.0, Color(1.0, 0.25, 0.2))

	# Player dot
	var pp_world := primary_vehicle.global_position if primary_vehicle.is_player_driving else player_char.global_position
	var pp := c + Vector2(pp_world.x, pp_world.z) * scale_f
	_minimap.draw_circle(pp.clamp(Vector2(6, 6), Vector2(162, 162)), 4.5, Color(0.25, 1.0, 0.45))


func _build_garage_ui() -> void:
	_garage_panel = _make_panel(Vector2(18, 96), Vector2(340, 740))
	_garage_panel.visible = false
	add_child(_garage_panel)

	var scroll := ScrollContainer.new()
	scroll.custom_minimum_size = Vector2(320, 720)
	_garage_panel.add_child(scroll)

	var vb := VBoxContainer.new()
	vb.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	scroll.add_child(vb)

	var title := Label.new()
	title.text = "ATELIER GARAGE 3D (Temps Reel)"
	title.add_theme_font_size_override("font_size", 18)
	vb.add_child(title)

	# Paint Primary Color
	_add_color_picker(vb, "Peinture Principale", SaveManager.data["vehicle"]["primary_color"], func(col: Color):
		SaveManager.data["vehicle"]["primary_color"] = "#" + col.to_html(false)
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)

	# Paint Finish
	_add_option_button(vb, "Finition Peinture", ["gloss", "matte", "metallic", "chrome"], SaveManager.data["vehicle"]["finish"], func(val: String):
		SaveManager.data["vehicle"]["finish"] = val
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)

	# Body parts
	_add_option_button(vb, "Aileron / Spoiler", ContentRegistry.SPOILER_OPTIONS, SaveManager.data["vehicle"]["spoiler"], func(val: String):
		SaveManager.data["vehicle"]["spoiler"] = val
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)
	_add_option_button(vb, "Pare-chocs Avant", ContentRegistry.BUMPER_OPTIONS, SaveManager.data["vehicle"]["front_bumper"], func(val: String):
		SaveManager.data["vehicle"]["front_bumper"] = val
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)
	_add_option_button(vb, "Bas de Caisse / Kit", ContentRegistry.SKIRT_OPTIONS, SaveManager.data["vehicle"]["side_skirts"], func(val: String):
		SaveManager.data["vehicle"]["side_skirts"] = val
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)
	_add_option_button(vb, "Jantes", ContentRegistry.RIM_OPTIONS, SaveManager.data["vehicle"]["rims"], func(val: String):
		SaveManager.data["vehicle"]["rims"] = val
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)

	# Neons
	var neon_chk := CheckBox.new()
	neon_chk.text = "Activer Neons Sous-Chassis"
	neon_chk.button_pressed = bool(SaveManager.data["vehicle"]["neon_enabled"])
	neon_chk.toggled.connect(func(on: bool):
		SaveManager.data["vehicle"]["neon_enabled"] = on
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)
	vb.add_child(neon_chk)

	_add_color_picker(vb, "Couleur Neons", SaveManager.data["vehicle"]["neon_color"], func(col: Color):
		SaveManager.data["vehicle"]["neon_color"] = "#" + col.to_html(false)
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)

	# Window Tint & Ride Height
	_add_slider(vb, "Teinte Vitres", 0.0, 1.0, 0.05, float(SaveManager.data["vehicle"]["window_tint"]), func(v: float):
		SaveManager.data["vehicle"]["window_tint"] = v
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)
	_add_slider(vb, "Hauteur Suspension", -0.07, 0.07, 0.01, float(SaveManager.data["vehicle"]["ride_height"]), func(v: float):
		SaveManager.data["vehicle"]["ride_height"] = v
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)

	# Performance tuning
	_add_slider(vb, "Moteur (Niveau 1-5)", 1, 5, 1, float(SaveManager.data["vehicle"]["engine_level"]), func(v: float):
		SaveManager.data["vehicle"]["engine_level"] = int(v)
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)
	_add_slider(vb, "Turbo (Niveau 1-5)", 1, 5, 1, float(SaveManager.data["vehicle"]["turbo_level"]), func(v: float):
		SaveManager.data["vehicle"]["turbo_level"] = int(v)
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)
	_add_slider(vb, "Pneus & Adhérence (1-5)", 1, 5, 1, float(SaveManager.data["vehicle"]["tires_level"]), func(v: float):
		SaveManager.data["vehicle"]["tires_level"] = int(v)
		primary_vehicle.apply_customization(SaveManager.data["vehicle"])
	)

	var save_btn := Button.new()
	save_btn.text = "Sauvegarder & Fermer [G]"
	save_btn.pressed.connect(func():
		SaveManager.save_game()
		toggle_garage()
	)
	vb.add_child(save_btn)


func _build_character_creator_ui() -> void:
	_creator_panel = _make_panel(Vector2(18, 96), Vector2(340, 740))
	_creator_panel.visible = false
	add_child(_creator_panel)

	var scroll := ScrollContainer.new()
	scroll.custom_minimum_size = Vector2(320, 720)
	_creator_panel.add_child(scroll)

	var vb := VBoxContainer.new()
	vb.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	scroll.add_child(vb)

	var title := Label.new()
	title.text = "EDITEUR PERSONNAGE & VETEMENTS"
	title.add_theme_font_size_override("font_size", 17)
	vb.add_child(title)

	_add_slider(vb, "Taille", 0.88, 1.12, 0.02, float(SaveManager.data["character"]["height_scale"]), func(v: float):
		SaveManager.data["character"]["height_scale"] = v
		player_char.apply_appearance(SaveManager.data["character"])
	)
	_add_slider(vb, "Morphologie", 0.85, 1.20, 0.02, float(SaveManager.data["character"]["build_scale"]), func(v: float):
		SaveManager.data["character"]["build_scale"] = v
		player_char.apply_appearance(SaveManager.data["character"])
	)

	_add_color_picker(vb, "Teint de Peau", SaveManager.data["character"]["skin_color"], func(col: Color):
		SaveManager.data["character"]["skin_color"] = "#" + col.to_html(false)
		player_char.apply_appearance(SaveManager.data["character"])
	)
	_add_option_button(vb, "Coiffure", ContentRegistry.HAIR_STYLES, SaveManager.data["character"]["hair_style"], func(val: String):
		SaveManager.data["character"]["hair_style"] = val
		player_char.apply_appearance(SaveManager.data["character"])
	)
	_add_color_picker(vb, "Couleur Cheveux", SaveManager.data["character"]["hair_color"], func(col: Color):
		SaveManager.data["character"]["hair_color"] = "#" + col.to_html(false)
		player_char.apply_appearance(SaveManager.data["character"])
	)

	_add_option_button(vb, "Haut / Veste", ContentRegistry.TOP_STYLES, SaveManager.data["character"]["top_style"], func(val: String):
		SaveManager.data["character"]["top_style"] = val
		player_char.apply_appearance(SaveManager.data["character"])
	)
	_add_color_picker(vb, "Couleur Haut", SaveManager.data["character"]["top_color"], func(col: Color):
		SaveManager.data["character"]["top_color"] = "#" + col.to_html(false)
		player_char.apply_appearance(SaveManager.data["character"])
	)
	_add_color_picker(vb, "Couleur Pantalon", SaveManager.data["character"]["bottom_color"], func(col: Color):
		SaveManager.data["character"]["bottom_color"] = "#" + col.to_html(false)
		player_char.apply_appearance(SaveManager.data["character"])
	)
	_add_color_picker(vb, "Couleur Chaussures", SaveManager.data["character"]["shoes_color"], func(col: Color):
		SaveManager.data["character"]["shoes_color"] = "#" + col.to_html(false)
		player_char.apply_appearance(SaveManager.data["character"])
	)

	for acc in [
		{"key": "has_sunglasses", "label": "Lunettes de Soleil"},
		{"key": "has_cap", "label": "Casquette"},
		{"key": "has_watch", "label": "Montre"}
	]:
		var chk := CheckBox.new()
		chk.text = acc["label"]
		chk.button_pressed = bool(SaveManager.data["character"][acc["key"]])
		var k: String = acc["key"]
		chk.toggled.connect(func(on: bool):
			SaveManager.data["character"][k] = on
			player_char.apply_appearance(SaveManager.data["character"])
		)
		vb.add_child(chk)

	var save_btn := Button.new()
	save_btn.text = "Sauvegarder & Fermer [P]"
	save_btn.pressed.connect(func():
		SaveManager.save_game()
		toggle_character_creator()
	)
	vb.add_child(save_btn)


func _make_panel(pos: Vector2, sz: Vector2) -> PanelContainer:
	var p := PanelContainer.new()
	p.position = pos
	p.size = sz
	var sb := StyleBoxFlat.new()
	sb.bg_color = Color(0.06, 0.08, 0.11, 0.84)
	sb.corner_radius_top_left = 10
	sb.corner_radius_top_right = 10
	sb.corner_radius_bottom_left = 10
	sb.corner_radius_bottom_right = 10
	sb.content_margin_left = 12
	sb.content_margin_right = 12
	sb.content_margin_top = 8
	sb.content_margin_bottom = 8
	p.add_theme_stylebox_override("panel", sb)
	return p


func _add_option_button(parent: VBoxContainer, label_txt: String, items: Array, current: String, on_change: Callable) -> void:
	var lbl := Label.new()
	lbl.text = label_txt
	parent.add_child(lbl)
	var opt := OptionButton.new()
	var selected_idx := 0
	for i in items.size():
		opt.add_item(str(items[i]))
		if str(items[i]) == current:
			selected_idx = i
	opt.select(selected_idx)
	opt.item_selected.connect(func(idx: int): on_change.call(str(items[idx])))
	parent.add_child(opt)


func _add_color_picker(parent: VBoxContainer, label_txt: String, hex: String, on_change: Callable) -> void:
	var hb := HBoxContainer.new()
	var lbl := Label.new()
	lbl.text = label_txt
	lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	hb.add_child(lbl)
	var cp := ColorPickerButton.new()
	cp.custom_minimum_size = Vector2(90, 26)
	cp.color = Color(hex)
	cp.color_changed.connect(on_change)
	hb.add_child(cp)
	parent.add_child(hb)


func _add_slider(parent: VBoxContainer, label_txt: String, min_v: float, max_v: float, step_v: float, current: float, on_change: Callable) -> void:
	var lbl := Label.new()
	lbl.text = label_txt
	parent.add_child(lbl)
	var sl := HSlider.new()
	sl.min_value = min_v
	sl.max_value = max_v
	sl.step = step_v
	sl.value = current
	sl.value_changed.connect(on_change)
	parent.add_child(sl)
