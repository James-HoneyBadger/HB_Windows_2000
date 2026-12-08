@echo off
rem Run with cmd /c from a Visual C++ 6.0 command prompt.
if not exist build mkdir build
rc /r /fo build\timewarp.res src\timewarp.rc
if errorlevel 1 goto failed
cl /nologo /GX /O1 /MT /W3 /DWINVER=0x0500 /D_WIN32_WINNT=0x0500 /Fobuild\ /Febuild\TimeWarp2000.exe src\win32.cpp src\engine.cpp build\timewarp.res user32.lib gdi32.lib comdlg32.lib /link /subsystem:windows,5.0 /machine:ix86
if errorlevel 1 goto failed
echo HB_BUILD_OK
exit 0
:failed
echo HB_BUILD_FAILED
exit 1
