# Kawaii Manor – Local Host + Web Lobby

Simple pure-Python HTTP server that hosts a pink web lobby so you can:

1. Create / list multiplayer rooms
2. See your LAN IP and the Godot ENet game port (2456)
3. Share the join address with other players on the same network

## Run

```bash
cd server
python3 server.py
# optional custom port:
python3 server.py 9000
```

Open in a browser:

- On this machine: http://localhost:8765  
- On phone / other PC / Quest browser: http://\<your-LAN-IP\>:8765

## How it fits with the game

| Piece | Port | Role |
|-------|------|------|
| Python web lobby | **8765** | Create / join room list, show LAN IP |
| Godot ENet multiplayer | **2456** | Actual game traffic (positions, avatars) |

### Host flow
1. Start `python3 server.py`
2. Open the web page → **Create / Host Room**
3. In Godot (or the APK when multiplayer is wired) press **MULTIPLAYER • HOST ROOM**
4. Other players open the same web page, click **Join**, and note the IP:port
5. They enter that IP in the Godot join field (edit `JOIN_ADDRESS` in `world_builder.gd` or use a future input field)

## Gorilla Tag style locomotion

The Godot prototype now uses an improved `gorilla_locomotion.gd`:

- **Arm swing** – move hands while gripping (or free-swing more weakly) to push yourself
- **Climb** – grip while hands are raised / extended; body is pulled toward the hand
- **Jump** – quick upward arm motion adds a hop
- Gravity + ground snap + horizontal speed cap

Tune `@export` values on the XROrigin3D node (swing_strength, climb_strength, etc.) in the editor.

## Notes

- This lobby is **LAN only**. For internet play you still need a relay / dedicated server.
- The official Quest APK (`ready_to_install/KawaiiManor.apk`) uses the native C++ OpenXR path and already has grip-pull arm locomotion; the Godot scripts are the prototype / upgrade source.
- Firewall: allow inbound TCP 8765 (web) and UDP 2456 (ENet).
