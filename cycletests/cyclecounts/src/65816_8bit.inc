;; Cycle accuracy tests for Commander X16 Emulator
;; Copyright (c) 2026 Catharine Manning
;; All rights reserved. License: 2-clause BSD

.code
.proc test_8bit
.data
INDIR: .addr jmpindir
INDIRX: .addr jmpindirx
INDIRL: .faraddr jmlindir
JSRINDIRX: .addr ret

.code
    lda TEST_KIND
    cmp #TK_65816_NATIVE
    bne :+ ;; leave emulation mode on, or this is a 65C02

    clc
    xce
    sep #$30
:
    stz z:ZPPTR
    lda #>ABSADDR
    sta z:ZPPTR+1
    stz z:ZPPTR+2

    lda #<(ABSADDR - 1)
    sta z:ZPPTR_OFF
    lda #>(ABSADDR - 1)
    sta z:ZPPTR_OFF+1
    stz z:ZPPTR_OFF+2

    ;; run every instruction to check for mismatch log
    ;; 8-bit M and X

    ldx #1
    ldy #1

    cli ;; enable interrupts in native mode
    nop ;; first one fires after nop
    nop ;; another nop bc we know it's 2 cycles. this will determine how many cycles to subtract from the timings

    adc a:ABSADDR
    adc a:ABSADDR, x ;; no page cross
    adc a:ABSADDR-1, x ;; page cross
    adc a:ABSADDR, y ;; no page cross
    adc a:ABSADDR-1, y ;; page cross
    adc #$42
    adc (ZPPTR, x)
    adc (ZPPTR), y
    adc (ZPPTR_OFF), y ;; page cross
    adc z:ZPPTR
    adc z:ZPPTR, x

    sed ;; bcd on
    adc a:ABSADDR
    adc a:ABSADDR, x ;; no page cross
    adc a:ABSADDR-1, x ;; page cross
    adc a:ABSADDR, y ;; no page cross
    adc a:ABSADDR-1, y ;; page cross
    adc #$42
    adc (ZPPTR, x)
    adc (ZPPTR), y
    adc (ZPPTR_OFF), y ;; page cross
    adc z:ZPPTR
    adc z:ZPPTR, x
    cld ;; bcd off

    and a:ABSADDR
    and a:ABSADDR, x ;; no page cross
    and a:ABSADDR-1, x ;; page cross
    and a:ABSADDR, y ;; no page cross
    and a:ABSADDR-1, y ;; page cross
    and #$42
    and (ZPPTR, x)
    and (ZPPTR), y
    and (ZPPTR_OFF), y ;; page cross
    and z:ZPPTR
    and z:ZPPTR, x

    asl a:ABSADDR
    asl a:ABSADDR, x ;; no page cross
    asl a:ABSADDR-1, x ;; page cross
    asl
    asl z:ZPWRT
    asl z:ZPWRT, x

    sei
    inc SKIP
    jsr branch_test_no_cross

    cli
    nop

    bit a:ABSADDR
    bit z:ZPPTR

    cmp a:ABSADDR
    cmp a:ABSADDR, x ;; no page cross
    cmp a:ABSADDR-1, x ;; page cross
    cmp a:ABSADDR, y ;; no page cross
    cmp a:ABSADDR-1, y ;; page cross
    cmp #$42
    cmp (ZPPTR, x)
    cmp (ZPPTR), y
    cmp (ZPPTR_OFF), y ;; page cross
    cmp z:ZPPTR
    cmp z:ZPPTR, x

    cpx a:ABSADDR
    cpx #0
    cpx z:ZPPTR

    cpy a:ABSADDR
    cpy #0
    cpy z:ZPPTR

    dec a:ABSADDR
    dec a:ABSADDR, x ;; no page cross
    dec a:ABSADDR-1, x ;; page cross
    dec z:ZPWRT
    dec z:ZPWRT, x

    dex
    dey

    inx
    iny

    eor a:ABSADDR
    eor a:ABSADDR, x ;; no page cross
    eor a:ABSADDR-1, x ;; page cross
    eor a:ABSADDR, y ;; no page cross
    eor a:ABSADDR-1, y ;; page cross
    eor #$42
    eor (ZPPTR, x)
    eor (ZPPTR), y
    eor (ZPPTR_OFF), y ;; page cross
    eor z:ZPPTR
    eor z:ZPPTR, x

    inc a:ABSADDR
    inc a:ABSADDR, x ;; no page cross
    inc a:ABSADDR-1, x ;; page cross
    inc z:ZPWRT
    inc z:ZPWRT, x

    jmp :+
