# Pink Manor illusion setup (Godot 4.x)

## The intended illusion

- A player walking into a selected doorway sees the room's real interior.
- Other clients who are not inside that doorway continue to see the mirror facade.
- Entering the mansion's marked hallway teleports only the local-authority player to a corridor far below the mansion.
- The corridor repeats the same portrait textures and quietly wraps the player back to its beginning.

## Scene setup

```text
Mansion (Node3D)
├── MansionModel (pink-manor-redesigned.glb)
├── MirrorRooms
│   ├── BedroomTrigger (Area3D) [mirror_room_illusion.gd]
│   │   └── CollisionShape3D
│   ├── BedroomActual (Node3D)   # real room interior, initially hidden
│   └── BedroomMirror (Node3D)   # mirror facade, initially visible
├── HallwayTrap (Area3D) [mansion_hallway_trap.gd]
│   └── CollisionShape3D
├── UndergroundLoop (Node3D) [endless_under_mansion_hallway.gd]
│   └── UndergroundSpawn (Marker3D)
└── Player (CharacterBody3D)
```

### Mirror room

1. Put the detailed room interior under `BedroomActual`.
2. Put a reflective-looking panel or mirror mesh under `BedroomMirror`.
3. Set `BedroomActual.visible = false` and `BedroomMirror.visible = true` in the editor.
4. Attach `mirror_room_illusion.gd` to `BedroomTrigger`.
5. Set `actual_room_path` to `../BedroomActual`; set `mirror_surface_path` to `../BedroomMirror`.
6. Give the trigger a collision shape that covers the doorway, not the entire room.

This is a **per-client visual illusion**: each client changes its own local scene visibility based on its own locally-authoritative player. Do not send these visibility changes as global RPCs. If your game uses server-authoritative player movement, validate the hallway teleport on the server and replicate the resulting player transform through your existing movement system.

### Endless hallway

1. Put `UndergroundLoop` far below the mansion, e.g. world Y = -45.
2. Add a `Marker3D` child called `UndergroundSpawn`, positioned at `(0, 0, 42)`, facing down -Z.
3. Attach `endless_under_mansion_hallway.gd` to `UndergroundLoop`.
4. Assign `player_path` to the local player's `CharacterBody3D`.
5. Assign the same portrait textures repeatedly in `picture_textures`.
6. Attach `mansion_hallway_trap.gd` to the mansion hallway `Area3D`; set `destination_path` to the spawn marker.

The player controller must move toward negative Z while in this corridor. The hallway builder adds basic floor and wall collision. Test collision dimensions against your character capsule.

## Multiplayer notes

This kit implements client-local visual state and local-authority checks. It is a gameplay prototype, not a complete network stack. For a competitive or server-authoritative game, the server should validate the teleport request, update the authoritative transform, and replicate it. Never rely on client-only teleports as anti-cheat or authoritative game state.

## C++ extension

The `cpp/` directory contains an optional Godot 4 GDExtension source project. It provides a native loop controller with the same local-authority rule. It is source code only; compile it against a matching `godot-cpp` checkout and your target platform's toolchain. The GDScript hallway remains usable without compiling the extension.
