# ===== Config básica =====
ifeq ($(OS),Windows_NT)
  EXEEXT := .exe
else
  EXEEXT :=
endif

CXX ?= g++
BUILD ?= debug
OUT ?= gantt.svg

BINDIR := bin
TARGET := $(BINDIR)/simulador$(EXEEXT)

# todos .cpp na raiz e em src/
SRCS := $(wildcard *.cpp) $(wildcard src/*.cpp)

# flags
CXXFLAGS_COMMON := -std=gnu++17 -Wall -Wextra -Wpedantic -DGANTT_OUTPUT_FILE=\"$(OUT)\"
ifeq ($(BUILD),release)
  CXXFLAGS := $(CXXFLAGS_COMMON) -O2 -DNDEBUG
else
  CXXFLAGS := $(CXXFLAGS_COMMON) -O0 -g3
endif

LDFLAGS :=

.PHONY: all debug release run step clean help

all: $(TARGET)

debug:
	@$(MAKE) --no-print-directory BUILD=debug all

release:
	@$(MAKE) --no-print-directory BUILD=release all

$(TARGET): $(SRCS)
	@mkdir -p $(BINDIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

run: $(TARGET)
	@echo ">> Rodando com config_exemplo.txt"
	@$(TARGET) --config config_exemplo.txt

step: $(TARGET)
	@echo ">> Rodando em passo-a-passo"
	@$(TARGET) --config config_exemplo.txt --mode step

clean:
ifeq ($(OS),Windows_NT)
	@if exist bin rmdir /S /Q bin
else
	@rm -rf bin
endif

help:
	@echo "Alvos: make | make release | make run | make step | make clean"
	@echo "Vars:  BUILD=debug|release  OUT=gantt.svg  CXX=g++|clang++"
