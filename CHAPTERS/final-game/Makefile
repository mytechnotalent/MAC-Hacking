# @file Makefile
# @brief Build for macOS with raylib installed via Homebrew (`brew install raylib`)
# @author Kevin Thomas
# @date 2026
#
# MIT License
#
# Copyright (c) 2026 Kevin Thomas
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to
# deal in the Software without restriction, including without limitation the
# rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
# sell copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
# FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
# IN THE SOFTWARE.

# Compiler and Homebrew prefix
CXX := clang++
BREW_PREFIX := $(shell brew --prefix 2>/dev/null)
ifeq ($(BREW_PREFIX),)
BREW_PREFIX := /opt/homebrew
endif

# Embedded asset data (generated)
ASSET_FILES := nature_tileset/OpenWorldMap24x24.png \
	nature_tileset/Rock.png \
	nature_tileset/Log.png \
	characters/knight_idle_spritesheet.png \
	characters/knight_run_spritesheet.png \
	characters/goblin_idle_spritesheet.png \
	characters/goblin_run_spritesheet.png \
	characters/slime_idle_spritesheet.png \
	characters/slime_run_spritesheet.png \
	characters/weapon_sword.png
GENERATED = $(OBJ_DIR)/assets_data.h

# Compiler and linker flags (raylib linked statically for a standalone binary)
CXXFLAGS := -std=c++14 -Wall -Wextra -O2 -g -MMD -MP -fdebug-prefix-map=$(CURDIR)=. -fdebug-compilation-dir=. -isystem $(BREW_PREFIX)/include -Ibuild
LDFLAGS := -Wl,-oso_prefix,$(CURDIR)/
LDLIBS := $(BREW_PREFIX)/lib/libraylib.a -framework IOKit -framework Cocoa -framework OpenGL -framework Metal -framework QuartzCore

# Target, binary directory, source directory, object directory, sources, objects, and dependencies
TARGET := bin/game
BIN_DIR := bin
SRC_DIR := .
OBJ_DIR := build
SRCS := $(sort $(wildcard $(SRC_DIR)/*.cpp))
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

# Icon source (square PNG). Override with `make app ICON_SOURCE=path/to/icon.png`.
ICON_SOURCE ?= characters/knight_icon.png

# App bundle and icon
APP_DIR := bin/game.app
ICON := $(OBJ_DIR)/game.icns
ICONSET := $(OBJ_DIR)/game.iconset

# Phony targets
.PHONY: all app run run\ app stripped clean

# Default target
all: $(TARGET)

# Link rule
$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS) $(LDLIBS)

# Embedded asset data rule (generated C arrays, one per image)
$(GENERATED): $(ASSET_FILES) | $(OBJ_DIR)
	rm -f $@
	@for file in $(ASSET_FILES); do \
		name=$$(basename "$$file" | tr '.' '_'); \
		xxd -i -n "$$name" "$$file" | sed 's/^unsigned char /static unsigned char /; s/^unsigned int /static unsigned int /' >> $@; \
	done

# Compile rule
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(GENERATED) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Build directory rule
$(OBJ_DIR):
	mkdir -p $@

# Binary directory rule
$(BIN_DIR):
	mkdir -p $@

# Header dependencies
-include $(DEPS)

# App bundle rule (bundles the game with an icon and its assets)
$(APP_DIR): $(TARGET) $(ICON) Info.plist
	rm -rf $@
	mkdir -p $@/Contents/MacOS $@/Contents/Resources
	cp $(TARGET) $@/Contents/MacOS/game-bin
	printf '%s\n' '#!/bin/sh' 'cd "$$(dirname "$$0")/../Resources" || exit 1' 'exec "../MacOS/game-bin"' > $@/Contents/MacOS/game
	chmod +x $@/Contents/MacOS/game
	cp Info.plist $@/Contents/Info.plist
	cp $(ICON) $@/Contents/Resources/game.icns

# App target
app: $(APP_DIR)

# Icon rule (builds an icns iconset from ICON_SOURCE)
$(ICON): $(ICON_SOURCE) | $(OBJ_DIR)
	rm -rf $(ICONSET)
	mkdir -p $(ICONSET)
	sips -z 16 16 $(ICON_SOURCE) --out $(ICONSET)/icon_16x16.png >/dev/null
	sips -z 32 32 $(ICON_SOURCE) --out $(ICONSET)/icon_16x16@2x.png >/dev/null
	sips -z 32 32 $(ICON_SOURCE) --out $(ICONSET)/icon_32x32.png >/dev/null
	sips -z 64 64 $(ICON_SOURCE) --out $(ICONSET)/icon_32x32@2x.png >/dev/null
	sips -z 128 128 $(ICON_SOURCE) --out $(ICONSET)/icon_128x128.png >/dev/null
	sips -z 256 256 $(ICON_SOURCE) --out $(ICONSET)/icon_128x128@2x.png >/dev/null
	sips -z 256 256 $(ICON_SOURCE) --out $(ICONSET)/icon_256x256.png >/dev/null
	sips -z 512 512 $(ICON_SOURCE) --out $(ICONSET)/icon_256x256@2x.png >/dev/null
	sips -z 512 512 $(ICON_SOURCE) --out $(ICONSET)/icon_512x512.png >/dev/null
	sips -z 1024 1024 $(ICON_SOURCE) --out $(ICONSET)/icon_512x512@2x.png >/dev/null
	iconutil -c icns $(ICONSET) -o $@
	rm -rf $(ICONSET)

# Run target (binary), unless `app` is also requested, in which case open the bundle.
ifeq ($(filter app,$(MAKECMDGOALS)),app)
run: $(APP_DIR)
	open $(APP_DIR)
else
run: $(TARGET)
	./$(TARGET)
endif

# Run the app bundle (quoted: make 'run app')
run\ app: $(APP_DIR)
	open $(APP_DIR)

# Stripped binary (no symbols) for reverse engineering
stripped: $(TARGET)
	strip -o $(BIN_DIR)/game-stripped $(TARGET)

# Clean target
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)
