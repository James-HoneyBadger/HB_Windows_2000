@echo off
rem Run with cmd /c from a Visual C++ 6.0 command prompt.
if not exist build mkdir build
cl /nologo /GX /MT /W3 /Fobuild\ /Febuild\engine-test.exe src\engine.cpp tests\engine_test.cpp
if errorlevel 1 goto failed
build\engine-test.exe
if errorlevel 1 goto failed
echo HB_BUILD_OK
exit 0
:failed
echo HB_BUILD_FAILED
exit 1