:   jmp (INDIR)
jmpindir:
    jmp (INDIRX - 1, X)
jmpindirx:
    jsr ret

    lda a:ABSADDR
    lda a:ABSADDR, x ;; no page cross
    lda a:ABSADDR-1, x ;; page cross
    lda a:ABSADDR, y ;; no page cross
    lda a:ABSADDR-1, y ;; page cross
    lda #$42
    lda (ZPPTR, x)
    lda (ZPPTR), y
    lda (ZPPTR_OFF), y ;; page cross
    lda z:ZPPTR
    lda z:ZPPTR, x

    ldx a:ABSADDR
    ldx a:ABSADDR, y ;; no page cross
    ldx a:ABSADDR-1, y ;; page cross
    ldx z:ZPPTR
    ldx z:ZPPTR, y
    ldx #1

    ldy a:ABSADDR
    ldy a:ABSADDR, x ;; no page cross
    ldy a:ABSADDR-1, x ;; page cross
    ldy z:ZPPTR
    ldy z:ZPPTR, x
    ldy #1

    lsr a:ABSADDR
    lsr a:ABSADDR, x ;; no page cross
    lsr a:ABSADDR-1, x ;; page cross
    lsr
    lsr z:ZPWRT
    lsr z:ZPWRT, x

    ora a:ABSADDR
    ora a:ABSADDR, x ;; no page cross
    ora a:ABSADDR-1, x ;; page cross
    ora a:ABSADDR, y ;; no page cross
    ora a:ABSADDR-1, y ;; page cross
    ora #$42
    ora (ZPPTR, x)
    ora (ZPPTR), y
    ora (ZPPTR_OFF), y ;; page cross
    ora z:ZPPTR
    ora z:ZPPTR, x

    pha
    pla
    php
    plp

    rol a:ABSADDR
    rol a:ABSADDR, x ;; no page cross
    rol a:ABSADDR-1, x ;; page cross
    rol
    rol z:ZPWRT
    rol z:ZPWRT, x

    ror a:ABSADDR
    ror a:ABSADDR, x ;; no page cross
    ror a:ABSADDR-1, x ;; page cross
    ror
    ror z:ZPWRT
    ror z:ZPWRT, x

    sbc a:ABSADDR
    sbc a:ABSADDR, x ;; no page cross
    sbc a:ABSADDR-1, x ;; page cross
    sbc a:ABSADDR, y ;; no page cross
    sbc a:ABSADDR-1, y ;; page cross
    sbc #$42
    sbc (ZPPTR, x)
    sbc (ZPPTR), y
    sbc (ZPPTR_OFF), y ;; page cross
    sbc z:ZPPTR
    sbc z:ZPPTR, x

    sed ;; bcd on
    sbc a:ABSADDR
    sbc a:ABSADDR, x ;; no page cross
    sbc a:ABSADDR-1, x ;; page cross
    sbc a:ABSADDR, y ;; no page cross
    sbc a:ABSADDR-1, y ;; page cross
    sbc #$42
    sbc (ZPPTR, x)
    sbc (ZPPTR), y
    sbc (ZPPTR_OFF), y ;; page cross
    sbc z:ZPPTR
    sbc z:ZPPTR, x
    cld ;; bcd off

    sec
    sed
    ; sei ;; dont want to set this until the end
    clc
    cld
    cli
    clv

    sta a:ABSADDR
    sta a:ABSADDR, x ;; no page cross
    sta a:ABSADDR-1, x ;; page cross
    sta a:ABSADDR, y ;; no page cross
    sta a:ABSADDR-1, y ;; page cross
    sta (ZPPTR-1, x)
    sta (ZPPTR), y
    sta (ZPPTR_OFF), y ;; page cross
    sta z:ZPWRT
    sta z:ZPWRT, x

    stx a:ABSADDR
    stx z:ZPWRT
    stx z:ZPWRT, y

    sty a:ABSADDR
    sty z:ZPWRT
    sty z:ZPWRT, x

    adc (ZPPTR)
    and (ZPPTR)
    cmp (ZPPTR)
    eor (ZPPTR)
    lda (ZPPTR)
    ora (ZPPTR)
    sbc (ZPPTR)
    sta (ZPPTR)

    bit #$ff
    bit z:ZPPTR, X
    bit a:ABSADDR, X
    bit a:ABSADDR-1, X

    stz z:ZPWRT
    stz z:ZPWRT, x
    stz a:ABSADDR
    stz a:ABSADDR, x
    stz a:ABSADDR-1, x

    txa
    tax

    tya
    tay

    phx
    plx

    phy
    ply

    trb z:ZPWRT
    trb a:ABSADDR
    tsb z:ZPWRT
    tsb a:ABSADDR

    wai

    ;; Will include the time for the handler
    brk #0

    nop

    sei
    inc SKIP
    jsr test_page_cross_branches

    lda TEST_KIND
    cmp #TK_65C02
    bne continue_c816_8bit

    ;; test 65C02-safe rti
    lda #>rti_c02
    pha
    lda #<rti_c02
    pha
    php
    pla
    and #%1111_1011
    pha

    inc SKIP
    cli
    nop

    rti
