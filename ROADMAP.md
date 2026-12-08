# Windows 2000 software collection

Target: Windows 2000 Professional SP4 x86, VC6, native Win32, offline guest. Keep each port in its canonical repository, preserve ownership and licensing, and distinguish host tests from native build and interactive qualification. No proprietary media or private data in Git.

## Approved development queue

1. Iago Academy 2000: native Reversi, AI, saves, themes and analysis.
2. HB Link 2000: serial and isolated LAN protocol client, host-mediated modern connectivity.
3. LoreSmith 2000: story player first, then authoring.
4. HB Commander 2000: dual-pane file manager, safe copy, checksums, hex viewer.
5. CHIP-8 2000: interpreter and debugger, then VIP emulation.
6. HB DataWorks 2000: local database and ODBC query tools.
7. HB Kestrel 2000: emulator and development tools.
8. HB PDF 2000: inspect and render first, then creation and editing.

Additional candidates: PebblePal, Lashon, Continuum, Citadel, Sentinel (host proxy), Grid spreadsheet, Terminal, System Monitor, RetroDisk and HB Arcade games.

Existing projects: Time Warp, TesseraGrid, SunRise and HB Guest Agent. Continue their qualification and feature work.

## Qualification gate

For each app: portable tests where feasible; VC6 build on actual guest; native tests; PE imports and subsystem checks; interactive smoke tests; document limitations. Do not claim release until qualified. Keep guest offline and host Git operations on macOS.
