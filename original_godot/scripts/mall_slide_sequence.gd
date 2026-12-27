extends Node
## Black + neon-pink corner slide → zoom/spin out → pitch-black abandoned mall
## with flaring Christmas lights, echoing Monster Sanctuary music, escalating
## dirt/scare as you fall, jumpscares, and a white-glow wall escape.

enum Phase {
	IDLE,
	ON_SLIDE,
	ZOOM_SPIN,
	BLACKOUT,
	MALL,
	ESCAPING,
	DONE
}

var phase: int = Phase.IDLE
var phase_t := 0.0
var world: Node3D
var xr_origin: XROrigin3D
var overlay_layer: CanvasLayer
var overlay: ColorRect
var overlay_label: Label
var slide_root: Node3D
var mall_root: Node3D
var escape_wall: Node3D
var music_player: AudioStreamPlayer
var sfx_player: AudioStreamPlayer
var christmas_lights: Array = []
var scare_props: Array = []
var fall_depth := 0.0
var spin_speed := 0.0
var jumpscare_cd := 0.0
var mall_started := false
var music_path := "res://assets/monster_sanctuary.mp3"

# Slide sits in a far forest corner
const SLIDE_POS := Vector3(-210, 8.5, -220)
const MALL_ORIGIN := Vector3(0, -80, 0)  # deep below the map

func setup(world_root: Node3D, origin: XROrigin3D) -> void:
	world = world_root
	xr_origin = origin
	_build_overlay()
	_build_slide()
	_prepare_audio()

func _build_overlay() -> void:
	overlay_layer = CanvasLayer.new()
	overlay_layer.name = "MallSlideOverlay"
	overlay_layer.layer = 40
	world.add_child(overlay_layer)
	overlay = ColorRect.new()
	overlay.color = Color(0, 0, 0, 0)
	overlay.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	overlay.mouse_filter = Control.MOUSE_FILTER_IGNORE
	overlay_layer.add_child(overlay)
	overlay_label = Label.new()
	overlay_label.set_anchors_and_offsets_preset(Control.PRESET_CENTER)
	overlay_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	overlay_label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	overlay_label.add_theme_font_size_override("font_size", 32)
	overlay_label.add_theme_color_override("font_color", Color("#ff4d9e"))
	overlay_label.text = ""
	overlay.add_child(overlay_label)

func _mat(c: Color, unshaded := false, emit := 0.0, emit_c: Color = Color.BLACK) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = c
	m.roughness = 0.9
	if unshaded:
		m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	if emit > 0.0:
		m.emission_enabled = true
		m.emission = emit_c if emit_c != Color.BLACK else c
		m.emission_energy_multiplier = emit
	return m

func _box(parent: Node, n: String, size: Vector3, pos: Vector3, mat: Material) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	mi.name = n
	var mesh := BoxMesh.new()
	mesh.size = size
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	parent.add_child(mi)
	return mi

