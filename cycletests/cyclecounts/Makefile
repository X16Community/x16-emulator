X16_EMU_ROOT = ../..
X16_EMU_EXE ?= $(X16_EMU_ROOT)/build/x16emu
X16_ROM_BIN ?= $(X16_EMU_ROOT)/../x16-rom/build/x16/rom.bin

SOURCES		= $(wildcard src/*.s)
INCLUDES	= $(wildcard ../asminc/*.inc) $(wildcard src/*.inc)
OBJECTS		= $(patsubst src/%.s,build/%.o,$(SOURCES))
PRG			= build/cyclecounts.prg
ASMFLAGS	= -I../asminc -tnone -g --cpu 65816 --warnings-as-errors --merge-scopes --feature underline_in_numbers --feature string_escapes --feature org_per_seg --verbose

DEPS		= build/bashdr.o build/init.o mem.cfg $(INCLUDES)

.PHONY: all
all: build

build/%.o: src/%.s $(INCLUDES)
	@mkdir -p build
	ca65 $(ASMFLAGS) -o $@ $<

$(PRG): $(OBJECTS) $(DEPS)
	ld65 -Ln $@.sym -m $@.map -C mem.cfg -o $@ $(filter %.o,$^)
	@./md5.sh $@

.PHONY: build
build: $(PRG)

.PHONY: clean
clean:
	rm -rfv build/

.PHONY: x16emu
x16emu:
	$(MAKE) -C $(X16_EMU_ROOT) -j$(shell nproc) ARGS=

RUN_ARGS = $(shell [[ -e "$(X16_ROM_BIN)" ]] && echo -n -rom $(X16_ROM_BIN)) -fsroot files/ -prg $(PRG) $(shell [[ -n $$DEBUG ]] && echo -debug $$(rg "\\b$$DEBUG\\b" $(PRG).sym | head -1 | cut -d' ' -f2))

.PHONY: run-c02
run-c02: $(PRG) x16emu
	@mkdir -p files/
	$(X16_EMU_EXE) $(RUN_ARGS) -rockwell -c02 -run $(ARGS)

.PHONY: run-c816
run-c816: $(PRG) x16emu
	@mkdir -p files/
	$(X16_EMU_EXE) $(RUN_ARGS) -c816 -run $(ARGS)

.PHONY: force
force:

EMU_HEADERS = $(wildcard $(X16_EMU_ROOT)/src/*.h) $(wildcard $(X16_EMU_ROOT)/src/cpu/*.h)
build/bincompare: bincompare.c $(EMU_HEADERS)
	@mkdir -p build
	gcc -I$(X16_EMU_ROOT)/src -std=gnu23 -D_GNU_SOURCE -Wall -Wextra -Werror -Wno-unused-parameter -Wno-error=unused-label -Wno-pointer-sign -g -Og -o $@ $<

.PHONY: build-bincompare
build-bincompare: build/bincompare

.PHONY: bincompare
bincompare: build/bincompare $(PRG)
	@./build/bincompare $(ARGS)

.PHONY: bincompare-c816
bincompare-c816: bincompare

.PHONY: bincompare-c02
bincompare-c02: build/bincompare $(PRG)
	@./build/bincompare -c02 $(ARGS)


.PHONY: debug-bincompare
debug-bincompare: build/bincompare
	gdb $(shell [[ $$TERM == dumb ]] || echo -n '-tui') $<
