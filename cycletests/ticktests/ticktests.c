// Cycle accuracy tests for Commander X16 Emulator
// Copyright (c) 2026 Catharine Manning
// All rights reserved. License: 2-clause BSD

#ifndef _GNU_SOURCE
#  define _GNU_SOURCE
#endif

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ != 202311L
#  error "C23 is required"
#endif

#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <libgen.h>
#include <string.h>
#include <stdbit.h>
// #include <unistd.h>
// can't include unistd.h bc it defines brk(), and so does fake6502.c
extern int close(int fd);
extern ssize_t write(int fd, void const *buf, size_t count);

#define strnul(STR) strchr((STR), '\0')

#include "cpu/fake6502.c"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
#include "cpu/mnemonics.h"
#pragma GCC diagnostic pop

#include "disasm.h"

#define zalloc(SZ) calloc(1, SZ)
#define zalloc_obj(TYP) zalloc(sizeof(TYP))
#define zalloc_arr(N, TYP) calloc((N), sizeof(TYP))

#define copy_arr(DEST, SRC, N)                      \
    ({                                              \
        __auto_type __DEST = (DEST);                \
        typeof(__DEST) __SRC = (SRC);               \
        memcpy(__DEST, __SRC, (N)*sizeof(*__DEST)); \
    })

#define countof(ARR) (sizeof(ARR) / sizeof(*(ARR)))

static FILE *$OUTPUT;
__attribute__((constructor)) static void init_output() {
    $OUTPUT = stderr;
}

static inline void restore_output(void *filep) {
    $OUTPUT = *(FILE**)filep;
}

#define gensym1(SYM, CTR) SYM##$##CTR
#define gensym0(SYM, CTR) gensym1(SYM, CTR)
#define gensym(SYM) gensym0(SYM, __COUNTER__)

#define bindoutput(FILEP) \
    __attribute__((cleanup(restore_output))) FILE *gensym(__OUT) = $OUTPUT; \
    $OUTPUT = (FILEP);


