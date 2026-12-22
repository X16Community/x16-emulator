;; Cycle accuracy tests for Commander X16 Emulator
;; Copyright (c) 2026 Catharine Manning
;; All rights reserved. License: 2-clause BSD

.setcpu "65816"
.include "65816.inc"

.import __CODE_START__, __ZP_START__, __ZP_SIZE__, __BSS_START__, __BSS_SIZE__

.segment "ADDRTAG"
.addr __CODE_START__

.bss
.res 252
ABS: .res 16
.assert <(ABS + 4) = 0 , error, "ABS must be 4 bytes before the a page boundary"

.zeropage
.res 4 ;; padding so we can still access values with dp incremented
ZP: .res 4
.res 4 ;; this is "ZP" when D=0004
ZPPTR: .res 4
.res 4
PEI_TARGET: .res 4
.res 4

.code
.assert start = __CODE_START__, error, "start must be at start of CODE memory block"
.proc start
    clc
    xce
    I16
    ldx #0
zpzero:
    stz __ZP_START__, X
    inx
    cpx #__ZP_SIZE__
    bcc zpzero

    ldx #0
bsszero:
    stz __BSS_START__, X
    inx
    cpx #__BSS_SIZE__
    bcc bsszero

    ldx #ABS
    stx ZPPTR
    stx ZPPTR+4

    ldx #pei_target
    stx PEI_TARGET
    stx PEI_TARGET+4

    AI_8
    ; AI_16
    sec
    xce
top:
    jsr absolute
    jsr absolute_jmp
    jsr absolute_jsr
    jsr absolute_rmw
    ldx #0
    jsr absolute_indx_jmp
    ldx #0
    jsr absolute_indx_jsr
    jsr absolute_ind_jml
    jsr absolute_ind_jmp
    jsr absolute_long
    jsr absolute_long_jml
    jsr absolute_long_jsl
    ldx #0
    jsr absolute_long_x
    ldx #0
    jsr absolute_x
    ldx #0
    jsr absolute_x_rmw
    ldy #0
    jsr absolute_y
    jsr accum

    jsr block_move
    jsr direct
    jsr direct_rmw
    jsr direct_indx
    jsr direct_ind
    ldy #0
    jsr direct_indy
    ldy #0
    jsr direct_long_indy
    jsr direct_long_ind
    ldx #0
    jsr direct_x
    ldx #0
    jsr direct_x_rmw
    ldy #0
    jsr direct_y

    jsr immed
    jsr implied

    ; jsr interrupts ;; don't test in emu, brk will crash it

    jsr stack_push_pull
    jsr stack_pea
    jsr stack_pei
    jsr stack_per
    jsr stack_rti
    jsr stack_rts
    jsr stack_rtl
    jsr stack_rel
    ldy #0
    jsr stack_rel_indy
    jsr relative_nottaken
    jsr relative_taken
    jsr relative_cross_page

    AI_8
    sec
    xce
    rts
.endproc

.code
.proc absolute
    adc a:ABS
    and a:ABS
    bit a:ABS
    cmp a:ABS
    cpx a:ABS
    cpy a:ABS
    eor a:ABS
    lda a:ABS
    ldx a:ABS
    ldy a:ABS
    ora a:ABS
    sbc a:ABS
    sta a:ABS
    stx a:ABS
    sty a:ABS
    stz a:ABS
    rts
.endproc

.code
.proc absolute_jmp
    jmp :+
:   rts
.endproc

.code
.proc absolute_jsr
    jsr :+
:   rts
.endproc

.code
.proc absolute_rmw
    asl a:ABS
    dec a:ABS
    inc a:ABS
    lsr a:ABS
    rol a:ABS
    ror a:ABS
    trb a:ABS
    tsb a:ABS
    rts
.endproc

.code
.proc absolute_indx_jmp
.data
TARGET: .addr target
.res 2
.addr target
.code
    jmp (TARGET,X)
target:
    rts
.endproc

.code
.proc absolute_indx_jsr
.data
TARGET: .addr target
    .res 2
.addr target
.code
    jsr (TARGET,X)
target:
    rts
.endproc

.code
.proc absolute_ind_jml
.data
TARGET: .faraddr target
.res 1
.faraddr target
.code
    jml (TARGET)
target:
    rts
.endproc

.code
.proc absolute_ind_jmp
.data
TARGET: .addr target
.res 2
.addr target
.code
    jmp (TARGET)
target:
    rts
.endproc

.code
.proc absolute_long
    adc f:ABS
    and f:ABS
    cmp f:ABS
    eor f:ABS
    lda f:ABS
    ora f:ABS
    sbc f:ABS
    sta f:ABS

    rts
