extends Node3D
## Kawaii Manor: rebuilt world scene. Godot 4.3+
## The forest is a broad, clean grassland with layered trees; the manor is a
## large multi-wing estate with towers, courtyards and a navigable ground floor.

const CHIMP = preload("res://assets/pink_baby_chimp.glb")
const MANOR_ASSET = preload("res://assets/pink-manor.glb")

var xr_origin: XROrigin3D
var xr_camera: XRCamera3D
var left_hand: XRController3D
var right_hand: XRController3D
var local_avatar: Node3D
var network_manager: Node
var menu_layer: CanvasLayer
var status_label: Label
var started := false
var pose_sync_timer := 0.0
var vfx_time := 0.0
var mall_slide: Node  # black/neon-pink slide → abandoned mall sequence
var hall_update: Node  # cake-triggered looping hallway and face-chaser
var egg_door: Node3D
var egg_world: Node3D
var egg_sequence := false
var egg_time := 0.0
var egg_yolk_meshes: Array[MeshInstance3D] = []
var egg_vine_root: Node3D

func _ready() -> void:
    _setup_environment()
    _build_forest()
    _build_giant_manor()
    _build_lighting_and_details()
    _build_vfx_layer()
    _build_anomaly_door()
    _build_player()
    _build_network()
    _build_menu()
    _build_anomaly_overlay()
    _build_mall_slide()
    _build_hall_update()
    _set_game_visible(false)
    var openxr := XRServer.find_interface("OpenXR")
    if openxr and openxr.is_initialized():
        get_viewport().use_xr = true
    elif openxr and openxr.initialize():
        get_viewport().use_xr = true
    else:
        push_warning("OpenXR runtime not detected. The project can still be previewed in desktop mode.")

func _setup_environment() -> void:
    var env := Environment.new()
    env.background_mode = Environment.BG_SKY
    var sky := Sky.new()
    var sky_mat := ProceduralSkyMaterial.new()
    sky_mat.sky_top_color = Color("#496f86")
    sky_mat.sky_horizon_color = Color("#c8d9c1")
    sky_mat.ground_bottom_color = Color("#293b2c")
    sky_mat.ground_horizon_color = Color("#78936b")
    sky_mat.sun_angle_max = 22.0
    sky_mat.energy_multiplier = 0.9
    sky.sky_material = sky_mat
    env.sky = sky
    env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
    env.ambient_light_color = Color("#c2d6c0")
    env.ambient_light_energy = 0.72
    env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
    env.fog_enabled = true
    env.fog_light_color = Color("#b9cdb0")
    env.fog_density = 0.0035
    env.volumetric_fog_enabled = true
    env.volumetric_fog_density = 0.025
    env.volumetric_fog_albedo = Color("#a7c6b0")
    env.glow_enabled = true
    env.glow_intensity = 0.38
    var world := WorldEnvironment.new()
    world.environment = env
    add_child(world)
    var sun := DirectionalLight3D.new()
    sun.rotation_degrees = Vector3(-48, -28, 0)
    sun.light_color = Color("#fff0d7")
    sun.light_energy = 1.15
    sun.shadow_enabled = true
    sun.directional_shadow_max_distance = 110.0
    add_child(sun)

func _mat(color: Color, roughness := 0.85, metallic := 0.0) -> StandardMaterial3D:
    var m := StandardMaterial3D.new()
    m.albedo_color = color
    m.roughness = roughness
    m.metallic = metallic
    return m

func _mesh_box(parent: Node, name: String, size: Vector3, pos: Vector3, material: Material) -> MeshInstance3D:
    var n := MeshInstance3D.new()
    n.name = name
    var mesh := BoxMesh.new()
    mesh.size = size
    n.mesh = mesh
    n.position = pos
    n.material_override = material
    parent.add_child(n)
    return n

func _mesh_cylinder(parent: Node, name: String, radius: float, height: float, pos: Vector3, material: Material, sides := 16) -> MeshInstance3D:
    var n := MeshInstance3D.new()
    n.name = name
    var mesh := CylinderMesh.new()
    mesh.top_radius = radius
    mesh.bottom_radius = radius
    mesh.height = height
    mesh.radial_segments = sides
    n.mesh = mesh
    n.position = pos
    n.material_override = material
    parent.add_child(n)
    return n

func _mesh_sphere(parent: Node, name: String, radius: float, pos: Vector3, scale: Vector3, material: Material) -> MeshInstance3D:
    var n := MeshInstance3D.new()
    n.name = name
    var mesh := SphereMesh.new()
    mesh.radius = radius
    mesh.height = radius * 2.0
    mesh.radial_segments = 12
    mesh.rings = 8
    n.mesh = mesh
    n.position = pos
    n.scale = scale
    n.material_override = material
    parent.add_child(n)
    return n

