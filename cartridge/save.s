; Battery storage. See engine/save.c for the portable format and repair rules.
.segment "STORE_HERO"
.org $03e419
.a8
.i16
storeTeam:
    ldy #0
@next:
    jsl storeHero
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl

storeHero:
    phy
    phx
    lda $0b00,y
    and #$c0
    beq @empty
    lda #0
    xba
    lda $0b1c,y
    rep #$20
.a16
    .repeat 5
        asl
    .endrepeat
    sta $00
    sty $02
    lda #$2800
    clc
    adc $00
    tay
    lda #$0b00
    clc
    adc $02
    tax
    lda #31
    mvn #$00,#$7e
    sep #$20
.a8
    lda #0
    pha
    plb
@empty:
    plx
    ply
    rtl
.assert * = $03e461, error, "hero store length"

.segment "BATTERY"
.org $03e556
.macro endTransfer
    sep #$20
.a8
    lda #0
    pha
    plb
.endmacro
.macro chooseSlot index
    lda #0
    xba
    lda index
    asl
    tax
    rep #$20
.a16
    lda f:slotOffsets,x
    sta $00
.endmacro
writeSlot:
    jsl savePartyOrder
    jsl storeTeam
    lda f:$7e4c02
    sta f:$7e2bda
    rep #$20
    lda f:$7e4c00
    sta f:$7e2bd8
    sep #$20
    ldx #0
@mark:
    lda f:slotMarker,x
    sta f:$7e2be0,x
    inx
    cpx #8
    bcc @mark
    chooseSlot $0d62
    tay
    lda a:$0033
    sta $01a6
    lda a:$0035
    sta $01a8
    lda $01a2
    sta $01aa
    lda $01a4
    sta $01ac
    ldx #$2800
    lda #$3ef
    mvn #$7e,#$70
    endTransfer
    rep #$20
.a16
    lda $00
    clc
    adc #$3f0
    tay
    ldx #$100
    lda #$ff
    mvn #$00,#$70
    endTransfer
    jsl stampSlot
    rep #$20
.a16
    ldx $00
    txa
    clc
    adc #$1000
    tay
    lda #$4ef
    mvn #$70,#$70
    endTransfer
    rtl
slotOffsets:
    .word $100,$600,$b00
slotMarker:
    .byte $fe,$dc,$ba,$98,$76,$54,$32,$10

readSlot:
    chooseSlot $0d8e
    tax
    lda $01a6
    sta a:$0033
    lda $01a8
    sta a:$0035
    lda $01aa
    sta $01a2
    lda $01ac
    sta $01a4
    ldy #$2800
    lda #$3ef
    mvn #$70,#$7e
    endTransfer
    rep #$20
.a16
    ldy #$100
    lda $00
    clc
    adc #$3f0
    tax
    lda #$ff
    mvn #$70,#$00
    endTransfer
    jsl restorePartyOrder
    jsl resumeStory
    rtl

checkMarker:
    ldx #0
@next:
    lda f:slotMarker,x
    cmp f:$7e2be0,x
    bne @missing
    inx
    cpx #8
    bcc @next
    rtl
@missing:
    clc
    rtl

resumeStory:
    stz $0d87
    stz $1661
    stz $1665
    lda $01d7
    bmi @event
    lda $01a0
    cmp #24
    bne :+
    jmp .loword(resumeNamek)
:
    cmp #55
    bne :+
    lda #12
@mode:
    sta $0d87
    rtl
:
    cmp #58
    bne @done
    lda #4
    bra @mode
@event:
    lda $01d8
    cmp #17
    bne @done
    lda #10
    sta $1661
    lda #4
    sta $1665
    stz $166e
    jsl $01fe4b
    lda f:$7e2bda
    sta f:$7e4c02
    rep #$20
    lda f:$7e2bd8
    sta f:$7e4c00
    sep #$20
    lda #1
    sta $01e2
    sta $01d2
    ora #$80
    sta $01d4
@done:
    rtl
resumeNamek:
    lda $0171
    lsr
    bcc @done
    lda #4
    sta $1661
    stz $01e2
    stz $01d2
@done:
    rtl

stampSlot:
    jsl sumSlot
    rep #$20
    lda $10
    sta f:$700000,x
    sep #$20
    rtl
sumSlot:
    rep #$20
    ldx $00
    ldy #0
    stz $10
@word:
    lda f:$700000,x
    clc
    adc $10
    sta $10
    inx
    inx
    iny
    iny
    cpy #$4ee
    bcc @word
    sep #$20
    rtl

scanBattery:
    lda #0
    sta $0d62
    sta f:$7e4e20
@next:
    ldx #0
    lda $0d62
    beq @one
    cmp #1
    beq @two
    jsr .loword(thirdMarker)
    bra @check
@one:
    jsr .loword(firstMarker)
    bra @check
@two:
    jsr .loword(secondMarker)
@check:
    jsl checkMarker
    bcc @skip
    chooseSlot $0d62
    sep #$20
.a8
    jsl repairSlot
@skip:
    inc $0d62
    lda $0d62
    cmp #3
    bcc @next
    rtl

.macro copyMarker source
    .local next
    ldx #0
next:
    lda f:source,x
    sta f:$7e2be0,x
    inx
    cpx #8
    bcc next
    rts
.endmacro
firstMarker:  copyMarker $7004e0
secondMarker: copyMarker $7009e0
thirdMarker:  copyMarker $700ee0

repairSlot:
    sep #$20
    jsl sumSlot
    rep #$20
    lda f:$700000,x
    cmp $10
    beq @done
    sep #$20
    jsl clearSlot
    rep #$20
.a16
    lda $00
    sta $02
    clc
    adc #$1000
    sta $00
    sep #$20
    jsl sumSlot
    rep #$20
    lda f:$700000,x
    cmp $10
    beq @restore
    sep #$20
.a8
    jsl clearSlot
    lda #0
    xba
    lda $0d62
    tax
    lda f:lostBits,x
    ora f:$7e4e20
    sta f:$7e4e20
    bra @done
@restore:
    rep #$20
.a16
    ldx $00
    ldy $02
    lda #$4ef
    mvn #$70,#$70
    endTransfer
@done:
    sep #$20
    rtl
lostBits:
    .byte 1,2,4
clearSlot:
    rep #$20
.a16
    ldy #0
    ldx $00
    lda #0
@word:
    sta f:$700000,x
    inx
    inx
    iny
    iny
    cpy #$4e0
    bcc @word
    sep #$20
.a8
    rtl
.assert * = $03e80c, error, "battery routines length"
