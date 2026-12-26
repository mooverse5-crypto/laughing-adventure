extends Node
## Small ENet room layer for LAN testing. A public multiplayer service still needs
## a hosted relay/dedicated server and deployment configuration.
const AVATAR_SCENE = preload("res://assets/pink_baby_chimp.glb")
const PORT := 2456
const MAX_PLAYERS := 4 # Remote clients; including the host, room capacity is five.
var peer: ENetMultiplayerPeer
var remote_players: Dictionary = {}

func _ready() -> void:
    multiplayer.peer_connected.connect(_on_peer_connected)
    multiplayer.peer_disconnected.connect(_on_peer_disconnected)
    multiplayer.connected_to_server.connect(_on_connected)
    multiplayer.connection_failed.connect(_on_connection_failed)
    multiplayer.server_disconnected.connect(_on_server_disconnected)

func host_game() -> bool:
    peer = ENetMultiplayerPeer.new()
    var err := peer.create_server(PORT, MAX_PLAYERS)
    if err != OK:
        return false
    multiplayer.multiplayer_peer = peer
    _spawn_remote(multiplayer.get_unique_id())
    return true

func join_game(address: String) -> bool:
    peer = ENetMultiplayerPeer.new()
    var err := peer.create_client(address, PORT)
    if err != OK:
        return false
    multiplayer.multiplayer_peer = peer
    return true

func leave_game() -> void:
    multiplayer.multiplayer_peer = null
    for id in remote_players.keys():
        remote_players[id].queue_free()
    remote_players.clear()

func _on_peer_connected(id: int) -> void:
    if multiplayer.is_server():
        _spawn_remote(id)
        rpc("request_spawn", id)

@rpc("any_peer", "call_local", "reliable")
func request_spawn(id: int) -> void:
    _spawn_remote(id)

func _spawn_remote(id: int) -> void:
    if remote_players.has(id):
        return
    # Use the supplied skinned character for remote players instead of a capsule.
    var avatar: Node3D = AVATAR_SCENE.instantiate()
    avatar.name = "RemotePlayer_%d" % id
    avatar.scale = Vector3(0.82, 0.82, 0.82)
    avatar.position.y = -1.35
    get_tree().current_scene.add_child(avatar)
    avatar.set_multiplayer_authority(id)
    remote_players[id] = avatar

func _on_peer_disconnected(id: int) -> void:
    if remote_players.has(id):
        remote_players[id].queue_free()
        remote_players.erase(id)

func _on_connected() -> void:
    var my_id := multiplayer.get_unique_id()
    _spawn_remote(my_id)
    rpc_id(1, "request_spawn", my_id)

func _on_connection_failed() -> void:
    leave_game()

func _on_server_disconnected() -> void:
    leave_game()

@rpc("any_peer", "call_local", "unreliable")
func update_remote_pose(id: int, pos: Vector3, rot: Vector3) -> void:
    if not remote_players.has(id):
        _spawn_remote(id)
    var avatar: Node3D = remote_players[id]
    if id != multiplayer.get_unique_id():
        avatar.global_position = pos
        avatar.rotation = rot

func send_pose(pos: Vector3, rot: Vector3) -> void:
    if multiplayer.multiplayer_peer == null:
        return
    rpc("update_remote_pose", multiplayer.get_unique_id(), pos, rot)
