;; Cycle accuracy tests for Commander X16 Emulator
;; Copyright (c) 2026 Catharine Manning
;; All rights reserved. License: 2-clause BSD

.include "kernal.inc"
.include "vera.inc"
.include "65816.inc"

.import __MD5SUM_LOAD__

.export start

.segment "MD5SUM"
;; no content, but force the linker to generate it

.zeropage
;; These values are only accessed with .DP = $0000
PTR: .addr 0
PBANK: .byte 0
VIAIER: .byte 0
VIAACR: .byte 0
PC: .addr 0

;; for native handler
IRQ_TAIL_CYCLES = 71 ;; this many cycles from the point when VIA
                     ;; Timer 1 is restarted until control returns to
                     ;; the next instruction after the
                     ;; interrupt. 33cyc in irqh_native + 37 cycles in
                     ;; the Kernal + 1cyc so start the next instruction

IRQ_TAIL_CYCLES_EMU = 23

.data
szWriting: .asciiz "Writing timings file..."
szComplete: .asciiz "Done.\rPress any key to exit."
szBytes: .asciiz " bytes"

.bss
ZPSAVE: .res 128
IRQ_BACKUP: .addr 0
BRK_BACKUP: .addr 0
IRQ_BACKUP_EMU: .res 3 ;; overwriting the in-mem handler with 'jmp irqh_emu', which is 3 bytes

DECIMAL: .res 4 ;; 4 bytes to convert 3-byte size to decimal

TEST_KIND: .byte 0
SKIP: .byte 0
DOBRK: .byte 0
TIMESTART: .byte 0

STARTPTR: .addr 0 ;; PTR at start of a timings run
STARTPBANK: .byte 0

HEADER:
X16_SIG: .res 16
MD5SUM: .res 16
TOTAL_LEN: .res 3 ;; total length of the file
TK_65C02_LEN: .res 3
TK_65816_NATIVE_LEN: .res 3
TK_65816_EMU_LEN: .res 3
HEADER_END:
HEADER_LEN = * - HEADER

TK_65C02 = 0
TK_65816_NATIVE = 1
TK_65816_EMU = 2

.code
.proc start
    lda $01
    pha
    stz $01

    lda #$0f
    jsr Kernal::bsout

    lda #1
    sta $00 ;; start in ram bank 1

    ;; copy X16 sig and MD5SUM into header
    ldx #$0f
:   lda $c000, X ;; we're in ROM 0 already
    sta X16_SIG, X
    lda __MD5SUM_LOAD__, X
    sta MD5SUM, X
    dex
    bpl :-

    clc
    sep #3
    bcc :+
    ldx #<sz816
    ldy #>sz816
    bra :++
:   ldx #<szC02
    ldy #>szC02
:   jsr println

    sei ;; interrupts off

    ;; disable vera interrupts
    lda #1
    trb Vera::IEN
    sta Vera::ISR

    ;; set VIA Timer 1 and 2 to free run, no pb6/7
    lda VIA::acr
    sta VIAACR
    lda #%1110_0000
    trb VIA::acr

    lda VIA::ier
    sta VIAIER
    lda #%1100_0000
    sta VIA::ier ;; enable Timer 1 irq
    lda #%0011_1111
    sta VIA::ier ;; ensure other irqs are off

    lda #$ff
    sta VIA::ifr ;; clear any interrupts flags

    ;; replace native irq handler
    lda Vect::inirq
    sta IRQ_BACKUP
    lda Vect::inirq+1
    sta IRQ_BACKUP+1

    lda #<irqh_native
    sta Vect::inirq
    lda #>irqh_native
    sta Vect::inirq+1

    lda Vect::inbrk
    sta BRK_BACKUP
    lda Vect::inbrk+1
    sta BRK_BACKUP+1

    lda #<brkh_native
    sta Vect::inbrk
    lda #>brkh_native
    sta Vect::inbrk+1

    lda $fffe
    sta PTR
    lda $ffff
    sta PTR+1
    ldy #2