func _build_slide() -> void:
	slide_root = Node3D.new()
	slide_root.name = "NeonPinkBlackSlide"
	slide_root.position = SLIDE_POS
	world.add_child(slide_root)

	var black := _mat(Color("#050508"), true)
	var neon := _mat(Color("#ff2d8a"), true, 3.2, Color("#ff4db8"))
	var neon_dim := _mat(Color("#c01060"), true, 1.1, Color("#ff2d8a"))

	# Elevated platform
	_box(slide_root, "Platform", Vector3(6, 0.4, 6), Vector3(0, 0, 0), black)
	_box(slide_root, "RailL", Vector3(0.2, 1.2, 6), Vector3(-2.9, 0.7, 0), neon)
	_box(slide_root, "RailR", Vector3(0.2, 1.2, 6), Vector3(2.9, 0.7, 0), neon)

	# Long steep slide ramp (black body, neon edges)
	var ramp := Node3D.new()
	ramp.name = "Ramp"
	ramp.position = Vector3(0, -0.2, -3)
	ramp.rotation_degrees.x = -38
	slide_root.add_child(ramp)
	_box(ramp, "SlideBed", Vector3(3.2, 0.18, 28), Vector3(0, 0, -14), black)
	_box(ramp, "EdgeL", Vector3(0.18, 0.55, 28), Vector3(-1.7, 0.25, -14), neon)
	_box(ramp, "EdgeR", Vector3(0.18, 0.55, 28), Vector3(1.7, 0.25, -14), neon)
	# Neon stripes down the middle
	for i in range(10):
		_box(ramp, "Stripe%d" % i, Vector3(0.35, 0.05, 1.4), Vector3(0, 0.12, -3 - i * 2.6), neon_dim)

	# Mouth / hole at the bottom of the slide
	var hole := _box(slide_root, "SlideMouth", Vector3(4.5, 3.5, 1.2), Vector3(0, -16.5, -24), black)
	var mouth_glow := OmniLight3D.new()
	mouth_glow.position = Vector3(0, -15, -22)
	mouth_glow.light_color = Color("#ff2d8a")
	mouth_glow.light_energy = 4.5
	mouth_glow.omni_range = 12
	slide_root.add_child(mouth_glow)

	# Marker beacon so players notice the corner
	var beacon := OmniLight3D.new()
	beacon.position = Vector3(0, 4, 0)
	beacon.light_color = Color("#ff4db8")
	beacon.light_energy = 2.8
	beacon.omni_range = 18
	slide_root.add_child(beacon)

	var sign := _box(slide_root, "Sign", Vector3(2.4, 0.9, 0.12), Vector3(0, 2.2, 2.8), neon)
	sign.rotation_degrees.y = 180

func _prepare_audio() -> void:
	music_player = AudioStreamPlayer.new()
	music_player.name = "MallMusic"
	music_player.volume_db = -6
	music_player.bus = "Master"
	world.add_child(music_player)
	if ResourceLoader.exists(music_path):
		var stream = load(music_path)
		if stream:
			music_player.stream = stream
			# Echo-ish: Godot AudioEffect can be added at runtime on a bus;
			# as a fallback we just play slightly quieter with reverb feel via volume modulation.
	sfx_player = AudioStreamPlayer.new()
	sfx_player.name = "MallSfx"
	world.add_child(sfx_player)