func _build_forest() -> void:
    var ground := MeshInstance3D.new()
    ground.name = "NaturalGrassland"
    var plane := PlaneMesh.new()
    plane.size = Vector2(760, 760)
    plane.subdivide_width = 64
    plane.subdivide_depth = 64
    ground.mesh = plane
    ground.position.y = -0.22
    ground.material_override = _mat(Color("#3d6841"), 1.0)
    add_child(ground)

    # A subtle, walkable clearing around the manor; no lumpy green blobs.
    var clearing := MeshInstance3D.new()
    var clear_mesh := PlaneMesh.new()
    clear_mesh.size = Vector2(250, 220)
    clearing.mesh = clear_mesh
    clearing.position = Vector3(0, -0.19, 0)
    clearing.material_override = _mat(Color("#5b824d"), 1.0)
    add_child(clearing)

    var rng := RandomNumberGenerator.new()
    rng.randomize()
    for i in range(520):
        var x := rng.randf_range(-350, 350)
        var z := rng.randf_range(-350, 350)
        if abs(x) < 82 and abs(z) < 72:
            continue
        _make_tree(Vector3(x, 0, z), rng.randf_range(0.8, 1.65), rng)
    for i in range(75):
        var x := rng.randf_range(-120, 120)
        var z := rng.randf_range(-155, 155)
        if abs(x) < 37 and abs(z) < 48:
            continue
        _make_bush(Vector3(x, 0, z), rng.randf_range(0.7, 1.4))
    # Sparse grass tufts and small flowers add texture without the lumpy "mold" look.
    var grass_mat := _mat(Color("#739b58"), 1.0)
    var flower_mat := _mat(Color("#e7c7d9"), 0.8)
    for i in range(850):
        var gx := rng.randf_range(-330, 330)
        var gz := rng.randf_range(-330, 330)
        if abs(gx) < 135 and abs(gz) < 115:
            continue
        for blade in range(2):
            var tuft := _mesh_box(self, "FineGrassBlade", Vector3(0.06, rng.randf_range(0.18, 0.42), 0.06), Vector3(gx + blade * 0.12, 0.12, gz), grass_mat)
            tuft.rotation.z = rng.randf_range(-0.25, 0.25)
        if i % 11 == 0:
            _mesh_sphere(self, "TinyForestFlower", 0.12, Vector3(gx, 0.16, gz), Vector3(1, 0.55, 1), flower_mat)
    _make_path()

func _make_tree(pos: Vector3, s: float, rng: RandomNumberGenerator) -> void:
    var trunk_mat := _mat(Color("#624a38"))
    var leaf_a := _mat(Color("#285c3d"))
    var leaf_b := _mat(Color("#397448"))
    var trunk := _mesh_cylinder(self, "ForestTreeTrunk", 0.48 * s, 6.0 * s, pos + Vector3(0, 3.0 * s, 0), trunk_mat, 10)
    trunk.rotation.z = rng.randf_range(-0.08, 0.08)
    for j in range(3):
        var crown_pos := pos + Vector3(rng.randf_range(-1.1, 1.1) * s, (5.0 + j * 1.05) * s, rng.randf_range(-1.0, 1.0) * s)
        _mesh_sphere(self, "LeafCanopy", 2.35 * s, crown_pos, Vector3(1.0, 0.9, 1.0), leaf_a if j % 2 == 0 else leaf_b)

func _make_bush(pos: Vector3, s: float) -> void:
    var green := _mat(Color("#3f7548"))
    for i in range(3):
        _mesh_sphere(self, "ForestShrub", 0.9 * s, pos + Vector3((i - 1) * 0.75 * s, 0.55 * s, 0), Vector3(1.0, 0.75, 0.9), green)

func _make_path() -> void:
    var path_mat := _mat(Color("#c6b99b"), 1.0)
    _mesh_box(self, "MainStoneApproach", Vector3(12, 0.12, 72), Vector3(0, -0.08, 70), path_mat)
    _mesh_box(self, "FrontCourtyard", Vector3(92, 0.14, 30), Vector3(0, -0.06, 31), path_mat)
    var edge_mat := _mat(Color("#8a9c70"))
    for side in [-1, 1]:
        for i in range(18):
            _mesh_sphere(self, "PathBorderShrub", 0.8, Vector3(side * 8.4, 0.45, 39 + i * 3.5), Vector3(1.1, 0.75, 1.1), edge_mat)

