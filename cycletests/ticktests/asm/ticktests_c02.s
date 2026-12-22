;; Cycle accuracy tests for Commander X16 Emulator
;; Copyright (c) 2026 Catharine Manning
;; All rights reserved. License: 2-clause BSD

.setcpu "W65C02"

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

.assert __ZP_SIZE__ < 256, error, "Zeropage is too big?"
.assert __ZP_SIZE__ >= 4, error, "Zeropage is too small"

.code
.assert start = __CODE_START__, error, "start must be at start of CODE memory block"
.proc start
    BSSPTR = __ZP_START__
    BSSREM = BSSPTR + 2
.code
    lda #<__BSS_START__
    sta BSSPTR
    lda #>__BSS_START__
    sta BSSPTR+1

    lda #<__BSS_SIZE__
    sta BSSREM
    lda #>__BSS_SIZE__
    sta BSSREM+1

    ldy BSSREM
    beq bsszero
    lda #0
bssextra:
    dey
    sta (<BSSPTR),y
    bne bssextra

    clc
    lda BSSREM
    stz BSSREM
    adc BSSPTR
    sta BSSPTR
    bcc bsszero
    inc BSSPTR+1
    lda BSSREM+1
    beq dozp

    lda #0
    ldy #0
bsszero:
    sta (<BSSPTR), y
    iny
    bne bsszero
    inc BSSPTR+1
    dec BSSREM+1
    bne bsszero

dozp:
    ldx #0
zpzero:
    stz <__ZP_START__, X
    inx
    cpx #<__ZP_SIZE__
    bcc zpzero


    ldx #<ABS
    ldy #>ABS
    stx ZPPTR
    sty ZPPTR+1
    stx ZPPTR+4
    sty ZPPTR+5

top:
    jsr absolute
    jsr absolute_jmp
    jsr absolute_jsr
    jsr absolute_rmw
    ldx #0
    jsr absolute_indx_jmp
    jsr absolute_ind_jmp
    ldx #0
    jsr absolute_x
    ldx #0
    jsr absolute_x_rmw
    ldy #0
    jsr absolute_y
    jsr accum

    jsr zeropage
    jsr zeropage_rmw
    jsr zeropage_indx
    jsr zeropage_ind
    ldy #0
    jsr zeropage_indy
    ldx #0
    jsr zeropage_x
    ldx #0
    jsr zeropage_x_rmw
    ldy #0
    jsr zeropage_y

    jsr immed
    jsr implied
    jsr stack_push_pull
    jsr stack_rti
    jsr stack_rts
    jsr relative_nottaken
    jsr relative_taken
    jsr relative_cross_page

    jsr rockwell_bit_manip
    jsr rockwell_branch_nottaken
    jsr rockwell_branch_taken
    jsr rockwell_cross_page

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
.proc zeropage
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
.proc zeropage_rmw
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
.proc zeropage_indx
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
.proc zeropage_ind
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
.proc zeropage_indy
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
.proc zeropage_x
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
.proc zeropage_x_rmw
    asl ZP,X
    dec ZP,X
    inc ZP,X
    lsr ZP,X
    rol ZP,X
    ror ZP,X
    rts
.endproc

.code
.proc zeropage_y
    ldx ZP, Y
    stx ZP, Y
    rts
.endproc

.code
.proc immed
    adc #$00
    and #$00
    bit #$00
    cmp #$00
    cpx #$00
    cpy #$00
    eor #$00
    lda #$00
    ldx #$00
    ldy #$00
    ora #$00
    sbc #$00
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

    tsx
    txs

    txa
    tya

    rts
.endproc

;; no stp

.code
.proc interrupts
    brk #0
    wai
    rts
.endproc

.code
.proc stack_push_pull
    pha
    php
    phx
    phy

    ply
    plx
    plp
    pla
    rts
.endproc

.code
.proc stack_rti
    lda #>ret
    pha
    lda #<ret
    pha
    php
    rti
ret:
    rts
