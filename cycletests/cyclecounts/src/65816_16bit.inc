;; Cycle accuracy tests for Commander X16 Emulator
;; Copyright (c) 2026 Catharine Manning
;; All rights reserved. License: 2-clause BSD

.code
.proc test_c816_16bit
    clc
    xce
    sep #$30

    stz z:ZPPTR
    lda #>ABSADDR
    sta z:ZPPTR+1
    stz z:ZPPTR+2

    lda #<(ABSADDR-1)
    sta z:ZPPTR_OFF
    lda #>(ABSADDR-1)
    sta z:ZPPTR_OFF+1
    stz z:ZPPTR_OFF+2

    ;; run every instruction to check for mismatch log
    ;; 16-bit M and X

    rep #$30
.a16
.i16

    cli
    nop

    ;; test mvn/mvp timing with interruptions
    ldx #ABSADDR
    ldy #ABSADDR+3
    lda #2
    mvn #00, #00
    ldx #ABSADDR+2
    ldy #ABSADDR+5
    lda #2
    mvp #00, #00

    ldx #1
    ldy #1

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

    txa
    tax

    tya
    tay

    tsx
    txs

    nop

    ldx #1
    ldy #1

    adc (ZPPTR)
    and (ZPPTR)
    cmp (ZPPTR)
    eor (ZPPTR)
    lda (ZPPTR)
    ora (ZPPTR)
    sbc (ZPPTR)
    sta (ZPPTR)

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

    lda #ABSADDR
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

    bit #$ff
    bit z:ZPPTR, X
    bit a:ABSADDR, X
    bit a:ABSADDR-1, X

    phx
    plx

    phy
    ply

    stz z:ZPWRT
    stz z:ZPWRT, x
    stz a:ABSADDR
    stz a:ABSADDR, x
    stz a:ABSADDR-1, x

    trb z:ZPWRT
    trb a:ABSADDR
    tsb z:ZPWRT
    tsb a:ABSADDR

    txy
    tyx