func _build_giant_manor() -> void:
    var manor := Node3D.new()
    manor.name = "GrandKawaiiManor"
    add_child(manor)
    var stone := _mat(Color("#f1d9df"), 0.78)
    var trim := _mat(Color("#fff0e9"), 0.65)
    var roof := _mat(Color("#754d70"), 0.72)
    var dark := _mat(Color("#332b3d"), 0.5)
    var glass := StandardMaterial3D.new()
    glass.albedo_color = Color("#a7d9e7")
    glass.metallic = 0.12
    glass.roughness = 0.18
    glass.emission_enabled = true
    glass.emission = Color("#6a9fb4")
    glass.emission_energy_multiplier = 0.22

    # Main block: broad footprint, three full floors, plus a central fourth-floor keep.
    # Open shell construction leaves an actual interior volume rather than a solid block.
    _mesh_box(manor, "MainGroundFloor", Vector3(92, 0.7, 54), Vector3(0, 0, 0), trim)
    _mesh_box(manor, "MainRearWall", Vector3(92, 30, 0.8), Vector3(0, 15, -26.8), stone)
    _mesh_box(manor, "MainLeftWall", Vector3(0.8, 30, 54), Vector3(-45.8, 15, 0), stone)
    _mesh_box(manor, "MainRightWall", Vector3(0.8, 30, 54), Vector3(45.8, 15, 0), stone)
    _mesh_box(manor, "MainFrontLeftWingWall", Vector3(32, 30, 0.8), Vector3(-30, 15, 26.8), stone)
    _mesh_box(manor, "MainFrontRightWingWall", Vector3(32, 30, 0.8), Vector3(30, 15, 26.8), stone)
    _mesh_box(manor, "EntranceLintel", Vector3(26, 6, 0.8), Vector3(0, 27, 26.8), stone)
    for floor in range(3):
        var y := 4.2 + floor * 6.1
        _mesh_box(manor, "FrontFloorBand", Vector3(94, 0.42, 1.1), Vector3(0, y, 27.4), trim)
        _mesh_box(manor, "RearFloorBand", Vector3(94, 0.42, 1.1), Vector3(0, y, -27.4), trim)
    # Long wings make the footprint much larger than a normal house or shop.
    for side in [-1, 1]:
        _mesh_box(manor, "WingGroundFloor", Vector3(30, 0.7, 26), Vector3(side * 42, 0, -1), trim)
        _mesh_box(manor, "WingFrontWall", Vector3(30, 17, 0.7), Vector3(side * 42, 8.5, 12), stone)
        _mesh_box(manor, "WingRearWall", Vector3(30, 17, 0.7), Vector3(side * 42, 8.5, -14), stone)
        _mesh_box(manor, "WingOuterWall", Vector3(0.7, 17, 26), Vector3(side * 57, 8.5, -1), stone)
        _mesh_box(manor, "WingRoof", Vector3(33, 1.2, 29), Vector3(side * 42, 17.8, -1), roof)
        _mesh_box(manor, "WingCornice", Vector3(31, 0.5, 27), Vector3(side * 42, 16.8, -1), trim)
        for floor in range(3):
            var y := 3.2 + floor * 5.4
            _mesh_box(manor, "WingWindowStrip", Vector3(28, 1.8, 0.18), Vector3(side * 42, y, 12.12), glass)
    _mesh_box(manor, "MainRoof", Vector3(61, 1.4, 37), Vector3(0, 21.7, 0), roof)
    _mesh_box(manor, "UpperKeep", Vector3(24, 9, 20), Vector3(0, 26.5, -1), stone)
    _mesh_box(manor, "KeepRoof", Vector3(27, 1.2, 23), Vector3(0, 31.6, -1), roof)
    _mesh_box(manor, "GrandEntrance", Vector3(13, 12, 2.0), Vector3(0, 6, 18.2), trim)
    _mesh_box(manor, "EntranceDoor", Vector3(5.2, 8.2, 0.35), Vector3(0, 4.1, 19.35), dark)

    # Extra estate-scale wings, gallery halls, covered walkways and grand courtyard.
    for side in [-1, 1]:
        _mesh_box(manor, "GrandGalleryWing", Vector3(52, 0.7, 42), Vector3(side * 91, 0, -18), trim)
        _mesh_box(manor, "GalleryRearWall", Vector3(52, 25, 0.8), Vector3(side * 91, 12.5, -38.8), stone)
        _mesh_box(manor, "GalleryOuterWall", Vector3(0.8, 25, 42), Vector3(side * 117, 12.5, -18), stone)
        _mesh_box(manor, "GalleryRoof", Vector3(56, 1.5, 46), Vector3(side * 91, 26, -18), roof)
        _mesh_box(manor, "ConnectingArcade", Vector3(24, 0.6, 16), Vector3(side * 65, 0.2, 18), trim)
        for i in range(8):
            _mesh_cylinder(manor, "GalleryPillar", 1.15, 18, Vector3(side * (68 + i * 6.2), 9, 20), trim, 12)
    _mesh_box(manor, "GrandBallroomFloor", Vector3(70, 0.8, 64), Vector3(0, 0.25, -70), trim)
    _mesh_box(manor, "BallroomRearWall", Vector3(70, 28, 0.8), Vector3(0, 14, -102), stone)
    _mesh_box(manor, "BallroomRoof", Vector3(74, 1.5, 68), Vector3(0, 28.5, -70), roof)
    _mesh_box(manor, "RoseGardenCourtyard", Vector3(125, 0.18, 85), Vector3(0, -0.1, 70), _mat(Color("#71905d")))
    for side in [-1, 1]:
        for i in range(12):
            _mesh_cylinder(manor, "CourtyardGardenColumn", 0.35, 2.6, Vector3(side * (16 + i * 4.2), 1.3, 70), trim, 8)

    # Four tall corner towers, each with visible roof cap and vertical window bays.
    for side_x in [-1, 1]:
        for side_z in [-1, 1]:
            var p := Vector3(side_x * 48, 0, side_z * 17)
            _mesh_cylinder(manor, "ManorTower", 5.2, 29, p + Vector3(0, 14.5, 0), stone, 20)
            _mesh_cylinder(manor, "TowerRoof", 6.0, 5.5, p + Vector3(0, 31.5, 0), roof, 20)
            _mesh_cylinder(manor, "TowerCrown", 1.0, 4.5, p + Vector3(0, 36, 0), trim, 12)
            for floor in range(4):
                _mesh_box(manor, "TowerWindow", Vector3(1.3, 2.7, 0.22), p + Vector3(0, 5.5 + floor * 5.7, 5.22), glass)
    # Repeated windows and pilasters make the scale legible.
    for side in [-1, 1]:
        for i in range(9):
            var x := side * (4.0 + i * 5.5)
            for floor in range(3):
                var y := 3.0 + floor * 6.0
                _mesh_box(manor, "TallManorWindow", Vector3(2.8, 3.3, 0.22), Vector3(x, y, 17.22), glass)
                _mesh_box(manor, "WindowFrameTop", Vector3(3.3, 0.22, 0.32), Vector3(x, y + 1.8, 17.2), trim)
    # Two courtyards and a wide front stair.
    _mesh_box(manor, "FrontTerrace", Vector3(80, 0.7, 18), Vector3(0, 0.0, 27), trim)
    for step in range(7):
        _mesh_box(manor, "EntranceStair", Vector3(18 - step * 1.1, 0.35, 2.0), Vector3(0, -0.5 + step * 0.34, 34 + step * 1.8), trim)
    var chandelier := OmniLight3D.new()
    chandelier.position = Vector3(0, 13, 18)
    chandelier.light_color = Color("#ffb8d4")
    chandelier.light_energy = 5.0
    chandelier.omni_range = 32
    manor.add_child(chandelier)

    # Retain the supplied manor mesh as a decorative interior landmark, scaled modestly.
    if MANOR_ASSET:
        var imported := MANOR_ASSET.instantiate()
        imported.name = "OriginalManorDetail"
        imported.scale = Vector3(0.32, 0.32, 0.32)
        imported.position = Vector3(0, 0.2, -5)
        manor.add_child(imported)



