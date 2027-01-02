; Battle effect sprite slots and the cliff impact particle system.
.segment "ROUND_BAG"
.scope ImpactSprites
.a8
.i16
.org $1d875f
DrawEffect:
    lda $1540
    cmp #$95
    bne DrawSlot
    cpx #0
    beq Smoke
Inactive:
    rtl
Smoke:
    lda $1558
    bpl Inactive
    ldx #8
    jsl StartSmoke
    jsl DrawSlot
    ldx #16
    jsl StartSmoke
    jsl DrawSlot
    ldx #0
DrawSlot:
    lda $1558,x
    bpl Inactive
    sta $1f
    lda $155f,x
    sta $1e
    lda $1559,x
    beq @place
    dec $1559,x
    bne @place
    lda $1558,x
    and #$7f
    sta $1558,x
@place:
    ldy $155a,x
    sty $0a
    ldy $155c,x
    sty $0c
    lda $155e,x
    and #$c0
    ora #$0e
    sta $03
    lda $1558,x
    cmp #$a8
    bcc @palette
    dec $03
    dec $03
@palette:
    lda $155e,x
    and #$3f
    sta $09
    lda #$a8
    sta $0e
    lda #0
    xba
    lda $1f
    asl
    tax
    cpx #80
    bcs @ape
    rep #$20
    lda $1b8000,x
    sta $00
    sep #$20
    lda #$1b
    bra @submit
@ape:
    stz $1e
    rep #$20
    lda $17ba09,x
    sta $00
    sep #$20
    lda #$17
@submit:
    sta $02
    lda $1e
    bne @alternate
    jml $0085b9
@alternate:
    jml $059626

StartSmoke:
    lda $1559,x
    bne @done
    jsl $0082a3
    and #3
    clc
    adc #$a0
    sta $1558,x
    jsl $0082b5
    and #7
    inc
    sta $1559,x
    jsl $0082a3
    and #$2f
    clc
    adc #104
    sta $155c,x
    jsl $0082b5
    and #$2f
    clc
    adc #72
    sta $155a,x
    lda #0
    sta $155b,x
    sta $155d,x
@done:
    rtl

UpdateRocks:
    lda $1570
    bmi @active
    rtl
@active:
    ldx #0
    ldy #1
@loop:
    lda $1570,y
    beq @move
    cmp #$ff
    beq @skip
    cmp #$fe
    beq @stationary
    dec
    sta $1570,y
    cpx #55
    bcc @stationary
@skip:
    jmp .loword(@next)
@stationary:
    rep #$20
    lda $1571,y
    sta $0a
    lda $1573,y
    sta $0c
    sep #$20
    bra @draw
@move:
    rep #$20
    .a16
    lda $1d8969,x
    sta $0a
    lda $1d896b,x
    sta $0c
    lda $01d6
    and #$60
    cmp #$60
    bne @advance
    lda $14cc
    and #$ff
    cmp #21
    bcs @normal
@half:
    lda $0a
    asl
    ror $0a
    lda $0c
    asl
    ror $0c
    bra @advance
@normal:
    cmp #35
    bcc @advance
    cmp #49
    bcs @double
    lda $0a
    sta $00
    asl
    clc
    adc $00
    sta $0a
    lda $0c
    sta $00
    asl
    clc
    adc $00
    sta $0c
    bra @half
@double:
    asl $0a
    asl $0c
@advance:
    lda $1571,y
    clc
    adc $0a
    sta $1571,y
    sta $0a
    lda $1573,y
    clc
    adc $0c
    sta $1573,y
    sta $0c
    sep #$20
    .a8
@draw:
    lda #0
    xba
    lda $1d8968,x
    phy
    phx
    tax
    jsr .loword(DrawRock)
    plx
    ply
@next:
    .repeat 5
    iny
    .endrepeat
    .repeat 5
    inx
    .endrepeat
    cpx #105
    bcs @done
    jmp .loword(@loop)
@done:
    rtl

DrawRock:
    rep #$20
    lda $1092b1,x
    sta $00
    sep #$20
    lda #$10
    sta $02
    lda $01d6
    and #$60
    cmp #$60
    php
    lda #1
    plp
    beq @flags
    jsr .loword(SelectActor)
    lda #0
    cpy #$1400
    beq @flags
    lda $0c
    eor #$ff
    inc
    sta $0c
    lda $0d
    eor #$ff
    inc
    sta $0d
    lda #$41
@flags:
    ora #$0e
    sta $03
    and #1
    sta $09
    lda #$a8
    sta $0e
    lda $0b
    cmp #$80
    lda $0d
    cmp #$80
    beq @stop
    ldy a:$33
    phy
    ldy $17db
    sty a:$33
    jsl $0085b9
    ply
    sty a:$33
    rts
@stop:
    stz $1570
    rts
.assert * = $1d8968, error, "impact sprite size"

.org $1d89d1
ResetRocks:
    ldx #105
@copy:
    lda $1d8a0d,x
    sta $1570,x
    dex
    bpl @copy
    rtl
ReleaseRocks:
    ldy #1
    ldx #0
@delay:
    lda $1d89f8,x
    sta $1570,y
    .repeat 5
    iny
    .endrepeat
    inx
    cpx #21
    bcc @delay
    rtl
.assert * = $1d89f8, error, "rock setup size"

.org $1d8a77
SelectActor:
    ldy #$1400
    lda $14c2
    and #1
    beq @done
    ldy #$1440
@done:
    rts
.assert * = $1d8a85, error, "actor selection size"
.endscope
