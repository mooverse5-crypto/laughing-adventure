#!/usr/bin/env python3
"""
Kawaii Manor – Local host + web lobby server

Run:
    python3 server.py
    # or with a custom port:
    python3 server.py 8080

Then open http://localhost:8765 in a browser.
Players can create / join rooms. The page shows the host LAN IP
so Quest / other devices on the same network can join the Godot
ENet game on port 2456.

This is a lightweight lobby + status page. The actual game traffic
still uses the Godot ENet multiplayer on port 2456.
"""

from __future__ import annotations

import json
import os
import socket
import threading
import time
import uuid
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

HOST = "0.0.0.0"
PORT = 8765
GAME_PORT = 2456
STATIC_DIR = Path(__file__).parent / "static"
ROOMS: dict[str, dict] = {}
LOCK = threading.Lock()


def get_lan_ip() -> str:
    """Best-effort LAN IP for other devices on the network."""
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.settimeout(0.3)
        s.connect(("8.8.8.8", 80))
        ip = s.getsockname()[0]
        s.close()
        return ip
    except Exception:
        return "127.0.0.1"


def cleanup_stale(max_age: float = 3600.0) -> None:
    now = time.time()
    with LOCK:
        dead = [rid for rid, r in ROOMS.items() if now - r.get("updated", 0) > max_age]
        for rid in dead:
            del ROOMS[rid]


class Handler(BaseHTTPRequestHandler):
    def log_message(self, fmt: str, *args) -> None:
        print(f"[{self.log_date_time_string()}] {fmt % args}")

    def _send(self, code: int, body: bytes, content_type: str = "text/html; charset=utf-8") -> None:
        self.send_response(code)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def _json(self, code: int, data: dict) -> None:
        self._send(code, json.dumps(data).encode("utf-8"), "application/json")

    def do_OPTIONS(self) -> None:
        self.send_response(204)
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")
        self.end_headers()

    def do_GET(self) -> None:
        cleanup_stale()
        path = urlparse(self.path).path

        if path in ("/", "/index.html"):
            html = (STATIC_DIR / "index.html").read_bytes()
            self._send(200, html)
            return

        if path.startswith("/static/"):
            rel = path[len("/static/") :]
            fp = (STATIC_DIR / rel).resolve()
            if not str(fp).startswith(str(STATIC_DIR.resolve())) or not fp.is_file():
                self._send(404, b"Not found")
                return
            ctype = "text/css" if fp.suffix == ".css" else "application/javascript" if fp.suffix == ".js" else "application/octet-stream"
            self._send(200, fp.read_bytes(), ctype)
            return

        if path == "/api/status":
            lan = get_lan_ip()
            with LOCK:
                rooms = [
                    {
                        "id": rid,
                        "name": r["name"],
                        "host": r["host"],
                        "players": r["players"],
                        "max": r["max"],
                        "game_port": GAME_PORT,
                        "created": r["created"],
                    }
                    for rid, r in ROOMS.items()
                ]
            self._json(200, {
                "ok": True,
                "lan_ip": lan,
                "game_port": GAME_PORT,
                "web_port": PORT,
                "rooms": rooms,
            })
            return

        if path == "/api/rooms":
            with LOCK:
                rooms = list(ROOMS.values())
            self._json(200, {"rooms": rooms})
            return

        self._send(404, b"Not found")

    def do_POST(self) -> None:
        cleanup_stale()
        path = urlparse(self.path).path
        length = int(self.headers.get("Content-Length", 0))
        raw = self.rfile.read(length) if length else b"{}"
        try:
            data = json.loads(raw.decode("utf-8") or "{}")
        except json.JSONDecodeError:
            self._json(400, {"ok": False, "error": "invalid json"})
            return

        if path == "/api/create":
            name = (data.get("name") or "Kawaii Room").strip()[:40] or "Kawaii Room"
            host = (data.get("host") or get_lan_ip()).strip()
            rid = uuid.uuid4().hex[:8]
            room = {
                "id": rid,
                "name": name,
                "host": host,
                "players": 1,
                "max": 5,
                "created": time.time(),
                "updated": time.time(),
            }
            with LOCK:
                ROOMS[rid] = room
            self._json(200, {"ok": True, "room": room, "join_address": f"{host}:{GAME_PORT}"})
            return

        if path == "/api/join":
            rid = data.get("id") or data.get("room_id")
            with LOCK:
                room = ROOMS.get(rid)
                if not room:
                    self._json(404, {"ok": False, "error": "room not found"})
                    return
                if room["players"] >= room["max"]:
                    self._json(400, {"ok": False, "error": "room full"})
                    return
                room["players"] += 1
                room["updated"] = time.time()
            self._json(200, {
                "ok": True,
                "room": room,
                "join_address": f"{room['host']}:{GAME_PORT}",
            })
            return

        if path == "/api/leave":
            rid = data.get("id") or data.get("room_id")
            with LOCK:
                room = ROOMS.get(rid)
                if room:
                    room["players"] = max(0, room["players"] - 1)
                    room["updated"] = time.time()
                    if room["players"] <= 0:
                        del ROOMS[rid]
            self._json(200, {"ok": True})
            return

        if path == "/api/heartbeat":
            rid = data.get("id") or data.get("room_id")
            with LOCK:
                if rid in ROOMS:
                    ROOMS[rid]["updated"] = time.time()
            self._json(200, {"ok": True})
            return

        self._json(404, {"ok": False, "error": "unknown endpoint"})


def main() -> None:
    global PORT
    import sys
    if len(sys.argv) > 1:
        PORT = int(sys.argv[1])

    STATIC_DIR.mkdir(parents=True, exist_ok=True)
    lan = get_lan_ip()
    server = ThreadingHTTPServer((HOST, PORT), Handler)
    print("=" * 56)
    print("  Kawaii Manor – Local Host + Web Lobby")
    print("=" * 56)
    print(f"  Web lobby : http://localhost:{PORT}")
    print(f"  On LAN    : http://{lan}:{PORT}")
    print(f"  Game port : {GAME_PORT}  (Godot ENet)")
    print()
    print("  1. Open the web page above on any device.")
    print("  2. Create a room (host) or join an existing one.")
    print("  3. In Godot / the APK, host or join using the")
    print(f"     shown IP on port {GAME_PORT}.")
    print("=" * 56)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nShutting down.")
        server.shutdown()


if __name__ == "__main__":
    main()