func _spawn_mall() -> void:
	if mall_root:
		return
	mall_root = Node3D.new()
	mall_root.name = "AbandonedMall"
	mall_root.position = MALL_ORIGIN
	world.add_child(mall_root)

	var black := _mat(Color("#020203"), true)
	var dirty := _mat(Color("#1a1410"), true)
	var filth := _mat(Color("#2a2218"), true)
	var concrete := _mat(Color("#121214"), true)
	var white_glow := _mat(Color("#f5f5ff"), true, 6.0, Color("#ffffff"))
	var red_dim := _mat(Color("#3a1010"), true, 0.4, Color("#ff2222"))

	# Vast dark floor + ceiling
	_box(mall_root, "Floor", Vector3(80, 0.4, 120), Vector3(0, 0, 0), concrete)
	_box(mall_root, "Ceiling", Vector3(80, 0.4, 120), Vector3(0, 9.5, 0), black)

	# Outer walls
	_box(mall_root, "WallN", Vector3(80, 10, 0.5), Vector3(0, 5, -60), dirty)
	_box(mall_root, "WallS", Vector3(80, 10, 0.5), Vector3(0, 5, 60), dirty)
	_box(mall_root, "WallW", Vector3(0.5, 10, 120), Vector3(-40, 5, 0), dirty)
	_box(mall_root, "WallE", Vector3(0.5, 10, 120), Vector3(40, 5, 0), dirty)

	# Store fronts / pillars along a central corridor
	for i in range(12):
		var z := -50.0 + i * 9.0
		_box(mall_root, "PillarL%d" % i, Vector3(1.2, 9, 1.2), Vector3(-8, 4.5, z), filth)
		_box(mall_root, "PillarR%d" % i, Vector3(1.2, 9, 1.2), Vector3(8, 4.5, z), filth)
		# Broken store fronts
		_box(mall_root, "StoreL%d" % i, Vector3(12, 7, 0.3), Vector3(-20, 3.5, z), dirty)
		_box(mall_root, "StoreR%d" % i, Vector3(12, 7, 0.3), Vector3(20, 3.5, z), dirty)
		# Dirt / trash piles
		if i % 2 == 0:
			_box(mall_root, "Trash%d" % i, Vector3(2.5, 0.4, 1.8), Vector3((-1 if i % 4 == 0 else 1) * 5.5, 0.25, z + 2), filth)

	# Christmas lights still hanging — strings of emissive spheres that flare
	var light_colors := [
		Color("#ff3030"), Color("#30ff60"), Color("#4060ff"),
		Color("#ffd030"), Color("#ff40c0"), Color("#ffffff")
	]
	for row in range(6):
		var z_base := -45.0 + row * 16.0
		for i in range(24):
			var x := -18.0 + i * 1.55
			var bulb := MeshInstance3D.new()
			var sm := SphereMesh.new()
			sm.radius = 0.12
			sm.height = 0.24
			bulb.mesh = sm
			var col: Color = light_colors[i % light_colors.size()]
			var bm := _mat(col, true, 2.5, col)
			bulb.material_override = bm
			bulb.position = Vector3(x, 8.2 + sin(i * 0.7 + row) * 0.35, z_base)
			mall_root.add_child(bulb)
			christmas_lights.append({"node": bulb, "mat": bm, "base": 2.5, "phase": i * 0.4 + row * 1.3})

			# Actual light source for flare
			if i % 3 == 0:
				var ol := OmniLight3D.new()
				ol.position = bulb.position
				ol.light_color = col
				ol.light_energy = 1.8
				ol.omni_range = 7
				mall_root.add_child(ol)
				christmas_lights.append({"node": ol, "mat": null, "base": 1.8, "phase": i * 0.4 + row * 1.3})

	# Escalating scare props (mannequins / dark figures that appear as you go deeper)
	for i in range(8):
		var fig := Node3D.new()
		fig.name = "ScareFigure%d" % i
		fig.position = Vector3((-1 if i % 2 == 0 else 1) * (12 + (i % 3) * 4), 0, -40 + i * 12)
		fig.visible = false
		mall_root.add_child(fig)
		_box(fig, "Body", Vector3(0.7, 2.4, 0.4), Vector3(0, 1.4, 0), black)
		_box(fig, "Head", Vector3(0.55, 0.55, 0.55), Vector3(0, 2.85, 0), black)
		# Red eye dots
		_box(fig, "EyeL", Vector3(0.12, 0.08, 0.08), Vector3(-0.12, 2.9, -0.28), red_dim)
		_box(fig, "EyeR", Vector3(0.12, 0.08, 0.08), Vector3(0.12, 2.9, -0.28), red_dim)
		scare_props.append(fig)

	# White glowing escape wall at the far end
	escape_wall = Node3D.new()
	escape_wall.name = "WhiteEscapeWall"
	escape_wall.position = Vector3(0, 4.5, 55)
	mall_root.add_child(escape_wall)
	_box(escape_wall, "GlowPlane", Vector3(10, 8, 0.4), Vector3(0, 0, 0), white_glow)
	var escape_light := OmniLight3D.new()
	escape_light.position = Vector3(0, 0, -2)
	escape_light.light_color = Color("#ffffff")
	escape_light.light_energy = 8.0
	escape_light.omni_range = 22
	escape_wall.add_child(escape_light)
	var rim := _mat(Color("#aaccff"), true, 3.0, Color("#ddeeff"))
	_box(escape_wall, "FrameL", Vector3(0.4, 8.5, 0.6), Vector3(-5.2, 0, 0), rim)
	_box(escape_wall, "FrameR", Vector3(0.4, 8.5, 0.6), Vector3(5.2, 0, 0), rim)
	_box(escape_wall, "FrameT", Vector3(11, 0.4, 0.6), Vector3(0, 4.2, 0), rim)

