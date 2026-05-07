# ============================================================================
# VM Build System
# ============================================================================
# Usage:
#   make              Build the VM binary (debug)
#   make release      Build the VM binary (optimized)
#   make run          Build and run the VM
#   make run ARGS="..."  Build and run with arguments
#   make test         Build and run all tests
#   make clean        Remove build artifacts
#   make distclean    Remove build artifacts and generated files
#   make info         Show build configuration
#   make help         Show this help
# ============================================================================

# ─── Configuration ──────────────────────────────────────────────────────────

CC          := gcc
CSTD        := c11
PREFIX      := /usr/local
BUILD_DIR   := build
BIN_DIR     := $(BUILD_DIR)/bin
OBJ_DIR     := $(BUILD_DIR)/obj
DEP_DIR     := $(BUILD_DIR)/dep

# ─── Source Discovery ───────────────────────────────────────────────────────

# Main entry point + all library sources (excluding plugin/ which are standalone)
MAIN_SRC    := vm.c
LIB_SRCS    := $(shell find src -name '*.c' -not -path 'src/plugin/*' 2>/dev/null)
TEST_SRCS   := $(shell find tests -name '*.c' 2>/dev/null)

# Object files — library only (no main) for linking tests
LIB_OBJS    := $(patsubst %.c,$(OBJ_DIR)/%.o,$(LIB_SRCS))
MAIN_OBJ    := $(patsubst %.c,$(OBJ_DIR)/%.o,$(MAIN_SRC))
ALL_OBJS    := $(MAIN_OBJ) $(LIB_OBJS)
DEPS        := $(patsubst %.c,$(DEP_DIR)/%.d,$(MAIN_SRC) $(LIB_SRCS))
TEST_BINS   := $(patsubst tests/%.c,$(BIN_DIR)/test_%,$(TEST_SRCS))

# ─── Binary ─────────────────────────────────────────────────────────────────

BIN         := $(BIN_DIR)/vm

# ─── Include Paths ─────────────────────────────────────────────────────────

INCLUDES    := -I./include -I./src

# ─── Library Flags ─────────────────────────────────────────────────────────

LIBS        := -ldl -lm

# ─── Compiler Flags ────────────────────────────────────────────────────────

CFLAGS      := -std=$(CSTD) -Wall -Wextra -Wpedantic
CFLAGS      += -Wshadow -Wconversion -Wsign-compare -Wmissing-prototypes
CFLAGS      += -Wstrict-prototypes -Wredundant-decls
CFLAGS      += $(INCLUDES)

# Dependency generation
DEPFLAGS    = -MT $@ -MMD -MP -MF $(DEP_DIR)/$*.d

# Debug flags (default)
CFLAGS_DBG  := $(CFLAGS) -g -O0 -DDEBUG
LDFLAGS_DBG := -g

# Release flags
CFLAGS_REL  := $(CFLAGS) -O3 -DNDEBUG -march=native -flto
LDFLAGS_REL := -O3 -flto

# Current mode
MODE        ?= debug
CFLAGS_CUR  := $(CFLAGS_DBG)
LDFLAGS_CUR := $(LDFLAGS_DBG)

ifeq ($(MODE),release)
  CFLAGS_CUR  := $(CFLAGS_REL)
  LDFLAGS_CUR := $(LDFLAGS_REL)
endif

# ─── Colors ─────────────────────────────────────────────────────────────────