.endproc

.code
.proc stack_rts
    lda #>(ret-1)
    pha
    lda #<(ret-1)
    pha
ret:
    rts
.endproc

;; skip brk

.pushseg
.segment "BR_NOCROSS"
.proc relative_nottaken
    php
    pla
    and #$3C ;; clear N, V, Z, C
    pha
    plp
    bmi :+ ;; branch if N=1
:   bvs :+ ;; branch if V=1
:   beq :+ ;; branch if Z=1
:   bcs :+ ;; branch if C=1
:
    php
    pla
    ora #$C3 ;; set N, V, Z, C
    pha
    plp
    bpl :+ ;; branch if N=0
:   bvc :+ ;; branch if V=0
:   bne :+ ;; branch if Z=0
:   bcc :+ ;; branch if C=0
:   rts
.endproc

.proc relative_taken
    php
    pla
    ora #$C3 ;; set N, V, Z, C
    pha
    plp
    bmi :+ ;; branch if N=1
:   bvs :+ ;; branch if V=1
:   beq :+ ;; branch if Z=1
:   bcs :+ ;; branch if C=1
:
    php
    pla
    and #$3C ;; clear N, V, Z, C
    pha
    plp
    bpl :+ ;; branch if N=0
:   bvc :+ ;; branch if V=0
:   bne :+ ;; branch if Z=0
:   bcc :+ ;; branch if C=0
:
    bra :+
:   rts
.endproc

.segment "BR_CROSS"
.proc relative_cross_page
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
.res 20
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
    php
    pla
    ora #$40
    pha
    plp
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

.code
.proc rockwell_bit_manip
    rmb0 ZP
    rmb1 ZP
    rmb2 ZP
    rmb3 ZP
    rmb4 ZP
    rmb5 ZP
    rmb6 ZP
    rmb7 ZP

    smb0 ZP
    smb1 ZP
    smb2 ZP
    smb3 ZP
    smb4 ZP
    smb5 ZP
    smb6 ZP
    smb7 ZP
    rts
.endproc

.code
.proc rockwell_branch_nottaken
    stz ZP
    bbs0 ZP, :+
:   bbs1 ZP, :+
:   bbs2 ZP, :+
:   bbs3 ZP, :+
:   bbs4 ZP, :+
:   bbs5 ZP, :+
:   bbs6 ZP, :+
:   bbs7 ZP, :+
:
    dec ZP
    bbr0 ZP, :+
:   bbr1 ZP, :+
:   bbr2 ZP, :+
:   bbr3 ZP, :+
:   bbr4 ZP, :+
:   bbr5 ZP, :+
:   bbr6 ZP, :+
:   bbr7 ZP, :+
:

    rts
.endproc

.code
.proc rockwell_branch_taken
    stz ZP
    bbr0 ZP, :+
:   bbr1 ZP, :+
:   bbr2 ZP, :+
:   bbr3 ZP, :+
:   bbr4 ZP, :+
:   bbr5 ZP, :+
:   bbr6 ZP, :+
:   bbr7 ZP, :+
:
    dec ZP

    bbs0 ZP, :+
:   bbs1 ZP, :+
:   bbs2 ZP, :+
:   bbs3 ZP, :+
:   bbs4 ZP, :+
:   bbs5 ZP, :+
:   bbs6 ZP, :+
:   bbs7 ZP, :+
:
    rts
.endproc
.assert >* = >rockwell_branch_taken, error, "rockwell_taken branches cross page"

.code
.proc rockwell_cross_page
    stz ZP
    bbr0 ZP, bbr_across_page
bbr_src:
bbs_across_page:
    rts
.res 100
bbr_across_page:
    dec ZP
    bbs0 ZP, bbs_across_page
bbs_src:
.assert .hibyte(bbs_src) <> .hibyte(bbs_across_page), error, "bbs does not cross page"
.assert .hibyte(bbr_src) <> .hibyte(bbr_across_page), error, "bbr does not cross page"
.endproc