# Extra character polish: keep the original pink chimp GLB intact, but give
# its existing materials a soft studio sheen and subtle pink rim glow.
func _polish_chimp_materials(root: Node) -> void:
    for child in root.get_children():
        if child is MeshInstance3D:
            var mesh_node := child as MeshInstance3D
            for surface in range(mesh_node.mesh.get_surface_count() if mesh_node.mesh else 0):
                var old := mesh_node.get_surface_override_material(surface)
                if old == null and mesh_node.mesh:
                    old = mesh_node.mesh.surface_get_material(surface)
                if old is StandardMaterial3D:
                    var shiny := (old as StandardMaterial3D).duplicate() as StandardMaterial3D
                    shiny.roughness = minf(shiny.roughness, 0.38)
                    shiny.metallic = maxf(shiny.metallic, 0.04)
                    shiny.emission_enabled = true
                    shiny.emission = Color("#ff8acb")
                    shiny.emission_energy_multiplier = 0.10
                    mesh_node.set_surface_override_material(surface, shiny)
        _polish_chimp_materials(child)

# A separate green forest door leads to a surreal egg anomaly, not the existing
# black/pink Blender door. All fluids are stylized glossy red/orange goo.
func _build_egg_door() -> void:
    egg_door = Node3D.new()
    egg_door.name = "GreenEggAnomalyDoor"
    egg_door.position = Vector3(184, 0, -172)
    add_child(egg_door)
    var green := _mat(Color("#42d86d"), 0.25)
    green.emission_enabled = true
    green.emission = Color("#19ff63")
    green.emission_energy_multiplier = 1.25
    var dark := _mat(Color("#123b25"), 0.4)
    _mesh_box(egg_door, "GreenDoorLeft", Vector3(0.4, 5.3, 0.35), Vector3(-1.45, 2.65, 0), green)
    _mesh_box(egg_door, "GreenDoorRight", Vector3(0.4, 5.3, 0.35), Vector3(1.45, 2.65, 0), green)
    _mesh_box(egg_door, "GreenDoorTop", Vector3(3.3, 0.4, 0.35), Vector3(0, 5.25, 0), green)
    _mesh_box(egg_door, "GreenDoorSlab", Vector3(2.55, 4.9, 0.22), Vector3(0, 2.6, 0.08), dark)
    var glow := OmniLight3D.new()
    glow.position = Vector3(0, 2.5, 1.6)
    glow.light_color = Color("#42ff78")
    glow.light_energy = 2.2
    glow.omni_range = 12
    egg_door.add_child(glow)

func _build_egg_world() -> void:
    egg_world = Node3D.new()
    egg_world.name = "SurrealRedEggInterior"
    add_child(egg_world)
    var shell := _mat(Color("#651d32"), 0.24)
    shell.emission_enabled = true
    shell.emission = Color("#8b1839")
    shell.emission_energy_multiplier = 0.38
    var inside := _mat(Color("#3b101f"), 0.55)
    _mesh_sphere(egg_world, "HugeEggShellInterior", 35, Vector3(0, 5, 0), Vector3(1.0, 1.35, 1.0), shell)
    _mesh_sphere(egg_world, "DarkInnerBasin", 28, Vector3(0, 1, 0), Vector3(1.0, 0.55, 1.0), inside)
    var yolk := StandardMaterial3D.new()
    yolk.albedo_color = Color("#ff382f", 0.88)
    yolk.roughness = 0.16
    yolk.metallic = 0.08
    yolk.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
    yolk.emission_enabled = true
    yolk.emission = Color("#ff241c")
    yolk.emission_energy_multiplier = 0.22
    for i in range(24):
        var blob := _mesh_sphere(egg_world, "FlowingEggYolkPool", 2.5, Vector3(sin(i * 2.4) * 17, -1.1 + (i % 4) * 0.12, cos(i * 2.4) * 17), Vector3(randf_range(1.0, 2.8), 0.16, randf_range(1.0, 2.8)), yolk)
        blob.add_to_group("egg_yolk")
        egg_yolk_meshes.append(blob)
    # Large central drain pipe and animated vine tunnel beyond the pool.
    var pipe_mat := _mat(Color("#221a29"), 0.35)
    _mesh_cylinder(egg_world, "DeepDrainPipe", 3.0, 26, Vector3(0, -12, -4), pipe_mat, 24)
    egg_vine_root = Node3D.new()
    egg_vine_root.name = "RumblingEggVines"
    egg_vine_root.position = Vector3(0, -25, -4)
    egg_world.add_child(egg_vine_root)
    var vine_mat := _mat(Color("#7b2949"), 0.32)
    vine_mat.emission_enabled = true
    vine_mat.emission = Color("#e34a74")
    vine_mat.emission_energy_multiplier = 0.25
    for i in range(22):
        var a := i * TAU / 22.0
        var start := Vector3(cos(a) * 7, -12, sin(a) * 7)
        var finish := Vector3(cos(a + 0.65) * 4.5, -34 - (i % 4) * 2, sin(a + 0.65) * 4.5)
        var vine := MeshInstance3D.new()
        vine.name = "ThickWobblingVine"
        vine.mesh = CylinderMesh.new()
        (vine.mesh as CylinderMesh).top_radius = 0.28
        (vine.mesh as CylinderMesh).bottom_radius = 0.65
        (vine.mesh as CylinderMesh).height = 25
        vine.material_override = vine_mat
        vine.position = (start + finish) * 0.5
        vine.look_at(finish, Vector3.UP)
        egg_vine_root.add_child(vine)
    var light := OmniLight3D.new()
    light.position = Vector3(0, 4, 0)
    light.light_color = Color("#ff526d")
    light.light_energy = 5.0
    light.omni_range = 60
    egg_world.add_child(light)
    egg_world.visible = false

