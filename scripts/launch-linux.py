#!/usr/bin/env python3
"""Run the portable presence app with a private local Discord IPC relay."""

import argparse
import hmac
import os
import secrets
import select
import socket
import subprocess
import sys
from pathlib import Path


def discord_socket():
    roots = [os.environ.get("XDG_RUNTIME_DIR"), os.environ.get("TMPDIR"), f"/run/user/{os.getuid()}", "/tmp"]
    subdirs = ("", "app/com.discordapp.Discord", "app/dev.vencord.Vesktop", ".flatpak/dev.vencord.Vesktop/xdg-run", "snap.discord")
    for root in dict.fromkeys(filter(None, roots)):
        for subdir in subdirs:
            for index in range(10):
                path = Path(root) / subdir / f"discord-ipc-{index}"
                if not path.is_socket():
                    continue
                connection = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
                try:
                    connection.connect(str(path))
                    return connection
                except OSError:
                    connection.close()
    return None


def authenticated(connection, token):
    connection.settimeout(2)
    supplied = bytearray()
    try:
        while len(supplied) < 65:
            chunk = connection.recv(65 - len(supplied))
            if not chunk:
                return False
            supplied.extend(chunk)
        return hmac.compare_digest(supplied, token.encode("ascii") + b"\n")
    except OSError:
        return False
    finally:
        connection.settimeout(None)


def relay(client, native, process):
    while process.poll() is None:
        readable, _, _ = select.select([client, native], [], [], 0.25)
        for source in readable:
            target = native if source is client else client
            try:
                data = source.recv(65536)
                if not data:
                    return
                target.settimeout(2)
                target.sendall(data)
            except OSError:
                return
            finally:
                target.settimeout(None)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, default=Path(__file__).with_name("DiscordPresence.exe"))
    parser.add_argument("--wine", default=os.environ.get("WINE", "wine"))
    parser.add_argument("app_args", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    if not args.exe.is_file():
        parser.error("DiscordPresence.exe was not found")
    token = secrets.token_hex(32)
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen(2)
        listener.settimeout(0.25)
        env = dict(os.environ, DISCORD_PRESENCE_BRIDGE_PORT=str(listener.getsockname()[1]), DISCORD_PRESENCE_BRIDGE_TOKEN=token)
        extra = args.app_args[1:] if args.app_args[:1] == ["--"] else args.app_args
        process = subprocess.Popen([args.wine, str(args.exe.resolve()), *extra], env=env)
        try:
            while process.poll() is None:
                try:
                    client, _ = listener.accept()
                except socket.timeout:
                    continue
                with client:
                    if not authenticated(client, token):
                        continue
                    native = discord_socket()
                    if native is None:
                        continue
                    with native:
                        relay(client, native, process)
            return process.returncode
        except KeyboardInterrupt:
            process.terminate()
            return process.wait(timeout=10)


if __name__ == "__main__":
    sys.exit(main())