#define log(MSG, ARGS...)                       \
        fprintf($OUTPUT, MSG, ##ARGS)

#define logln(MSG, ARGS...) log(MSG "\n", ##ARGS)

#define fail(MSG, ARGS...)                                  \
    do {                                                    \
        $OUTPUT = stderr;									\
        logln("%s:%d: " MSG, __FILE__, __LINE__, ##ARGS);   \
        exit(1);                                            \
    } while (0)

#define failerrno(MSG, ARGS...) \
    fail(MSG " - %s %m", ##ARGS, strerrorname_np(errno));

#ifdef assert
#undef assert
#endif
#define assert(EXPR) \
    do { if (!(EXPR)) fail("Assertion failed: %s", #EXPR); } while (0)

enum REGWIDTH {
    REG_16BIT = 0, // to match M/X bit in status
    REG_8BIT = 1,
};

enum ACCESS_TYPE {
    ACC_NONE = 0,
    ACC_READ,
    ACC_WRITE,
    ACC_RW,
};

struct mem_access {
    enum ACCESS_TYPE acctype;
    uint16_t pc;
    uint32_t tick;
    uint32_t address;
    bool is_clobber;
    uint8_t value;
};


enum PENALTYFLAGS {
    PF_NONE = 0,
    PF_INDEXPAGE = 1,
    PF_DPALIGN = 2,
    PF_BCD = 4,
};
#define ALL_PENALTYFLAGS (PF_NONE | PF_INDEXPAGE | PF_DPALIGN | PF_BCD)
#define PENALTYFLAGS_BOUND (ALL_PENALTYFLAGS + 1)

#define COMMON_TEST_ATTRS								\
    {													\
        char const *funcname;							\
        bool is65c816;									\
        bool e;											\
        enum REGWIDTH m;								\
        enum REGWIDTH x;								\
    }

struct common_test_attrs COMMON_TEST_ATTRS;

static inline char *attrs_str(struct common_test_attrs *attrs) {
    static char buf[256] = "";
    if (attrs->is65c816) {
        snprintf(buf, sizeof(buf), "65816 E=%d M=%d X=%d", attrs->e, attrs->m, attrs->x);
        return buf;
    }
    else return "65C02";
}

static inline void print_attrs(struct common_test_attrs *attrs) {
    logln("funcname=%s, is65c816=%d, E=%d, M=%d, X=%d", attrs->funcname, attrs->is65c816, attrs->e, attrs->m, attrs->x);
}

#define HAS_COMMON_TEST_ATTRS(FIELD)				\
    union {											\
        struct COMMON_TEST_ATTRS;					\
        struct common_test_attrs FIELD;				\
    }

// TODO maybe just include a copy of regs?
struct instruction_test {
    bool valid; // false when this slot is empty
    uint16_t pc;
    uint8_t opcode;
    uint8_t status;
    uint16_t sp;
    HAS_COMMON_TEST_ATTRS(attrs);
    enum PENALTYFLAGS penalties;
    int cycles;
    struct mem_access ticks[16]; // 16 is enough for anything, including 2 iterations of mvn/mvp (which should only be 14)
};

struct addrmode_test {
    bool valid;
    HAS_COMMON_TEST_ATTRS(attrs);
    enum PENALTYFLAGS penalties;
    struct instruction_test results[256];
};

struct test_group {
    HAS_COMMON_TEST_ATTRS(attrs);
    bool (*opcode_filter)(uint8_t, bool is65c816);
    enum PENALTYFLAGS all_penalties;
    // tests indexed by intersections of PENALTYFLAGS. mostly empty but even in
    // 2026 I think I can afford to waste a few kilobytes
    struct addrmode_test tests[PENALTYFLAGS_BOUND];
};

struct c816_batch {
    char const *funcname;
    enum PENALTYFLAGS all_penalties;
    bool (*opcode_filter)(uint8_t, bool);
    struct test_group emulation;
    struct test_group native[4]; // indexed by MX as 2-bit number
};

static uint64_t start_clockticks6502 = 0;

static inline uint64_t this_tick() { return clockticks6502 - start_clockticks6502; }

static struct regs start_regs = {};

static struct instruction_test current_test;

static void record_access(uint16_t address, enum ACCESS_TYPE acctype, uint8_t value) {
    // assert(this_tick() < 16);
    if (this_tick() >= 16) {
        fail("this_tick()=%lu, clockticks6502=%lu, start_clockticks6502=%lu", this_tick(), clockticks6502, start_clockticks6502);
    }

    bool is_clobber = current_test.cycles >= (int)this_tick();
    current_test.ticks[this_tick()-1] = (struct mem_access){
        .acctype = acctype,
        .tick = this_tick(),
        .address = (uint32_t)address,
        .is_clobber = is_clobber,
        .pc = start_regs.pc,
        .value = value,
    };
    current_test.cycles = (int)this_tick();
}

static uint8_t TESTPROG[0x10000];

uint8_t real_read6502(uint16_t address, uint8_t bank, bool debugOn, int16_t x16Bank) {
    uint8_t value = TESTPROG[address];
    if (!debugOn) {
        record_access(address, ACC_READ, value);
    }
    return value;
}

uint8_t read6502(uint16_t addr, uint8_t bank) {
    return real_read6502(addr, bank, false, 0);
}

void write6502(uint16_t address, uint8_t bank, uint8_t value) {
    TESTPROG[address] = value;
    record_access(address, ACC_WRITE, value);
}

void vp6502() { /* logln("Vector pull %04hX", regs.pc); */ }
void stop6502(uint16_t addr, uint8_t bank) { logln("HALTED!"); }
uint8_t memory_get_ram_bank() { return 0; }
uint8_t memory_get_rom_bank() { return 0; }

__attribute__((unused))
static void dump_mem(char const *fname) {
    {
        int fd = open(fname, O_WRONLY | O_CREAT, 0644);
        if (fd < 0) fail("Failed to open dump file %s - %m", fname);
        size_t nwrt = 0;
        while (nwrt < sizeof(TESTPROG)) {
            ssize_t n = write(fd,TESTPROG+nwrt, sizeof(TESTPROG)-nwrt);
            if (n < 0) fail("failed to write to dump file %s - %m", fname);
            nwrt += n;
        }
        close(fd);
    }
}

struct filedata {
    uint8_t const *data;
    size_t size;
};

struct prg {
    struct filedata file;
    uint8_t const *prog_start;
    size_t prog_len;
    uint16_t load_addr;
};

struct filedata load_file(char const *path) {
    struct filedata file = {};
    int fd = open(path, O_RDONLY);
    if (fd < 0) fail("Failed to open %s - %m", path);
    struct stat st;
    if (fstat(fd, &st) < 0) fail("Failed to stat %s - %m", path);
    file.data = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (file.data == MAP_FAILED) fail("Failed to mmap file - %m");
    file.size = st.st_size;
    close(fd);
    return file;
}

static struct prg ticktests_c816;
static struct prg ticktests_c02;
static struct filedata symfile_c816;
static struct filedata symfile_c02;

static uint16_t lookup_sym(char const *sym, bool is65c816);

#define ENDTEST_PC 0xFF00

static void load_prg(struct prg *prg, char const *prgpath) {
    prg->file = load_file(prgpath);
    if (prg->file.size < 2) fail("prg is too small");
    prg->load_addr = *(uint16_t*)prg->file.data;
    prg->prog_len = prg->file.size-2;
    prg->prog_start = prg->file.data+2;
}

static void init_mem(uint16_t test_target, bool is65c816) {
    memset(TESTPROG, 0, sizeof(TESTPROG));

    // init address 0xFF10 to just 'rti' (0x40) and point all the interrupt vectors at it (except reset)
    TESTPROG[0xFF10] = 0x40; // rti

    // Emulation Vectors
    *(uint16_t*)(TESTPROG+0xFFFE) = 0xFF10;   // IRQB/BRK
    *(uint16_t*)(TESTPROG+0xFFFC) = test_target; // RESET
    *(uint16_t*)(TESTPROG+0xFFFA) = 0xFF10;   // NMIB
    *(uint16_t*)(TESTPROG+0xFFF8) = 0xFF10;   // ABORTB
    *(uint16_t*)(TESTPROG+0xFFF4) = 0xFF10;   // COP

    // Native Vectors
    *(uint16_t*)(TESTPROG+0xFFEE) = 0xFF10;   // IRQB
    *(uint16_t*)(TESTPROG+0xFFEA) = 0xFF10;   // NMIB
    *(uint16_t*)(TESTPROG+0xFFE8) = 0xFF10;   // ABORTB
    *(uint16_t*)(TESTPROG+0xFFE6) = 0xFF10;   // BRK
    *(uint16_t*)(TESTPROG+0xFFE4) = 0xFF10;   // COP

    // TODO pass path
    char const *prgpath_c816 = "./asm/build/ticktests_c816.prg";
    char const *prgpath_c02 = "./asm/build/ticktests_c02.prg";
    if (ticktests_c816.prog_start == 0) load_prg(&ticktests_c816, prgpath_c816);
    if (ticktests_c02.prog_start == 0) load_prg(&ticktests_c02, prgpath_c02);
    struct prg *ticktests_prg = is65c816 ? &ticktests_c816 : &ticktests_c02;
    if (ticktests_prg->prog_len > sizeof(TESTPROG) - ticktests_prg->load_addr)
        fail("Program is too big?");

    memcpy(TESTPROG+ticktests_prg->load_addr, ticktests_prg->prog_start, ticktests_prg->prog_len);

    uint16_t pABS = lookup_sym("ABS", is65c816);
    uint16_t pZPPTR = lookup_sym("ZPPTR", is65c816);

    *(uint16_t*)(TESTPROG+pZPPTR) = pABS;
    *(uint16_t*)(TESTPROG+pZPPTR+4) = pABS;

    if (is65c816) {
        uint16_t pPEI_TARGET = lookup_sym("PEI_TARGET", is65c816);
        uint16_t ppei_target = lookup_sym("pei_target", is65c816);
        *(uint16_t*)(TESTPROG+pPEI_TARGET) = ppei_target;
        *(uint16_t*)(TESTPROG+pPEI_TARGET+4) = ppei_target;
    }

    // init with ENDTEST_PC on stack for final rts
    *(uint16_t*)(TESTPROG+0x1fe) = (ENDTEST_PC-1);

    // dump_mem("mem.dump");
}

static uint16_t lookup_sym(char const *sym, bool is65c816) {
    if (symfile_c816.size == 0)
        symfile_c816 = load_file("./asm/build/ticktests_c816.prg.sym");
    if (symfile_c02.size == 0)
        symfile_c02 = load_file("./asm/build/ticktests_c02.prg.sym");

    struct filedata symfile = is65c816 ? symfile_c816 : symfile_c02;
    size_t const symlen = strlen(sym);
    char const *buf = (char const*)symfile.data;
    char const *const end = buf+symfile.size;
    size_t buflen = symfile.size;
    // symbols are on column 11 of every line
    buf += 11;
    buflen -= 11;
    while (buf < end) {
        char *match = memmem(buf, buflen, sym, symlen);
        if (!match) break;
        if (*(match-1) == '.' && (match+symlen == end || *(match+symlen) == '\n')) {
            char *nptr = match - 8;
            char *end;
            uint64_t addr = strtol(nptr, &end, 16);
            errno = 0;
            if (*end != ' ' || end - nptr != 6 || addr > (uint64_t)UINT16_MAX)
                fail("error parsing number: %.6s", nptr);

            return (uint16_t)addr;
        }
        char const *nl = memchr(buf, '\n', buflen);
        if (!nl) break;
        buflen -= nl - buf;
        buflen -= 11;
        buf = nl + 11;
    }
    fail("symbol not found: `%s'", sym);
}

static void print_ticks0(struct mem_access *ticks, int cycles) {
    for (int i = 0; i < cycles; i++) {
        struct mem_access *acc = ticks+i;
        if (acc->acctype == ACC_READ)
            log("\t%d: READ  %04X", acc->tick, acc->address);
        else if (acc->acctype == ACC_WRITE)
            log("\t%d: WRITE %04X", acc->tick, acc->address);
        else if (acc->acctype == ACC_RW)
            log("\t%d: R/W   %04X", acc->tick, acc->address);
        else if (acc->acctype == ACC_NONE)
            log("\t%d: IO", acc->tick);
        else
            log("\tINVALID ACCTYPE %d", acc->acctype);
        if (acc->is_clobber) log(" !! CLOBBER !!");
        logln("");
    }
}

static void print_ticks(struct instruction_test *test) {
    print_ticks0(test->ticks, test->cycles);
}

__attribute__((unused))
static void print_instruction_test(struct instruction_test *test) {
    static char line[32] = "";
    if (test->valid) {
        if (test->is65c816)
            logln("65816 E=%hhu M=%d X=%d", test->e, test->m, test->x);
        else
            logln("65C02");
        int32_t ea;
        disasm(test->pc, 0, TESTPROG, line, sizeof(line)-1, 0, test->status, &ea);
        logln("PC=%04hX OPCODE=%02hhX   %.*s\nPENALTY=%hhu, DP ALIGNED=%hhu, CYCLES=%d",
              test->pc, test->opcode, (int)sizeof(line), line,
              !!(test->penalties & PF_INDEXPAGE), !(test->penalties & PF_DPALIGN), test->cycles);
        print_ticks(test);
    }
    else logln("<INVALID>");
    logln("");
}

__attribute__((noreturn)) static void print_mismatch_and_exit(struct instruction_test *prev) {
    $OUTPUT = stderr;
    logln("Mismatched ticks for the same opcode and conditions:\n"
          "\t%s OPCODE=%02hhX%s PENALTY=%hhu\n"
          "\tPREV PC=%04hX, THIS PC=%04hX",
          current_test.is65c816 ? "65816" : "65C02",
          current_test.opcode,
          current_test.is65c816 ? (current_test.e ? " E=1" : " E=0") : "",
          !!(current_test.penalties & PF_INDEXPAGE), prev->pc, current_test.pc);
    logln("\nPREVIOUS TICKS:");
    print_ticks(prev);
    logln("\nCURRENT TICKS:");
    print_ticks(&current_test);
    exit(1);
}

enum CYCLE_MATCH {
    MATCH_EXACT,
    MATCH_FOLD_RW,
};

static bool has_same_cycle_layout(struct mem_access *lhs_ticks, int lhs_cycles, struct mem_access *rhs_ticks, int rhs_cycles, enum CYCLE_MATCH match) {
    if (lhs_cycles != rhs_cycles) return false;
    for (int i = 0; i < lhs_cycles; i++) {
        struct mem_access *lhs = lhs_ticks + i;
        struct mem_access *rhs = rhs_ticks + i;
        if (match == MATCH_EXACT && lhs->acctype != rhs->acctype) return false;
        else if (lhs->acctype != rhs->acctype && (lhs->acctype == ACC_NONE || rhs->acctype == ACC_NONE)) return false;
        // fold mismatched read/write
    }
    return true;
}


static void step_test() {
    start_clockticks6502 = clockticks6502;
    start_regs = regs;

    step6502();
    if (waiting) {
        // we'll test wai as though in interrupt fired immediately
        uint8_t status = regs.status;
        regs.status |= FLAG_INTERRUPT;
        irq6502();
        regs.status = status;
    }
    if (penaltyaddr) current_test.penalties |= PF_INDEXPAGE;
    current_test.opcode = opcode;
    if (current_test.cycles > (int64_t)this_tick()) {
        fail("ticks are bad and stuff");
    }
    current_test.cycles = (int)this_tick();
}

static inline bool is_branch(uint8_t opcode, bool is65c816) {
    if (((opcode & 0xE0) | 0x10) == opcode || opcode == 0x80) return true;
    if (is65c816 && opcode == 0x82) return true;
    if (!is65c816 && ((opcode & 0xF0) | 0x0F) == opcode) return true;
    return false;
}

static inline bool is_jmp(uint8_t opcode, bool is65c816) {
    if (opcode == 0x4C || opcode == 0x6C || opcode == 0x7C) return true;
    if (is65c816 && (opcode == 0x5C || opcode == 0xDC)) return true;
    return false;
}

static inline bool is_jsr(uint8_t opcode, bool is65c816) {
    if (opcode == 0x20) return true;
    if (is65c816 && (opcode == 0xFC || opcode == 0x22)) return true;
    return false;
}

static inline bool is_indirect_jmp_or_jsr(uint8_t opcode, bool is65c816) {
    if (opcode == 0x6C || opcode == 0x7C) return true;
    if (is65c816 && (opcode == 0xDC || opcode == 0xFC)) return true;
    return false;
}

static inline bool is_jmp_or_jsr(uint8_t opcode, bool is65c816) {
    return is_jmp(opcode, is65c816) || is_jsr(opcode, is65c816);
}

static inline bool is_jump_or_branch(uint8_t opcode, bool is65c816) {
    return is_branch(opcode, is65c816) || is_jmp(opcode, is65c816) || is_jsr(opcode, is65c816);
}

static inline bool is_return(uint8_t opcode, bool is65c816) {
    if (opcode == 0x60 /* rts */ || opcode == 0x40 /* rti */) return true;
    if (is65c816 && opcode == 0x6B /* rtl */) return true;
    return false;
}

static inline bool is_rti(uint8_t opcode, bool is65c816) {
    return opcode == 0x40;
}

static inline bool is_rtl(uint8_t opcode, bool is65c816) {
    return is65c816 && opcode == 0x6B;
}

static inline bool is_software_interrupt(uint8_t opcode, bool is65c816) {
    if (opcode == 0x00 /* brk */) return true;
    if (is65c816 && opcode == 0x02 /* cop */) return true;
    return false;
}

static void *get_addrmode(uint8_t opcode, bool is65c816) {
    void (**addrtable)() = is65c816 ? addrtable_c816 : addrtable_c02;
    return addrtable[opcode];
}

static inline bool is_immediate(uint8_t opcode, bool is65c816) {
    void *addrmode = get_addrmode(opcode, is65c816);
    return addrmode == immm || addrmode == immx || addrmode == imm8 || addrmode == imm16;
}

static inline bool is_push(uint8_t opcode, bool is65c816) {
    if (opcode == 0x08 || opcode == 0x48 || opcode == 0x5A || opcode == 0xDA) return true;
    if (!is65c816) return false;
    if (opcode == 0x0B || opcode == 0x4B || opcode == 0x8B) return true;
    return false;
}

static inline bool is_pull(uint8_t opcode, bool is65c816) {
    if (opcode == 0x28 || opcode == 0x68 || opcode == 0x7A || opcode == 0xFA) return true;
    if (!is65c816) return false;
    if (opcode == 0x2B || opcode == 0xAB) return true;
    return false;
}

static inline bool is_push_pull(uint8_t opcode, bool is65c816) {
    return is_push(opcode, is65c816) || is_pull(opcode, is65c816);
}

static inline bool is_implied(uint8_t opcode, bool is65c816) {
    void *addrmode = get_addrmode(opcode, is65c816);
    return (addrmode == imp || addrmode == imp8) && !is_push_pull(opcode, is65c816) && opcode != 0x60 ;
}

static inline bool is_accum(uint8_t opcode, bool is65c816) {
    return get_addrmode(opcode, is65c816) == acc;
}

static inline bool is_absx(uint8_t opcode, bool is65c816) {
    return get_addrmode(opcode, is65c816) == absx;
}

static inline bool is_absy(uint8_t opcode, bool is65c816) {
    return get_addrmode(opcode, is65c816) == absy;
}

static inline bool is_indy(uint8_t opcode, bool is65c816) {
    return get_addrmode(opcode, is65c816) == indy;
}

static inline bool is_sridy(uint8_t opcode, bool is65c816) {
    return get_addrmode(opcode, is65c816) == sridy;
}

static inline bool is_any_absolute(uint8_t opcode, bool is65c816) {
    void *addrmode = get_addrmode(opcode, is65c816);
    bool res = addrmode == abso || addrmode == absx || addrmode == absy || addrmode == ainx || addrmode == ind || addrmode == aindl;
    return res;
}

static inline bool is_any_absolute_long(uint8_t opcode, bool is65c816) {
    void *addrmode = get_addrmode(opcode, is65c816);
    return is65c816 && (addrmode == absl || addrmode == abslx);
}

static inline bool is_any_dp_indir(uint8_t opcode, bool is65c816) {
    void *addrmode = get_addrmode(opcode, is65c816);
    return addrmode == indx || addrmode == indy || addrmode == ind0 || addrmode == indl0 || addrmode == indly || addrmode == ind0p;
}

static inline bool is_any_dp(uint8_t opcode, bool is65c816) {
    void *addrmode = get_addrmode(opcode, is65c816);
    return addrmode == zp || addrmode == zpx || addrmode == zpy || addrmode == indx || addrmode == indy || addrmode == ind0
        || addrmode == indl0 || addrmode == indly || addrmode == ind0p;
}

static inline bool is_block_move(uint8_t opcode, bool is65c816) {
    return is65c816 && (opcode == 0x44 || opcode == 0x54);
}

static inline bool is_any_rel(uint8_t opcode, bool is65c816) {
    void *addrmode = get_addrmode(opcode, is65c816);
    return addrmode == rel || addrmode == rel16;
}

static inline bool is_any_stack_rel(uint8_t opcode, bool is65c816) {
    void *addrmode = get_addrmode(opcode, is65c816);
    return addrmode == sr || addrmode == sridy;
}

static inline bool is_rockwell(uint8_t opcode, bool is65c816) {
    return !is65c816 && ((opcode & 0x07) == 0x07); // true for x7 and xF opcodes
}

static inline bool is_rockwell_branch(uint8_t opcode, bool is65c816) {
    return !is65c816 && ((opcode & 0x0F) == 0x0F);
}

static inline bool is_undefined_nop(uint8_t opcode, bool is65c816) {
    if (is65c816) return false;
    return opcode != 0xEA && optable_c02[opcode] == nop;
}

static void run_batch(struct addrmode_test *batch) {
    uint16_t testproc = lookup_sym(batch->funcname, batch->is65c816);
    init_mem(testproc, batch->is65c816);
    reset6502(batch->is65c816);
    regs.sp = 0x1fd; // pushed 2 down, ENDTEST_PC is at the top of the stack after init_mem
    if (batch->penalties & PF_INDEXPAGE) {
        regs.x = 4;
        regs.y = 4;
    }
    if (batch->is65c816 && (batch->penalties & PF_DPALIGN)) {
        regs.dp = 4;
    }
    if (batch->penalties & PF_BCD) {
        regs.status |= FLAG_DECIMAL;
    }
    if (batch->is65c816) {
        // reset6502 defaults to E=1 M=1 X=1
        if (!batch->e) {
            regs.e = 0;
            uint8_t mx = ((uint8_t)batch->m << 5) | ((uint8_t)batch->x << 4);
            regs.status &= ~0x30;
            regs.status |= mx;
        }
    }
    clockticks6502 = 0;
    while (regs.pc != ENDTEST_PC) {
        if (clockticks6502 > 1000)
            fail("runaway test? ran more than 1000 cycles: PC=%04hX, funcname=%s, %s", regs.pc, batch->funcname, attrs_str(&batch->attrs));
        current_test = (struct instruction_test){
            .valid = true,
            .pc = regs.pc,
            .funcname = batch->funcname,
            .is65c816 = regs.is65c816,
            .e = !batch->is65c816 || regs.e,
            .m = !batch->is65c816 || (regs.status & FLAG_MEMORY_WIDTH) != 0,
            .x = !batch->is65c816 || (regs.status & FLAG_INDEX_WIDTH) != 0,
            .status = regs.status,
            .sp = regs.sp,
            .penalties = ((regs.dp & 0x00FF) ? PF_DPALIGN : 0) | ((regs.status & FLAG_DECIMAL) ? PF_BCD : 0),
        };
        step_test();

        if (batch->results[opcode].valid &&
            !has_same_cycle_layout(batch->results[opcode].ticks, batch->results[opcode].cycles,
                                   current_test.ticks, current_test.cycles, MATCH_EXACT)) {
            print_mismatch_and_exit(&batch->results[opcode]);
        }
        batch->results[opcode] = current_test;
    }
}

static void run_test_group(struct test_group *group) {
    for (int flags = 0; flags < PENALTYFLAGS_BOUND; flags++) {
        // skip mask with flags we don't care about
        if (flags & ~group->all_penalties) continue;
        struct addrmode_test *batch = &group->tests[flags];
        batch->valid = true;
        batch->attrs = group->attrs;
        batch->penalties = flags;
        run_batch(batch);
    }
}

static void init_c816_batch(struct c816_batch *batch, char const *funcname, bool (*opcode_filter)(uint8_t, bool))
{
    memset(batch, 0, sizeof(*batch));
    batch->funcname = funcname;
    batch->all_penalties = ALL_PENALTYFLAGS;
    batch->opcode_filter = opcode_filter;
    batch->emulation = (struct test_group){
        .funcname = funcname,
        .is65c816 = true,
        .e = true,
        .m = 1,
        .x = 1,
        .all_penalties = ALL_PENALTYFLAGS,
        .opcode_filter = opcode_filter,
    };
    for (uint8_t mx = 0; mx < 4; mx++) {
        batch->native[mx] = (struct test_group){
            .funcname = funcname,
            .is65c816 = true,
            .e = false,
            .m = mx >> 1,
            .x = mx & 1,
            .all_penalties = ALL_PENALTYFLAGS,
            .opcode_filter = opcode_filter,
        };
    }
}

static void validate_test_group(struct test_group *group) {
    void (**optable)() = group->is65c816 ? optable_c816 : optable_c02;
    for (int flags = 0; flags < PENALTYFLAGS_BOUND; flags++) {
        struct addrmode_test *batch = &group->tests[flags];
        if (flags & ~group->all_penalties) {
            if (batch->valid) {
                fail("INTERNAL ERROR: flags run which should not have been: func=%s, flags=%04b, all_penalties=%04b", group->funcname, flags, group->all_penalties);
            }
            continue;
        }
        if (!batch->valid) {
            fail("INTERNAL ERROR: flags which should have been run were not: func=%s, flags=%04b, all_penalties=%04b", group->funcname, flags, group->all_penalties);
        }

        for (int opcode = 0; opcode < 256; opcode++) {
            struct instruction_test *optest = &batch->results[opcode];
            if (!optest->valid) continue;
            if (group->opcode_filter && !group->opcode_filter(opcode, group->is65c816)) {
                optest->valid = false;
            }
            else if ((flags & PF_BCD) && optable[opcode] != adc && optable[opcode] != sbc) {
                // disregard tests other than adc/sbc that had the BCD flag set
                optest->valid = false;
            }
            else if (memcmp(&group->attrs, &optest->attrs, sizeof(group->attrs)) && optable[opcode] != xce) {
                $OUTPUT = stderr;
                logln("instruction test's attributes do not match its group's");
                log("group attrs:\n\t");
                print_attrs(&group->attrs);
                log("optest attrs:\n\t");
                print_attrs(&optest->attrs);

                print_instruction_test(optest);

                exit(1);
            }
            else {
                for (int i = 0; i < optest->cycles; i++) {
                    if (optest->ticks[i].is_clobber) {
                        $OUTPUT = stderr;
                        logln("ERROR: Clobbered mem access in test!");
                        print_instruction_test(optest);
                        exit(1);
                    }
                    if (optest->ticks[i].acctype == ACC_NONE && optest->ticks[i].tick == 0) optest->ticks[i].tick = i+1;
                    else if ((int)optest->ticks[i].tick != i + 1) {
                        $OUTPUT = stderr;
                        logln("ERROR: incorrectly assigned tick");
                        print_instruction_test(optest);
                        exit(1);
                    }
                }
            }
            // if (optest->valid) logln("opcode is kept: %02hhX", (uint8_t)opcode);
        }
    }
}

static void validate_c816_batch(struct c816_batch *batch) {
    validate_test_group(&batch->emulation);
    for (uint8_t mx = 0; mx < 4; mx++) {
        validate_test_group(&batch->native[mx]);
    }
}

static void run_c816_batch(struct c816_batch *batch) {
    run_test_group(&batch->emulation);
    for (uint8_t mx = 0; mx < 4; mx++) {
        run_test_group(&batch->native[mx]);
    }
}

__attribute__((unused)) static FILE *c02_log;
__attribute__((unused)) static FILE *c816_emulation_log;
__attribute__((unused)) static FILE *c816_native_logs[4];

struct grouped_results {
    uint8_t *opcodes;
    size_t num_opcodes;
    struct mem_access *ticks;
    int cycles;
    enum PENALTYFLAGS all_penalties;
    enum PENALTYFLAGS relevant_penalties;
    struct grouped_results *next;
};

static int partition_opcodes(struct addrmode_test *batch, int comparator_opcode, uint8_t *opcodes, int num_opcodes) {
    int num_matches = 0;
    struct instruction_test *comparator = &batch->results[comparator_opcode];
    int tail = num_opcodes;
    for (;;) {
        if (num_matches == tail) break;
        uint8_t opcode = opcodes[num_matches];
        struct instruction_test *t = &batch->results[opcode];
        // we fold mismatched read/write pairs later on
        if (has_same_cycle_layout(comparator->ticks, comparator->cycles, t->ticks, t->cycles, MATCH_EXACT)) num_matches++;
        else {
            uint8_t tailopcode = opcodes[tail-1];
            opcodes[tail-1] = opcode;
            opcodes[num_matches] = tailopcode;
            tail--;
        }
    }
    return num_matches;
}

static int compare_byte(void const *lp, void const *rp) {
    uint8_t l = *(uint8_t*)lp, r = *(uint8_t*)rp;
    if (l < r) return -1;
    return l - r;
}

static int compare_opcode(void const *lp, void const *rp, void *mnemonicsp) {
    uint8_t l = *(uint8_t*)lp, r = *(uint8_t*)rp;
    char const **mnemonics = mnemonicsp;
    size_t cmplen = 4; // 4 is ok for 3-char mnemonics, but will cover 4-char rockwells too
    return memcmp(mnemonics[l], mnemonics[r], cmplen);
}

static struct grouped_results *merge_groups(struct grouped_results *lhs, struct grouped_results *rhs);

static struct grouped_results *collect_batch_results(struct addrmode_test *batch) {
    struct grouped_results *results = NULL;
    int test_count = 0;
    uint8_t used_opcodes[256] = {};
    for (int opcode = 0; opcode < 256; opcode++) {
        struct instruction_test *t = &batch->results[opcode];
        if (!t->valid) continue;
        used_opcodes[test_count++] = opcode;
    }

    int opcodes_left = test_count;
    uint8_t *matches = used_opcodes;
    while (opcodes_left > 0) {
        uint8_t comparator = *matches;
        uint8_t *remaining = matches + 1;
        int num_matches = partition_opcodes(batch, comparator, remaining, opcodes_left - 1);

        num_matches++; // include comparator
        struct grouped_results *g = zalloc_obj(*g);

        g->opcodes = zalloc_arr(num_matches, *matches);
        copy_arr(g->opcodes, matches, num_matches);
        g->num_opcodes = num_matches;
        qsort(g->opcodes, num_matches, 1, compare_byte);

        struct instruction_test *t = &batch->results[comparator];
        g->ticks = zalloc_arr(t->cycles, *g->ticks);
        copy_arr(g->ticks, t->ticks, t->cycles);
        g->cycles = t->cycles;

        g->all_penalties = batch->penalties;
        // fold new group into existing list. merge_groups folds read/write ticks
        results = merge_groups(results, g);

        matches += num_matches;
        opcodes_left -= num_matches;
    }

    return results;
}

static size_t merge_opcodes(uint8_t **lhs, size_t nlhs, uint8_t *rhs, size_t nrhs) {
    if (nlhs == nrhs && !memcmp(*lhs, rhs, nlhs)) {
        return nlhs;
    }
    uint8_t *result = zalloc(nlhs + nrhs); // just allocate enough for all of them
    uint8_t *l = *lhs;
    uint8_t *r = rhs;
    uint8_t *out = result;
    // lists are sorted
    while (l < *lhs + nlhs && r < rhs + nrhs) {
        if (*l == *r) {
            *out++ = *l++;
            r++;
        }
        else if (*l < *r) *out++ = *l++;
        else *out++ = *r++;
    }
    while (l < *lhs + nlhs) *out++ = *l++;
    while (r < rhs + nrhs) *out++ = *r++;
    free(*lhs);
    *lhs = result;
    return out - result;
}

static inline void free_grouped_results_node(struct grouped_results *g) {
    if (!g) return;
    free(g->opcodes);
    free(g->ticks);
    free(g);
}

static void free_grouped_results_list(struct grouped_results *g) {
    while (g) {
        struct grouped_results *gnext = g->next;
        free_grouped_results_node(g);
        g = gnext;
    }
}

static void merge_result_ticks(struct mem_access *lhs, struct mem_access *rhs, int cycles) {
    for (int i = 0; i < cycles; i++) {
        if (lhs[i].acctype != rhs[i].acctype) {
            assert(lhs[i].acctype != ACC_NONE && rhs[i].acctype != ACC_NONE);
            lhs[i].acctype = ACC_RW;
        }
    }
}

static struct grouped_results *merge_groups(struct grouped_results *lhs, struct grouped_results *rhs) {
    struct grouped_results *results = NULL;
    struct grouped_results **endp = &results;

    struct grouped_results *l = lhs;
    struct grouped_results *r = rhs;
    struct grouped_results *rprev = NULL;
    while (l && r) {
        if (has_same_cycle_layout(l->ticks, l->cycles, r->ticks, r->cycles, MATCH_FOLD_RW)) {
            l->num_opcodes = merge_opcodes(&l->opcodes, l->num_opcodes, r->opcodes, r->num_opcodes);
            merge_result_ticks(l->ticks, r->ticks, l->cycles);
            // BCD was a bad candidate for a general-purpose PENALTYFLAG. Only include it if both
            // sides of the merge ran it (effectively, both sides only ran adc/sbc).
            bool one_has_bcd = (l->all_penalties ^ r->all_penalties) & PF_BCD;
            l->all_penalties |= r->all_penalties;
            if (one_has_bcd) l->all_penalties &= ~PF_BCD;

            struct grouped_results *lnext = l->next;

            *endp = l;
            l->next = NULL;
            endp = &l->next;

            l = lnext;

            struct grouped_results *rnext = r->next;
            free_grouped_results_node(r);

            if (rprev) rprev->next = rnext;
            else rhs = rnext;

            r = rnext;
        }
        else if (r->next) {
            rprev = r;
            r = r->next;
        }
        else {
            struct grouped_results *lnext = l->next;
            *endp = l;
            l->next = NULL;
            endp = &l->next;

            l = lnext;

            r = rhs;
            rprev = NULL;
        }
    }
    if (l) *endp = l;
    else *endp = r;

    return results;
}

static char const *penalty_set_string(int penalties);

static struct grouped_results *collect_results(struct test_group *group) {
    struct grouped_results *results = NULL;
    for (int flags = 0; flags < PENALTYFLAGS_BOUND; flags++) {
        struct addrmode_test *batch = &group->tests[flags];
        if (batch->valid) {
            struct grouped_results *g = collect_batch_results(batch);
            results = merge_groups(results, g);
        }
    }
    // relevant penalties for each group of results is the set of all penalties run in
    // that group, minus any penalty run in every other group
    int run_in_all = ALL_PENALTYFLAGS;
    for (struct grouped_results *r = results; r; r = r->next) {
        run_in_all &= r->all_penalties;
    }
    for (struct grouped_results *r = results; r; r = r->next) {
        r->relevant_penalties = r->all_penalties & ~run_in_all;
    }
    return results;
}

__attribute__((unused))
static bool abso_no_jmp(uint8_t opcode, bool is65c816) {
    return get_addrmode(opcode, is65c816) == abso && !is_jump_or_branch(opcode, is65c816);
}

static char const *penalty_set_string(int penalties) {
    static char str[128] = "";
    memset(str, 0, sizeof(str));
    size_t len = 0;

    if (penalties & PF_INDEXPAGE) {
        penalties &= ~PF_INDEXPAGE;
        len += snprintf(str+len, sizeof(str)-len, "INDEXPAGE%s", penalties ? ", " : "");
    }
    if (penalties & PF_DPALIGN) {
        penalties &= ~PF_DPALIGN;
        len += snprintf(str+len, sizeof(str)-len, "DPALIGN%s", penalties ? ", " : "");
    }
    if (penalties & PF_BCD) {
        penalties &= ~PF_BCD;
        len += snprintf(str+len, sizeof(str)-len, "BCD");
    }
    assert(len < sizeof(str));
    return str;
}

static inline uint32_t penalty_count(enum PENALTYFLAGS penalties) {
    return stdc_count_ones((uint32_t)penalties);
}

static inline int push_count(uint8_t opcode, struct common_test_attrs *attrs) {
    if (is_push(opcode, attrs->is65c816)) {
        if (opcode == 0x48 /* pha */)
            return 1 + !attrs->m;
        if (opcode == 0xDA /* phx */ || opcode == 0x5A /* phy */)
            return 1 + !attrs->x;
        if (opcode == 0x08 /* php */ || opcode == 0x8B /* phb */ || opcode == 0x4B /* phk */)
            return 1;
        if (opcode == 0x0B /* phd */)
            return 2;
    } else if (is_jsr(opcode, attrs->is65c816)) {
        if (opcode == 0x22 /* jsl */)
            return 3;
        return 2;
    } else if (is_software_interrupt(opcode, attrs->is65c816)) {
        return 3 + !attrs->e;
    }
    return 0;
}

static void print_grouped_results(struct grouped_results *results, struct common_test_attrs *attrs) {
    bool is65c816 = attrs->is65c816;
    char const *funcname = attrs->funcname;

    logln("================================================================================");
    if (!results) {
        logln("No results for %s\n", funcname);
    }
    char const **mnemonics = is65c816 ? mnemonics_c816 : mnemonics_c02;
    while (results) {
        uint8_t alphabetical_opcodes[256] = {};
        memcpy(alphabetical_opcodes, results->opcodes, results->num_opcodes);
        qsort_r(alphabetical_opcodes, results->num_opcodes, 1, compare_opcode, mnemonics);

        uint8_t opcode = alphabetical_opcodes[0];
        {
            char line[32];
            size_t len = 0;
            int32_t ea;
            TESTPROG[0] = opcode;
            TESTPROG[1] = 0x34;
            TESTPROG[2] = 0x12;
            TESTPROG[3] = 0xab;
            regs.is65c816 = is65c816;
            regs.e = 1;
            uint8_t status = ((uint8_t)attrs->m << 5) | ((uint8_t)attrs->x << 4);
            regs.status = status;
            disasm(0, 0, TESTPROG, line, sizeof(line)-1, 0, status, &ea);
            len = strnlen(line, sizeof(line)-1);
            while(len && line[len-1] == ' ') len--;
            for (size_t i = 3; i < len; i++) line[i] = toupper(line[i]);

            bool has_arg = len > 4; // instruction has an argument
            log ("%s: ", funcname);
            if (has_arg) {
                log("%.*s", (int)len, line);
                if (results->num_opcodes > 1) log(" /// ");
            }
            if (results->num_opcodes > 1 || !has_arg) {
                for (size_t i = 0; i < results->num_opcodes; i++) {
                    uint8_t opcode = alphabetical_opcodes[i];
                    log("%.*s", is_rockwell(opcode, is65c816) ? 4 : 3, mnemonics[opcode]);
                    if (i+1 < results->num_opcodes) log(", ");
                }
            }
            logln("");
        }
        log("%s /// ", attrs_str(attrs));
        // special case branches because there's no penalty flags for them
        if (is_branch(opcode, is65c816)) {
            if (strstr(funcname, "nottaken"))
                log("No penalties");
            else if (strstr(funcname, "taken")) {
                log("1 relevant penalty: TAKEN");
            }
            else {
                log("%d relevant penalt%s: TAKEN", attrs->e ? 2 : 1, attrs->e ? "ies" : "y");
                if (attrs->e)
                    log(", CROSSPAGE");
                else
                    log(" [CROSSPAGE had no effect]");
            }
        }
        else if (results->all_penalties == PF_NONE)
            log("No penalties");
        else {
            uint32_t relevant_count = penalty_count(results->relevant_penalties);
            if (relevant_count == 0)
                log("No relevant penalties");
            else
                log("%u relevant penalt%s: %s", relevant_count,
                    relevant_count > 1 ? "ies" : "y",
                    penalty_set_string(results->relevant_penalties));
            enum PENALTYFLAGS irrelevant = results->all_penalties & ~results->relevant_penalties;
            if (irrelevant) {
                log("  [%s had no effect]", penalty_set_string(irrelevant));
            }
        }
        logln("");
        uint32_t data_addr = 0;
        int data_addr_bytes = 0;
        for (int i = 0; i < results->cycles; i++) {
            struct mem_access *acc = &results->ticks[i];
            if (acc->address - acc->pc < 5) {
                if (acc->address > acc->pc && is_indirect_jmp_or_jsr(opcode, is65c816) && data_addr_bytes < 2) {
                    data_addr |= (uint32_t)acc->value << (8 * data_addr_bytes++);
                }
            }
            else if (acc->acctype == ACC_READ && is_any_dp_indir(opcode, is65c816) && acc->address < 0x100) {
                data_addr |= (uint32_t)acc->value << (8 * data_addr_bytes++);
            } else if (acc->acctype == ACC_READ && is_sridy(opcode, is65c816) && acc->address - 0x100 < 0x100) {
                data_addr |= (uint32_t)acc->value << (8 * data_addr_bytes++);
            }
            else if (acc->acctype != ACC_NONE && data_addr_bytes == 0) {
                data_addr = acc->address;
                break;
            }
        }

        int dpind_start = -1;
        int pullcnt = 0;
        int pushrem = push_count(opcode, attrs);
        for (int i = 0; i < results->cycles; i++) {
            struct mem_access *acc = &results->ticks[i];
            log("\t%u: ", acc->tick);
            char const *data = NULL;
            if (is_jmp(opcode, is65c816) || is_jsr(opcode, is65c816)) {
                if (acc->address == data_addr) data = "NEW PCL";
                else if (acc->address == data_addr+1) data = "NEW PCH";
                else if (acc->address == data_addr+2) data = "NEW PBR";
            }
            else if (acc->acctype == ACC_READ && ((is_any_dp_indir(opcode, is65c816) && acc->address < 0x100) || ((is_sridy(opcode, is65c816) && acc->address - 0x100 < 0x100)))) {
                if (dpind_start < 0) dpind_start = acc->address;
                if ((int)acc->address - dpind_start == 0) data = "AAL";
                if ((int)acc->address - dpind_start == 1) data = "AAH";
                if ((int)acc->address - dpind_start == 2) data = "AAB";
            }
            else {
                uint32_t addrdiff = acc->address - data_addr;
                if ((int32_t)addrdiff < 0) addrdiff = -(int32_t)addrdiff;
                addrdiff &= ~4u;
                if (addrdiff == 0) data = "DATA L";
                else if (addrdiff == 1) data = "DATA H";
                else if (addrdiff == 2) data = "DATA B";
            }

            if (acc->acctype == ACC_NONE) logln("IO");
            else if (acc->acctype == ACC_READ) {
                int addroff = acc->address - acc->pc;
                if (addroff == 0)
                    logln("READ  OPCODE (PC)");
                else if (addroff == 1 || addroff == 2) {
                    if (is_jmp_or_jsr(opcode, is65c816) && !is_indirect_jmp_or_jsr(opcode, is65c816))
                        logln("READ  NEW PC%c (PC+%d)", addroff == 1 ? 'L' : 'H', addroff);
                    else if (is_any_absolute(opcode, is65c816) || is_any_absolute_long(opcode, is65c816))
                        logln("READ  AA%c (PC+%d)", addroff == 1 ? 'L' : 'H', addroff);
                    else if (is_immediate(opcode, is65c816))
                        logln("READ  ID%c (PC+%d)", addroff == 1 ? 'L' : 'H', addroff);
                    else if (is_any_dp(opcode, is65c816))
                        logln("READ  DO  (PC+%d)", addroff);
                    else if (is_any_stack_rel(opcode, is65c816))
                        logln("READ  SO  (PC+%d)", addroff);
                    else if (is_block_move(opcode, is65c816))
                        logln("READ  %cDB (PC+%d)", addroff == 1 ? 'D' : 'S', addroff);
                    else if (is_any_rel(opcode, is65c816))
                        logln("READ  OFFSET %c (PC+%d)", addroff == 1 ? 'L' : 'H', addroff);
                    else if (is_rockwell_branch(opcode, is65c816)) {
                        if (addroff == 1)
                            logln("READ  DO  (PC+%d)", addroff);
                        else
                            logln("READ  OFFSET L (PC+%d)", addroff);
                    }
                    else
                        logln("READ  PC+%d (%04hX)", addroff, acc->address);
                }
                else if (addroff == 3) {
                    if (is_jmp_or_jsr(opcode, is65c816) && !is_indirect_jmp_or_jsr(opcode, is65c816))
                        logln("READ  NEW PBR (PC+3)");
                    else if (is_any_absolute_long(opcode, is65c816))
                        logln("READ  AAB (PC+3)");
                    else
                        logln("READ  PC+%d (%04hX)", addroff, acc->address);
                }
                else if (acc->address < 0x200 && acc->address >= 0x100 && !is_any_stack_rel(opcode, is65c816)) {
                    pullcnt++;
                    if (is_pull(opcode, is65c816)) {
                        logln("PULL  REG %c (%04hX)", pullcnt == 1 ? 'L' : 'H', acc->address);
                    }
                    else if (is_return(opcode, is65c816)) {
                        int not_rti = opcode != 0x40;
                        char *regname[] = { "P", "PCL", "PCH", "PBR" };
                        logln("PULL  NEW %s (%04hX)", regname[pullcnt + not_rti - 1], acc->address);
                    }
                    else
                        logln("PULL  (%04hX)", acc->address);
                }
                else if (data)
                    logln("READ  %s (%04hX)", data, acc->address);
                else if (acc->address >= 0xffe0)
                    logln("READ  AAV%c", (acc->address & 1) ? 'H' : 'L');
                else
                    logln("READ  %04hX !!CAN'T DETERMINE", acc->address);
            }
            else if (acc->acctype == ACC_WRITE) {
                if (acc->address < 0x200 && acc->address >= 0x100 && !is_any_stack_rel(opcode, is65c816)) {
                    pushrem--;
                    if (is_push(opcode, is65c816)) {
                        logln("PUSH  REG %c (%04hX)", pushrem == 0 ? 'L' : 'H', acc->address);
                    }
                    else if (is_jsr(opcode, is65c816) || is_software_interrupt(opcode, is65c816)) {
                        int not_irq = !is_software_interrupt(opcode, is65c816);
                        char *regname[] = { "P", "PCL", "PCH", "PBR" };
                        logln("PUSH  %s (%04hX)", regname[pushrem + not_irq], acc->address);
                    } else
                        logln("PUSH  (%04hX)", acc->address);
                }
                else if (data)
                    logln("WRITE %s (%04hX)", data, acc->address);
                else
                    logln("WRITE %04hX !!CAN'T DETERMINE", acc->address);
            }
            else if (data) logln("R/W   %s (%04hX)", data, acc->address);
            else logln("R/W   %04hX !!CAN'T DETERMINE", acc->address);
        }
        logln("");
        results = results->next;
    }
}

struct test_init_values {
    char const *funcname;
    bool (*opcode_filter)(uint8_t, bool);
};

static bool is_interrupt_test(uint8_t opcode, bool is65c816) {
    if (opcode == 0x00 /* brk */ || opcode == 0xCB /* wai */) return true;
    if (is65c816 && opcode == 0x02 /* cop */) return true;
    return false;
}

struct test_init_values all_c816_tests[] = {
    { "absolute", abso_no_jmp },
    { "absolute_jmp", is_any_absolute},
    { "absolute_jsr", is_any_absolute },
    { "absolute_rmw", is_any_absolute },
    { "absolute_indx_jmp", is_any_absolute },
    { "absolute_indx_jsr", is_any_absolute },
    { "absolute_ind_jml", is_any_absolute },
    { "absolute_ind_jmp", is_any_absolute },
    { "absolute_long", is_any_absolute_long },
    { "absolute_long_jml", is_any_absolute_long },
    { "absolute_long_jsl", is_any_absolute_long },
    { "absolute_long_x", is_any_absolute_long },
    { "absolute_x", is_any_absolute },
    { "absolute_x_rmw", is_any_absolute },
    { "absolute_y", is_any_absolute },
    { "accum", is_accum },
    { "block_move", is_block_move },
    { "direct", is_any_dp },
    { "direct_rmw", is_any_dp },
    { "direct_indx", is_any_dp },
    { "direct_ind", is_any_dp },
    { "direct_indy", is_any_dp },
    { "direct_long_indy", is_any_dp },
    { "direct_long_ind", is_any_dp },
    { "direct_x", is_any_dp },
    { "direct_x_rmw", is_any_dp },
    { "direct_y", is_any_dp },
    { "immed", is_immediate },
    { "immed_rep_sep", is_immediate },
    { "implied", is_implied },
    { "interrupts", is_interrupt_test },
    { "stack_push_pull", is_push_pull },
    { "stack_pea", is_immediate },
    { "stack_pei", is_any_dp },
    { "stack_per", is_any_rel },
    { "stack_rti", is_rti },
    { "stack_rts", is_return },
    { "stack_rtl", is_rtl },
    { "stack_rel", is_any_stack_rel },
    { "stack_rel_indy", is_any_stack_rel },
    { "relative_nottaken", is_any_rel },
    { "relative_taken", is_any_rel },
    { "relative_cross_page", is_any_rel },
};

static struct test_init_values all_c02_tests[] = {
    { "absolute", abso_no_jmp },
    { "absolute_jmp", is_any_absolute},
    { "absolute_jsr", is_any_absolute },
    { "absolute_rmw", is_any_absolute },
    { "absolute_indx_jmp", is_any_absolute },
    { "absolute_ind_jmp", is_any_absolute },
    { "absolute_x", is_any_absolute },
    { "absolute_x_rmw", is_any_absolute },
    { "absolute_y", is_any_absolute },
    { "accum", is_accum },
    { "zeropage", is_any_dp },
    { "zeropage_rmw", is_any_dp },
    { "zeropage_indx", is_any_dp },
    { "zeropage_ind", is_any_dp },
    { "zeropage_indy", is_any_dp },
    { "zeropage_x", is_any_dp },
    { "zeropage_x_rmw", is_any_dp },
    { "zeropage_y", is_any_dp },
    { "immed", is_immediate },
    { "implied", is_implied },
    { "interrupts", is_interrupt_test },
    { "stack_push_pull", is_push_pull },
    { "stack_rti", is_rti },
    { "stack_rts", is_return },
    { "relative_nottaken", is_any_rel },
    { "relative_taken", is_any_rel },
    { "relative_cross_page", is_any_rel },
    { "rockwell_bit_manip", is_rockwell },
    { "rockwell_branch_nottaken", is_rockwell },
    { "rockwell_branch_taken", is_rockwell },
    { "rockwell_cross_page", is_rockwell },
};


static void cleanup_results(struct grouped_results **gp) {
    free_grouped_results_list(*gp);
}

static bool c816_opcodes_tested[256];
static bool c02_opcodes_tested[256];

static void record_opcodes_tested(struct grouped_results *results, bool *opcodes_tested) {
    while (results) {
        for (size_t i = 0; i < results->num_opcodes; i++) {
            uint8_t opcode = results->opcodes[i];
            opcodes_tested[opcode] = true;
        }
        results = results->next;
    }
}

static void run_c816_test(struct test_init_values init) {
    // oopsies batch is huge (~3.7M)... just make it static, it's single use anyway
    static struct c816_batch batch;
    // if (strcmp(init.funcname, "direct_indy")) return;
    init_c816_batch(&batch, init.funcname, init.opcode_filter);
    run_c816_batch(&batch);
    validate_c816_batch(&batch);

    {
        __attribute__((cleanup(cleanup_results)))
            struct grouped_results *emu_results = collect_results(&batch.emulation);

        record_opcodes_tested(emu_results, c816_opcodes_tested);

        bindoutput(c816_emulation_log);
        print_grouped_results(emu_results, &batch.emulation.attrs);
    }
    for (uint8_t mx = 0; mx < 4; mx++) {
        __attribute__((cleanup(cleanup_results)))
            struct grouped_results *results = collect_results(&batch.native[mx]);
        record_opcodes_tested(results, c816_opcodes_tested);
        bindoutput(c816_native_logs[mx]);
        print_grouped_results(results, &batch.native[mx].attrs);
    }
}

static void run_c02_test(struct test_init_values init) {
    // about 700KB, make it static
    static struct test_group c02_tests;
    c02_tests = (struct test_group){
        .funcname = init.funcname,
        .is65c816 = false,
        .e = true, // e/m/x are meaningless, but leave them set b/c
                   // they're conceptually true
        .m = 1,
        .x = 1,
        .all_penalties = ALL_PENALTYFLAGS & ~PF_DPALIGN,
        .opcode_filter = init.opcode_filter,
    };

    run_test_group(&c02_tests);
    validate_test_group(&c02_tests);

    __attribute__((cleanup(cleanup_results)))
        struct grouped_results *results = collect_results(&c02_tests);

    record_opcodes_tested(results, c02_opcodes_tested);

    bindoutput(c02_log);
    print_grouped_results(results, &c02_tests.attrs);
}

static void create_dir_for_file(char const *path) {
    char copy[256] = {};
    if (strnlen(path, sizeof(copy)) == sizeof(copy))
        fail("path too long! %.*s...", (int)sizeof(copy), path);
    strncpy(copy, path, sizeof(copy)-1);
    char *dirpart = "";
    size_t missing_parts = 0;
    while (strcmp(dirpart, ".") && strcmp(dirpart, "/")) {
        dirpart = dirname(copy);
        struct stat st;
        if (stat(dirpart, &st) == 0) break;
        if (errno != ENOENT)
            failerrno("invalid directory: %s", dirpart);
        missing_parts++;
    }
    int dir = open(dirpart, O_RDONLY | O_DIRECTORY);
    if (dir < 0)
        failerrno("path is not writable or not a directory: %s", dirpart);

    dirpart = (dirpart == copy) ? strnul(dirpart) + 1 : copy;
    while (missing_parts-- > 0) {
        struct stat st;
        fstat(dir, &st);
        if (mkdirat(dir, dirpart, st.st_mode & 0777) < 0)
            failerrno("error creating dir %s", dirpart);
        int subdir = openat(dir, dirpart, O_RDONLY | O_DIRECTORY);
        if (subdir < 0) failerrno("error creating dir %s", dirpart);
        close(dir);
        dir = subdir;
        dirpart = strnul(dirpart) + 1;
    }

    close(dir);
}

static FILE *open_log_file(char const *path) {
    create_dir_for_file(path);
    FILE *f = fopen(path, "w");
    if (!f)
        failerrno("error opening file %s", path);
    return f;
}

void report_missed_opcodes(bool *opcodes_tested, bool is65c816) {
    char const *cpu = is65c816 ? "65816" : "65C02";

    int opcodes_missed = 0;
    for (int i = 0; i < 256; i++) {
        if (is_undefined_nop(i, is65c816) || i == 0xDB /* STP */) continue;
        if (!opcodes_tested[i]) opcodes_missed++;
    }

    if (opcodes_missed == 0) {
        logln("All %s opcodes tested! (excluding STP%s)",
              cpu, is65c816 ? "" : " and undefined NOPs");
    }
    else {
        logln("%d %s opcodes were not tested:", opcodes_missed, cpu);
        for (int i = 0; i < 256; i++) {
            if (is_undefined_nop(i, is65c816) || i == 0xDB /* STP */) continue;
            if (!opcodes_tested[i]) {
                char line[32];
                int32_t ea;
                TESTPROG[0] = (uint8_t)i;
                TESTPROG[1] = 0x0F;
                TESTPROG[2] = 0xF0;
                TESTPROG[3] = 0xAA;
                regs.is65c816 = is65c816;
                regs.e = 1;
                regs.status = 0x30;
                disasm(0, 0, TESTPROG, line, sizeof(line)-1, 0, 0x30, &ea);
                size_t len = strnlen(line, sizeof(line)-1);
                while (len && line[len-1] == ' ') len--;
                logln("\t%02X (%.*s)", i, (int)len, line);
            }
        }
    }
}

int main() {
    warn_rockwell = false;

    char const *c816_emulation_log_path = "./output/65c816_emulation.log";
    char c816_native_log_paths[4][256] = {};
    for (uint8_t mx = 0; mx < 4; mx++) {
        char *path = c816_native_log_paths[mx];
        sprintf(path, "./output/65c816_native_m%d_x%d.log", mx >> 1, mx & 1);
    }
    char const *c02_log_path = "./output/65c02.log";

    c816_emulation_log = open_log_file(c816_emulation_log_path);
    if (!c816_emulation_log) failerrno("failed to open %s", c816_emulation_log_path);
    for (uint8_t mx = 0; mx < 4; mx++) {
        c816_native_logs[mx] = open_log_file(c816_native_log_paths[mx]);
        if (!c816_native_logs[mx]) fail("failed to open %s", c816_native_log_paths[mx]);
    }
    for (size_t i = 0; i < countof(all_c816_tests); i++) {
        struct test_init_values init = all_c816_tests[i];
        run_c816_test(init);
    }

    report_missed_opcodes(c816_opcodes_tested, true);

    c02_log = open_log_file(c02_log_path);
    if (!c02_log) fail("failed to open %s", c02_log_path);

    for (size_t i = 0; i < countof(all_c02_tests); i++) {
        struct test_init_values init = all_c02_tests[i];
        run_c02_test(init);
    }

    report_missed_opcodes(c02_opcodes_tested, false);

    return 0;
}
