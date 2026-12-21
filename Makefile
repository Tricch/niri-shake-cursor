PREFIX ?= $(HOME)/.local
CFLAGS ?= -O2 -Wall -std=gnu17  # gnu23 reads `void nop()` as nop(void)
PKGS   := wayland-client wayland-cursor
GEN    := build/wlr-layer-shell-client.h build/wlr-layer-shell-protocol.c \
          build/wp-viewporter-client.h build/wp-viewporter-protocol.c

all: build/niri-bigcursor

build/%-client.h: protocols/%.xml
	@mkdir -p build
	wayland-scanner client-header $< $@
build/%-protocol.c: protocols/%.xml
	@mkdir -p build
	wayland-scanner private-code $< $@

build/niri-bigcursor: src/bigcursor.c $(GEN)
	$(CC) $(CFLAGS) -Ibuild -o $@ src/bigcursor.c \
	  build/wlr-layer-shell-protocol.c build/wp-viewporter-protocol.c \
	  $(shell pkg-config --cflags --libs $(PKGS)) -lm

install: all
	install -Dm755 build/niri-bigcursor $(PREFIX)/bin/niri-bigcursor
	install -Dm755 bin/niri-shake-cursor $(PREFIX)/bin/niri-shake-cursor
	mkdir -p $(HOME)/.local/share/icons && cp -r assets/shake-big $(HOME)/.local/share/icons/

test:
	python3 bin/niri-shake-cursor --selftest

clean:
	rm -rf build
.PHONY: all install test clean
