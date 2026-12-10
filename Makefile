#┌─────────────────────────────────────────────────────────────────────────────┐#
#│                                                                             │#
#│  Makefile                                               ▒▒▒▒    ▒▒▒▒        │#
#│                                                         ▒▒▒▒    ▒▒▒▒        │#
#│  By: 0xK92JL4                                               ▒▒▒▒            │#
#│                                                           ▒▒▒▒▒▒▒▒          │#
#│  Created: 2026/10/17 12:31:30 by 0xK92JL4                 ▒▒▒▒▒▒▒▒          │#
#│  Updated: 2026/10/17 12:31:30 by 0xK92JL4                 ▒▒    ▒▒          │#
#│                                                                             │#
#└─────────────────────────────────────────────────────────────────────────────┘#

CXX        := c++
PKG_CONFIG := pkg-config

BIN_DIR   := build/bin
SRC_DIR   := src
LIB_DIR   := $(SRC_DIR)/lib
OBJ_DIR   := .obj
THEME_DIR := build/themes
ASSET_DIR := templates

TARGET := $(BIN_DIR)/media-center

PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin

SRCS := $(shell find $(SRC_DIR) -name '*.cpp')
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

PKGS := sdl2

CPPFLAGS += -isystem $(LIB_DIR) -I$(THEME_DIR) -Isrc
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags $(PKGS))
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -MMD -MP -O3
LDLIBS   += $(shell $(PKG_CONFIG) --libs $(PKGS))

all: $(TARGET)

$(OBJS): | themes

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS) $(LDLIBS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

themes:
	./tools/theme-builder.rb

run: $(TARGET)
	./$(TARGET)

install: all
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/media-center

clean:
	rm -rf $(OBJ_DIR) build

-include $(DEPS)

.PHONY: all themes run clean install
