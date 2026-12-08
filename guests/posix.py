#!/usr/bin/env python3
"""HBGA/1 guest for Linux, BSD and macOS with Python 3."""
import argparse
import os
from pathlib import Path
import re
import stat
import subprocess
import sys
import tempfile
import termios
import tty

LIMIT = 8 * 1024 * 1024
CHUNK = 512
NAME = re.compile(r"[A-Za-z0-9_-][A-Za-z0-9_.-]{0,126}\Z")
RESERVED = {"CON", "PRN", "AUX", "NUL", "HBUPLOAD"} | {
    prefix + str(n) for prefix in ("COM", "LPT") for n in range(10)
}


class Agent:
    def __init__(self, root):
        root.mkdir(mode=0o700, parents=True, exist_ok=True)
        if root.is_symlink() or not root.is_dir():
            raise ValueError("Workspace must be a real directory")
        self.root = root.resolve()
        self.upload = None
        self.child = None

    def path(self, name, create=False):
        parts = name.split("/")
        if len(name) > 220 or any(
            not NAME.fullmatch(p) or p.endswith(".") or p.split(".")[0].upper() in RESERVED
            for p in parts
        ):
            raise ValueError("path")
        path = self.root
        for i, part in enumerate(parts):
            path = path / part
            if path.is_symlink():
                raise ValueError("symlink")
            if i < len(parts) - 1:
                if create:
                    path.mkdir(mode=0o700, exist_ok=True)
                if not path.is_dir():
                    raise ValueError("directory")
            elif path.exists() and not stat.S_ISREG(path.stat().st_mode):
                raise ValueError("not a regular file")
        return path

    def abort(self):
        if self.upload:
            f, temp, _, _, _ = self.upload
            f.close()
            temp.unlink(missing_ok=True)
            self.upload = None

    def dispatch(self, command):
        fields = command.split()
        if not fields:
            return "ERR command"
        op, args = fields[0], fields[1:]
        try:
            if op == "PING" and not args:
                return "HBGA/1"
            if op == "INFO" and not args:
                return "INFO POSIX PUT GET BUILD TEST LAUNCH"
            if op == "PUT" and len(args) == 2:
                if self.child or self.upload:
                    return "ERR busy"
                size = int(args[1])
                if not 0 <= size <= LIMIT:
                    return "ERR size"
                dest = self.path(args[0], create=True)
                f = tempfile.NamedTemporaryFile(dir=dest.parent, prefix=".hbupload-", delete=False)
                self.upload = (f, Path(f.name), dest, size, 0)
                return "OK"
            if op == "DATA" and len(args) == 1:
                if not self.upload:
                    return "ERR no upload"
                f, temp, dest, size, written = self.upload
                try:
                    data = bytes.fromhex(args[0])
                    if not data or len(data) > CHUNK or written + len(data) > size:
                        raise ValueError("data length")
                    f.write(data)
                except (ValueError, OSError):
                    self.abort()
                    return "ERR data"
                self.upload = (f, temp, dest, size, written + len(data))
                return "OK"
            if op == "END" and not args:
                if not self.upload:
                    return "ERR no upload"
                f, temp, dest, size, written = self.upload
                if written != size:
                    self.abort()
                    return "ERR incomplete upload"
                try:
                    f.flush()
                    os.fsync(f.fileno())
                    f.close()
                    os.replace(temp, dest)
                except OSError:
                    self.abort()
                    raise
                self.upload = None
                return "OK"
            if op == "ABORT" and not args:
                self.abort()
                return "OK"
            if op == "GET" and len(args) == 2:
                offset = int(args[1])
                if not 0 <= offset <= LIMIT:
                    return "ERR offset"
                with self.path(args[0]).open("rb") as f:
                    f.seek(offset)
                    data = f.read(CHUNK)
                return "DATA " + data.hex() if data else "EOF"
            if (op == "RUN" and len(args) == 1 and args[0] in ("BUILD", "TEST")) or (op == "LAUNCH" and not args):
                if self.child or self.upload:
                    return "ERR busy"
                kind = args[0].lower() if op == "RUN" else "launch"
                script = self.path("hb-" + kind + ".sh")
                if not script.is_file():
                    return "ERR missing script"
                log = self.path("hb-build.log")
                with log.open("wb") as f:
                    self.child = subprocess.Popen(
                        ["/bin/sh", str(script)], cwd=self.root,
                        stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT,
                    )
                return "OK"
            if op == "STATUS" and not args:
                if not self.child:
                    return "IDLE"
                code = self.child.poll()
                if code is None:
                    return "BUSY"
                self.child = None
                return "EXIT " + str(code)
            if op == "QUIT" and not args:
                if self.child:
                    return "ERR collect STATUS first"
                self.abort()
                return None
        except (ValueError, OSError) as exc:
            # Never put raw filenames or newline-bearing exception text on the wire.
            return "ERR invalid request or filesystem error"
        return "ERR command"


def serve(agent, reader, writer):
    try:
        while True:
            raw = reader.readline(1402)
            if not raw:
                break
            if not raw.endswith(b"\n"):
                while raw and not raw.endswith(b"\n"):
                    raw = reader.readline(1402)
                response = "ERR line too long"
            else:
                try:
                    response = agent.dispatch(raw.rstrip(b"\r\n").decode("ascii"))
                except UnicodeError:
                    response = "ERR encoding"
            writer.write(((response or "OK") + "\r\n").encode("ascii"))
            writer.flush()
            if response is None:
                break
    finally:
        agent.abort()


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--root", required=True, type=Path)
    mode = p.add_mutually_exclusive_group(required=True)
    mode.add_argument("--port", help="Guest serial device, e.g. /dev/ttyS0")
    mode.add_argument("--stdio", action="store_true", help="Test or dedicated pipe transport")
    a = p.parse_args()
    agent = Agent(a.root)
    if a.stdio:
        serve(agent, sys.stdin.buffer, sys.stdout.buffer)
    else:
        fd = os.open(a.port, os.O_RDWR | os.O_NOCTTY)
        old = termios.tcgetattr(fd)
        try:
            tty.setraw(fd)
            attrs = termios.tcgetattr(fd)
            attrs[4] = attrs[5] = termios.B115200
            attrs[2] |= termios.CLOCAL | termios.CREAD
            attrs[2] &= ~getattr(termios, "CRTSCTS", 0)
            termios.tcsetattr(fd, termios.TCSANOW, attrs)
            with os.fdopen(os.dup(fd), "rb") as reader, os.fdopen(os.dup(fd), "wb") as writer:
                serve(agent, reader, writer)
        finally:
            termios.tcsetattr(fd, termios.TCSANOW, old)
            os.close(fd)


if __name__ == "__main__":
    main()
