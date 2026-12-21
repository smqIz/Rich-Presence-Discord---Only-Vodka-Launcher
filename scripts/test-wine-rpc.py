"""Exercise the Windows executable's Wine AF_UNIX Discord handshake on Linux."""
import json
import os
import socket
import struct
import subprocess
import sys
import tempfile
from pathlib import Path


def read_exact(connection, count):
    result = bytearray()
    while len(result) < count:
        chunk = connection.recv(count - len(result))
        if not chunk:
            raise RuntimeError("Discord frame ended early")
        result.extend(chunk)
    return bytes(result)


exe = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="presence-wine-") as temporary:
    runtime = Path(temporary)
    env = dict(os.environ, XDG_RUNTIME_DIR=str(runtime), WINEDEBUG="-all")
    with socket.socket(socket.AF_UNIX) as server:
        server.bind(str(runtime / "discord-ipc-0"))
        server.listen(1)
        server.settimeout(45)
        launcher = Path(__file__).with_name("launch-linux.py")
        process = subprocess.Popen([sys.executable, str(launcher), "--exe", str(exe), "--", "--check-discord"], env=env)
        try:
            connection, _ = server.accept()
            with connection:
                connection.settimeout(5)
                opcode, length = struct.unpack("<II", read_exact(connection, 8))
                assert opcode == 0 and 0 < length < 1024
                request = json.loads(read_exact(connection, length))
                assert request["v"] == 1 and request["client_id"].isdigit()
                reply = json.dumps({"cmd": "DISPATCH", "evt": "READY", "data": {}}).encode()
                connection.sendall(struct.pack("<II", 1, len(reply)) + reply)
            assert process.wait(timeout=15) == 0
        finally:
            if process.poll() is None:
                process.kill()
                process.wait()
print("PASS: Wine Discord Unix socket handshake")

