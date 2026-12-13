CC      = gcc
WINDRES = windres
CFLAGS  = -Wall -Wextra -O2
LIBS    = -liphlpapi -lws2_32
GUILIBS = $(LIBS) -ldwmapi -lgdi32 -luser32

all: build/ZeaPulse.exe build/ZeaPulse-CLI.exe

build/resource.o: src/resource.rc assets/zeapulse.ico
	@mkdir -p build
	$(WINDRES) $< -O coff -o $@

build/ZeaPulse.exe: src/network_monitor_gui.c build/resource.o
	@mkdir -p build
	$(CC) $(CFLAGS) $^ -o $@ -mwindows $(GUILIBS)

build/ZeaPulse-CLI.exe: src/network_monitor_cli.c
	@mkdir -p build
	$(CC) $(CFLAGS) $< -o $@ $(LIBS)

clean:
	rm -rf build

.PHONY: all clean