GREEN       := \033[0;32m
YELLOW      := \033[0;33m
CYAN        := \033[0;36m
RED         := \033[0;31m
BOLD        := \033[1m
RESET       := \033[0m

# ─── Phony Targets ──────────────────────────────────────────────────────────

.PHONY: all build release run test clean distclean info help

# ─── Default Target ─────────────────────────────────────────────────────────

all: build

# ─── Help ───────────────────────────────────────────────────────────────────

help:
	@echo "$(BOLD)VM Build System$(RESET)"
	@echo ""
	@echo "$(BOLD)Build:$(RESET)"
	@echo "  make              Build VM binary (debug)"
	@echo "  make release      Build VM binary (release, optimized)"
	@echo "  make MODE=release Build with release flags"
	@echo ""
	@echo "$(BOLD)Run:$(RESET)"
	@echo "  make run          Build and run the VM"
	@echo "  make run ARGS=\"...\"  Run with arguments"
	@echo ""
	@echo "$(BOLD)Test:$(RESET)"
	@echo "  make test         Build and run all tests"
	@echo ""
	@echo "$(BOLD)Clean:$(RESET)"
	@echo "  make clean        Remove build artifacts"
	@echo "  make distclean    Remove build and generated files"
	@echo ""
	@echo "$(BOLD)Other:$(RESET)"
	@echo "  make info         Show build configuration"
	@echo "  make help         Show this message"

# ─── Build ──────────────────────────────────────────────────────────────────

build: $(BIN)
	@printf "$(GREEN)$(BOLD)    Finished$(RESET) $(MODE) target\n"

# Compile .c to .o with automatic dependency tracking
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@) $(dir $(DEP_DIR)/$*.d)
	@printf "$(CYAN)   Compiling$(RESET) %s\n" $<
	@$(CC) $(CFLAGS_CUR) $(DEPFLAGS) -c $< -o $@

# Link the VM binary
$(BIN): $(MAIN_OBJ) $(LIB_OBJS)
	@mkdir -p $(dir $@)
	@printf "$(CYAN)    Linking$(RESET) $(notdir $@)\n"
	@$(CC) $(LDFLAGS_CUR) $^ -o $@ $(LIBS)

# ─── Release ────────────────────────────────────────────────────────────────

release:
	@$(MAKE) build MODE=release

# ─── Run ────────────────────────────────────────────────────────────────────

ARGS ?=
run: $(BIN)
	@printf "$(GREEN)$(BOLD)     Running$(RESET) $(BIN) $(ARGS)\n"
	@$(BIN) $(ARGS)

# ─── Test ───────────────────────────────────────────────────────────────────

test: $(TEST_BINS)
	@printf "\n$(BOLD)$(YELLOW)  Running Tests$(RESET)\n"
	@printf "$(BOLD)$(YELLOW)  ─────────────────────────────────$(RESET)\n"
	@export PASSED=0; export FAILED=0; export TOTAL=0; \
	for bin in $(TEST_BINS); do \
		TOTAL=$$((TOTAL + 1)); \
		name=$$(basename $$bin); \
		if $$bin > /dev/null 2>&1; then \
			printf "$(GREEN)    PASS$(RESET) %s\n" $$name; \
			PASSED=$$((PASSED + 1)); \
		else \
			$$bin; \
			printf "$(RED)    FAIL$(RESET) %s\n" $$name; \
			FAILED=$$((FAILED + 1)); \
		fi; \
	done; \
	printf "$(BOLD)$(YELLOW)  ─────────────────────────────────$(RESET)\n"; \
	if [ $$FAILED -eq 0 ]; then \
		printf "$(GREEN)$(BOLD)    OK$(RESET) $$PASSED/$$TOTAL tests passed\n"; \
	else \
		printf "$(RED)$(BOLD)  FAILED$(RESET) $$FAILED/$$TOTAL tests failed\n"; \
		exit 1; \
	fi

# Build individual test binaries
$(BIN_DIR)/test_%: tests/%.c $(LIB_OBJS)
	@mkdir -p $(dir $@)
	@printf "$(CYAN)   Compiling$(RESET) $<\n"
	@$(CC) $(CFLAGS_CUR) $< $(filter %.o,$^) -o $@ $(LIBS)

# ─── TUI Debugger ────────────────────────────────────────────────────────────

TUI_SRC     := src/plugin/tui.c
TUI_BIN     := $(BIN_DIR)/tui
TUI_OBJ     := $(OBJ_DIR)/src/plugin/tui.o

$(TUI_BIN): $(TUI_SRC) $(LIB_OBJS)
	@mkdir -p $(dir $@) $(dir $(TUI_OBJ))
	@printf "$(CYAN)   Compiling$(RESET) $<\n"
	@$(CC) $(CFLAGS_CUR) -c $< -o $(TUI_OBJ)
	@printf "$(CYAN)    Linking$(RESET) $(notdir $@)\n"
	@$(CC) $(LDFLAGS_CUR) $(LIB_OBJS) $(TUI_OBJ) -o $@ $(LIBS) -lncursesw

tui: $(TUI_BIN)
	@printf "$(GREEN)$(BOLD)    Finished$(RESET) tui debugger\n"

run-tui: $(TUI_BIN)
	@$(TUI_BIN) $(ARGS)

.PHONY: tui run-tui

# ─── Clean ──────────────────────────────────────────────────────────────────

clean:
	@printf "$(YELLOW)    Cleaning$(RESET) build directory\n"
	@rm -rf $(BUILD_DIR)
	@printf "$(GREEN)$(BOLD)     Done$(RESET)\n"

distclean: clean
	@printf "$(YELLOW)  Distclean$(RESET) removing generated files\n"
	@rm -f *.bc *.bin *.out
	@find . -name '*.gcno' -delete 2>/dev/null
	@find . -name '*.gcda' -delete 2>/dev/null
	@printf "$(GREEN)$(BOLD)     Done$(RESET)\n"

# ─── Info ───────────────────────────────────────────────────────────────────

info:
	@printf "$(BOLD)Build Configuration$(RESET)\n"
	@printf "$(BOLD)$(YELLOW)  ─────────────────────────────────$(RESET)\n"
	@printf "  CC:          $(CC)\n"
	@printf "  CSTD:        $(CSTD)\n"
	@printf "  MODE:        $(MODE)\n"
	@printf "  CFLAGS:      $(CFLAGS_CUR)\n"
	@printf "  LDFLAGS:     $(LDFLAGS_CUR)\n"
	@printf "  INCLUDES:    $(INCLUDES)\n"
	@printf "  LIBS:        $(LIBS)\n"
	@printf "  PREFIX:      $(PREFIX)\n"
	@printf "  BUILD_DIR:   $(BUILD_DIR)\n"
	@printf "  BIN:         $(BIN)\n"
	@printf "$(BOLD)$(YELLOW)  ─────────────────────────────────$(RESET)\n"
	@printf "  Sources:     $(words $(LIB_SRCS)) library files\n"
	@printf "  Main:        $(MAIN_SRC)\n"
	@printf "  Tests:       $(words $(TEST_SRCS)) files\n"
	@printf "$(BOLD)$(YELLOW)  ─────────────────────────────────$(RESET)\n"

# ─── Include Dependencies ───────────────────────────────────────────────────

-include $(wildcard $(DEP_DIR)/**/*.d)