func _start_egg_sequence() -> void:
    if egg_sequence:
        return
    egg_sequence = true
    egg_time = 0.0
    if egg_world == null:
        _build_egg_world()
    for child in get_children():
        if child != egg_world and child != menu_layer and child != xr_origin and child != network_manager and child != anomaly_layer:
            child.visible = false
    egg_world.visible = true
    xr_origin.position = Vector3(0, 3, 26)
    anomaly_layer.visible = true
    anomaly_overlay.visible = true
    anomaly_overlay.color = Color(0.0, 0.0, 0.0, 0.0)
    anomaly_label.text = "BUFFERING EGG_REALITY // PLEASE WAIT"

func _process_egg(delta: float) -> void:
    egg_time += delta
    anomaly_overlay.color = Color(0.08, 0.0, 0.03, 0.14 + 0.10 * sin(egg_time * 3.2))
    if egg_time < 3.0:
        anomaly_label.text = "BUFFERING EGG_REALITY  " + str(int(egg_time * 31.0)) + "%"
        xr_origin.position.y = 3.0 + sin(egg_time * 13.0) * 0.24
        xr_origin.rotation.y += delta * 0.16
    elif egg_time < 7.0:
        anomaly_label.text = "FALLING THROUGH THE EGG"
        xr_origin.position.y = 3.0 - (egg_time - 3.0) * 3.8
        xr_origin.position.z = 26.0 - (egg_time - 3.0) * 1.8
    elif egg_time < 10.0:
        anomaly_label.text = "DRAIN PIPE // TRANSFER"
        xr_origin.position = Vector3(sin(egg_time * 8.0) * 0.35, -14.0 - (egg_time - 7.0) * 3.5, -4.0)
    else:
        anomaly_label.text = "THE VINES ARE MOVING"
        xr_origin.position = Vector3(0, -25 + sin(egg_time * 2.4) * 0.3, -4)
        egg_vine_root.rotation.z = sin(egg_time * 1.7) * 0.12
        egg_vine_root.rotation.x = cos(egg_time * 1.3) * 0.09
    for i in range(egg_yolk_meshes.size()):
        var blob := egg_yolk_meshes[i]
        blob.position.y = -1.1 + sin(egg_time * 1.8 + i * 0.7) * 0.16
        blob.position.x += sin(egg_time * 0.7 + i) * delta * 0.35
        blob.position.z += cos(egg_time * 0.8 + i * 0.4) * delta * 0.35
        blob.scale.x = 1.0 + 0.08 * sin(egg_time * 2.0 + i)
        blob.scale.z = 1.0 + 0.08 * cos(egg_time * 1.8 + i)

# --- Forest corner anomaly / textureless door easter egg ---
var anomaly_door: Node3D
var anomaly_triggered := false
var anomaly_room: Node3D
var anomaly_overlay: ColorRect
var anomaly_layer: CanvasLayer
var anomaly_label: Label
var anomaly_phase := 0.0
var anomaly_active := false
var anomaly_square: Node3D

func _build_anomaly_door() -> void:
    anomaly_door = Node3D.new()
    anomaly_door.name = "TexturelessForestCornerDoor"
    anomaly_door.position = Vector3(168, 0, -188)
    add_child(anomaly_door)
    # Flat untextured black/pink geometry only—no image textures.
    var black := _mat(Color("#050307"), 1.0)
    var dusty_pink := _mat(Color("#9b647f"), 1.0)
    _mesh_box(anomaly_door, "DoorFrameLeft", Vector3(0.35, 4.8, 0.3), Vector3(-1.25, 2.4, 0), dusty_pink)
    _mesh_box(anomaly_door, "DoorFrameRight", Vector3(0.35, 4.8, 0.3), Vector3(1.25, 2.4, 0), dusty_pink)
    _mesh_box(anomaly_door, "DoorFrameTop", Vector3(2.8, 0.35, 0.3), Vector3(0, 4.65, 0), dusty_pink)
    _mesh_box(anomaly_door, "DoorSlabNoTexture", Vector3(2.25, 4.35, 0.18), Vector3(0, 2.35, 0.08), black)
    var glow := OmniLight3D.new()
    glow.position = Vector3(0, 2.2, 1.8)
    glow.light_color = Color("#d78bb8")
    glow.light_energy = 0.45
    glow.omni_range = 7
    anomaly_door.add_child(glow)

func _build_anomaly_overlay() -> void:
    # Keep the anomaly overlay on its own CanvasLayer. The boot menu CanvasLayer
    # is hidden during gameplay, which would otherwise hide the whole scare.
    anomaly_layer = CanvasLayer.new()
    anomaly_layer.name = "AnomalyOverlayLayer"
    anomaly_layer.layer = 30
    add_child(anomaly_layer)
    anomaly_overlay = ColorRect.new()
    anomaly_overlay.name = "SoftGlitchOverlay"
    anomaly_overlay.color = Color(0, 0, 0, 0)
    anomaly_overlay.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
    anomaly_overlay.mouse_filter = Control.MOUSE_FILTER_IGNORE
    anomaly_layer.add_child(anomaly_overlay)
    anomaly_label = Label.new()
    anomaly_label.set_anchors_and_offsets_preset(Control.PRESET_CENTER)
    anomaly_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    anomaly_label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
    anomaly_label.add_theme_font_size_override("font_size", 28)
    anomaly_label.add_theme_color_override("font_color", Color("#f5c5e4"))
    anomaly_overlay.add_child(anomaly_label)

