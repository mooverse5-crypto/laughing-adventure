# Kawaii Manor 2.0

**Casual mode:** explore the manor without the monster or its horror effects. Press **A** or **X** at the title to switch to Story mode; press a trigger to start. The optional slide leads to a separate horror sequence with jumpscares.

**Story mode:** take her 5 red bows and reach the door. She moves when you look away. Stare 3 seconds and she charges.

Build: push to GitHub (Actions > Build APK), or `gradle assembleDebug`.
The APK is built from `app/`. `original_godot/` is the separate Godot prototype.

- **Mirror** (left of the start): in Casual mode, look into it to see your reflected avatar and tracked arms. In Story mode it can crack, shatter, and pull you into the void.
- **Pink camera:** press A or X to place or remove it; its screen films you.
- **Neon slide** (map corner): ride the black-and-pink slide through a zoom-and-spin transition into a dark abandoned mall. Flickering Christmas lights, the supplied echoing music track, dirt, and jumpscares intensify as you explore. Pass through the glowing white wall to escape back to the manor.

## Controls (Gorilla Tag style)
- **Arm swing** – swing your arms to walk / run (stronger while gripping). Free-swing still works at lower strength.
- **Climb** – grip with a raised or extended hand; your body is pulled toward the hand.
- Left stick: walk (backup). Hold left trigger: sprint.
- Right stick: 45° turn.
- Hold grip and pull (or reach low): classic arm-pull also still active.

The native Android APK is a local single-player build. The separate Godot prototype contains the LAN ENet multiplayer code; it is not wired into the native APK or an internet matchmaking service.

## Local host + website lobby
```bash
cd server
python3 server.py          # opens http://localhost:8765
```
- Create / join rooms from any browser on the LAN.
- Shows your machine’s LAN IP so Quest / other PCs can join the Godot ENet game on port **2456**.
- See `server/README.md` for full instructions.

## Secrets
- The door by the start takes you near the hidden tree (it no longer closes the game).
- Hidden tree: behind and left of the manor. Follow the clicking.
- Far: clicks and faint screams. Closer: 5D warp. Closer still: bubbling glitch.
  Right up to it: the glitch stops and the trees become the photo.
- Walk 30 m away to reset.
- **Black + neon-pink slide** (far corner ≈ -210, -220): ride it → zoom/spin out →
  pitch-black abandoned mall with flaring Christmas lights and echoing
  *Monster Sanctuary* music. Dirt and jumpscares escalate as you go deeper.
  Pass through the **white glowing wall** at the far end to escape back to the manor.

`tools/bake.py` rebuilt `scene.z` from the old one; only needed again if you change the photo (run it on the OLD scene.z).
