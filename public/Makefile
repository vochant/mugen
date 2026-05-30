PROBLEM ?= problem

CXX ?= g++
CXXFLAGS ?= -std=gnu++17 -O2 -Wall -Wextra -march=native

MAKEFILE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
EXTRA_INCLUDE_DIR := $(abspath $(MAKEFILE_DIR)/../include)
BUILD_DIR := $(CURDIR)/build
WORK_DIR_NAME := $(notdir $(patsubst %/,%,$(CURDIR)))
DATA_DIR := $(abspath $(MAKEFILE_DIR)/../data/$(WORK_DIR_NAME))

CONFIG_SRC := $(CURDIR)/$(PROBLEM).config
CONFIG_DST := $(BUILD_DIR)/$(PROBLEM).config

SRCS := $(wildcard $(CURDIR)/*.cpp)
BINS := $(patsubst $(CURDIR)/%.cpp,$(BUILD_DIR)/%,$(SRCS))
GEN_BIN := $(BUILD_DIR)/gen

.PHONY: all run clean install uninstall

all: run

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/%: $(CURDIR)/%.cpp | $(BUILD_DIR)
	$(CXX) -I"$(EXTRA_INCLUDE_DIR)" $(CXXFLAGS) "$<" -o "$@"

$(CONFIG_DST): $(CONFIG_SRC) | $(BUILD_DIR)
	cp "$<" "$@"

run: $(GEN_BIN) $(BINS) $(CONFIG_DST)
	cd "$(BUILD_DIR)" && ./gen

clean:
	rm -rf "$(BUILD_DIR)"

install: $(BUILD_DIR)
	mkdir -p "$(DATA_DIR)"
	for ext in in out ans; do \
		for f in "$(BUILD_DIR)"/*.$$ext; do \
			[ -e "$$f" ] || continue; \
			cp "$$f" "$(DATA_DIR)/"; \
		done; \
	done

uninstall:
	rm -rf "$(DATA_DIR)"