rti_c02:
    ;; OK to do this on C02 without breaking the stack pointer
    tsx
    txs

    sei

    inc SKIP
    jmp test_c02_only_ops

continue_c816_8bit:
    inc SKIP
    cli
    nop

    ;; test '816 tsx/txs here bc in native we need tcs to fix the broken stack
    ;; from 8-bit txs, but on 65C02 tcs/tsc are 1-cycle nops that throw off the
    ;; timings
    tsx
    tsc

    txs ;; the interrupt handler will overwrite part of the high zeropage, but we restore at exit
    tcs ;; 8-bit .X will destroy stack in native, so restore with tcs

    ;; remaining instructions are 65816 only

    ldx #1
    ldy #1

    lda #1
    pha

    adc 1,S
    and 1,S
    cmp 1,S
    eor 1,S
    lda 1,S
    ora 1,S
    sbc 1,S
    sta 1,S

    pla

    lda #>ABSADDR
    pha
    lda #<ABSADDR
    pha

    adc (1,S), y
    and (1,S), y
    cmp (1,S), y
    eor (1,S), y
    lda (1,S), y
    ora (1,S), y
    sbc (1,S), y
    sta (1,S), y

    pla
    pla

    adc f:ABSADDR
    and f:ABSADDR
    cmp f:ABSADDR
    eor f:ABSADDR
    lda f:ABSADDR
    ora f:ABSADDR
    sbc f:ABSADDR
    sta f:ABSADDR

    adc f:ABSADDR, X
    and f:ABSADDR, X
    cmp f:ABSADDR, X
    eor f:ABSADDR, X
    lda f:ABSADDR, X
    ora f:ABSADDR, X
    sbc f:ABSADDR, X
    sta f:ABSADDR, X

    adc f:ABSADDR-1, X
    and f:ABSADDR-1, X
    cmp f:ABSADDR-1, X
    eor f:ABSADDR-1, X
    lda f:ABSADDR-1, X
    ora f:ABSADDR-1, X
    sbc f:ABSADDR-1, X
    sta f:ABSADDR-1, X

    adc [ZPPTR]
    and [ZPPTR]
    cmp [ZPPTR]
    eor [ZPPTR]
    lda [ZPPTR]
    ora [ZPPTR]
    sbc [ZPPTR]
    sta [ZPPTR]

    adc [ZPPTR], Y
    and [ZPPTR], Y
    cmp [ZPPTR], Y
    eor [ZPPTR], Y
    lda [ZPPTR], Y
    ora [ZPPTR], Y
    sbc [ZPPTR], Y
    sta [ZPPTR], Y

    brl :+
:
    dec
    inc

    jml :+
:   jml (INDIRL)
jmlindir:

    jsl f:ret_long
    jsr (JSRINDIRX - 1, X)

    pea ret
    pei (ZPPTR)
    per ret

    pea :+ - 1
    rts
