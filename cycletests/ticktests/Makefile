X16_EMU_ROOT = ../..

SOURCES = ticktests.c
X16SOURCES = $(X16_EMU_ROOT)/src/disasm.c
OBJECTS = $(patsubst %.c,build/%.o,$(SOURCES)) $(patsubst $(X16_EMU_ROOT)/src/%.c,build/%.o,$(X16SOURCES))
INCLUDES = $(wildcard $(X16_EMU_ROOT)/src/cpu/*.h) $(wildcard $(X16_EMU_ROOT)/src/cpu/*.c) $(wildcard $(X16_EMU_ROOT)/src/*.h)
CFLAGS = -I$(X16_EMU_ROOT)/src -I$(X16_EMU_ROOT)/src/cpu -std=gnu23 -D_GNU_SOURCE -g -Og -Wall -Wextra -Werror -Wno-unused-parameter -Wno-error=unused-function
EXE = build/ticktests

.PHONY: all
all: build

build/%.o: %.c $(INCLUDES) x16emu
	@mkdir -p build/
	gcc $(CFLAGS) -o $@ -c $<

build/%.o: $(X16_EMU_ROOT)/src/%.c
	@mkdir -p build/
	gcc $(CFLAGS) -I./fake_sdl -Wno-discarded-qualifiers -o $@ -c $<

$(EXE): $(OBJECTS)
	gcc $(CFLAGS) -o $@ $(filter %.o,$^)

.PHONY: x16emu
x16emu:
	$(MAKE) -C $(X16_EMU_ROOT) -j$(shell nproc) ARGS=

.PHONY: build
build: $(EXE)

.PHONY: build-asm
build-asm:
	$(MAKE) -C asm

.PHONY: run
run: $(EXE) build-asm
	@./$(EXE) $(ARGS)

.PHONY: clean
clean:
	rm -rfv build/

.PHONY: clean-all
clean-all:
	$(MAKE) -C $(X16_EMU_ROOT) clean
	$(MAKE) -C asm clean
	$(MAKE) clean

.PHONY: debug
debug: $(EXE) build-asm
	gdb $(shell [[ $$TERM = DUMB ]] || echo '-tui') --args $(EXE)

.PHONY: valgrind
valgrind: $(EXE) build-asm
	valgrind --leak-check=full --track-origins=yes $(VGARGS) $<
