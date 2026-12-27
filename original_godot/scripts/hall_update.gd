extends Node
## Hall anomaly: cake trigger, shifting ring corridor, stylized face-chaser,
## fast-but-controlled trip sequence, door slam, and a temporary lobby avatar glitch.

var world: Node3D
var origin: XROrigin3D
var cake_root: Node3D
var hall_root: Node3D
var monster: Node3D
var monster_face: Sprite3D
var overlay: ColorRect
var overlay_label: Label
var layer: CanvasLayer
var disgust_tex: Texture2D
var chase_tex: Texture2D
var slam: AudioStreamPlayer
var state := "idle"
var timer := 0.0
var ring_angle := 0.0
var chase_delay := 5.0
var caught_time := 0.0
var glitch_time := 0.0
var saved_world_visible := true
var ring_segments: Array[Node3D] = []
var old_scale := Vector3.ONE

func setup(world_node: Node3D, player_origin: XROrigin3D) -> void:
    world = world_node
    origin = player_origin
    disgust_tex = load("res://assets/hall_disgust_face.png")
    chase_tex = load("res://assets/hall_chase_face.png")
    _make_cake()
    _make_overlay()
    _make_slam()
    _make_hall()

func _mat(c: Color, glow := 0.0) -> StandardMaterial3D:
    var m := StandardMaterial3D.new()
    m.albedo_color = c
    m.roughness = 0.82
    if glow > 0.0:
        m.emission_enabled = true
        m.emission = c
        m.emission_energy_multiplier = glow
    return m

func _box(parent: Node, name: String, size: Vector3, pos: Vector3, mat: Material) -> MeshInstance3D:
    var n := MeshInstance3D.new()
    n.name = name
    var mesh := BoxMesh.new()
    mesh.size = size
    n.mesh = mesh
    n.position = pos
    n.material_override = mat
    parent.add_child(n)
    return n

func _make_cake() -> void:
    cake_root = Node3D.new()
    cake_root.name = "LeftCornerBloodyCake"
    cake_root.position = Vector3(-72, 0, 42)
    world.add_child(cake_root)
    var frosting := _mat(Color("#f6c8df"), 0.18)
    var red := _mat(Color("#7d102b"), 0.25)
    var base := _box(cake_root, "CakeBase", Vector3(2.0, 0.75, 1.8), Vector3(0, 0.45, 0), frosting)
    var top := _box(cake_root, "RedJamTop", Vector3(1.86, 0.13, 1.68), Vector3(0, 0.86, 0), red)
    for i in range(5):
        var drip := _box(cake_root, "StylizedJamDrip", Vector3(0.12, 0.25 + (i%2)*0.15, 0.12), Vector3(-0.7+i*0.35, 0.75, 0.82), red)
    var candle_mat := _mat(Color("#fff5c8"), 1.3)
    _box(cake_root, "TinyCandle", Vector3(0.08, 0.4, 0.08), Vector3(0, 1.12, 0), candle_mat)
    var light := OmniLight3D.new()
    light.position = Vector3(0, 1.7, 0)
    light.light_color = Color("#ff315f")
    light.light_energy = 1.3
    light.omni_range = 5
    cake_root.add_child(light)
    var label := Label3D.new()
    label.text = "DON'T TOUCH"
    label.position = Vector3(0, 1.8, 0)
    label.font_size = 28
    label.modulate = Color("#ffb4d0")
    cake_root.add_child(label)

func _make_overlay() -> void:
    layer = CanvasLayer.new()
    layer.name = "HallGlitchOverlay"
    layer.layer = 45
    world.add_child(layer)
    overlay = ColorRect.new()
    overlay.color = Color(0,0,0,0)
    overlay.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
    overlay.mouse_filter = Control.MOUSE_FILTER_IGNORE
    layer.add_child(overlay)
    overlay_label = Label.new()
    overlay_label.set_anchors_and_offsets_preset(Control.PRESET_CENTER)
    overlay_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    overlay_label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
    overlay_label.add_theme_font_size_override("font_size", 30)
    overlay_label.add_theme_color_override("font_color", Color("#ffb8d7"))
    overlay.add_child(overlay_label)

func _make_slam() -> void:
    slam = AudioStreamPlayer.new()
    slam.name = "HallDoorSlamSFX"
    slam.stream = load("res://assets/hall_door_slam.wav")
    slam.volume_db = -1.5
    world.add_child(slam)

func _make_hall() -> void:
    hall_root = Node3D.new()
    hall_root.name = "ImpossibleRingHall"
    hall_root.position = Vector3(0, -90, 0)
    world.add_child(hall_root)
    var floor_mat := _mat(Color("#25202b"))
    var wall_mat := _mat(Color("#38303e"))
    var stripe_mat := _mat(Color("#b52b75"), 1.7)
    var ceiling_mat := _mat(Color("#17131e"))
    # The user's supplied GLB hallway is repeated around a circular path
    # to create the impossible looping ring corridor.
    var hallway_scene: PackedScene = load("res://assets/overdue_wing_hallway.glb")
    if hallway_scene:
        for i in range(24):
            var segment := Node3D.new()
            segment.name = "GLB_RingHallSegment_%02d" % i
            var a := TAU * float(i) / 24.0
            segment.position = Vector3(sin(a)*110.0, 0, cos(a)*110.0)
            segment.rotation.y = a
            hall_root.add_child(segment)
            var hallway_model := hallway_scene.instantiate() as Node3D
            hallway_model.name = "OverdueWingHallway_GLBCopy"
            hallway_model.scale = Vector3(0.4, 0.4, 0.4)
            # Center the imported long hallway segment on its placement pivot.
            hallway_model.position = Vector3(0, 0, 36.0)
            segment.add_child(hallway_model)
            ring_segments.append(segment)
    else:
        push_warning("Could not load overdue_wing_hallway.glb; hallway model missing.")
    monster = Node3D.new()
    monster.name = "HallwayFaceMonster"
    monster.position = Vector3(0, 1.8, 82)
    hall_root.add_child(monster)
    var body := MeshInstance3D.new()
    var body_mesh := SphereMesh.new()
    body_mesh.radius = 1.6
    body_mesh.height = 3.2
    body.mesh = body_mesh
    body.material_override = _mat(Color("#13101b"), 0.35)
    monster.add_child(body)
    monster_face = Sprite3D.new()
    monster_face.name = "FaceExpression"
    monster_face.texture = disgust_tex
    monster_face.pixel_size = 0.018
    monster_face.position = Vector3(0,0.15,1.52)
    monster_face.billboard = BaseMaterial3D.BILLBOARD_ENABLED
    monster.add_child(monster_face)
    var eyes := OmniLight3D.new()
    eyes.position = Vector3(0,0.2,1.8)
    eyes.light_color = Color("#ff236d")
    eyes.light_energy = 0.9
    eyes.omni_range = 5
    monster.add_child(eyes)
    hall_root.visible = false

