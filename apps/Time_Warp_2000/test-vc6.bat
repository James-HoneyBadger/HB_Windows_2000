@echo off
rem Run from a Visual C++ 6.0 command prompt.
if not exist build mkdir build
cl /nologo /GX /MT /W3 /Fobuild\ /Febuild\engine-test.exe src\engine.cpp tests\engine_test.cpp
if errorlevel 1 exit /b 1
build\engine-test.exe
