.scope Vera
    Base = $9F20

    Addr_L       = (Base + $00)
    Addr_M       = (Base + $01)
    Addr_H       = (Base + $02)
    Data0        = (Base + $03)
    Data1        = (Base + $04)
    Ctrl         = (Base + $05)

    IEN          = (Base + $06)
    ISR          = (Base + $07)
    Irq_Line_L   = (Base + $08)

    DC_Video     = (Base + $09)
    DC_Hscale    = (Base + $0A)
    DC_Vscale    = (Base + $0B)
    DC_Border    = (Base + $0C)

    DC_Hstart    = (Base + $09)
    DC_Hstop     = (Base + $0A)
    DC_Vstart    = (Base + $0B)
    DC_Vstop     = (Base + $0C)

    L0_Config    = (Base + $0D)
    L0_Mapbase   = (Base + $0E)
    L0_Tilebase  = (Base + $0F)
    L0_Hscroll_L = (Base + $10)
    L0_Hscroll_H = (Base + $11)
    L0_Vscroll_L = (Base + $12)
    L0_Vscroll_H = (Base + $13)

    L1_Config    = (Base + $14)
    L1_Mapbase   = (Base + $15)
    L1_Tilebase  = (Base + $16)
    L1_Hscroll_L = (Base + $17)
    L1_Hscroll_H = (Base + $18)
    L1_Vscroll_L = (Base + $19)
    L1_Vscroll_H = (Base + $1A)

    Audio_Ctrl   = (Base + $1B)
    Audio_Rate   = (Base + $1C)
    Audio_Data   = (Base + $1D)

    SPI_Data     = (Base + $1E)
    SPI_Ctrl     = (Base + $1F)

    PSG_Base     = $1F9C0
    Palette_Base = $1FA00
    Sprites_Base = $1FC00

    ;; What the KERNAL uses, maybe we relocate
    Charset_Base = $1F000
    Text_Base    = $1B000
    Overlay_Base = $17000
.endscope