:

    pla
    pla
    pla
    pla
    pla
    pla

    phb
    plb

    phk
    pla

    phd
    pld

    phb
    pea :+ - 1
ret_long:
    rtl
:

    rep #1
    sep #1

    tdc
    tcd

    tsc
    tcs

    txy
    tyx

    wdm #$42

    xba

    ;; these timings will include the handler, but if they match on both machines then it's fine
    cop #0

    sei ;; turn off interrupts to figure out which mode we're in

    xce ;; put E in C
    bcs :+
    phb ;; in emu mode, push bank to set up rti test below
:
    php ;; save expected E state
    xce ;; restore E
    pla
    and #%1111_1011 ;; toggle off I bit so the next plp doesn't re-mask them
    pha
    inc SKIP ;; don't time the plp
    cli
    plp
    xce ;; get an xce timing

    pea :+
    php
    rti
:
    sei ;; and disable interrupts to exit
    sec
    xce
ret:
    rts
.endproc

.proc test_c02_only_ops
;; on real hardware, the 1-cycle nops mess up the interrupt trigger logic and the
;; irq handler doesn't run. For those, I put brks after each nop to trigger the
;; handler. I don't think there's a compelling reason to match this irq weirdness
;; in the emulator, but we should get the cycle timings and byte lengths right at
;; least

    lda #$10
    sta DOBRK ;; set DOBRK to the B flag so the irq handler will mask it off and
              ;; go through the normal irq code

    ;; I got the timings and byte lengths I list below from a test file posted
    ;; here: https://6502.org/forum/viewtopic.php?t=6618
    ;; https://6502.org/forum/download/file.php?id=11990&sid=3a448d0115e5a2eac716835d144fa8f3

    ;; This test confirms these timings and instruction lengths on real hardware

    ;; consume the SKIP
    brk #00

;; 1 cycle, 1 byte
.byte $03, $00, $00
.byte $13, $00, $00
.byte $23, $00, $00
.byte $33, $00, $00
.byte $43, $00, $00
.byte $53, $00, $00
.byte $63, $00, $00
.byte $73, $00, $00
.byte $83, $00, $00
.byte $93, $00, $00
.byte $A3, $00, $00
.byte $B3, $00, $00
.byte $C3, $00, $00
.byte $D3, $00, $00
.byte $E3, $00, $00
.byte $F3, $00, $00
.byte $0B, $00, $00
.byte $1B, $00, $00
.byte $2B, $00, $00
.byte $3B, $00, $00
.byte $4B, $00, $00
.byte $5B, $00, $00
.byte $6B, $00, $00
.byte $7B, $00, $00
.byte $8B, $00, $00
.byte $9B, $00, $00
.byte $AB, $00, $00
.byte $BB, $00, $00
.byte $EB, $00, $00
.byte $FB, $00, $00

    stz DOBRK
    inc SKIP
    cli
    nop

;; 2 cycles, 2 bytes
.byte $02, $02
.byte $22, $22
.byte $42, $42
.byte $62, $62
.byte $82, $82
.byte $C2, $C2
.byte $E2, $E2

;; 3 cycles, 2 bytes
.byte $44, $44

;; 4 cycles, 2 bytes
.byte $54, $54
.byte $D4, $D4
.byte $F4, $F4

;; 4 cycles, 3 bytes
.byte $DC, $DC, $DC
.byte $FC, $FC, $FC

;; 8 cycles, 3 bytes
.byte $5C, $5C, $5C

    ;; and the rockwell instructions

.pushcpu
.setcpu "W65C02"
    rmb0 ZPWRT
    rmb1 ZPWRT
    rmb2 ZPWRT
    rmb3 ZPWRT
    rmb4 ZPWRT
    rmb5 ZPWRT
    rmb6 ZPWRT
    rmb7 ZPWRT

    ;; test all with ZPWRT = 0
    bbr0 ZPWRT, :+
:   bbr1 ZPWRT, :+
:   bbr2 ZPWRT, :+
:   bbr3 ZPWRT, :+
:   bbr4 ZPWRT, :+
:   bbr5 ZPWRT, :+
:   bbr6 ZPWRT, :+
:   bbr7 ZPWRT, :+
:
    bbs0 ZPWRT, :+