test_a16_i8:
    ;; do indexed stuff with 8-bit index
    I8

    adc a:ABSADDR, x ;; no page cross
    adc a:ABSADDR-1, x ;; page cross
    adc a:ABSADDR, y ;; no page cross
    adc a:ABSADDR-1, y ;; page cross
    adc (ZPPTR, x)
    adc (ZPPTR), y
    adc (ZPPTR_OFF), y ;; page cross
    adc z:ZPPTR, x

    sed ;; bcd on
    adc a:ABSADDR, x ;; no page cross
    adc a:ABSADDR-1, x ;; page cross
    adc a:ABSADDR, y ;; no page cross
    adc a:ABSADDR-1, y ;; page cross
    adc (ZPPTR, x)
    adc (ZPPTR), y
    adc (ZPPTR_OFF), y ;; page cross
    adc z:ZPPTR, x
    cld ;; bcd off

    and a:ABSADDR, x ;; no page cross
    and a:ABSADDR-1, x ;; page cross
    and a:ABSADDR, y ;; no page cross
    and a:ABSADDR-1, y ;; page cross
    and (ZPPTR, x)
    and (ZPPTR), y
    and (ZPPTR_OFF), y ;; page cross
    and z:ZPPTR, x

    asl a:ABSADDR, x ;; no page cross
    asl a:ABSADDR-1, x ;; page cross
    asl z:ZPWRT, x

    cmp a:ABSADDR, x ;; no page cross
    cmp a:ABSADDR-1, x ;; page cross
    cmp a:ABSADDR, y ;; no page cross
    cmp a:ABSADDR-1, y ;; page cross
    cmp (ZPPTR, x)
    cmp (ZPPTR), y
    cmp (ZPPTR_OFF), y ;; page cross
    cmp z:ZPPTR, x

    dec a:ABSADDR, x ;; no page cross
    dec a:ABSADDR-1, x ;; page cross
    dec z:ZPWRT, x

    eor a:ABSADDR, x ;; no page cross
    eor a:ABSADDR-1, x ;; page cross
    eor a:ABSADDR, y ;; no page cross
    eor a:ABSADDR-1, y ;; page cross
    eor (ZPPTR, x)
    eor (ZPPTR), y
    eor (ZPPTR_OFF), y ;; page cross
    eor z:ZPPTR, x

    inc a:ABSADDR, x ;; no page cross
    inc a:ABSADDR-1, x ;; page cross
    inc z:ZPWRT, x

    lda a:ABSADDR, x ;; no page cross
    lda a:ABSADDR-1, x ;; page cross
    lda a:ABSADDR, y ;; no page cross
    lda a:ABSADDR-1, y ;; page cross
    lda (ZPPTR, x)
    lda (ZPPTR), y
    lda (ZPPTR_OFF), y ;; page cross
    lda z:ZPPTR, x

    ldx a:ABSADDR, y ;; no page cross
    ldx a:ABSADDR-1, y ;; page cross
    ldx z:ZPPTR, y
    ldx #1

    ldy a:ABSADDR, x ;; no page cross
    ldy a:ABSADDR-1, x ;; page cross
    ldy z:ZPPTR, x
    ldy #1

    lsr a:ABSADDR, x ;; no page cross
    lsr a:ABSADDR-1, x ;; page cross
    lsr z:ZPWRT, x

    ora a:ABSADDR, x ;; no page cross
    ora a:ABSADDR-1, x ;; page cross
    ora a:ABSADDR, y ;; no page cross
    ora a:ABSADDR-1, y ;; page cross
    ora (ZPPTR, x)
    ora (ZPPTR), y
    ora (ZPPTR_OFF), y ;; page cross
    ora z:ZPPTR, x


    rol a:ABSADDR, x ;; no page cross
    rol a:ABSADDR-1, x ;; page cross
    rol z:ZPWRT, x

    ror a:ABSADDR, x ;; no page cross
    ror a:ABSADDR-1, x ;; page cross
    ror z:ZPWRT, x

    sbc a:ABSADDR, x ;; no page cross
    sbc a:ABSADDR-1, x ;; page cross
    sbc a:ABSADDR, y ;; no page cross
    sbc a:ABSADDR-1, y ;; page cross
    sbc (ZPPTR, x)
    sbc (ZPPTR), y
    sbc (ZPPTR_OFF), y ;; page cross
    sbc z:ZPPTR, x

    sed ;; bcd on
    sbc a:ABSADDR, x ;; no page cross
    sbc a:ABSADDR-1, x ;; page cross
    sbc a:ABSADDR, y ;; no page cross
    sbc a:ABSADDR-1, y ;; page cross
    sbc (ZPPTR, x)
    sbc (ZPPTR), y
    sbc (ZPPTR_OFF), y ;; page cross
    sbc z:ZPPTR, x
    cld ;; bcd off

    sta a:ABSADDR, x ;; no page cross
    sta a:ABSADDR-1, x ;; page cross
    sta a:ABSADDR, y ;; no page cross
    sta a:ABSADDR-1, y ;; page cross
    sta (ZPPTR-1, x)
    sta (ZPPTR), y
    sta (ZPPTR_OFF), y ;; page cross
    sta z:ZPWRT, x

    txa
    tax

    tya
    tay

    ldx #1
    ldy #1

    lda #ABSADDR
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

    adc [ZPPTR], Y
    and [ZPPTR], Y
    cmp [ZPPTR], Y
    eor [ZPPTR], Y
    lda [ZPPTR], Y
    ora [ZPPTR], Y
    sbc [ZPPTR], Y
    sta [ZPPTR], Y

    bit z:ZPPTR, X
    bit a:ABSADDR, X
    bit a:ABSADDR-1, X

    stz z:ZPWRT, x
    stz a:ABSADDR, x
    stz a:ABSADDR-1, x

