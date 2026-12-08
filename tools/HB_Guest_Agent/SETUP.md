# Guest setup

## UTM
Shut down the selected VM normally before adding a serial device. In its settings, add a serial device using host pseudo-TTY mode, not TCP. For PC guests select an ISA serial port (COM1). ARM machines require a compatible virtual UART and guest driver. Use a private PTY and a dedicated development VM; keep legacy guests offline.

Boot the guest. Obtain the host serial PTY address from UTM's serial port settings or scripting interface. Do not share it with a terminal or another client.

## Windows 2000
Mount the HBGuest bootstrap ISO and copy HBGuest.exe to a writable folder. Run it interactively from a development command prompt (e.g. VC6); it uses COM1 at 115200 8N1 and C:\HBDEV. It creates the workspace if missing.

## Linux/BSD/macOS
Copy guests/posix.py into the guest. Use Python 3.8+ and an unprivileged account with access to an unused serial device. Ensure no getty or console uses that device.

    python3 posix.py --root ~/HBDEV --port /dev/ttyS0

The actual device name varies by guest and virtual hardware. A dedicated stdio connection is also supported for testing.

## Host
    python3 tools/hbguest.py --port /dev/tty... ping
    python3 tools/hbguest.py --port /dev/tty... info
    python3 tools/hbguest.py --port /dev/tty... put local.txt sample.txt
    python3 tools/hbguest.py --port /dev/tty... get sample.txt roundtrip.txt

Transfer one reviewed project into its guest workspace. Provide hb-build.bat, hb-test.bat and hb-launch.bat (Windows), or hb-build.sh, hb-test.sh and hb-launch.sh (POSIX). The Windows backend also recognizes build-vc6.bat and test-vc6.bat for older projects. Scripts must be noninteractive and return meaningful exit codes. Use build, test, launch, status, get hb-build.log LOGFILE and quit as appropriate. Collect STATUS after launch before running another task.

Security: the trusted host can overwrite workspace files and execute project scripts with the guest user's permissions. This is not an authenticated service or sandbox. No network listener, auto-start or elevation. Restrict access to the PTY; do not run as root or on production systems. Path validation rejects traversal, device names and symlinks/junctions, but is not a defense against concurrent guest filesystem changes or hostile scripts. Windows uses a fixed upload temporary file; review and remove a stale HBUPLOAD.TMP after an interrupted process before restarting transfers.

Status: live host PTY tests and PE inspection only; guest installation and VM-to-host transport are not verified.
