@echo off
rem Run with cmd /c from a Visual C++ 6.0 command prompt.
if not exist build mkdir build
cl /nologo /O1 /MT /W3 /Febuild\sunrise-cli.exe /Fobuild\ reader.c main.c /link /subsystem:console,5.0 /machine:ix86
if errorlevel 1 exit 1
cl /nologo /O1 /MT /W3 /Febuild\SunRise2000.exe /Fobuild\ reader.c win32.c user32.lib gdi32.lib comdlg32.lib /link /subsystem:windows,5.0 /machine:ix86
if errorlevel 1 exit 1
exit 0