:   lda (PTR),y
    sta IRQ_BACKUP_EMU,y
    lda jmp_irqh_emu,y
    sta (PTR),y
    dey
    bpl :-

    ;; setup a timer that will fire right after the interrupt handler
    ;; returns, so each instruction will be immediately followed by
    ;; the interrupt
    lda #IRQ_TAIL_CYCLES - 3 ;; subtract 3 cycles: 1 for loading timer
                             ;; from latch, 1 for rolling over to
                             ;; FFFF, 1 bc it takes an extra cycle for
                             ;; the cpu to detect the irq level
    sta VIA::t1cl
    stz VIA::t1ch

    ;; initialize PTR and STARTPTR to $a000.
    stz PTR
    stz STARTPTR
    lda #$a0
    sta PTR+1
    sta STARTPTR+1
    lda #1
    sta PBANK
    sta STARTPBANK

    ;; save the high zeropage bc it gets clobbered in the test
    ldx #$7f
zpsave:
    lda $80, X
    sta ZPSAVE, X
    dex
    bpl zpsave

    clc
    sep #$03 ;; set carry iff 65816. I think the KERNAL uses $03 bc it's also a
             ;; NOP on 65C02? Though sep NOP ($E2) consumes the next byte so maybe
             ;; doesn't matter
    bcc test_65C02

    lda #TK_65816_NATIVE
    sta TEST_KIND

    ;; leave interrupts disabled, will enable at the start of tests
    inc SKIP
    jsr test_8bit

    tdc ;; ensure high byte is 0
    lda #4
    tcd
    inc SKIP
    jsr test_8bit

    tdc ;; ensure high byte is 0
    lda #0
    tcd
    inc SKIP
    jsr test_c816_16bit

    tdc ;; ensure high byte is 0
    lda #4
    tcd
    inc SKIP
    jsr test_c816_16bit

    tdc ;; ensure high byte is 0
    lda #0
    tcd
    ;; test mvn/mvp timings uninterrupted
    jsr test_mvn_mvp

    ldx #TK_65816_NATIVE_LEN - HEADER
    jsr store_length

    inc TEST_KIND ;; increment to 65816_EMU

test_65C02: ;; or emulation
    ;; if we branched here, TEST_KIND = 0 TK_65C02

    lda PTR
    sta STARTPTR
    lda PTR+1
    sta STARTPTR+1
    lda PBANK
    sta STARTPBANK

    lda #IRQ_TAIL_CYCLES_EMU - 3
    sta VIA::t1ll

    inc SKIP
    jsr test_8bit

    lda TEST_KIND
    cmp #TK_65C02
    beq @0

    tdc
    lda #4
    tcd
    inc SKIP
    jsr test_8bit

    tdc
    lda #0
    tcd
    ldx #TK_65816_EMU_LEN - HEADER
    bra :+
@0: ldx #TK_65C02_LEN - HEADER
:   jsr store_length

    lda #1
    sta STARTPBANK
    lda #$a0
    sta STARTPTR+1
    stz STARTPTR
    ldx #TOTAL_LEN - HEADER
    jsr store_length

    ;; restore clobbered high zeropage
    ldx #$7f
zprestore:
    lda ZPSAVE, X
    sta $80, X
    dex
    bpl zprestore

    ;; restore irq handler
    lda IRQ_BACKUP
    sta Vect::inirq
    lda IRQ_BACKUP+1
    sta Vect::inirq+1

    lda BRK_BACKUP
    sta Vect::inbrk
    lda BRK_BACKUP+1
    sta Vect::inbrk+1

    lda $fffe
    sta PTR
    lda $ffff
    sta PTR+1
    ldy #2
:   lda IRQ_BACKUP_EMU,y
    sta (PTR),y
    dey
    bpl :-

    lda VIAACR
    sta VIA::acr ;; restore ACR

    lda #$7f
    sta VIA::ifr ;; clear any leftover interrupt flags
    lda VIAIER
    ora #$80
    sta VIA::ier ;; re-enable previously enabled interrupts

    lda #1
    tsb Vera::IEN ;; reenable vsync interrupt

    cli ;; reenable interrupts

