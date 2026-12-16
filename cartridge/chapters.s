; Story command 41 hands control to the scene player.
.segment "START_SCENE"
.org $03b45d
.a8
.i16
startScene:
    lda #$e0
    sta $2132
    stz $2130
    jsl $03ac1b
    sta $121f
    lda #7
    sta $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
    jmp $acd7

; The five parallel tables after this code are packed by story.c.
.segment "NARRATION"
.org $04d89d
showNarration:
    jsr .loword(narrationIndex)
    asl
    tax
    rep #$20
.a16
    lda f:$04d937,x
    tay
    sep #$20
.a8
    jsl $0089ac
    jsr .loword(narrationIndex)
    lda f:$04d977,x
    sta $121e
    lda f:$04d997,x
    bmi @map
    sta $121f
@map:
    lda f:$04d9b7,x
    cmp #$ff
    beq @event
    sta $01a0
@event:
    lda f:$04d9d7,x
    cmp #$ff
    beq @done
    sta $01d8
@done:
    stz $1229
    plp
    rtl

tickNarration:
    php
    sep #$20
    rep #$10
    jsl $048000
    lda $0716
    bne @refresh
    lda $071b
    bne @refresh
    lda $1229
    bne @check
    inc $1229
    lda $121e
    sta a:$0024
    lda #$82
    sta $0716
@check:
    lda $0716
    bmi @refresh
    lda #15
    sta a:$0029
    lda $1228
    cmp #16
    beq @special
    cmp #6
    beq @special
@refresh:
    jsl $01cbe0
    plp
    rtl
@special:
    lda #$8c
    sta a:$0024
    lda #$80
    sta $121b
    lda #0
    sta $121c
    plp
    rtl
narrationIndex:
    lda #0
    xba
    lda $1228
    tax
    rts
.assert * = $04d937, error, "narration table address changed"
