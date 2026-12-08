# Guest setup

Use the Windows 2000 development VM, with a guest backup and networking disabled. Shut down normally before adding a serial port in UTM. Add a serial device (ISA COM1), host pseudo-TTY mode. Do not use TCP mode. Boot and mount the HBGuest bootstrap ISO in its CD drive.

Copy HBGuest.exe to the guest (for example C:\Development\HBGuest.exe). Open a Visual C++ 6.0 command prompt and run it manually. The agent creates C:\HBDEV. No auto-start or elevated account required.

Get the UTM serial port's host PTY address from its serial settings/AppleScript interface; use the Mac client with --port /dev/tty... . Ensure no other program holds the serial connection.

    python3 tools/hbguest.py --port /dev/tty... ping
    python3 tools/hbguest.py --port /dev/tty... put local.txt sample.txt
    python3 tools/hbguest.py --port /dev/tty... get sample.txt roundtrip.txt

Transfer a reviewed project's source and build-vc6.bat/test-vc6.bat to C:\HBDEV, preserving relative paths. Use build or test to invoke that project's scripts. They must be noninteractive, return a meaningful errorlevel and use relative paths. Current LAUNCH is specific to Time Warp 2000. Select other projects manually; do not mix unrelated source trees.

Security: anyone controlling the local serial link can upload or overwrite workspace files, including build scripts, and execute those scripts with the agent's user permissions. This is a trusted local development link, not a sandbox or an authenticated remote administration service. Restrict access to the host PTY and keep the VM isolated. Do not share the agent's port, run it as a service, or use it on production systems. Workspace path validation rejects traversal and junctions; it does not protect against concurrent guest-side modifications, hostile build scripts or an adversary with guest filesystem access. Stop the agent with QUIT or Ctrl+C when not needed. A stale HBUPLOAD.TMP after an interrupted process must be reviewed and removed manually before restarting transfers.

Status: host protocol tests and cross-compiled executable only; no guest session established.
