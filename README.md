# HB Guest Agent

A small native Windows 2000 console program for transferring development files and running build scripts from a Mac over an emulated COM1 serial port. No TCP listener, guest networking, service installation or modern runtime.

The agent runs interactively under the guest user's account. Use only a private host PTY, not TCP serial forwarding. Start it from a VC6 command prompt so compiler environment variables are inherited. Its file commands work under C:\HBDEV; BUILD and TEST invoke the corresponding workspace batch files. LAUNCH starts the Time Warp 2000 executable.

Run make on a Mac with LLVM and lld-link; make test checks the host client against a simulated peer. The PE32 build is not yet qualified inside Windows 2000.

See SETUP.md for the one-time guest setup and limitations.
