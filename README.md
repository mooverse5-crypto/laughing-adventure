# Kawaii Manor 2.0

**The hunt:** pull a trigger, take her 5 red bows, reach the door. She moves when you look away. Stare 3 seconds and she charges.

Press **B** on the right controller or **Y** on the left to open Settings. Use the left stick to select Casual Mode or Piano Music, and squeeze either trigger to toggle. Casual Mode keeps the manor, bows, shop, and cute-gore details but stops the hunter from chasing or catching you. Settings are saved on the headset.
Regenerate the bundled menu panels with `python3 tools/make_settings.py`.
The loading screen assembles a 79-by-79 pixel-art manor preview in 79 animated tiles; regenerate it with `python3 tools/make_loading.py`.

Build: push to GitHub (Actions > Build APK), or `gradle assembleDebug`.
The APK is built from `app/`. `original_godot/` is the separate Godot prototype.

- **Mirror** (left of the start): walk up to it. It cracks, shatters and pulls you into the void; walk into the light to leave.
- **Pink camera:** press A or X to place or remove it; its screen films you.

## Egg Anomaly
Green door to the right of the start.
- Moving (walking or waving your hands) tightens the egg vines.
- Walk, then stop: a paper-thin spike flies at you and the screaming starts.
- Turn around and walk or run: calm, and the MISSING poster appears until you turn or stop.
- Leave: hold both grips and both triggers for 2 seconds.

## BONNIE blue IKEA
Blue stall left of the start. Touch an item and grip to buy, wear or take off (green bar = wearing).
Grip SOS to squeeze him; walk into him to jump on him.
Tokens: 30 to start, bow +10, escape +100, every 30s of the hunt +5, each new map +50 (egg, mirror void, hidden tree). Progress is saved.
Head bows show in the mirror and pink camera.

## Controls (Gorilla Tag style)
- **Arm swing** – swing your arms to walk / run (stronger while gripping). Free-swing still works at lower strength.
- **Climb** – grip with a raised or extended hand; your body is pulled toward the hand.
- Arm swing and climbing adapt to your tracked head height.
- Left stick: walk (backup). Hold left trigger: sprint.
- Right stick: 45° turn.
- Hold grip and pull (or reach low): classic arm-pull also still active.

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
