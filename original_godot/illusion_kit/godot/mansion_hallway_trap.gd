extends Area3D
class_name MansionHallwayTrap

## Attach to the ordinary mansion hallway entrance Area3D.
## Destination should be a Marker3D at the underground corridor entrance.
@export var destination_path: NodePath
@export var require_multiplayer_authority: bool = true
@export var one_way_per_player: bool = true
@export var fade_time: float = 0.35

var _trapped_players: Dictionary = {}

func _ready() -> void:
    body_entered.connect(_on_body_entered)

func _on_body_entered(body: Node3D) -> void:
    if not body is CharacterBody3D:
        return
    if require_multiplayer_authority and not body.is_multiplayer_authority():
        return
    var key := str(body.get_multiplayer_authority())
    if one_way_per_player and _trapped_players.has(key):
        return

    var destination := get_node_or_null(destination_path) as Node3D
    if destination == null:
        push_warning("Hallway trap: assign destination_path to the underground spawn Marker3D.")
        return

    _trapped_players[key] = true
    _teleport_local_player(body, destination)

func _teleport_local_player(player: CharacterBody3D, destination: Node3D) -> void:
    # This is intentionally client-local. For authoritative multiplayer,
    # replace this transform assignment with your game's validated server RPC.
    player.global_transform = destination.global_transform
    player.velocity = Vector3.ZERO
