# Native development on Windows 2000

Use an isolated Windows 2000 Professional SP4 x86 VM. Take a powered-off snapshot or backup before installing development software. Install Visual C++ 6.0 Professional from privately held media, with SP6 if available. Use the Windows 2000-era Platform SDK if the original SDK headers are insufficient.

Mount the source-only CD image in the VM and copy its contents to a writable folder such as C:\TW2000. From a VC6 command prompt (or after running VCVARS32.BAT), change into that folder and run cmd /c test-vc6.bat followed by cmd /c build-vc6.bat. Launch build\TimeWarp2000.exe and try all three examples, file open/save, input cancellation and stopping an infinite loop.

Keep the guest offline; transfer source through CD images or a dedicated removable data disk. Maintain Git and GitHub operations on the Mac. Native qualification (2026-12-08): Windows 2000 5.00.2195, VC6 12.00.8168; 14 engine checks passed, GUI PE32 executable built and retrieved through HB Guest VM Agent. Launch command returned success; interactive GUI qualification is pending. Original VC6 SDK emits a pre-release WINVER warning.
