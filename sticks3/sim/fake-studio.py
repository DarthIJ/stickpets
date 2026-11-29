#!/usr/bin/env python3
"""A stand-in Studio for sim/link-check: the stick's door as ../studio/STICK-LINK.md has it, offering one image.

    sim/fake-studio.py PORT TOKEN IMAGE COMMIT [wrong-sha | drop | stall-hello]

It offers IMAGE as COMMIT to a trusted stick that runs something else and hasn't turned it down, until the stick says
it got it. Something going wrong, on purpose:
  wrong-sha     the offer names a SHA-256 that isn't the image's, and the image is served under it anyway
  drop          the download's headers come, then the connection closes before its first byte
  stall-hello   the first hello's answer stops halfway and never ends
Each request is a line on stdout, after "listening": "hello <the state's last line> -> <answer>", "screen <bytes>",
"firmware sent <bytes>", "firmware dropped", "got <sha256>", or "<code> <path>" for one it turned away (a wrong token,
a body the contract doesn't allow, an offer that isn't on).
"""
import hashlib
import re
import socket
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

port, token, path, commit = sys.argv[1:5]
mode = sys.argv[5] if len(sys.argv) > 5 else ""
image = open(path, "rb").read()
digest = image[-32:-24].hex()  # how /state names an image: the start of the SHA-256 ESP-IDF appends
sha = hashlib.sha256(image + b"wrong" if mode == "wrong-sha" else image).hexdigest()
STATE_LINE = re.compile(r"firmware \S+ trusted ([01]) wifi (saved|none) image (\S+) rejected (\S+)(?: (?:gave-up|aborted) \S+)?")
last_screen = None
got = False  # the offer ends once the stick has it
hellos = 0


class Door(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def say(self, line):
        print(line, flush=True)

    def answer(self, code, body=b"", kind="text/plain"):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def refuse(self, code):
        self.say(f"{code} {self.path}")
        self.answer(code)

    def body(self):
        return self.rfile.read(int(self.headers.get("Content-Length", 0)))

    def authorized(self):
        if self.headers.get("Authorization") == f"Bearer {token}":
            return True
        self.refuse(401)
        return False

    def do_POST(self):
        global got, hellos
        if not self.authorized():
            return
        text = self.body().decode()
        if self.path.startswith("/got/"):
            if self.path != f"/got/{sha}" or got:
                return self.refuse(404)
            got = True
            self.say(f"got {sha}")
            return self.answer(204)
        last = text.rstrip("\n").split("\n")[-1]
        state = STATE_LINE.fullmatch(last)
        if self.path != "/hello" or not text.startswith("scene ") or not text.endswith("\n") or not state:
            return self.refuse(400)
        trusted, _, running, rejected = state.groups()
        offer = trusted == "1" and digest not in (running, rejected) and not got
        reply = f"update {sha} {len(image)} {commit}\n" if offer else "ok\n"
        hellos += 1
        if mode == "stall-hello" and hellos == 1:
            self.say(f"hello {last} -> stalled")
            self.send_response(200)
            self.send_header("Content-Length", str(len(reply) + 20))
            self.end_headers()
            self.wfile.write(reply[:2].encode())
            self.wfile.flush()
            time.sleep(60)
            return
        self.say(f"hello {last} -> {reply.strip()}")
        self.answer(200, reply.encode())

    def do_PUT(self):
        global last_screen
        if not self.authorized():
            return
        picture = self.body()
        if self.path != "/screen" or self.headers.get("Content-Type") != "image/bmp" or picture[:2] != b"BM" \
                or len(picture) > 256 * 1024:
            return self.refuse(400)
        last_screen = picture
        self.say(f"screen {len(picture)}")
        self.answer(204)

    def do_GET(self):
        if self.path == "/screen.bmp":
            return self.answer(200, last_screen, "image/bmp") if last_screen else self.refuse(404)
        if not self.authorized():
            return
        if self.path != f"/firmware/{sha}" or got:
            return self.refuse(404)
        if mode == "drop":
            self.send_response(200)
            self.send_header("Content-Length", str(len(image)))
            self.end_headers()
            self.wfile.flush()
            self.connection.shutdown(socket.SHUT_RDWR)
            self.close_connection = True
            return self.say("firmware dropped")
        self.answer(200, image, "application/octet-stream")
        self.say(f"firmware sent {len(image)}")


server = ThreadingHTTPServer(("127.0.0.1", int(port)), Door)
print("listening", flush=True)
server.serve_forever()
