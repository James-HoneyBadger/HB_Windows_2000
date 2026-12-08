#!/usr/bin/env python3
"""Local serial client for the Windows 2000 development workspace."""
import argparse
import os
from pathlib import Path
import select
import sys
import termios
import time
import tty

LIMIT = 8 * 1024 * 1024
CHUNK = 512


class ProtocolError(RuntimeError):
    pass


class Serial:
    def __init__(self, path):
        self.fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        self.original = termios.tcgetattr(self.fd)
        tty.setraw(self.fd)
        self.buffer = bytearray()

    def close(self):
        termios.tcsetattr(self.fd, termios.TCSANOW, self.original)
        os.close(self.fd)

    def request(self, command):
        data = (command + "\n").encode("ascii")
        deadline = time.monotonic() + 10
        while data:
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not select.select([], [self.fd], [], remaining)[1]:
                raise ProtocolError("Serial write timeout")
            n = os.write(self.fd, data)
            data = data[n:]
        while b"\n" not in self.buffer:
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not select.select([self.fd], [], [], remaining)[0]:
                raise ProtocolError("Serial response timeout; do not retry a write blindly")
            data = os.read(self.fd, 4096)
            if not data:
                raise ProtocolError("Serial disconnected")
            self.buffer.extend(data)
            if len(self.buffer) > 4096:
                raise ProtocolError("Oversized response")
        raw, _, tail = self.buffer.partition(b"\n")
        self.buffer = bytearray(tail)
        response = raw.rstrip(b"\r").decode("ascii")
        if response.startswith("ERR"):
            raise ProtocolError(response)
        return response


def expect(link, command, response="OK"):
    actual = link.request(command)
    if actual != response:
        raise ProtocolError(f"Unexpected response: {actual}")


def get(link, remote):
    result = bytearray()
    while True:
        response = link.request(f"GET {remote} {len(result)}")
        if response == "EOF":
            return bytes(result)
        if not response.startswith("DATA "):
            raise ProtocolError("Expected file data")
        data = bytes.fromhex(response[5:])
        if not data or len(data) > CHUNK or len(result) + len(data) > LIMIT:
            raise ProtocolError("Bad download length")
        result.extend(data)


def put(link, remote, data):
    if len(data) > LIMIT:
        raise ProtocolError("File exceeds 8 MiB")
    expect(link, f"PUT {remote} {len(data)}")
    try:
        for offset in range(0, len(data), CHUNK):
            expect(link, "DATA " + data[offset:offset + CHUNK].hex())
        expect(link, "END")
    except Exception:
        # A lost acknowledgement leaves state uncertain. Stop and let the
        # operator reconnect, PING and explicitly ABORT the pending upload.
        raise
    if get(link, remote) != data:
        raise ProtocolError("Read-back verification failed")


def build(link, kind):
    expect(link, "RUN " + kind)
    deadline = time.monotonic() + 300
    while time.monotonic() < deadline:
        response = link.request("STATUS")
        if response.startswith("EXIT "):
            sys.stdout.buffer.write(get(link, "hb-build.log"))
            return int(response.split()[1])
        if response != "BUSY":
            raise ProtocolError(response)
        time.sleep(0.5)
    raise ProtocolError("Build still running; query STATUS before starting another")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--port", required=True, help="UTM host PTY (not a network socket)")
    p.add_argument("action", choices=["ping", "put", "get", "build", "test", "launch", "abort", "status", "quit"])
    p.add_argument("paths", nargs="*")
    a = p.parse_args()
    count = 2 if a.action in ("put", "get") else 0
    if len(a.paths) != count:
        p.error("put requires LOCAL REMOTE; get requires REMOTE LOCAL")
    link = Serial(a.port)
    try:
        expect(link, "PING", "HBGA/1")
        if a.action == "put":
            put(link, a.paths[1], Path(a.paths[0]).read_bytes())
        elif a.action == "get":
            Path(a.paths[1]).write_bytes(get(link, a.paths[0]))
        elif a.action in ("build", "test"):
            return build(link, a.action.upper())
        elif a.action != "ping":
            print(link.request(a.action.upper()))
        else:
            print("HBGA/1")
        return 0
    finally:
        link.close()


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, ProtocolError) as exc:
        print(exc, file=sys.stderr)
        sys.exit(1)
