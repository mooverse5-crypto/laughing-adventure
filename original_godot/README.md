# Kawaii Manor — Ultimate Upgrade Source

Open `original_godot/project.godot` in **Godot 4.3 or newer**.

## Upgrade pass
- Estate-scale manor with broad gallery wings, grand ballroom, connecting arcades, towers and courtyard.
- Expanded forest map with green ground, more trees, subtle grass blades and flowers (no fluffy green blob ground).
- Redesigned boot/menu UI, title branding, larger panel and clearer play / multiplayer options.
- Player avatar uses the supplied `pink_baby_chimp.glb` as a wearable VR avatar under the XR origin, with head/hand pose driver.
- LAN multiplayer prototype now instantiates the supplied skinned avatar for remote players instead of a generic capsule.
- New SVG project icon at `assets/manor_boot_icon.svg`.

## Visual effects pass
- Low forest mist ribbons for atmosphere.
- 150 gently drifting emissive firefly motes, including occasional pink particles.
- Blue glowing crystal markers and small path lights.
- Cinematic pink/blue accent lights around manor entrances.
- Rose-garden sparkles, stronger glow and volumetric fog.
- Procedural animated particles, no external VFX textures needed.

## Run
1. Install Godot 4.3+.
2. Open `original_godot/project.godot`.
3. Let Godot import the GLB and SVG assets.
4. Run in desktop mode for a preview, or configure OpenXR and matching export templates for headset play.
5. Multiplayer uses LAN ENet on port `2456`. Host a room, then join using the host's LAN IP. The menu's join action currently uses localhost for a quick local test; change the address in `scripts/world_builder.gd` for another machine.

## Important
This is an upgraded **source project**, not a tested APK. Godot's editor/export pipeline was not run here, so the scene and scripts still need a Godot import and runtime test. Multiplayer is a basic LAN prototype, not public matchmaking / internet relay. Avatar bone names and scale depend on the imported GLB skeleton; adjust `avatar_pose_driver.gd` if the rig uses different names.
