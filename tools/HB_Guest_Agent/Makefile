LLVM ?= /opt/homebrew/opt/llvm/bin
CLANG ?= $(LLVM)/clang
DLLTOOL ?= $(LLVM)/llvm-dlltool
LINK ?= lld-link

.PHONY: all clean test
all: build/HBGuest.exe
build/kernel32.lib: src/kernel32.def
	mkdir -p build
	$(DLLTOOL) -m i386 -k -d $< -l $@
build/agent.obj: src/agent.c src/win32_min.h
	mkdir -p build
	$(CLANG) --target=i686-pc-windows-msvc -march=i486 -std=c89 -O2 -ffreestanding -fno-builtin -fno-stack-protector -DHB_FREESTANDING -Wall -Wextra -c $< -o $@
build/HBGuest.exe: build/agent.obj build/kernel32.lib
	$(LINK) /machine:x86 /subsystem:console,5.0 /osversion:5.0 /nodefaultlib /dynamicbase:no /nxcompat:no /entry:mainCRTStartup /out:$@ $^
test:
	python3 -m unittest discover -s tests -v
clean:
	rm -rf build