func _spawn_anomaly_room() -> void:
    anomaly_room = Node3D.new()
    anomaly_room.name = "BlenderLikeEmptyAnomalyMap"
    add_child(anomaly_room)
    # Minimal, eerie gray/pink blockout room inspired by a Blender viewport.
    var floor_mat := _mat(Color("#777777"), 1.0)
    var wall_mat := _mat(Color("#6c596d"), 1.0)
    _mesh_box(anomaly_room, "PlainViewportFloor", Vector3(34, 0.25, 34), Vector3(0, -0.2, 0), floor_mat)
    _mesh_box(anomaly_room, "BackWall", Vector3(34, 12, 0.25), Vector3(0, 5.8, -17), wall_mat)
    _mesh_box(anomaly_room, "LeftWall", Vector3(0.25, 12, 34), Vector3(-17, 5.8, 0), wall_mat)
    _mesh_box(anomaly_room, "RightWall", Vector3(0.25, 12, 34), Vector3(17, 5.8, 0), wall_mat)
    var square_mat := StandardMaterial3D.new()
    square_mat.albedo_color = Color("#050505")
    square_mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
    anomaly_square = Node3D.new()
    anomaly_square.name = "TinyBlackSquareWithCartoonTeeth"
    anomaly_square.position = Vector3(0, 1.4, -8)
    anomaly_room.add_child(anomaly_square)
    var cube := MeshInstance3D.new()
    var cube_mesh := BoxMesh.new()
    cube_mesh.size = Vector3(0.72, 0.72, 0.16)
    cube.mesh = cube_mesh
    cube.material_override = square_mat
    anomaly_square.add_child(cube)
    var tooth_mat := _mat(Color("#f4e8e9"), 0.8)
    for i in range(4):
        var tooth := MeshInstance3D.new()
        var tooth_mesh := BoxMesh.new()
        tooth_mesh.size = Vector3(0.11, 0.17, 0.08)
        tooth.mesh = tooth_mesh
        tooth.material_override = tooth_mat
        tooth.position = Vector3(-0.22 + i * 0.14, -0.19, -0.11)
        anomaly_square.add_child(tooth)
    var point_light := OmniLight3D.new()
    point_light.position = Vector3(0, 4, -7)
    point_light.light_color = Color("#d78bb8")
    point_light.light_energy = 2.0
    point_light.omni_range = 14
    anomaly_room.add_child(point_light)

func _start_anomaly_sequence() -> void:
    if anomaly_triggered:
        return
    anomaly_triggered = true
    anomaly_active = true
    anomaly_phase = 0.0
    if anomaly_room == null:
        _spawn_anomaly_room()
    # Teleport player into the odd room and temporarily hide the normal world.
    for child in get_children():
        if child != anomaly_room and child != menu_layer and child != xr_origin and child != network_manager:
            child.visible = false
    anomaly_room.visible = true
    xr_origin.position = Vector3(0, 0.1, 5)
    anomaly_layer.visible = true
    anomaly_overlay.visible = true
    anomaly_label.text = "loading: forest_corner.blend"

func _process_anomaly(delta: float) -> void:
    anomaly_phase += delta
    if anomaly_square:
        anomaly_square.rotation.y += delta * (2.5 + anomaly_phase * 0.45)
        anomaly_square.rotation.z = sin(anomaly_phase * 13.0) * 0.16
        anomaly_square.position.x = sin(anomaly_phase * 9.0) * 0.18
    # A brief stylized glitch flash, not rapid strobing.
    if anomaly_phase > 4.0 and anomaly_phase < 5.2:
        anomaly_overlay.color = Color(0.82, 0.35, 0.68, 0.28 if int(anomaly_phase * 3.0) % 2 == 0 else 0.08)
        anomaly_label.text = "SIGNAL LOST  //  OBJECT SPREAD"
    elif anomaly_phase >= 5.2 and anomaly_phase < 6.8:
        anomaly_overlay.color = Color(0.0, 0.0, 0.0, 0.82)
        anomaly_label.text = " "
    elif anomaly_phase >= 6.8 and anomaly_phase < 8.2:
        anomaly_overlay.color = Color(0.0, 0.0, 0.0, 1.0)
        anomaly_label.text = " "
    elif anomaly_phase >= 8.2:
        anomaly_active = false
        anomaly_overlay.color = Color(0.0, 0.0, 0.0, 1.0)
        anomaly_overlay.visible = true
        anomaly_label.text = " "
        # Close the application after the anomaly sequence.
        # This is a clean app exit (not a deliberate native crash), avoiding
        # corrupting save data or destabilizing the Android/OpenXR runtime.
        get_tree().reload_current_scene()

func _process(delta: float) -> void:
    vfx_time += delta
    if not anomaly_triggered and started and xr_origin and anomaly_door:
        if xr_origin.global_position.distance_to(anomaly_door.global_position) < 3.2:
            _start_anomaly_sequence()
    if anomaly_active:
        _process_anomaly(delta)
    if started and mall_slide and mall_slide.has_method("tick"):
        mall_slide.tick(delta)
    if hall_update and hall_update.has_method("tick"):
        hall_update.tick(delta)
    for n in get_tree().get_nodes_in_group("animated_vfx"):
        if is_instance_valid(n):
            n.position.y += sin(vfx_time * 1.3 + n.position.x * 0.07) * delta * 0.12
            n.position.x += cos(vfx_time * 0.7 + n.position.z * 0.04) * delta * 0.08
    if started and network_manager and xr_origin:
        pose_sync_timer += delta
        if pose_sync_timer >= 0.05:
            pose_sync_timer = 0.0
            network_manager.send_pose(xr_origin.global_position, xr_origin.rotation)

func _build_hall_update() -> void:
    hall_update = Node.new()
    hall_update.name = "HallUpdateSequence"
    hall_update.set_script(load("res://scripts/hall_update.gd"))
    add_child(hall_update)
    hall_update.setup(self, xr_origin)

