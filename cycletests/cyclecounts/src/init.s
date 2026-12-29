;; Cycle accuracy tests for Commander X16 Emulator
;; Copyright (c) 2026 Catharine Manning
;; All rights reserved. License: 2-clause BSD

.setcpu "65816"

.import __GOLDMEM_START__, __GOLDMEM_SIZE__, __ZP_START__, __ZP_SIZE__, start
.assert __ZP_SIZE__ >= 0 && __ZP_SIZE__ < 256, error, "Invalid zeropage"
tmp = <__ZP_START__
.segment "INIT"
init:
    php
    clc
    sep #3
    bcc :+ ;; is 65c02, skip xce
    xce ;; run in emulation mode
:   phy
    phx
    pha
    lda #(<__GOLDMEM_SIZE__ | >__GOLDMEM_SIZE__)
    beq zp

    lda #<__GOLDMEM_START__
    sta tmp
    lda #>__GOLDMEM_START__
    sta tmp+1

    lda #0 ;; A is 0 throughout (no indirect stz)
    ldy #0
    ldx #>__GOLDMEM_SIZE__
    beq @tail
:   sta (tmp),y
    iny
    bne :-
    inc tmp+1
    dex
    bne :-
@tail:
    cpy #<__GOLDMEM_SIZE__
    beq zp
    sta (tmp),y
    iny
    bra @tail

zp:
    ldx #<__ZP_SIZE__
    beq done
:   dex
    stz <__ZP_START__,x
    bne :-

done:
    pla
    plx
    ply
    plp
    jmp start
