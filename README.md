# HB Guest Agent

A local development bridge for UTM and other emulators with a guest serial port. One host client, a small common protocol, and separate guest backends.

- Win32: native x86 executable targeting Windows 2000.
- POSIX: Python 3.8+ backend for Linux, BSD and macOS.

Transfer files, run project build/test/launch scripts and retrieve logs and exit codes. No guest network connection is needed. Use a private host PTY.

Build the Windows executable on a Mac with LLVM and lld-link using make. Run make test for client and live POSIX pseudo-terminal tests. See [setup](SETUP.md) and [protocol](PROTOCOL.md).

Actual Windows 2000 and other UTM guest qualification is pending. MIT licensed.
