import importlib.util
import os
from pathlib import Path
import pty
import subprocess
import sys
import tempfile
import time
import unittest

BASE = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("client", BASE / "tools/hbguest.py")
client = importlib.util.module_from_spec(spec)
spec.loader.exec_module(client)


class Integration(unittest.TestCase):
    def test_live_protocol(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "guest"
            master, slave = pty.openpty()
            link = client.Serial(os.ttyname(slave))
            proc = subprocess.Popen(
                [sys.executable, str(BASE / "guests/posix.py"), "--stdio", "--root", str(root)],
                stdin=master, stdout=master, stderr=subprocess.PIPE,
            )
            os.close(master)
            try:
                client.expect(link, "PING", "HBGA/1")
                self.assertEqual(link.request("INFO"), "INFO POSIX PUT GET BUILD TEST LAUNCH")
                data = bytes(range(256)) * 8
                client.put(link, "src/test.bin", data)
                self.assertEqual(client.get(link, "src/test.bin"), data)
                with self.assertRaises(client.ProtocolError):
                    client.put(link, "../escape", b"bad")
                (root / "redirect").symlink_to(tmp, target_is_directory=True)
                with self.assertRaises(client.ProtocolError):
                    client.put(link, "redirect/escape", b"bad")
                client.expect(link, "PUT src/test.bin 4")
                client.expect(link, "DATA 00")
                with self.assertRaises(client.ProtocolError):
                    link.request("END")
                self.assertEqual(client.get(link, "src/test.bin"), data)
                client.put(link, "hb-test.sh", b"printf 'native backend works\\n'\nexit 7\n")
                client.expect(link, "RUN TEST")
                for _ in range(100):
                    status = link.request("STATUS")
                    if status != "BUSY":
                        break
                    time.sleep(.02)
                self.assertEqual(status, "EXIT 7")
                self.assertEqual(client.get(link, "hb-build.log"), b"native backend works\n")
                client.expect(link, "QUIT")
                self.assertEqual(proc.wait(timeout=5), 0)
            finally:
                link.close()
                os.close(slave)
                if proc.poll() is None:
                    proc.kill()
                    proc.wait()
                proc.stderr.close()


if __name__ == "__main__":
    unittest.main()