wait:
    ldx #<szWriting
    ldy #>szWriting
    jsr println

    lda TEST_KIND
    cmp #TK_65C02
    bne :+

    lda #binfile_c02_len
    ldx #<binfile_c02
    ldy #>binfile_c02
    bra write

:   lda #binfile_c816_len
    ldx #<binfile_c816
    ldy #>binfile_c816

write:
    jsr write_bin_file

    jsr printsize

    ldx #<szComplete
    ldy #>szComplete
    jsr println

:   wai
    jsr Kernal::getin
    beq :-

    pla
    sta $01
    jmp Kernal::cint
.endproc

;; Called with .X = length's offset into the header
.code
.proc store_length
    sec
    lda PBANK
    sbc STARTPBANK

    ;; each bank is $2000 bytes. bottom 3 bits become high 3 bits of the hibyte; remaining 5 bits are the bankbyte
    lsr
    ror HEADER+1,X
    lsr
    ror HEADER+1,X
    lsr
    ror HEADER+1,X
    sta HEADER+2,X

    sec
    lda PTR
    sbc STARTPTR
    sta HEADER,X
    lda PTR+1
    sbc STARTPTR+1
    clc
    adc HEADER+1,X
    sta HEADER+1,X

    rts

.endproc

.data
szC02: .asciiz "Running 65C02 timing tests..."
sz816: .asciiz "Running 65816 timing tests..."

.bss
HEXNUM: .res 3

.code
.proc printsize
    stz DECIMAL
    stz DECIMAL+1
    stz DECIMAL+2
    stz DECIMAL+3

    lda TOTAL_LEN
    sta HEXNUM
    lda TOTAL_LEN+1
    sta HEXNUM+1
    lda TOTAL_LEN+2
    sta HEXNUM+2

    clc
    lda #HEADER_LEN
    adc HEXNUM
    sta HEXNUM
    bcc :+
    inc HEXNUM+1
    bne :+
    inc HEXNUM+2

:   sed

    ldx #24 ;; source is 24 bits
:   asl HEXNUM
    rol HEXNUM+1
    rol HEXNUM+2

    ;; set DECIMAL := (2*DECIMAL)+carry
    lda DECIMAL
    adc DECIMAL
    sta DECIMAL
    lda DECIMAL+1
    adc DECIMAL+1
    sta DECIMAL+1
    lda DECIMAL+2
    adc DECIMAL+2
    sta DECIMAL+2
    lda DECIMAL+3
    adc DECIMAL+3
    sta DECIMAL+3
    dex
    bne :-

    cld

    lda DECIMAL+3
    beq :+
    inx
    jsr prhex
:   lda DECIMAL+2
    beq :+
    inx
:   cpx #0
    beq :+
    jsr prhex
:   lda DECIMAL+1
    beq :+
    inx
:   cpx #0
    beq :+
    jsr prhex
:   lda DECIMAL
    jsr prhex
    ldx #<szBytes
    ldy #>szBytes
    jmp println
.endproc

.code
.proc incptr
    inc PTR
    bne continue
    lda PTR+1
    inc
    cmp #$c0
    bcc :+
    inc $00
    inc PBANK
    lda #$a0
:   sta PTR+1
continue:
    rts
.endproc

.code
.proc irqh_native
    ;; invoked with M=0 I=0
    sep #$30
    jsr irqh_body ;; 15cyc after timer reset (incl rts)

    lda 18,S ;; low byte of real rti target (next instruction)
    sta PC
    lda 19,S ;; high byte
    sta PC+1

    stz VIA::t1ch ;; restart timer and clear interrupt flag. cycles after this insn determine timer length
    lda VIA::t2l  ;; 4cyc - store timer value for next subtraction. after branch for stable cycle difference
    sta TIMESTART ;; 4cyc

    rep #$30      ;; 3cyc - back to 16-bit for return
