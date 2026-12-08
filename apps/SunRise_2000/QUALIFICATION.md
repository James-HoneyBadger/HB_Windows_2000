# Qualification

Reader port derived from HoneyBadgerUniverseLLC/Honey_Ledger, apps/sunrise/pkg/converters/msmoney/msisam, commit 794f1289e2d93488a753598942873c1efc4820d4. GPL-3.0-or-later, original copyright retained.

Host validation on macOS uses the upstream synthetic database (15 pages, six catalog objects). From the canonical Go module, run go run /absolute/path/to/tests/generate.go /absolute/path/to/build/synthetic.mny. In this project run make and python3 tests/check.py build/sunrise2000 build/synthetic.mny.

Native VC6 build passed on Windows 2000 (2026-12-08) after closing Time Warp to release the guest-agent log handle. The native CLI inspected the synthetic fixture: 15 pages, six catalog objects, zero warnings. GUI executable: 34,816 bytes; CLI: 33,792 bytes. Interactive GUI and actual Money file compatibility remain unqualified. No original financial files were opened or copied. The catalog reports declared row counts, not verified live transaction counts. Non-ASCII labels are escaped. The GUI uses an ANSI report pane with a bounded display; large inspection output may not fit.

Next: catalog/row decoding, exact scaled money values, CAB extraction, validation against synthetic and authorized real samples, QIF export/import comparison with Money 2004. Do not write directly to original Money databases.