func tick(delta: float) -> void:
	if xr_origin == null:
		return
	phase_t += delta
	jumpscare_cd = maxf(0.0, jumpscare_cd - delta)

	match phase:
		Phase.IDLE:
			_check_slide_enter()
		Phase.ON_SLIDE:
			_process_slide(delta)
		Phase.ZOOM_SPIN:
			_process_zoom_spin(delta)
		Phase.BLACKOUT:
			_process_blackout(delta)
		Phase.MALL:
			_process_mall(delta)
		Phase.ESCAPING:
			_process_escape(delta)
		Phase.DONE:
			pass

func _check_slide_enter() -> void:
	var p: Vector3 = xr_origin.global_position
	# Near the top platform
	if p.distance_to(SLIDE_POS) < 4.5 and p.y > SLIDE_POS.y - 2.0:
		phase = Phase.ON_SLIDE
		phase_t = 0.0
		overlay_label.text = ""
		overlay.color = Color(0, 0, 0, 0)

func _process_slide(delta: float) -> void:
	# Auto-pull player down the ramp
	var t := clampf(phase_t / 4.5, 0.0, 1.0)
	var start := SLIDE_POS + Vector3(0, 0.5, -1)
	var end := SLIDE_POS + Vector3(0, -17, -24)
	xr_origin.global_position = start.lerp(end, t * t)  # accelerate
	# Pink vignette intensifies
	overlay.color = Color(0.15, 0.0, 0.08, t * 0.35)
	if t >= 1.0:
		phase = Phase.ZOOM_SPIN
		phase_t = 0.0
		spin_speed = 0.0

func _process_zoom_spin(delta: float) -> void:
	# Zoom out feel + wild spin
	spin_speed = lerpf(spin_speed, 14.0, delta * 2.0)
	xr_origin.rotation.y += spin_speed * delta
	xr_origin.rotation.z = sin(phase_t * 9.0) * 0.55
	xr_origin.rotation.x = cos(phase_t * 7.0) * 0.35
	# Camera "zoom" simulated by rising + pull back
	xr_origin.global_position.y += delta * 2.5
	xr_origin.global_position.z -= delta * 1.5
	var a := clampf(phase_t / 2.8, 0.0, 1.0)
	overlay.color = Color(0.05 + a * 0.1, 0, 0.04, a * 0.7)
	overlay_label.text = "..."
	if phase_t > 3.2:
		phase = Phase.BLACKOUT
		phase_t = 0.0
		overlay.color = Color(0, 0, 0, 1)
		overlay_label.text = ""
		xr_origin.rotation = Vector3.ZERO

func _process_blackout(delta: float) -> void:
	overlay.color = Color(0, 0, 0, 1)
	if phase_t > 1.6:
		_enter_mall()

func _enter_mall() -> void:
	_spawn_mall()
	# Hide normal world
	for child in world.get_children():
		if child == mall_root or child == overlay_layer or child == xr_origin:
			continue
		if child.name in ["NetworkManager", "MallMusic", "MallSfx", "MallSlideOverlay"]:
			continue
		if child is CanvasLayer:
			continue
		child.visible = false
	if slide_root:
		slide_root.visible = false
	mall_root.visible = true
	xr_origin.global_position = MALL_ORIGIN + Vector3(0, 1.6, -50)
	xr_origin.rotation = Vector3.ZERO
	fall_depth = 0.0
	phase = Phase.MALL
	phase_t = 0.0
	overlay.color = Color(0, 0, 0, 0.55)
	overlay_label.text = ""
	# Start echoing music
	if music_player and music_player.stream:
		music_player.play()
		music_player.volume_db = -18
	mall_started = true

