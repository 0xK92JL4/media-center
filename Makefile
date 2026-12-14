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

BIN_DIR := build/bin
SRC_DIR := src
LIB_DIR := $(SRC_DIR)/lib
OBJ_DIR := .obj

TARGET := $(BIN_DIR)/media-center

PREFIX    ?= $(HOME)/.local
BINDIR    ?= $(PREFIX)/bin
CONFIGDIR ?= $(if $(XDG_CONFIG_HOME),$(XDG_CONFIG_HOME),$(HOME)/.config)
APP_CONFIGDIR := $(CONFIGDIR)/media-center

SRCS := $(shell find $(SRC_DIR) -name '*.cpp')
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

PKGS := sdl2 yaml-cpp

CPPFLAGS += -isystem $(LIB_DIR) -Isrc
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags $(PKGS))
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -MMD -MP -O3
LDLIBS   += $(shell $(PKG_CONFIG) --libs $(PKGS))

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS) $(LDLIBS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

install: all
	install -Dm755 $(TARGET) $(BINDIR)/media-center
	install -d $(APP_CONFIGDIR)
	@if [ ! -e "$(APP_CONFIGDIR)/theme.yml" ]; then \
		install -m644 theme.yml "$(APP_CONFIGDIR)/theme.yml"; \
	fi

clean:
	rm -rf $(OBJ_DIR) build

-include $(DEPS)

.PHONY: all run clean install