pull_and_ret:
    ply           ;; 5 cyc
    plx           ;; 5 cyc
    pla           ;; 5 cyc
ret:
    rti           ;; 7 cyc
.endproc ;; 33 cycles for return
.a8
.i8

.code
.proc irqh_body
    sec
    lda TIMESTART
    sbc VIA::t2l ;; subtract current timer value from previous
    sta TIMESTART
    dec SKIP ;; while SKIP is > 0, don't increment PTR, effectively skipping this
             ;; measurement (only up to 127 skips i guess, but that's fine)
    bpl ret
    stz SKIP
    sta (PTR) ;; time diff
    jsr incptr
    lda PC
    sta (PTR)
    jsr incptr
    lda PC+1
    sta (PTR)
    jsr incptr
ret:
    rts           ;; 6cyc
.endproc

brkh_native := irqh_native::pull_and_ret
coph_native := irqh_native::ret

.code
.proc irqh_emu
    pha
    phx
    tsx

    lda $103,X ;; status byte
    eor DOBRK ;; DOBRK will be set to $10 if we want to use BRK as the interrupt trigger
    bit #$10 ;; check BRK flag
    bne done

    tdc ;; tdc/tcd are 1-byte nop on 65C02, have no effect
    pha ;; only 8 bits but high byte is 0
    lda #0
    tcd

    jsr irqh_body

    lda $104,X
    sta PC
    lda $105,X
    sta PC+1

    pla ;; dp
    tcd ;; high byte still 0

    stz VIA::t1ch ;; restart timer and clear interrupt flag. cycles after this insn determine timer length
    lda VIA::t2l  ;; 4cyc - store timer value for next subtraction. after branch for stable cycle difference
    sta TIMESTART ;; 4cyc

done:
    plx           ;; 4cyc
    pla           ;; 4cyc
    rti           ;; 6cyc
.endproc
jmp_irqh_emu:
    jmp irqh_emu

.zeropage
;; These values are accessed inside tests when DP may be $0000 or $0004
ZPPTR: .res 4
.res 4 ;; duplicate ZPPTR for misaligned direct page
ZPWRT: .res 4
.res 4 ;; duplicate
ZPPTR_OFF: .res 4 ;; will contain the value in ZPPTR minus 1, to test page crossing timings for (dp),Y
.res 4 ;; duplicate

.bss
TESTBLOB: .res 256
ABSADDR = .hibyte(TESTBLOB+255) << 8
.assert ABSADDR .mod 256 = 0, error, "ABSADDR must be page aligned"

.include "./65816_8bit.inc"
.include "./65816_16bit.inc"

.assert test_8bit < test_c816_16bit && test_c816_16bit < test_a16_i8 && test_a16_i8 < test_a8_i16, error, "bincompare requires a specific test order"

.zeropage
SPTR: .addr 0

.code
.proc print
    pha
    stx SPTR
    sty SPTR+1

    ldy #0
loop:
    lda (SPTR), Y
    beq done
    jsr Kernal::bsout
    iny
    bne loop

done:
    ldy SPTR+1
    pla
    rts
.endproc

.code
.proc endl
    pha
    lda #$0d
    jsr Kernal::bsout
    pla
    rts
.endproc

.code
.proc println
    jsr print
    jmp endl
.endproc

.code
.proc prhex
    pha
    pha
    lsr
    lsr
    lsr
    lsr
    jsr prnib
    pla
    and #$0f
    jsr prnib
    pla
    rts

prnib:
    clc
    adc #$30
    cmp #$3a
    bcc :+
    adc #6
:   jsr Kernal::bsout
    rts
.endproc

.data
binfile_c816: .byte "@:TIMINGS_C816.BIN,S,W"
binfile_c816_len = * - binfile_c816
binfile_c02: .byte "@:TIMINGS_C02.BIN,S,W"
binfile_c02_len = * - binfile_c02

.zeropage
WRPTR: .addr 0
WRSIZE: .faraddr 0

;; Called with .A/.X/.Y set for SETNAM
.code
.proc write_bin_file
    phy
    phx
    pha

open:
    jsr Kernal::setnam

    lda #1
    ldx #8
    ldy #2
    jsr Kernal::setlfs

    jsr Kernal::open
    bcs end

    ldx #1
    jsr Kernal::ckout
    bcs end

    ldx #0
headerloop:
    lda HEADER, X
    jsr Kernal::bsout
    jsr Kernal::readst
    bne sec_end
    inx
    cpx #HEADER_LEN
    bcc headerloop

    lda TOTAL_LEN
    sta WRSIZE
    lda TOTAL_LEN+1
    sta WRSIZE+1
    lda TOTAL_LEN+2
    sta WRSIZE+2

    lda #$a0
    sta WRPTR+1
    stz WRPTR
    lda #1
    sta $00

    ;; just do byte at a time
wrloop:
    ;; subtract first, ends when size rolls past 0
    sec
    lda WRSIZE
    sbc #1
    sta WRSIZE
    bcs write
    lda WRSIZE+1
    sbc #0
    sta WRSIZE+1
    bcs write
    lda WRSIZE+2
    beq wrdone
    dec WRSIZE+2

write:
    lda (WRPTR)
    jsr Kernal::bsout
    jsr Kernal::readst
    bne sec_end
    inc WRPTR
    bne wrloop
    lda WRPTR+1
    inc
    cmp #$c0
    bcc :+
    inc $00
    lda #$a0
:   sta WRPTR+1
    bra wrloop

wrdone:
    lda #1
    jsr Kernal::close

    clc
    bra end
sec_end:
    sec
end:
    php ;;save carry

    jsr Kernal::clrch

    lda #0
    jsr Kernal::setnam

    lda #15
    ldx #8
    ldy #15
    jsr Kernal::setlfs

    jsr Kernal::open

    ldx #15
    jsr Kernal::chkin

pr:
    jsr Kernal::getin
    jsr Kernal::bsout
    cmp #$0d
    bne pr

    jsr Kernal::close_all
    jsr Kernal::clrch

    plp ;; restore carry
    pla
    plx
    ply
    rts
.endproc

.bss
BASE_OFFSET: .byte 0

.code
.proc test_mvn_mvp
    clc
    xce

    lda #1
    sta $00
    lda $a000
    sta BASE_OFFSET
    lda PBANK
    sta $00

    I16
    ldx #ABSADDR
    ldy #ABSADDR+2
    lda VIA::t2l
    sta (PTR)       ;; 5cyc
    A16             ;; 3
    lda #1          ;; 3
mvn_pc:
    mvn #00, #00
    A8              ;; 3
    sec             ;; 2
    lda (PTR)       ;; 5
    sbc VIA::t2l    ;; 4
    sec
    sbc #27 ;; subtract 25 cycles of overhead and 2 more bc we're going to add the unnormalized nop cycle count
    clc
    adc BASE_OFFSET
    sta (PTR)
    jsr incptr
    lda #<mvn_pc
    sta (PTR)
    jsr incptr
    lda #>mvn_pc
    sta (PTR)
    jsr incptr

    ldx #ABSADDR+1
    ldy #ABSADDR+3
    lda VIA::t2l
    sta (PTR)       ;; 5cyc
    A16             ;; 3
    lda #1          ;; 3
mvp_pc:
    mvp #00, #00
    A8              ;; 3
    sec             ;; 2
    lda (PTR)       ;; 5
    sbc VIA::t2l    ;; 4
    sec
    sbc #27 ;; subtract 25 cycles of overhead and 2 more bc we're going to add the unnormalized nop cycle count
    clc
    adc BASE_OFFSET
    sta (PTR)
    jsr incptr
    lda #<mvp_pc
    sta (PTR)
    jsr incptr
    lda #>mvp_pc
    sta (PTR)
    jsr incptr

    sec
    xce
    rts
.endproc
.a8
.i8