func _process_mall(delta: float) -> void:
	fall_depth += delta
	# Music slowly rises and "echoes" via volume pulse
	if music_player and music_player.playing:
		var pulse := 0.5 + 0.5 * sin(phase_t * 0.7)
		music_player.volume_db = lerpf(-16.0, -4.0, clampf(fall_depth / 40.0, 0.0, 1.0)) - pulse * 2.5

	# Christmas lights flare harder the deeper you go
	var flare := 1.0 + clampf(fall_depth / 25.0, 0.0, 3.5)
	for item in christmas_lights:
		var ph: float = item.phase + phase_t * (2.0 + flare * 0.8)
		var intensity: float = item.base * flare * (0.55 + 0.45 * sin(ph * 3.1))
		if item.mat:
			item.mat.emission_energy_multiplier = intensity
		elif item.node is OmniLight3D:
			item.node.light_energy = intensity

	# Dirt / darkening overlay intensifies
	var dirt := clampf(fall_depth / 50.0, 0.0, 0.72)
	overlay.color = Color(0.04, 0.02, 0.01, dirt * 0.55)
	# Occasional static flicker
	if int(phase_t * 4.0) % 17 == 0:
		overlay.color = Color(0.08, 0.0, 0.04, 0.35 + dirt * 0.3)

	# Reveal scare figures as you walk deeper (higher Z)
	var z := xr_origin.global_position.z
	for i in range(scare_props.size()):
		var fig: Node3D = scare_props[i]
		var trigger_z: float = -40.0 + i * 12.0
		if z > trigger_z - 6.0 and not fig.visible:
			fig.visible = true
			_jumpscare_flash()
		if fig.visible:
			# Creep toward player slowly
			var to_p := xr_origin.global_position - fig.global_position
			to_p.y = 0
			if to_p.length() > 2.5:
				fig.global_position += to_p.normalized() * delta * (0.6 + fall_depth * 0.02)
			fig.look_at(Vector3(xr_origin.global_position.x, fig.global_position.y, xr_origin.global_position.z), Vector3.UP)

	# Random ambient jumpscares
	if jumpscare_cd <= 0.0 and fall_depth > 8.0 and randf() < delta * 0.08:
		_jumpscare_flash()
		jumpscare_cd = randf_range(4.0, 9.0)

	# Escape check — pass through white wall
	if escape_wall and xr_origin.global_position.distance_to(escape_wall.global_position) < 5.5:
		phase = Phase.ESCAPING
		phase_t = 0.0
		overlay.color = Color(1, 1, 1, 0)
		overlay_label.text = ""

func _jumpscare_flash() -> void:
	overlay.color = Color(0.9, 0.05, 0.15, 0.85)
	overlay_label.text = " "
	# Brief red flash, then return to dirt overlay on next frames
	var t := get_tree().create_timer(0.18)
	t.timeout.connect(func ():
		if phase == Phase.MALL:
			overlay.color = Color(0.04, 0.02, 0.01, clampf(fall_depth / 50.0, 0.0, 0.5))
			overlay_label.text = ""
	)

func _process_escape(delta: float) -> void:
	var a := clampf(phase_t / 1.4, 0.0, 1.0)
	overlay.color = Color(1, 1, 1, a)
	if music_player and music_player.playing:
		music_player.volume_db = lerpf(music_player.volume_db, -40.0, delta * 2.0)
	if phase_t > 1.6:
		# White → black → back to manor start
		overlay.color = Color(0, 0, 0, clampf((phase_t - 1.6) / 1.2, 0.0, 1.0))
	if phase_t > 3.2:
		_return_to_manor()

func _return_to_manor() -> void:
	if music_player:
		music_player.stop()
	if mall_root:
		mall_root.queue_free()
		mall_root = null
	christmas_lights.clear()
	scare_props.clear()
	for child in world.get_children():
		if child is CanvasLayer:
			continue
		child.visible = true
	if slide_root:
		slide_root.visible = true
	xr_origin.global_position = Vector3(0, 0.1, 58)
	xr_origin.rotation = Vector3.ZERO
	overlay.color = Color(0, 0, 0, 0)
	overlay_label.text = ""
	phase = Phase.DONE
	phase_t = 0.0
	# Allow replay after a short delay
	var t := get_tree().create_timer(2.0)
	t.timeout.connect(func (): phase = Phase.IDLE)
