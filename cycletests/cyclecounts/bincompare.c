// Cycle accuracy tests for Commander X16 Emulator
// Copyright (c) 2026 Catharine Manning
// All rights reserved. License: 2-clause BSD

#ifndef _GNU_SOURCE
#  define _GNU_SOURCE
#endif

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ != 202311L
#  error "C23 is required"
#endif

#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <stdint.h>

#include "cpu/mnemonics.h"

#define zalloc(SZ) calloc(SZ, 1)

#define log(MSG, ARGS...)                       \
    do {                                        \
        fprintf(stderr, MSG, ##ARGS);           \
    } while (0)

#define logln(MSG, ARGS...) \
    log(MSG "\n", ##ARGS)

#define errorln(MSG, ARGS...) \
    logln("%s:%d: " MSG, __FILE__, __LINE__, ##ARGS)

#define errnoln(MSG, ARGS...) \
    errorln(MSG ": %s - %s", ##ARGS, strerrorname_np(errno), strerror(errno))

#define must(EXPR, MSG, ARGS...)                                        \
    ({                                                                  \
        __auto_type _RES = (EXPR);                                      \
        if ((intptr_t)_RES < 0) {                                       \
            errorln("%s: "MSG, #EXPR, ##ARGS);                          \
            exit(1);                                                    \
        }                                                               \
        _RES;                                                           \
    })

#define musterrno(EXPR)                                                 \
    ({                                                                  \
        __auto_type _RES = (EXPR);                                      \
        if ((intptr_t)_RES < 0) {                                       \
            errnoln("%s", #EXPR);                                       \
            exit(1);                                                    \
        }                                                               \
        _RES;                                                           \
    })

#define tryerrno(EXPR)                                                  \
    ({                                                                  \
        __auto_type _RES = (EXPR);                                      \
        if ((intptr_t)_RES < 0) {                                       \
            errnoln("%s", #EXPR);                                       \
            return (ssize_t)_RES;                                       \
        }                                                               \
        _RES;                                                           \
    })

#define try(EXPR, MSG, ARGS...)                                         \
    ({                                                                  \
        __auto_type _RES = (EXPR);                                      \
        if ((intptr_t)_RES < 0) {                                       \
            errorln("%s: " MSG, #EXPR, ##ARGS);                         \
            return (ssize_t)_RES;                                       \
        }                                                               \
        _RES;                                                           \
    })

#define fail(MSG, ARGS...) \
    do { errorln("FATAL: " MSG, ##ARGS); exit(1); } while (0)

#define failerrno(MSG, ARGS...) \
    do { errnoln("FATAL: " MSG, ##ARGS); exit(1); } while (0)

#ifdef assert
#undef assert
#endif
#define assert(EXPR) \
    do { if (!(EXPR)) { errorln("ASSERT FAILED: %s", #EXPR); exit(1); } } while (0)

struct binfile {
    int fd;
    size_t size;
    uint8_t const *bin;
};

static int openbin(char const *fname, struct binfile *bf) {
    bf->fd = tryerrno(open(fname, O_RDONLY));
    struct stat st;
    tryerrno(fstat(bf->fd, &st));
    bf->size = st.st_size;
    bf->bin = tryerrno(mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, bf->fd, 0));
    return 0;
}

enum TEST_KIND {
    TK_65C02 = 1, // start at one bc we use these for size indexing and size 0 is whole file
    TK_65816_NATIVE,
    TK_65816_EMU,
    TK_END,
};

#define SIGNATURE_LEN 16 // 16-byte X16 signature from beginning of ROM image
#define MD5SUM_LEN 16 // 16-byte MD5 sum of the prg file
#define SIZES_OFFSET (SIGNATURE_LEN + MD5SUM_LEN)
#define HEADER_LEN (SIZES_OFFSET + 12) // signature + git rev + 4 3-byte lengths

uint32_t extract_len(struct binfile *bf, size_t test_kind) {
    size_t size_off = test_kind * 3;
    assert(bf->size >= SIZES_OFFSET + size_off + 3);
    union {
        uint32_t i;
        uint8_t b[3];
    } ret = {.i = 0 };
    ret.b[0] = bf->bin[SIZES_OFFSET+size_off];
    ret.b[1] = bf->bin[SIZES_OFFSET+size_off+1];
    ret.b[2] = bf->bin[SIZES_OFFSET+size_off+2];
    return ret.i;
}


static char const *disasm(uint16_t pc);

static char const *const default_timings_c816_bin = "TIMINGS_C816.BIN";
static char const *const default_timings_c02_bin = "TIMINGS_C02.BIN";
static char const *const default_prg_path = "./build/cyclecounts.prg";

static char const *argv0 = "";
static char hwfile[256] = "";
static char emufile[256] = "";
static char prgfile[256] = "";
static char symfile[256] = "";
static bool biglog = false;
static bool c02mode = false;
static bool force_literal = false;

static uint8_t RAM[0x10000];

__attribute__((noreturn))
static void usage(int exitcode) {
    logln("usage: %s", argv0);
    logln("\t-emu  PATH\tpath to the timings file generated by the emulator. Default: ./files/%1$s\n"
          "\t          \t\tIf a directory is given, %1$s is assumed to be inside (or %2$s with -c02)",
          default_timings_c816_bin, default_timings_c02_bin);
    logln("\t-hw   PATH\tpath to the timings file generated by the X16 hardware. Default: ./cpu_results/%1$s\n"
          "\t          \t\tIf a directory is given, %1$s is assumed to be inside (or %2$s with -c02)",
          default_timings_c816_bin, default_timings_c02_bin);
    logln("\t-c02      \tdefault filename is %s instead of %s", default_timings_c02_bin, default_timings_c816_bin);
    logln("\t-prog PATH\tpath to compiled .PRG file. Default: %s", default_prg_path);
    logln("\t-biglog   \ton successful match log, all recorded instructions and their cycle timings");
    logln("\t-literal  \tforce a literal binary match of timings data, even if ROM signatures differ");
    logln("\t-help     \tdisplay this message");
    exit(exitcode);
}

static bool stringarg(int *argc, char ***argv, char *flag, char *out, size_t blen) {
    if (!strcmp(**argv, flag)) {
        (*argc)--;
        (*argv)++;
        if (*argc == 0 || ***argv == '-') {
            usage(1);
        }
        strncpy(out, **argv, blen);
        if (out[blen-1] != '\0') fail("string too long: \"%s\"", **argv);
        (*argc)--;
        (*argv)++;
        return true;
    }
    return false;
}

static bool flagarg(int *argc, char ***argv, char *flag, bool *out) {
    bool match = false;
    if (!strcmp(**argv, flag)) {
        *out = true;
        match = true;
    }
    else if (!strncmp(**argv, "-no", 3) && !strcmp(**argv + 3, flag)) {
        *out = false;
        match = true;
    }
    if (match) {
        (*argc)--;
        (*argv)++;
    }
    return match;
}

static void fixup_path(char *path, size_t pmax) {
    if (pmax < 2) fail("path buffer is too small to fit any path: pmax=%zu", pmax);
    if (path[0] == '~') {
        // don't try to handle anything but the current user's homedir
        if (path[1] && path[1] != '/') return;
        char *home = getenv("HOME");
        if (!home || !*home) fail("HOME is not set");
        size_t homelen = strlen(home);
        size_t pathlen = strnlen(path, pmax);
        if (homelen + pathlen + 1 >= pmax) fail("path too long: \"%s%s\"", home, path+1);
        // move path except for the leading ~ forward to the end of where the HOME path will go
        memmove(path + homelen, path + 1, pathlen); // NB pathlen does not include nul, but we're
                                                    // dropping the ~ so the nul wil be copied
        memcpy(path, home, homelen); // and here the nul in HOME will be dropped
    }
}

static void maybe_append_timings_file(char *path, size_t pmax) {
    struct stat st;
    if (stat(path, &st) < 0)
        failerrno("can't stat path: %s", path);

    if (!(st.st_mode & S_IFDIR)) return;

    char const *filename = c02mode ? default_timings_c02_bin : default_timings_c816_bin;
    size_t pathlen = strnlen(path, pmax);
    size_t filelen = strlen(filename);
    if (pathlen < pmax && path[pathlen-1] != '/')
        path[pathlen++] = '/';
    if (pathlen + filelen >= pmax) {
        if (pathlen == pmax) fail("path too long %.*s.../%s", (int)pathlen, path, filename);
        else fail("path too long %s%s", path, filename);
    }
    memcpy(path+pathlen, filename, filelen+1);
}

static ssize_t a16_i16_pc = -1;
static ssize_t a8_i16_pc = -1;
static ssize_t a16_i8_pc = -1;

#define A16_I16_LABEL ".test_c816_16bit"
#define A16_I8_LABEL ".test_a16_i8"
#define A8_I16_LABEL ".test_a8_i16"

static void find_magic_pcs(struct binfile *symbin) {
    char *p = NULL;
    if ((p = memmem(symbin->bin, symbin->size, A16_I16_LABEL, strlen(A16_I16_LABEL)))) {
        p-=7;
        a16_i16_pc = strtol(p, NULL, 16);
        errno = 0;
    }
    if ((p = memmem(symbin->bin, symbin->size, A16_I8_LABEL, strlen(A16_I8_LABEL)))) {
        p-=7;
        a16_i8_pc = strtol(p, NULL, 16);
        errno = 0;
    }
    if ((p = memmem(symbin->bin, symbin->size, A8_I16_LABEL, strlen(A8_I16_LABEL)))) {
        p-=7;
        a8_i16_pc = strtol(p, NULL, 16);
        errno = 0;
    }
    // logln("a16_i16_pc: %lX, a16_i8_pc: %lX, a8_i16_pc: %lX", a16_i16_pc, a16_i8_pc, a8_i16_pc);
    if (a16_i8_pc <= a16_i16_pc || a8_i16_pc <= a16_i8_pc) {
        fail("Couldn't find the labels for changing register widths");
    }
}

static enum TEST_KIND test_kind;

int main(int argc, char **argv) {
    argv0 = argv[0];
    argc--;
    argv++;

    biglog = getenv("BIGLOG") && *getenv("BIGLOG") && *getenv("BIGLOG") != '0';
    while (argc) {
        if (!strcmp(argv[0], "-help")) usage(0);
        if (flagarg(&argc, &argv, "-biglog", &biglog)) continue;
        if (flagarg(&argc, &argv, "-c02", &c02mode)) continue;
        if (flagarg(&argc, &argv, "-literal", &force_literal)) continue;
        if (stringarg(&argc, &argv, "-emu", emufile, sizeof(emufile))) continue;
        if (stringarg(&argc, &argv, "-hw", hwfile, sizeof(hwfile))) continue;
        logln("unrecognized flag: %s", argv[0]);
        usage(1);
    }


    if (hwfile[0] == '\0') {
        strcpy(hwfile, "./cpu_results/");
    }
    if (emufile[0] == '\0') {
        strcpy(emufile, "./files/");
    }
    if (prgfile[0] == '\0') {
        strcpy(prgfile, default_prg_path);
    }

    fixup_path(hwfile, sizeof(hwfile));
    fixup_path(emufile, sizeof(emufile));
    fixup_path(prgfile, sizeof(prgfile));
    size_t max_sym_len = sizeof(prgfile) - strlen(".sym") - 1;
    if (max_sym_len >= sizeof(symfile)) fail("path too long: %s.sym", prgfile);
    snprintf(symfile, sizeof(symfile), "%.*s.sym", (int)max_sym_len, prgfile);

    maybe_append_timings_file(hwfile, sizeof(hwfile));
    maybe_append_timings_file(emufile, sizeof(hwfile));

    logln("emu file: %s", emufile);
    logln("hw file:  %s", hwfile);
    logln("prg file: %s", prgfile);
    logln("sym file: %s", symfile);

    struct binfile hwbin;
    must(openbin(hwfile, &hwbin), "Failed to open %s", hwfile);
    struct binfile emubin;
    must(openbin(emufile, &emubin), "Failed to open %s", emufile);

    struct binfile prgbin;
    must(openbin(prgfile, &prgbin), "Failed to open %s", prgfile);
    struct binfile symbin;
    must(openbin(symfile, &symbin), "Failed to open %s", symfile);
    // TODO check the modify times maybe?

    find_magic_pcs(&symbin);

    // init RAM
    {
        uint16_t prgload = *(uint16_t*)prgbin.bin;
        if (prgbin.size - 2 > sizeof(RAM) - prgload) fail("PRG overruns memory");
        memcpy(RAM+prgload, prgbin.bin+2, prgbin.size - 2);
    }

    if (hwbin.size != emubin.size) {
        fail("sizes don't match: hwbin.size = %zu, emubin.size = %zu", hwbin.size, emubin.size);
    }

    if (hwbin.size < HEADER_LEN) {
        fail("binfiles are not large enough for the header");
    }

    bool literal_compare = true;

    if (memcmp(hwbin.bin, emubin.bin, 16) || memcmp(hwbin.bin + 8, "MIST\0\0\0\0", 8)) {
        logln("WARNING: files were generated by different ROM versions or have invalid signatures:\n"
              "         hw sig: %.16s, emu sig: %.16s", hwbin.bin, emubin.bin);
        if (!force_literal) {
            literal_compare = false;
            logln("=== Timing data comparison may have invalid results");
        }

    }

    if (memcmp(hwbin.bin+SIGNATURE_LEN, emubin.bin+SIGNATURE_LEN, 16)) {
        fail("timings files were generated by PRG with different MD5 sums");
    }

    bool disasm_is_possible = true;
    if (prgbin.size < 16 || memcmp(hwbin.bin+SIGNATURE_LEN, prgbin.bin+prgbin.size-16, 16)) {
        disasm_is_possible = false;
        logln("WARNING: the MD5 in %s does not match the generated timings files. Disassembled output will not be possible.",
              prgfile);
        if (biglog) {
            logln("         `-biglog' has been disabled");
            biglog = false;
        }
    }

    if ((hwbin.size - HEADER_LEN) % 3 != 0) {
        fail("timings buffer size is bad: %zu - must be multiple of 3 bytes", hwbin.size - HEADER_LEN);
    }

    uint32_t const total_hwlen = extract_len(&hwbin, 0);
    uint32_t const total_emulen = extract_len(&emubin, 0);
    if (total_hwlen != hwbin.size-HEADER_LEN || total_emulen != emubin.size-HEADER_LEN) {
        fail("lengths in blob don't match: hwlen = %u, hwbin.size = %zu, emulen = %u, emubin.size = %zu",
             total_hwlen, hwbin.size-HEADER_LEN, total_emulen, emubin.size-HEADER_LEN);
    }

    uint32_t len_sum = 0;
    for (enum TEST_KIND tk = TK_65C02; tk < TK_END; tk++) {
        uint32_t hwlen = extract_len(&hwbin, tk);
        uint32_t emulen = extract_len(&emubin, tk);
        if (hwlen != emulen) {
            log("FATAL: ");
            if (tk == TK_65C02) log("65C02 timing ");
            else if (tk == TK_65816_NATIVE) log("65816 native timing ");
            else log("65816 emu timing ");
            logln("lengths don't match: hwlen = %u, emulen = %u", hwlen, emulen);
            exit(1);
        }
        len_sum += hwlen;
    }

    logln("FILE LENGTH: %u, 65C02: %u, 65816 NATIVE: %u, 65816 EMU: %u",
          total_hwlen, extract_len(&hwbin, TK_65C02), extract_len(&hwbin, TK_65816_NATIVE), extract_len(&hwbin, TK_65816_EMU));
    if (len_sum != total_hwlen) {
        fail("Section lengths don't sum to the total length!");
    }


    int num_errors = 0;
    size_t num_matches = 0;

    if (memcmp(&hwbin.bin[HEADER_LEN], &emubin.bin[HEADER_LEN], total_hwlen) == 0) {
        num_matches += total_hwlen / 3;
    }
    else {
        if (!literal_compare)
            logln("=== Literal compare failed. Retrying with adjusted timings to account for differing ROM versions");
        uint32_t previous_section_len = HEADER_LEN;
        for (test_kind = TK_65C02; test_kind < TK_END; test_kind++) {
            uint32_t this_section_len = extract_len(&hwbin, test_kind);
            size_t section_start = previous_section_len;
            size_t section_end = previous_section_len + this_section_len;
            previous_section_len += this_section_len;
            uint8_t hw_adjustment = hwbin.bin[section_start] - 2;
            // if we're comparing literally, then the hw version is the true adjustment
            uint8_t emu_adjustment = literal_compare ? hw_adjustment : emubin.bin[section_start] - 2;
            for (size_t n = section_start; n < section_end; n+=3) {
                uint8_t hwcycles = hwbin.bin[n] - hw_adjustment;
                uint8_t emucycles = emubin.bin[n] - emu_adjustment;
                uint16_t hwpc = *(uint16_t*)&hwbin.bin[n+1];
                uint16_t emupc = *(uint16_t*)&emubin.bin[n+1];
                if (hwpc == emupc && hwcycles == emucycles) num_matches++;
                else if (++num_errors < 16) {
                    if (hwpc == emupc) {
                        logln("Timing mismatch at index %zu: PC=%04hX: HW = %02hhX, EMU = %02hhX, OPCODE = %02hhX",
                              (n-HEADER_LEN)/3, hwpc, hwcycles, emucycles, RAM[hwpc]);
                        if (disasm_is_possible) logln("\t%s", disasm(hwpc));
                    }
                    else {
                        logln("Timing and PC mismatch at byte index %zu:", (n-HEADER_LEN)/3);
                        log("\tHW  PC = %04hX, timing = %02hhX", hwpc, hwcycles);
                        if (disasm_is_possible) log(" -- %s", disasm(hwpc));
                        logln("");

                        logln("\tEMU PC = %04hX, timing = %02hhX", emupc, emucycles);
                        if (disasm_is_possible) log(" -- %s", disasm(emupc));
                        logln("");
                    }
                }
                else if (num_errors == 16)
                    logln("Too many errors. No more will be logged.");
            }
        }
    }
    logln("%zu timings matched, %d had errors", num_matches, num_errors);

    if (biglog) {
        if (num_errors > 0)
            logln("not doing biglog because there were mismatches");
        else {
            uint32_t previous_section_len = HEADER_LEN;
            for (test_kind = TK_65C02; test_kind < TK_END; test_kind++) {
                uint32_t this_section_len = extract_len(&hwbin, test_kind);
                size_t section_start = previous_section_len;
                size_t section_end = previous_section_len + this_section_len;
                previous_section_len += this_section_len;

                // First timed instruction is nop, which is 2 cycles. The recorded timing less 2 gives us
                // the offset to subtract for every timing
                uint8_t timing_adjust = hwbin.bin[section_start] - 2;

                uint16_t logsize_pc = 0;
                for (size_t n = section_start; n < section_end; n += 3) {
                    uint16_t pc = *(uint16_t*)&hwbin.bin[n+1];
                    if (logsize_pc == 0 && test_kind == TK_65C02) {
                        logln("\n=== 65C02 ===\n");
                        logsize_pc = 1;
                    }
                    else if (logsize_pc == 0 && test_kind == TK_65816_EMU) {
                        logln("\n=== 65816 EMULATION ===\n");
                        logsize_pc = 1;
                    }
                    else if (test_kind == TK_65816_NATIVE) {
                        if (pc < a16_i16_pc && logsize_pc == 0) {
                            logln("\n=== 8-BIT MEMORY, 8-BIT INDEX ===\n");
                            logsize_pc = pc;
                        } else if (pc >= a16_i16_pc && logsize_pc < a16_i16_pc) {
                            logln("\n=== 16-BIT MEMORY, 16-BIT INDEX ===\n");
                            logsize_pc = pc;
                        } else if (pc >= a16_i8_pc && logsize_pc < a16_i8_pc) {
                            logln("\n=== 16-BIT MEMORY, 8-BIT INDEX ===\n");
                            logsize_pc = pc;
                        } else if (pc >= a8_i16_pc && logsize_pc < a8_i16_pc) {
                            logln("\n=== 8-BIT MEMORY, 16-BIT INDEX ===\n");
                            logsize_pc = pc;
                        }
                    }
                    uint8_t opcode = RAM[pc];
                    log("PC=%04hX  %-15s%3hhu cyc (OPCODE %02hhX)", pc, disasm(pc), hwbin.bin[n]-timing_adjust, opcode);
                    if (opcode == 0x00 || (opcode == 0x02 && test_kind != TK_65C02)) { // if BRK or COP
                        log(" ;; NB includes handler");
                    }
                    logln("");
                }
            }
        }
        logln("");
    }

    if (num_errors == 0) {
        bool was_65C02_test = extract_len(&hwbin, TK_65C02) != 0;
        bool opcodes_seen[256] = {};
        opcodes_seen[0xDB] = true; // mark STP as tested because we can't test it
        for (size_t n = HEADER_LEN; n < hwbin.size; n += 3) {
            uint16_t pc = *(uint16_t*)&hwbin.bin[n+1];
            uint8_t opcode = RAM[pc];
            opcodes_seen[opcode] = true;
        }
        bool some_missed = false;
        const char **mnemonics = was_65C02_test ? mnemonics_c02 : mnemonics_c816;
        for (size_t n = 0; n < 256; n++) {
            if (!opcodes_seen[n]) {
                some_missed = true;
                int mnemlen = (was_65C02_test && ((uint8_t)n & 7) == 7) ? 4 : 3;
                logln("Opcode %02hhX (%.*s) was not tested", (uint8_t)n, mnemlen, mnemonics[n]);
            }
        }
        if (!some_missed) logln("All 256 opcodes were tested! (except STP :p)");
    }

    return num_errors != 0;
}

uint8_t debug_read6502(uint16_t addr, uint8_t bank, uint8_t x16bank) {
    (void)bank;
    (void)x16bank;
    return RAM[addr];
}

// Copied and adapted from src/disasm.c
// Copyright (c) 2019 Michael Steil
// Modifications (c) 2026 Catharine Manning
// All rights reserved. License: 2-clause BSD

#define FLAG_CARRY     0x01
#define FLAG_ZERO      0x02
#define FLAG_INTERRUPT 0x04
#define FLAG_DECIMAL   0x08
#define FLAG_INDEX_WIDTH 0x10
#define FLAG_MEMORY_WIDTH  0x20
#define FLAG_OVERFLOW  0x40
#define FLAG_SIGN      0x80

#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
static char const *disasm(uint16_t pc) {
    static char line[32] = "";
    static size_t max_line = sizeof(line)-1;
    uint8_t bank = 0;
    uint8_t x16Bank = 0;
    uint8_t opcode = debug_read6502(pc, 0, 0);
    const char *mnemonic = test_kind == TK_65C02 ? mnemonics_c02[opcode] : mnemonics_c816[opcode];

    uint8_t implied_status = 0x30; // a8 i8
    if (test_kind == TK_65816_NATIVE) {
        if (pc >= a8_i16_pc) implied_status = 0x20;
        else if (pc >= a16_i8_pc) implied_status = 0x10;
        else if (pc >= a16_i16_pc) implied_status = 0;
    }

    int isZprel = 0;
    int isRel16 = 0;
    int isYrel = 0;
    int isXrel = 0;
    int isIndirect = 0;
    int isBlockMove = 0;
    int isImmediate = 0;
    int isStackRel = 0;

    if (test_kind != TK_65C02 /*regs.is65c816*/) {
        // Immediate opcodes (65C816)
        switch (opcode) {
            case 0xC2: // rep #imm8
            case 0xE2: // sep #imm8
                isImmediate = 1;
                ;;
            default:
                ;;
        }

        // X relative opcodes (65C816)
        switch (opcode) {
            case 0x1F: // ora long,x
            case 0x3F: // and long,x
            case 0x5F: // eor long,x
            case 0x7F: // adc long,x
            case 0x9F: // sta long,x
            case 0xBF: // lda long,x
            case 0xDF: // cmp long,x
            case 0xFC: // jsr (abs,x)
            case 0xFF: // sbc long,x
                isXrel = 1;
                ;;
            default:
                ;;
        }

        // PER and BRL
        switch (opcode) {
            case 0x62: // per rel16
            case 0x82: // brl rel16
                isRel16 = 1;
            default:
                ;;
        }

        // Y relative opcodes (65C816)
        switch (opcode) {
            case 0x13: // ora (zp,S),Y
            case 0x17: // ora [zp],y
            case 0x33: // and (zp,S),Y
            case 0x37: // and [zp],y
            case 0x53: // eor (zp,S),Y
            case 0x57: // eor [zp],y
            case 0x73: // adc (zp,S),Y
            case 0x77: // adc [zp],y
            case 0x93: // sta (zp,S),Y
            case 0x97: // sta [zp],y
            case 0xB3: // lda (zp,S),Y
            case 0xB7: // lda [zp],y
            case 0xD3: // cmp (zp,S),Y
            case 0xD7: // cmp [zp],y
            case 0xF3: // sbc (zp,S),Y
            case 0xF7: // sbc [zp],y
                isYrel = 1;
                ;;
            default:
                ;;
        }

        // indirect opcodes (65C816)
        switch (opcode) {
            case 0x07: // ora [zp]
            case 0x13: // ora (zp,S),Y
            case 0x17: // ora [zp],y
            case 0x27: // and [zp]
            case 0x33: // and (zp,S),Y
            case 0x37: // and [zp],y
            case 0x47: // eor [zp]
            case 0x53: // eor (zp,S),Y
            case 0x57: // eor [zp],y
            case 0x67: // adc [zp]
            case 0x73: // adc (zp,S),Y
            case 0x77: // adc [zp],y
            case 0x87: // sta [zp]
            case 0x93: // sta (zp,S),Y
            case 0x97: // sta [zp],y
            case 0xA7: // lda [zp]
            case 0xB3: // lda (zp,S),Y
            case 0xB7: // lda [zp],y
            case 0xC7: // cmp [zp]
            case 0xD3: // cmp (zp,S),Y
            case 0xD4: // pei (zp)
            case 0xD7: // cmp [zp],y
            case 0xDC: // jmp [abs]
            case 0xE7: // sbc [zp]
            case 0xF3: // sbc (zp,S),Y
            case 0xF7: // sbc [zp],y
            case 0xFC: // jsr (abs,x)
                isIndirect = 1;
                ;;
            default:
                ;;
        }

        // stack-relative opcodes (65C816)
        isStackRel = (opcode & 0x0F) == 0x03;

        // block move (MVN and MVP)
        isBlockMove = opcode == 0x44 || opcode == 0x54;

    } else {
        // BBRx and BBSx
        isZprel = (opcode & 0x0F) == 0x0F;

    }

    //
    //		The following cases are common to both 65C816 and 65C02
    //

    //
    //      X relative opcodes (including indirect/indexed)
    //
    switch (opcode) {
        case 0x01: // ora (zp,x)
        case 0x15: // ora zp,x
        case 0x16: // asl zp,x
        case 0x1D: // ora abs,x
        case 0x1E: // asl abs,x
        case 0x21: // and (zp,x)
        case 0x34: // bit zp,x
        case 0x35: // and zp,x
        case 0x36: // rol zp,x
        case 0x3C: // bit abs,x
        case 0x3D: // rol abs,x
        case 0x41: // eor (zp,x)
        case 0x55: // eor zp,x
        case 0x56: // lsr zp,x
        case 0x5d: // eor abs,x
        case 0x5e: // lsr abs,x
        case 0x61: // adc (zp,x)
        case 0x74: // stz zp,x
        case 0x75: // adc zp,x
        case 0x76: // ror zp,x
        case 0x7C: // jmp (abs,x)
        case 0x7D: // adc abs,x
        case 0x7e: // ror abs,x
        case 0x81: // sta (zp,x)
        case 0x94: // sty zp,x
        case 0x95: // sta zp,x
        case 0x9D: // sta abs,x
        case 0x9E: // stz abs,x
        case 0xA1: // lda (zp,x)
        case 0xB4: // ldy zp,x
        case 0xB5: // lda zp,x
        case 0xBC: // ldy abs,x
        case 0xBD: // lda abs,x
        case 0xC1: // cmp (zp,x)
        case 0xD5: // cmp zp,x
        case 0xD6: // dec zp,x
        case 0xDD: // cmp abs,x
        case 0xDE: // dec abs,x
        case 0xD1: // sbc (zp,x)
        case 0xF5: // sbc zp,x
        case 0xF6: // inc zp,x
        case 0xFC: // jsr (abs,x)
        case 0xFD: // sbc abs,x
        case 0xFE: // inc abs,x
            isXrel = 1;
            ;;
        default:
            ;;
    }

    //
    //		Test for branches, relative address. These are BRA ($80) and
    //		$10,$30,$50,$70,$90,$B0,$D0,$F0.
    //
    int isRel8 = (opcode == 0x80) || ((opcode & 0x1F) == 0x10);

    // is opcode immediate?
    switch (opcode) {
        case 0x09: // ora #imm
        case 0x29: // and #imm
        case 0x49: // eor #imm
        case 0x69: // adc #imm
        case 0x89: // bit #imm
        case 0xA0: // ldy #imm
        case 0xA2: // ldx #imm
        case 0xA9: // lda #imm
        case 0xC0: // cpy #imm
        case 0xC9: // cmp #imm
        case 0xE0: // cpx #imm
        case 0xE9: // sbc #imm
            isImmediate = 1;
            ;;
        default:
            ;;
    }

    //      Y relative opcodes (including indirect/indexed)
    switch (opcode) {
        case 0x11: // ora (zp),y
        case 0x19: // ora abs,y
        case 0x31: // and (zp),y
        case 0x39: // and abs,y
        case 0x51: // eor (zp),y
        case 0x59: // eor abs,y
        case 0x71: // adc (zp),y
        case 0x79: // adc abs,y
        case 0x91: // sta (zp),y
        case 0x96: // stx zp,y
        case 0x99: // sta abs,y
        case 0xB1: // lda (zp),y
        case 0xB6: // ldx zp,y
        case 0xB9: // lda abs,y
        case 0xBE: // ldx abs,y
        case 0xD1: // cmp (zp),y
        case 0xD9: // cmp abs,y
        case 0xF1: // sbc (zp),y
        case 0xF9: // sbc abs,y
            isYrel = 1;
            ;;
        default:
            ;;
    }

    //	All indirect opcodes

    switch (opcode) {
        case 0x01: // ora (zp,x)
        case 0x11: // ora (zp),y
        case 0x12: // ora (zp)
        case 0x21: // and (zp,x)
        case 0x31: // and (zp),y
        case 0x32: // and (zp)
        case 0x41: // eor (zp,x)
        case 0x51: // eor (zp),y
        case 0x52: // eor (zp)
        case 0x61: // adc (zp,x)
        case 0x6C: // jmp (abs)
        case 0x71: // adc (zp),y
        case 0x72: // adc (zp)
        case 0x7C: // jmp (abs,x)
        case 0x81: // sta (zp,x)
        case 0x91: // sta (zp),y
        case 0x92: // sta (zp)
        case 0xA1: // lda (zp,x)
        case 0xB1: // lda (zp),y
        case 0xB2: // lda (zp)
        case 0xC1: // cmp (zp,x)
        case 0xD1: // cmp (zp),y
        case 0xD2: // cmp (zp)
        case 0xE1: // sbc (zp,x)
        case 0xF1: // sbc (zp),y
        case 0xF2: // sbc (zp)
            isIndirect = 1;
            ;;
        default:
            ;;
    }

    // BRK and COP (works with 65C02 as well since it's a nop #imm8)
    int isBrkOrCop = opcode == 0x00 || opcode == 0x02;

    int length = 1;

    char const *where = strstr(mnemonic, "%%0%hhux");
    if (where) {
        int isImmediateIndex = (opcode == 0xa0) || (opcode == 0xa2) || (opcode == 0xc0) || (opcode == 0xe0);
        int len = snprintf(line, max_line, mnemonic, (implied_status & (isImmediateIndex ? FLAG_INDEX_WIDTH : FLAG_MEMORY_WIDTH)) ? 2 : 4);

        if (len == -1) {
            return "";
        }

        mnemonic = malloc(len + 1);
        memcpy((char *) mnemonic, line, len + 1);
    }
    else {
        strncpy(line,mnemonic,max_line);
    }

    if (isBlockMove) {
        snprintf(line, max_line, mnemonic, debug_read6502(pc + 2, bank, x16Bank), debug_read6502(pc + 1, bank, x16Bank));
        length = 3;
        // if (regs.c != 0xFFFF) *eff_addr = regs.y; // We can have only one effective address, so we're choosing the destination
    }
    else if (isZprel) {
        snprintf(line, max_line, mnemonic, debug_read6502(pc + 1, bank, x16Bank), pc + 3 + (int8_t)debug_read6502(pc + 2, bank, x16Bank));
        length = 3;
    }
    else if (isRel16) {
        snprintf(line, max_line, mnemonic, (pc + 3 + (int16_t)(debug_read6502(pc + 1, bank, x16Bank) | (debug_read6502(pc + 2, bank, x16Bank) << 8))) & 0xffff);
        length = 3;
    }
    else if (isBrkOrCop) {
        snprintf(line, max_line, mnemonic, debug_read6502(pc + 1, bank, x16Bank));
        length = 2;
    } else {
        if (strstr(line, "%02x")) {
            length = 2;
            if (isRel8) {
                snprintf(line, max_line, mnemonic, pc + 2 + (int8_t)debug_read6502(pc + 1, bank, x16Bank));
            } else {
                snprintf(line, max_line, mnemonic, debug_read6502(pc + 1, bank, x16Bank));
                // if (isStackRel) {
                //     uint16_t ptr = regs.sp + debug_read6502(pc + 1, bank, x16Bank);
                //     uint8_t ind_bank = ptr < 0xc000 ? memory_get_ram_bank() : memory_get_rom_bank();
                //     if (isIndirect && isYrel) {
                //         *eff_addr = (debug_read6502(ptr, bank, ind_bank) | (debug_read6502(ptr + 1, bank, ind_bank) << 8)) + regs.y;
                //     } else {
                //         *eff_addr = ptr;
                //     }
                // } else if (isIndirect) {
                //     uint16_t ptr = debug_read6502(pc + 1, bank, x16Bank);
                //     if (isXrel)
                //         ptr += regs.x;
                //     *eff_addr = debug_read6502(ptr, bank, x16Bank) | (debug_read6502(ptr + 1, bank, x16Bank) << 8);
                //     if (isYrel)
                //         *eff_addr += regs.y;
                // } else if (!isImmediate) {
                //     *eff_addr = debug_read6502(pc + 1, bank, x16Bank);
                //     if (isXrel)
                //         *eff_addr += regs.x;
                //     if (isYrel)
                //         *eff_addr += regs.y;
                // }
            }
        }
        if (strstr(line, "%04x")) {
            length = 3;
            snprintf(line, max_line, mnemonic, debug_read6502(pc + 1, bank, x16Bank) | debug_read6502(pc + 2, bank, x16Bank) << 8);
            // if (isIndirect) {
            //     uint16_t ptr = debug_read6502(pc + 1, bank, x16Bank) | (debug_read6502(pc + 2, bank, x16Bank) << 8);
            //     if (isXrel)
            //         ptr += regs.x;
            //     uint8_t ind_bank = ptr < 0xc000 ? memory_get_ram_bank() : memory_get_rom_bank();
            //     *eff_addr = debug_read6502(ptr, bank, ind_bank) | (debug_read6502(ptr + 1, bank, ind_bank) << 8);
            //     if (isYrel)
            //         *eff_addr += regs.y;
            // } else if (!isImmediate) {
            //     *eff_addr = debug_read6502(pc + 1, bank, x16Bank) | (debug_read6502(pc + 2, bank, x16Bank) << 8);
            //     if (isXrel)
            //         *eff_addr += regs.x;
            //     if (isYrel)
            //         *eff_addr += regs.y;
            // }
        }
        if (strstr(line, "%06x")) {
            length = 4;
            snprintf(line, max_line, mnemonic, debug_read6502(pc + 1, bank, x16Bank) | debug_read6502(pc + 2, bank, x16Bank) << 8 | debug_read6502(pc + 3, bank, x16Bank) << 16);
            // if (isIndirect) {
            //     uint16_t ptr = debug_read6502(pc + 1, bank, x16Bank) | (debug_read6502(pc + 2, bank, x16Bank) << 8);
            //     if (isXrel)
            //         ptr += regs.x;
            //     uint8_t ind_bank = ptr < 0xc000 ? memory_get_ram_bank() : memory_get_rom_bank();
            //     *eff_addr = debug_read6502(ptr, bank, ind_bank) | (debug_read6502(ptr + 1, bank, ind_bank) << 8);
            //     if (isYrel)
            //         *eff_addr += regs.y;
            // } else {
            //     *eff_addr = debug_read6502(pc + 1, bank, x16Bank) | (debug_read6502(pc + 2, bank, x16Bank) << 8);
            //     if (isXrel)
            //         *eff_addr += regs.x;
            //     if (isYrel)
            //         *eff_addr += regs.y;
            // }
        }
        if (opcode == 0x00 || opcode == 0x02) {
            // BRK and COP instructions are 2 bytes long according to WDC datasheet.
            // CPU skips the second byte when it executes a BRK / COP.
            length = 2;
        }
    }

    if (where) {
        free((char *) mnemonic);
    }

    // if (*eff_addr >= 0x10000) {
    //     *eff_addr &= 0xffff;
    // }

    return line;
}
