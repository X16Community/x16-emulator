;; Cycle accuracy tests for Commander X16 Emulator
;; Copyright (c) 2026 Catharine Manning
;; All rights reserved. License: 2-clause BSD

.import __CODE_LOAD__

.segment "BASHDR"
.word $0801
.org $0801
.word __CODE_LOAD__ - 2
.byte $45,$00,$9e
.byte "$80D"
.byte $00,$00,$00