func _build_mall_slide() -> void:
    mall_slide = Node.new()
    mall_slide.name = "MallSlideSequence"
    mall_slide.set_script(load("res://scripts/mall_slide_sequence.gd"))
    add_child(mall_slide)
    if xr_origin:
        mall_slide.setup(self, xr_origin)

func _build_vfx_layer() -> void:
    # Procedural atmospheric effects: drifting fireflies, low forest mist,
    # magical path crystals, rose-garden sparkles and cinematic accent lights.
    var fx_root := Node3D.new()
    fx_root.name = "AtmosphericVFX"
    add_child(fx_root)

    var mote_mat := StandardMaterial3D.new()
    mote_mat.albedo_color = Color("#d9ffd1")
    mote_mat.emission_enabled = true
    mote_mat.emission = Color("#b9ff9d")
    mote_mat.emission_energy_multiplier = 2.8
    mote_mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED

    var pink_mat := StandardMaterial3D.new()
    pink_mat.albedo_color = Color("#ffc2e0")
    pink_mat.emission_enabled = true
    pink_mat.emission = Color("#ff8acb")
    pink_mat.emission_energy_multiplier = 1.6
    pink_mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED

    var mist_mat := StandardMaterial3D.new()
    mist_mat.albedo_color = Color(0.72, 0.83, 0.88, 0.10)
    mist_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
    mist_mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED

    for i in range(9):
        var mist := MeshInstance3D.new()
        mist.name = "ForestMistRibbon"
        var mesh := PlaneMesh.new()
        mesh.size = Vector2(68 + i * 5, 9 + (i % 3) * 2)
        mist.mesh = mesh
        mist.material_override = mist_mat
        mist.position = Vector3(-80 + i * 20, 0.45 + (i % 2) * 0.35, 55 - i * 13)
        mist.rotation_degrees.x = -90
        fx_root.add_child(mist)

    var rng := RandomNumberGenerator.new()
    rng.randomize()
    for i in range(150):
        var mote := MeshInstance3D.new()
        mote.name = "FireflyMote"
        var sphere := SphereMesh.new()
        sphere.radius = rng.randf_range(0.035, 0.075)
        sphere.height = sphere.radius * 2.0
        sphere.radial_segments = 8
        sphere.rings = 4
        mote.mesh = sphere
        mote.material_override = pink_mat if i % 5 == 0 else mote_mat
        mote.position = Vector3(rng.randf_range(-120, 120), rng.randf_range(0.5, 7.5), rng.randf_range(-125, 125))
        mote.add_to_group("animated_vfx")
        fx_root.add_child(mote)

    var crystal_mat := StandardMaterial3D.new()
    crystal_mat.albedo_color = Color("#91d8ed")
    crystal_mat.emission_enabled = true
    crystal_mat.emission = Color("#59bde0")
    crystal_mat.emission_energy_multiplier = 1.7
    for side in [-1, 1]:
        for i in range(14):
            var crystal := MeshInstance3D.new()
            crystal.name = "BlueForestGlow"
            var cmesh := PrismMesh.new()
            cmesh.size = Vector3(0.28, 0.9, 0.28)
            crystal.mesh = cmesh
            crystal.material_override = crystal_mat
            crystal.position = Vector3(side * (9.5 + i * 1.8), 0.55, 25 + i * 5.0)
            fx_root.add_child(crystal)
            var glow := OmniLight3D.new()
            glow.position = crystal.position + Vector3(0, 0.65, 0)
            glow.light_color = Color("#83d9ff")
            glow.light_energy = 0.5
            glow.omni_range = 5.5
            fx_root.add_child(glow)

    for p in [Vector3(-22, 8, 20), Vector3(22, 8, 20), Vector3(0, 17, -18)]:
        var light := OmniLight3D.new()
        light.name = "CinematicAccentLight"
        light.position = p
        light.light_color = Color("#f5a9dc") if p.x == 0 else Color("#8edaff")
        light.light_energy = 1.15
        light.omni_range = 22
        light.shadow_enabled = false
        fx_root.add_child(light)

    for i in range(36):
        var sparkle := MeshInstance3D.new()
        sparkle.name = "RoseGardenSparkle"
        var sm := SphereMesh.new()
        sm.radius = 0.045
        sm.height = 0.09
        sparkle.mesh = sm
        sparkle.material_override = pink_mat
        sparkle.position = Vector3(rng.randf_range(-50, 50), rng.randf_range(0.3, 2.4), rng.randf_range(48, 90))
        sparkle.add_to_group("animated_vfx")
        fx_root.add_child(sparkle)

func _build_lighting_and_details() -> void:
    var rng := RandomNumberGenerator.new()
    rng.randomize()
    for i in range(34):
        var lamp := OmniLight3D.new()
        lamp.position = Vector3(rng.randf_range(-90, 90), rng.randf_range(2, 7), rng.randf_range(-100, 100))
        lamp.light_color = Color("#e9ffd0")
        lamp.light_energy = 0.45
        lamp.omni_range = 5.5
        add_child(lamp)
    for side in [-1, 1]:
        for i in range(14):
            var lantern := OmniLight3D.new()
            lantern.position = Vector3(side * 9.0, 2.2, 36 + i * 4.0)
            lantern.light_color = Color("#ffe0aa")
            lantern.light_energy = 0.8
            lantern.omni_range = 5.0
            add_child(lantern)