test_a8_i16:
    ;; do indexed stuff with 16-bit index, 8-bit accum
    I16
    A8

    adc a:ABSADDR, x ;; no page cross
    adc a:ABSADDR-1, x ;; page cross
    adc a:ABSADDR, y ;; no page cross
    adc a:ABSADDR-1, y ;; page cross
    adc (ZPPTR, x)
    adc (ZPPTR), y
    adc (ZPPTR_OFF), y ;; page cross
    adc z:ZPPTR, x

    sed ;; bcd on
    adc a:ABSADDR, x ;; no page cross
    adc a:ABSADDR-1, x ;; page cross
    adc a:ABSADDR, y ;; no page cross
    adc a:ABSADDR-1, y ;; page cross
    adc (ZPPTR, x)
    adc (ZPPTR), y
    adc (ZPPTR_OFF), y ;; page cross
    adc z:ZPPTR, x
    cld ;; bcd off

    and a:ABSADDR, x ;; no page cross
    and a:ABSADDR-1, x ;; page cross
    and a:ABSADDR, y ;; no page cross
    and a:ABSADDR-1, y ;; page cross
    and (ZPPTR, x)
    and (ZPPTR), y
    and (ZPPTR_OFF), y ;; page cross
    and z:ZPPTR, x

    asl a:ABSADDR, x ;; no page cross
    asl a:ABSADDR-1, x ;; page cross
    asl z:ZPWRT, x

    cmp a:ABSADDR, x ;; no page cross
    cmp a:ABSADDR-1, x ;; page cross
    cmp a:ABSADDR, y ;; no page cross
    cmp a:ABSADDR-1, y ;; page cross
    cmp (ZPPTR, x)
    cmp (ZPPTR), y
    cmp (ZPPTR_OFF), y ;; page cross
    cmp z:ZPPTR, x

    dec a:ABSADDR, x ;; no page cross
    dec a:ABSADDR-1, x ;; page cross
    dec z:ZPWRT, x

    eor a:ABSADDR, x ;; no page cross
    eor a:ABSADDR-1, x ;; page cross
    eor a:ABSADDR, y ;; no page cross
    eor a:ABSADDR-1, y ;; page cross
    eor (ZPPTR, x)
    eor (ZPPTR), y
    eor (ZPPTR_OFF), y ;; page cross
    eor z:ZPPTR, x

    inc a:ABSADDR, x ;; no page cross
    inc a:ABSADDR-1, x ;; page cross
    inc z:ZPWRT, x

    lda a:ABSADDR, x ;; no page cross
    lda a:ABSADDR-1, x ;; page cross
    lda a:ABSADDR, y ;; no page cross
    lda a:ABSADDR-1, y ;; page cross
    lda (ZPPTR, x)
    lda (ZPPTR), y
    lda (ZPPTR_OFF), y ;; page cross
    lda z:ZPPTR, x

    ldx a:ABSADDR, y ;; no page cross
    ldx a:ABSADDR-1, y ;; page cross
    ldx z:ZPPTR, y
    ldx #1

    ldy a:ABSADDR, x ;; no page cross
    ldy a:ABSADDR-1, x ;; page cross
    ldy z:ZPPTR, x
    ldy #1

    lsr a:ABSADDR, x ;; no page cross
    lsr a:ABSADDR-1, x ;; page cross
    lsr z:ZPWRT, x

    ora a:ABSADDR, x ;; no page cross
    ora a:ABSADDR-1, x ;; page cross
    ora a:ABSADDR, y ;; no page cross
    ora a:ABSADDR-1, y ;; page cross
    ora (ZPPTR, x)
    ora (ZPPTR), y
    ora (ZPPTR_OFF), y ;; page cross
    ora z:ZPPTR, x


    rol a:ABSADDR, x ;; no page cross
    rol a:ABSADDR-1, x ;; page cross
    rol z:ZPWRT, x

    ror a:ABSADDR, x ;; no page cross
    ror a:ABSADDR-1, x ;; page cross
    ror z:ZPWRT, x

    sbc a:ABSADDR, x ;; no page cross
    sbc a:ABSADDR-1, x ;; page cross
    sbc a:ABSADDR, y ;; no page cross
    sbc a:ABSADDR-1, y ;; page cross
    sbc (ZPPTR, x)
    sbc (ZPPTR), y
    sbc (ZPPTR_OFF), y ;; page cross
    sbc z:ZPPTR, x

    sed ;; bcd on
    sbc a:ABSADDR, x ;; no page cross
    sbc a:ABSADDR-1, x ;; page cross
    sbc a:ABSADDR, y ;; no page cross
    sbc a:ABSADDR-1, y ;; page cross
    sbc (ZPPTR, x)
    sbc (ZPPTR), y
    sbc (ZPPTR_OFF), y ;; page cross
    sbc z:ZPPTR, x
    cld ;; bcd off

    sta a:ABSADDR, x ;; no page cross
    sta a:ABSADDR-1, x ;; page cross
    sta a:ABSADDR, y ;; no page cross
    sta a:ABSADDR-1, y ;; page cross
    sta (ZPPTR-1, x)
    sta (ZPPTR), y
    sta (ZPPTR_OFF), y ;; page cross
    sta z:ZPWRT, x

    txa
    tax

    tya
    tay

    ldx #1
    ldy #1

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

    adc [ZPPTR], Y
    and [ZPPTR], Y
    cmp [ZPPTR], Y
    eor [ZPPTR], Y
    lda [ZPPTR], Y
    ora [ZPPTR], Y
    sbc [ZPPTR], Y
    sta [ZPPTR], Y

    bit z:ZPPTR, X
    bit a:ABSADDR, X
    bit a:ABSADDR-1, X

    stz z:ZPWRT, x
    stz a:ABSADDR, x
    stz a:ABSADDR-1, x

    sei ;; disable interrupts to return

    sec
    xce
.a8
.i8
ret:
    rts
.endproc
.a8
.i8

test_a8_i16 = test_c816_16bit::test_a8_i16
test_a16_i8 = test_c816_16bit::test_a16_i8
