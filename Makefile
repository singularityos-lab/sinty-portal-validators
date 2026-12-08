ICON := xdg-desktop-portal-validate-icon
SOUND := xdg-desktop-portal-validate-sound
PREFIX ?= /usr
FOUNDATION ?= foundation
OUT ?= build
FOUNDATIONC ?= foundationc

.PHONY: all build test check install clean

all: build

build:
	$(FOUNDATION) build . -o $(OUT)

test:
	$(FOUNDATION) test .

check:
	$(FOUNDATIONC) format --check validator && $(FOUNDATIONC) lint validator
	$(FOUNDATIONC) format --check $(ICON) && $(FOUNDATIONC) lint $(ICON)
	$(FOUNDATIONC) format --check $(SOUND) && $(FOUNDATIONC) lint $(SOUND)

install: build
	install -Dm755 $(OUT)/$(ICON) $(DESTDIR)$(PREFIX)/libexec/$(ICON)
	install -Dm755 $(OUT)/$(SOUND) $(DESTDIR)$(PREFIX)/libexec/$(SOUND)

clean:
	rm -rf $(OUT)
