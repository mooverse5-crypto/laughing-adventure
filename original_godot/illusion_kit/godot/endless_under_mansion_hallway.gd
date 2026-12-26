extends Node3D
class_name EndlessUnderMansionHallway

## Builds a long corridor with repeating picture frames and quietly wraps the
## local player's position. Player must travel toward negative Z.
@export var player_path: NodePath
@export var picture_textures: Array[Texture2D] = []
@export var corridor_width := 8.0
@export var corridor_height := 4.5
@export var corridor_length := 120.0
@export var picture_spacing := 6.0
@export var loop_start_z := 48.0
@export var loop_end_z := -48.0
@export var build_on_ready := true
@export var add_static_collision := true
@export var require_multiplayer_authority := true

var _player: CharacterBody3D
var _built := false
var loop_count := 0

func _ready() -> void:
    _player = get_node_or_null(player_path) as CharacterBody3D
    if build_on_ready:
        build_corridor()

func _physics_process(_delta: float) -> void:
    if not is_instance_valid(_player):
        _player = get_node_or_null(player_path) as CharacterBody3D
    if not is_instance_valid(_player):
        return
    if require_multiplayer_authority and not _player.is_multiplayer_authority():
        return

    if _player.global_position.z <= loop_end_z:
        var p := _player.global_position
        p.z = loop_start_z
        _player.global_position = p
        _player.velocity = Vector3.ZERO
        loop_count += 1

func build_corridor() -> void:
    if _built:
        return
    _built = true
    var half_w := corridor_width * 0.5
    var half_l := corridor_length * 0.5
    _add_box("LoopFloor", Vector3(corridor_width, 0.3, corridor_length), Vector3(0, -0.2, 0), Color("#34252f"))
    _add_box("LoopCeiling", Vector3(corridor_width, 0.3, corridor_length), Vector3(0, corridor_height, 0), Color("#392c36"))
    _add_box("LoopLeftWall", Vector3(0.25, corridor_height, corridor_length), Vector3(-half_w, corridor_height * 0.5, 0), Color("#755565"))
    _add_box("LoopRightWall", Vector3(0.25, corridor_height, corridor_length), Vector3(half_w, corridor_height * 0.5, 0), Color("#755565"))

    var count := int(corridor_length / picture_spacing) + 1
    for i in range(count):
        var z := -half_l + float(i) * picture_spacing
        _add_picture("Portrait_L_%03d" % i, Vector3(-half_w + 0.18, 2.2, z), PI * 0.5, i)
        _add_picture("Portrait_R_%03d" % i, Vector3(half_w - 0.18, 2.2, z), -PI * 0.5, i)

    _add_box("FarShadowEnd", Vector3(corridor_width - 0.4, corridor_height, 0.2), Vector3(0, corridor_height * 0.5, -half_l), Color("#171118"))
    _add_box("NearShadowEnd", Vector3(corridor_width - 0.4, corridor_height, 0.2), Vector3(0, corridor_height * 0.5, half_l), Color("#171118"))

func _add_picture(node_name: String, pos: Vector3, rot_y: float, index: int) -> void:
    var frame := MeshInstance3D.new()
    frame.name = node_name + "_Frame"
    var frame_mesh := BoxMesh.new()
    frame_mesh.size = Vector3(0.14, 1.5, 1.95)
    frame.mesh = frame_mesh
    frame.position = pos
    frame.rotation.y = rot_y
    var frame_mat := StandardMaterial3D.new()
    frame_mat.albedo_color = Color("#21151e")
    frame_mat.metallic = 0.45
    frame_mat.roughness = 0.35
    frame.material_override = frame_mat
    add_child(frame)

    var picture := MeshInstance3D.new()
    picture.name = node_name
    var quad := QuadMesh.new()
    quad.size = Vector2(1.55, 1.12)
    picture.mesh = quad
    picture.position = pos + Vector3(0, 0, 0)
    picture.rotation.y = rot_y
    var mat := StandardMaterial3D.new()
    mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
    mat.cull_mode = BaseMaterial3D.CULL_DISABLED
    if picture_textures.size() > 0:
        mat.albedo_texture = picture_textures[index % picture_textures.size()]
    else:
        mat.albedo_color = Color("#d6a9c1") if index % 2 == 0 else Color("#8e6a82")
    picture.material_override = mat
    add_child(picture)

func _add_box(node_name: String, box_size: Vector3, pos: Vector3, color: Color) -> void:
    var mesh_instance := MeshInstance3D.new()
    mesh_instance.name = node_name
    var box := BoxMesh.new()
    box.size = box_size
    mesh_instance.mesh = box
    mesh_instance.position = pos
    var mat := StandardMaterial3D.new()
    mat.albedo_color = color
    mat.roughness = 0.9
    mesh_instance.material_override = mat
    add_child(mesh_instance)

    if add_static_collision and node_name != "LoopCeiling":
        var body := StaticBody3D.new()
        body.name = node_name + "_Collision"
        var shape_node := CollisionShape3D.new()
        var shape := BoxShape3D.new()
        shape.size = box_size
        shape_node.shape = shape
        body.position = pos
        body.add_child(shape_node)
        add_child(body)
