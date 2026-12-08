# Native development on Windows 2000

Use an isolated Windows 2000 Professional SP4 x86 VM. Take a powered-off snapshot or backup before installing development software. Install Visual C++ 6.0 Professional from privately held media, with SP6 if available. Use the Windows 2000-era Platform SDK if the original SDK headers are insufficient.

Mount the source-only CD image in the VM and copy its contents to a writable folder such as C:\TW2000. From a VC6 command prompt (or after running VCVARS32.BAT), change into that folder and run test-vc6.bat followed by build-vc6.bat. Launch build\TimeWarp2000.exe and try all three examples, file open/save, input cancellation and stopping an infinite loop.

Keep the guest offline; transfer source through CD images or a dedicated removable data disk. Maintain Git and GitHub operations on the Mac. The first native build and actual guest execution are still unverified.
