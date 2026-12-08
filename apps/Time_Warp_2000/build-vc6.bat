@echo off
rem Run from a Visual C++ 6.0 command prompt.
if not exist build mkdir build
rc /nologo /fo build\timewarp.res src\timewarp.rc
if errorlevel 1 exit /b 1
cl /nologo /GX /O1 /MT /W3 /DWINVER=0x0500 /D_WIN32_WINNT=0x0500 /Fobuild\ /Febuild\TimeWarp2000.exe src\win32.cpp src\engine.cpp build\timewarp.res user32.lib gdi32.lib comdlg32.lib /link /subsystem:windows,5.0 /machine:ix86