func _build_player() -> void:
    xr_origin = XROrigin3D.new()
    xr_origin.name = "XROrigin3D"
    xr_origin.position = Vector3(0, 0.1, 58)
    xr_origin.set_script(load("res://scripts/gorilla_locomotion.gd"))
    add_child(xr_origin)
    xr_camera = XRCamera3D.new()
    xr_camera.name = "XRCamera3D"
    xr_camera.position.y = 1.65
    xr_origin.add_child(xr_camera)
    left_hand = XRController3D.new()
    left_hand.name = "LeftHand"
    left_hand.tracker = "left_hand"
    xr_origin.add_child(left_hand)
    right_hand = XRController3D.new()
    right_hand.name = "RightHand"
    right_hand.tracker = "right_hand"
    xr_origin.add_child(right_hand)

    local_avatar = CHIMP.instantiate()
    local_avatar.name = "PlayerWearableAvatar"
    local_avatar.scale = Vector3(0.82, 0.82, 0.82)
    local_avatar.position = Vector3(0, -1.48, -0.28)
    xr_origin.add_child(local_avatar)
    _attach_avatar_tracking(local_avatar)

func _attach_avatar_tracking(avatar: Node3D) -> void:
    # The supplied GLB contains a real ChimpArmature skin with head and arm bones.
    # This keeps the character centered on the tracked player rather than floating
    # as a detached preview model.
    var skeleton := _find_skeleton(avatar)
    if skeleton:
        var tracker := Node.new()
        tracker.name = "AvatarPoseDriver"
        tracker.set_script(load("res://scripts/avatar_pose_driver.gd"))
        tracker.set("camera_path", NodePath("../../XRCamera3D"))
        tracker.set("left_controller_path", NodePath("../../LeftHand"))
        tracker.set("right_controller_path", NodePath("../../RightHand"))
        avatar.add_child(tracker)

func _find_skeleton(root: Node) -> Skeleton3D:
    if root is Skeleton3D:
        return root
    for child in root.get_children():
        var found := _find_skeleton(child)
        if found:
            return found
    return null

func _build_network() -> void:
    network_manager = Node.new()
    network_manager.name = "NetworkManager"
    network_manager.set_script(load("res://scripts/network_manager.gd"))
    add_child(network_manager)

func _build_menu() -> void:
    menu_layer = CanvasLayer.new()
    menu_layer.layer = 20
    add_child(menu_layer)
    var panel := PanelContainer.new()
    panel.name = "BootMenu"
    panel.set_anchors_preset(Control.PRESET_CENTER)
    panel.position = Vector2(-310, -255)
    panel.size = Vector2(620, 510)
    var style := StyleBoxFlat.new()
    style.bg_color = Color("#101a25")
    style.border_color = Color("#ffb6d4")
    style.set_border_width_all(2)
    style.set_corner_radius_all(30)
    style.content_margin_left = 30
    style.content_margin_right = 30
    style.content_margin_top = 24
    style.content_margin_bottom = 24
    panel.add_theme_stylebox_override("panel", style)
    menu_layer.add_child(panel)
    var column := VBoxContainer.new()
    column.add_theme_constant_override("separation", 12)
    panel.add_child(column)
    var title := Label.new()
    title.text = "KAWAII MANOR\nGRAND ESTATE"
    title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    title.add_theme_font_size_override("font_size", 38)
    title.add_theme_color_override("font_color", Color("#ffe5ee"))
    column.add_child(title)
    var subtitle := Label.new()
    subtitle.text = "A MYSTERIOUS WORLD • EXPLORE TOGETHER"
    subtitle.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    subtitle.add_theme_font_size_override("font_size", 13)
    subtitle.add_theme_color_override("font_color", Color("#b9d8c0"))
    column.add_child(subtitle)
    _add_menu_button(column, "PLAY • ENTER THE MANOR", _start_game)
    _add_menu_button(column, "MULTIPLAYER • HOST ROOM", _host_game)
    _add_menu_button(column, "MULTIPLAYER • JOIN ROOM", _join_game)
    _add_menu_button(column, "QUIT", _quit_game)
    status_label = Label.new()
    status_label.text = "Single player + LAN multiplayer prototype\nOpenXR headset support • Desktop preview"
    status_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    status_label.add_theme_color_override("font_color", Color("#d3e7d2"))
    status_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    column.add_child(status_label)

func _add_menu_button(parent: VBoxContainer, caption: String, action: Callable) -> void:
    var button := Button.new()
    button.text = caption
    button.custom_minimum_size = Vector2(0, 48)
    button.add_theme_font_size_override("font_size", 17)
    button.add_theme_color_override("font_color", Color("#293b32"))
    var normal := StyleBoxFlat.new()
    normal.bg_color = Color("#eacbd6")
    normal.set_corner_radius_all(12)
    normal.content_margin_top = 8
    normal.content_margin_bottom = 8
    button.add_theme_stylebox_override("normal", normal)
    var hover := normal.duplicate()
    hover.bg_color = Color("#fff0d8")
    button.add_theme_stylebox_override("hover", hover)
    button.pressed.connect(action)
    parent.add_child(button)

func _set_game_visible(value: bool) -> void:
    started = value
    if menu_layer:
        menu_layer.visible = not value

func _start_game() -> void:
    _set_game_visible(true)
    if status_label:
        status_label.text = "Exploring the manor"

func _host_game() -> void:
    var ok: bool = network_manager.host_game()
    status_label.text = "Room hosted on LAN port 2456\nOpen the Python lobby at http://<your-ip>:8765" if ok else "Could not host. Check network permissions."

func _join_game() -> void:
    # Default to localhost for quick testing. Change JOIN_ADDRESS or set via the web lobby IP.
    const JOIN_ADDRESS := "127.0.0.1"
    var ok: bool = network_manager.join_game(JOIN_ADDRESS)
    status_label.text = ("Connecting to %s:2456...\n(Use the web lobby to see the host LAN IP)" % JOIN_ADDRESS) if ok else "Could not connect. Edit JOIN_ADDRESS in world_builder.gd or use the lobby."

func _quit_game() -> void:
    get_tree().quit()
