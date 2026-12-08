import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("hbguest", Path(__file__).resolve().parents[1] / "tools/hbguest.py")
client = importlib.util.module_from_spec(spec)
spec.loader.exec_module(client)


class Fake:
    def __init__(self):
        self.data = bytearray()
        self.name = None

    def request(self, cmd):
        fields = cmd.split()
        if fields[0] == "PUT":
            self.name = fields[1]
            self.data.clear()
        elif fields[0] == "DATA":
            self.data.extend(bytes.fromhex(fields[1]))
        elif fields[0] == "GET":
            start = int(fields[2])
            chunk = self.data[start:start + 512]
            return "DATA " + chunk.hex() if chunk else "EOF"
        elif fields[0] != "END":
            raise AssertionError(cmd)
        return "OK"


class ClientTests(unittest.TestCase):
    def test_binary_roundtrip(self):
        link = Fake()
        data = bytes(range(256)) * 9
        client.put(link, "src/test.c", data)
        self.assertEqual(client.get(link, "src/test.c"), data)

    def test_empty(self):
        client.put(Fake(), "empty.txt", b"")

    def test_size_limit(self):
        with self.assertRaises(client.ProtocolError):
            client.put(Fake(), "too_big", b"x" * (client.LIMIT + 1))


if __name__ == "__main__":
    unittest.main()
