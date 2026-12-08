# HB SunRise 2000

A native Win32, read-only Microsoft Money database inspector, intended as the first component of Honey Ledger 2000.

This preview inspects Jet 4 MSISAM headers, page types and catalog objects. It detects Cabinet backups but does not decompress them yet. Account and transaction recovery, Money 2004-compatible QIF export, and real-file qualification are planned. Older and encrypted databases are rejected.

Build with cmd /c build-vc6.bat from a VC6 command prompt. Host CLI: make. Tests: see [qualification](QUALIFICATION.md).

GPL-3.0-or-later. Honey Badger Universe LLC; upstream notices preserved.
