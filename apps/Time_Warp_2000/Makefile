CXX ?= c++
CXXFLAGS ?= -O2 -Wall -Wextra -pedantic -std=c++98
WINCXX ?= i686-w64-mingw32-g++
WINDRES ?= i686-w64-mingw32-windres

.PHONY: test windows clean
test: build/engine-test
	./build/engine-test

build/engine-test: src/engine.cpp src/engine.h tests/engine_test.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) src/engine.cpp tests/engine_test.cpp -o $@

windows:
	mkdir -p build
	$(WINDRES) src/timewarp.rc -O coff -o build/timewarp-res.o
	$(WINCXX) $(CXXFLAGS) -DWINVER=0x0500 -D_WIN32_WINNT=0x0500 -march=i486 -mwindows -static -Wl,--major-subsystem-version,5,--minor-subsystem-version,0 src/win32.cpp src/engine.cpp build/timewarp-res.o -lcomdlg32 -lgdi32 -o build/TimeWarp2000.exe

clean:
	rm -rf build