.endproc

.code
.proc absolute_long_jml
    jml f:ret
ret:
    rts
.endproc

.code
.proc absolute_long_jsl
    jsl f:longret
    rts
longret:
    rtl
.endproc

.code
.proc absolute_long_x
    adc f:ABS,X
    and f:ABS,X
    cmp f:ABS,X
    eor f:ABS,X
    lda f:ABS,X
    ora f:ABS,X
    sbc f:ABS,X
    sta f:ABS,X

    rts
.endproc

.code
.proc absolute_x
    adc a:ABS,X
    and a:ABS,X
    bit a:ABS,X
    cmp a:ABS,X
    eor a:ABS,X
    lda a:ABS,X
    ldy a:ABS,X
    ora a:ABS,X
    sbc a:ABS,X
    sta a:ABS,X
    stz a:ABS,X
    rts
.endproc

.code
.proc absolute_x_rmw
    asl a:ABS,X
    dec a:ABS,X
    inc a:ABS,X
    lsr a:ABS,X
    rol a:ABS,X
    ror a:ABS,X
    rts
.endproc

.code
.proc absolute_y
    adc a:ABS,Y
    and a:ABS,Y
    cmp a:ABS,Y
    eor a:ABS,Y
    lda a:ABS,Y
    ldx a:ABS,Y
    ora a:ABS,Y
    sbc a:ABS,Y
    sta a:ABS,Y
    rts
.endproc

.code
.proc accum
    asl
    dec
    inc
    lsr
    rol
    ror
    rts
.endproc

.code
.proc block_move
    clc
    xce
    php
    bcs done ;; don't test in emulation
    A8
    lda 1,S
    and #$30
    bne done ;; don't test unless M=0 and I=0
    AI_16
    lda #0
    ldx #ABS
    ldy #ABS+1
    mvn #0, #0

    lda #0
    ldx #ABS+1
    ldy #ABS+2
    mvp #0, #0
done:
    plp
    xce
    rts
.endproc
.a8
.i8

.code
.proc direct
    adc ZP
    and ZP
    bit ZP
    cmp ZP
    cpx ZP
    cpy ZP
    eor ZP
    lda ZP
    ldx ZP
    ldy ZP
    ora ZP
    sbc ZP
    sta ZP
    stx ZP
    sty ZP
    stz ZP
    rts
.endproc

.code
.proc direct_rmw
    asl ZP
    dec ZP
    inc ZP
    lsr ZP
    rol ZP
    ror ZP
    trb ZP
    tsb ZP
    rts
.endproc

.code
.proc direct_indx
    adc (ZPPTR,X)
    and (ZPPTR,X)
    cmp (ZPPTR,X)
    eor (ZPPTR,X)
    lda (ZPPTR,X)
    ora (ZPPTR,X)
    sbc (ZPPTR,X)
    sta (ZPPTR,X)
    rts
.endproc

.code
.proc direct_ind
    adc (ZPPTR)
    and (ZPPTR)
    cmp (ZPPTR)
    eor (ZPPTR)
    lda (ZPPTR)
    ora (ZPPTR)
    sbc (ZPPTR)
    sta (ZPPTR)
    rts
.endproc

.code
.proc direct_indy
    adc (ZPPTR),Y
    and (ZPPTR),Y
    cmp (ZPPTR),Y
    eor (ZPPTR),Y
    lda (ZPPTR),Y
    ora (ZPPTR),Y
    sbc (ZPPTR),Y
    sta (ZPPTR),Y
    rts
.endproc

.code
.proc direct_long_indy
    adc [ZPPTR],Y
    and [ZPPTR],Y
    cmp [ZPPTR],Y
    eor [ZPPTR],Y
    lda [ZPPTR],Y
    ora [ZPPTR],Y
    sbc [ZPPTR],Y
    sta [ZPPTR],Y
    rts
.endproc

.code
.proc direct_long_ind
    adc [ZPPTR]
    and [ZPPTR]
    cmp [ZPPTR]
    eor [ZPPTR]
    lda [ZPPTR]
    ora [ZPPTR]
    sbc [ZPPTR]
    sta [ZPPTR]
    rts
.endproc

.code
.proc direct_x
    adc ZP,X
    and ZP,X
    bit ZP,X
    cmp ZP,X
    eor ZP,X
    lda ZP,X
    ldy ZP,X
    ora ZP,X
    sbc ZP,X
    sta ZP,X
    sty ZP,X
    stz ZP,X
    rts
.endproc

