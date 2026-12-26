extends Area3D
class_name MirrorRoomIllusion

## Local-view illusion:
## The local player sees the real room while inside. Everyone else sees the mirror.
## Attach to an Area3D doorway trigger with a CollisionShape3D.
@export var actual_room_path: NodePath
@export var mirror_surface_path: NodePath
@export var require_multiplayer_authority: bool = true

var _inside_local_player := false

func _ready() -> void:
    body_entered.connect(_on_body_entered)
    body_exited.connect(_on_body_exited)
    _apply_view()

func _is_local_player(body: Node) -> bool:
    if not body is CharacterBody3D:
        return false
    if require_multiplayer_authority and not body.is_multiplayer_authority():
        return false
    return true

func _on_body_entered(body: Node3D) -> void:
    if not _is_local_player(body):
        return
    _inside_local_player = true
    _apply_view()

func _on_body_exited(body: Node3D) -> void:
    if not _is_local_player(body):
        return
    _inside_local_player = false
    _apply_view()

func _apply_view() -> void:
    var room := get_node_or_null(actual_room_path) as Node3D
    var mirror := get_node_or_null(mirror_surface_path) as Node3D
    if room:
        room.visible = _inside_local_player
    if mirror:
        mirror.visible = not _inside_local_player