:   bbs1 ZPWRT, :+
:   bbs2 ZPWRT, :+
:   bbs3 ZPWRT, :+
:   bbs4 ZPWRT, :+
:   bbs5 ZPWRT, :+
:   bbs6 ZPWRT, :+
:   bbs7 ZPWRT, :+
:

    ;; retest with ZPWRT = FF
    smb0 ZPWRT
    smb1 ZPWRT
    smb2 ZPWRT
    smb3 ZPWRT
    smb4 ZPWRT
    smb5 ZPWRT
    smb6 ZPWRT
    smb7 ZPWRT

    bbr0 ZPWRT, :+
:   bbr1 ZPWRT, :+
:   bbr2 ZPWRT, :+
:   bbr3 ZPWRT, :+
:   bbr4 ZPWRT, :+
:   bbr5 ZPWRT, :+
:   bbr6 ZPWRT, :+
:   bbr7 ZPWRT, :+
:
    bbs0 ZPWRT, :+
:   bbs1 ZPWRT, :+
:   bbs2 ZPWRT, :+
:   bbs3 ZPWRT, :+
:   bbs4 ZPWRT, :+
:   bbs5 ZPWRT, :+
:   bbs6 ZPWRT, :+
:   bbs7 ZPWRT, :+
:

    bbs0 ZPWRT, bbs_across_page
bbs_src:
bbr_across_page:

    sei
    rts

.res 100
bbs_across_page:
    stz ZPWRT
    bbr0 ZPWRT, bbr_across_page
bbr_src:
.assert .hibyte(bbs_src) <> .hibyte(bbs_across_page), error, "bbs does not cross page"
.assert .hibyte(bbr_src) <> .hibyte(bbr_across_page), error, "bbr does not cross page"
.popcpu
.endproc

.pushseg
.segment "BRANCHES" ;; aligned to a page
.proc branch_test_no_cross
    cli
    nop

    sec
    bcc :+
:   clc
    bcc :+
:   sec
    bcs :+
:   clc
    bcs :+

:   lda #1
    beq :+
:   lda #0
    beq :+
:   bmi :+
:   dec ;; $ff
    bmi :+
:   inc ;; $00
    bne :+
:   dec ;; $ff
    bne :+
:   bpl :+
:   inc ;; $00
    bpl :+
:   clv
    bvc :+
:   lda #$7f
    adc #2
    bvc :+
:   clv
    bvs :+
:   clc
    adc #$80
    bvs :+
:
    bra :+
:   sei
    rts
.assert .hibyte(*) = .hibyte(branch_test_no_cross), error, "branch tests cross a page"
.endproc

.res $b0

.proc test_page_cross_branches
    cli
    nop

    clc
    bcc bcc_target
bcc_source:
bcs_target:
    lda #0
    beq beq_target
beq_source:
bne_target:
    lda #0
    bpl bpl_target
bpl_source:
bmi_target:
    clv
    bvc bvc_target
bvc_source:
bvs_target:
    bra bra_target
bra_source:
.res 10
bcc_target:
    sec
    bcs bcs_target
bcs_source:
beq_target:
    inc
    bne bne_target
bne_source:
bpl_target:
    dec
    bmi bmi_target
bmi_source:
bvc_target:
    lda #$7f
    adc #1
    bvs bvs_target
bvs_source:
bra_target:
    sei
    rts

.assert .hibyte(bcc_target) <> .hibyte(bcc_source), error, "bcc does not cross page"
.assert .hibyte(bcs_target) <> .hibyte(bcs_source), error, "bcs does not cross page"
.assert .hibyte(beq_target) <> .hibyte(beq_source), error, "beq does not cross page"
.assert .hibyte(bne_target) <> .hibyte(bne_source), error, "bne does not cross page"
.assert .hibyte(bpl_target) <> .hibyte(bpl_source), error, "bpl does not cross page"
.assert .hibyte(bmi_target) <> .hibyte(bmi_source), error, "bmi does not cross page"
.assert .hibyte(bvc_target) <> .hibyte(bvc_source), error, "bvc does not cross page"
.assert .hibyte(bvs_target) <> .hibyte(bvs_source), error, "bvs does not cross page"
.assert .hibyte(bra_target) <> .hibyte(bra_source), error, "bra does not cross page"
.endproc
.popseg