.code
.proc direct_x_rmw
    asl ZP,X
    dec ZP,X
    inc ZP,X
    lsr ZP,X
    rol ZP,X
    ror ZP,X
    rts
.endproc

.code
.proc direct_y
    ldx ZP, Y
    stx ZP, Y
    rts
.endproc

.code
.proc immed
.a16 ;; 16-bit immeds will be $EAxx which will become an 8-bit immed followed by nop in 8-bit mode
.i16
    adc #$EA00
    and #$EA00
    bit #$EA00
    cmp #$EA00
    cpx #$EA00
    cpy #$EA00
    eor #$EA00
    lda #$EA00
    ldx #$EA00
    ldy #$EA00
    ora #$EA00
    sbc #$EA00
    rts
.a8
.i8
.endproc

.code
.proc immed_rep_sep
    rep #0
    sep #0
    rts
.endproc

.code
.proc implied
    php
    clc
    cld
    cli
    clv
    sec
    sed
    sei
    plp

    dex
    dey
    inx
    iny

    nop

    tax
    tay

    tdc
    tcd

    tsc
    tsx
    txs
    tcs

    txa
    txy
    tya
    tyx

    xba

    clc
    xce
    xce

    wdm #$42

    rts
.endproc

;; no stp

.code
.proc interrupts
    brk #0
    cop #0
    wai
    rts
.endproc

.code
.proc stack_push_pull
    pha
    phb
    php
    phd
    phk
    phx
    phy

    ply
    plx
    plb ;; paired with phk! guaranteed to be 1-byte. no plk
    pld
    plp
    plb
    pla
    rts
.endproc

.code
.proc stack_pea
    pea ret-1
ret:
    rts
.endproc

.code
.proc stack_pei
    pei (PEI_TARGET)
ret:
    rts
.endproc
pei_target := stack_pei::ret

.code
.proc stack_per
    per ret-1
ret:
    rts
.endproc

.code
.proc stack_rti
    tsc ;; save stack pointer
    phb
    pea ret
    php
    rti
ret:
    tcs ;; restore stack ptr, discarding b if we're in emu
    rts
.endproc

.code
.proc stack_rts
    pea ret-1
ret:
    rts
.endproc

.code
.proc stack_rtl
    phb
    pea ret-1
    rtl
ret:
    rts
.endproc

;; skip brk and cop

.code
.proc stack_rel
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
    rts
.endproc

.code
.proc stack_rel_indy
.a16
    lda #$EA05
    pha
    lda #$EA00
    pha ;; addr will either be $EA00 or $0500. both are safe to write to
    adc (1,S),Y
    and (1,S),Y
    cmp (1,S),Y
    eor (1,S),Y
    lda (1,S),Y
    ora (1,S),Y
    sbc (1,S),Y
    sta (1,S),Y
    pla
    pla
    rts
.endproc
.a8

.pushseg
.segment "BR_NOCROSS"
.proc relative_nottaken
    rep #$C3 ;; clear N, V, Z, C
    bmi :+ ;; branch if N=1
:   bvs :+ ;; branch if V=1
:   beq :+ ;; branch if Z=1
:   bcs :+ ;; branch if C=1
:
    sep #$C3 ;; set N, V, Z, C
    bpl :+ ;; branch if N=0
:   bvc :+ ;; branch if V=0
:   bne :+ ;; branch if Z=0
:   bcc :+ ;; branch if C=0
:   rts
.endproc

.proc relative_taken
    sep #$C3 ;; set N, V, Z, C
    bmi :+ ;; branch if N=1
:   bvs :+ ;; branch if V=1
:   beq :+ ;; branch if Z=1
:   bcs :+ ;; branch if C=1
:
    rep #$C3 ;; clear N, V, Z, C
    bpl :+ ;; branch if N=0
:   bvc :+ ;; branch if V=0
:   bne :+ ;; branch if Z=0
:   bcc :+ ;; branch if C=0
:
    bra :+
:   brl :+
:   rts
.endproc

.segment "BR_CROSS"
.proc relative_cross_page
    clc
    bcc bcc_target
bcc_source:
bcs_target:
    sep #$02
    beq beq_target
beq_source:
bne_target:
    rep #$80
    bpl bpl_target
bpl_source:
bmi_target:
    clv
    bvc bvc_target
bvc_source:
bvs_target:
    bra bra_target
bra_source:
.res 20
bcc_target:
    sec
    bcs bcs_target
bcs_source:
beq_target:
    rep #$02
    bne bne_target
bne_source:
bpl_target:
    sep #$80
    bmi bmi_target
bmi_source:
bvc_target:
    sep #$40
    bvs bvs_target
bvs_source:
bra_target:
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
