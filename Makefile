CROSS ?= x86_64-w64-mingw32-
CC_WIN := $(CROSS)gcc
WINDRES := $(CROSS)windres
CC_HOST ?= cc

CFLAGS := -std=c11 -Os -Wall -Wextra -municode -DUNICODE -D_UNICODE \
          -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -ffunction-sections -fdata-sections
LDFLAGS := -mwindows -municode -static -s -Wl,--gc-sections
LDLIBS := -lsetupapi -lcfgmgr32 -lhid -lbthprops -lole32 -lgdi32 -ladvapi32 -lshell32 -luser32

SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o) build/resources.o

build/pulsium.exe: $(OBJECTS)
	$(CC_WIN) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: src/%.c $(wildcard src/*.h) | build
	$(CC_WIN) $(CFLAGS) -c -o $@ $<

build/resources.o: $(wildcard res/*) | build
	$(WINDRES) -I res -o $@ res/pulsium.rc

build:
	mkdir -p build

test: | build
	$(CC_HOST) -std=c11 -Wall -Wextra -Werror -Isrc -o build/test_hidpp tests/test_hidpp.c src/hidpp.c src/battery.c
	$(CC_HOST) -std=c11 -Wall -Wextra -Werror -Isrc -o build/test_vendor tests/test_vendor.c src/vendor.c src/names.c
	$(CC_HOST) -std=c11 -Wall -Wextra -Werror -Isrc -o build/test_probe tests/test_probe.c src/probe.c src/probes.c src/battery.c
	./build/test_hidpp
	./build/test_vendor
	./build/test_probe

sleep-test: build/test_sleep.exe

build/test_sleep.exe: tests/test_sleep.c $(filter-out build/hid.o build/scan.o build/main.o build/report.o build/customize.o build/widget.o build/resources.o,$(OBJECTS))
	$(CC_WIN) $(CFLAGS) -Isrc -municode -static -o $@ $^ $(LDLIBS)

preview: build/preview.exe

build/preview.exe: tests/preview.c $(filter-out build/scan.o,$(OBJECTS))
	$(CC_WIN) $(CFLAGS) -Isrc $(LDFLAGS) -o $@ $^ $(LDLIBS)

clean:
	rm -rf build

.PHONY: test sleep-test preview clean
