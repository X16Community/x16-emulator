SHARED_INCDIR = ../../asminc
INCLUDES = $(wildcard *.inc) $(wildcard $(SHARED_INCDIR)/*.inc)

PRG_C816 = build/ticktests_c816.prg
PRG_C02 = build/ticktests_c02.prg

CA65_ARGS = -I$(SHARED_INCDIR) -tnone -g --warnings-as-errors --merge-scopes --feature underline_in_numbers --feature string_escapes --feature org_per_seg --verbose

LD65_ARGS = -Ln $@.sym -m $@.map -C mem.cfg

.PHONY: all
all: build

.PHONY: build
build: build-c816 build-c02

build/ticktests_c816.o: ticktests_c816.s $(INCLUDES)
	@mkdir -p build
	ca65 $(CA65_ARGS) --cpu 65816 -o $@ $<

build/ticktests_c02.o: ticktests_c02.s $(INCLUDES)
	@mkdir -p build
	ca65 $(CA65_ARGS) -DBUILD_65C02=1 --cpu W65C02 -o $@ $<

$(PRG_C816): build/ticktests_c816.o mem.cfg
	ld65 $(LD65_ARGS) -o $@ $<

$(PRG_C02): build/ticktests_c02.o mem.cfg
	ld65 $(LD65_ARGS) -o $@ $<

.PHONY: build-c816
build-c816: $(PRG_C816)

.PHONY: build-c02
build-c02: $(PRG_C02)

.PHONY: clean
clean:
	rm -rfv build