func tick(delta: float) -> void:
    if state == "idle":
        if world.started and origin and cake_root and origin.global_position.distance_to(cake_root.global_position) < 2.8:
            _enter_hall()
        return
    timer += delta
    if state == "hall":
        _ring_vfx(delta)
        if timer < chase_delay:
            monster_face.texture = disgust_tex
            monster.position = Vector3(sin(timer*1.3)*1.0, 1.8+sin(timer*2.1)*0.12, 82)
            overlay.color = Color(0.12,0.02,0.12,0.08+0.06*sin(timer*2.5))
            overlay_label.text = "THE HALL IS LOOPING"
        else:
            monster_face.texture = chase_tex
            var player := origin.position
            var target := Vector3(player.x, 1.8, player.z)
            monster.position = monster.position.move_toward(target, delta*38.0)
            monster.look_at(Vector3(player.x, 1.8, player.z), Vector3.UP)
            overlay.color = Color(0.1,0.0,0.2,0.1+0.08*sin(timer*7.0))
            overlay_label.text = "RUN  //  HALLWAY ERROR"
            if monster.position.distance_to(Vector3(player.x,1.8,player.z)) < 1.9:
                _caught()
    elif state == "caught":
        caught_time += delta
        origin.position = origin.position.move_toward(Vector3(0, -90, 0), delta*55.0)
        origin.rotation.z = sin(timer*23.0)*0.12
        overlay.color = Color(0.0,0.0,0.0,min(0.85,caught_time*0.4))
        overlay_label.text = "SLIPPING OUT OF REALITY"
        if caught_time > 2.4:
            _return_glitched()
    elif state == "glitched":
        glitch_time += delta
        overlay.color = Color(0.02,0.0,0.08,0.13+0.09*sin(glitch_time*5.0))
        overlay_label.text = "LOBBY CORRUPTED  //  RESTART TO RESET"
        if glitch_time > 3.0:
            overlay.color = Color(0,0,0,0)
            overlay_label.text = ""
            state = "done"

func _enter_hall() -> void:
    state = "hall"
    timer = 0
    for child in world.get_children():
        if child != hall_root and child != world.menu_layer and child != origin and child != world.network_manager and child != layer and child != slam:
            child.visible = false
    hall_root.visible = true
    origin.position = Vector3(0, -90, 110)
    origin.rotation = Vector3.ZERO
    overlay_label.text = "HALL UPDATE // LOADING LOOP"
    overlay.color = Color(0.2,0.0,0.14,0.45)

func _ring_vfx(delta: float) -> void:
    ring_angle += delta*0.42
    hall_root.rotation.y = sin(ring_angle*0.5)*0.13
    for i in range(ring_segments.size()):
        var seg := ring_segments[i]
        seg.rotation.y = TAU*float(i)/24.0 + sin(ring_angle+i*0.45)*0.035
        seg.position.y = sin(ring_angle*2.0+i*0.6)*0.10
        seg.scale = Vector3.ONE * (1.0 + 0.025*sin(ring_angle*3.0+i))
    monster.scale = Vector3.ONE * (1.0 + 0.07*sin(timer*5.5))

func _caught() -> void:
    state = "caught"
    caught_time = 0
    timer = 0
    if slam:
        slam.play()
    overlay_label.text = "DOOR SLAM // PLAYER LOST"

func _return_glitched() -> void:
    state = "glitched"
    glitch_time = 0
    hall_root.visible = false
    for child in world.get_children():
        if child != hall_root and child != world.menu_layer and child != origin and child != world.network_manager and child != layer and child != slam:
            child.visible = true
    origin.position = Vector3(0, 0.1, 58)
    origin.rotation = Vector3.ZERO
    # Temporary visual corruption on avatar, reset when restarting the game.
    if world.local_avatar:
        old_scale = world.local_avatar.scale
        world.local_avatar.scale = Vector3(2.8, 0.32, 2.4)
        var eye := MeshInstance3D.new()
        eye.name = "TemporaryGiantLobbyEye"
        var mesh := SphereMesh.new()
        mesh.radius = 1.0
        mesh.height = 2.0
        eye.mesh = mesh
        eye.material_override = _mat(Color("#f5eaff"), 1.5)
        eye.scale = Vector3(8.0, 8.0, 2.0)
        eye.position = Vector3(0, 4.5, -2)
        world.local_avatar.add_child(eye)
    overlay_label.text = "LOBBY CORRUPTED"
    overlay.color = Color(0.12,0.0,0.18,0.55)
