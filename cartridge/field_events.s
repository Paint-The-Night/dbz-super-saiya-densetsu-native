; Field party search and training allowance.
.segment "FIND_HERO"
.org $03f021
.a8
.i16
findActivePath:
    sta $00
    ldy #0
@next:
    lda $0b00,y
    cmp #$c0
    bcc @skip
    lda $0b1c,y
    cmp $00
    beq @found
@skip:
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl
@found:
    clc
    rtl

resetTrainingSessions:
    lda #0
    xba
    lda $01a0
    tax
    lda f:sessionCounts,x
    sta $01e4
    rtl
sessionCounts:
.assert * = $03f04f, error, "training allowance offset changed"

.segment "MAP_EVENTS"
.org $03f163
checkMapEvents:
    lda $4f
    and #63
    bne @check
    jsl $02d37d
@check:
    lda $0716
    bne @done
    lda $24
    bmi @done
    lda $01bc
    lsr
    bcs @flying
    lda $01a1
    bpl @outdoors
    lda #0
    xba
    lda $01a0
    cmp #51
    bne @otherRoom
    lda #48
    bra @dispatch
@otherRoom:
    cmp #52
    bne @done
    lda #49
    bra @dispatch
@done:
    rtl
@outdoors:
    lda #0
    xba
    lda $01a0
@dispatch:
    asl
    tax
    jmp (.loword(mapHandlers),x)
@flying:
    lda #0
    xba
    lda $01a0
    cmp #16
    beq @dispatch
    rtl

mapHandlers:
    .word .loword(checkEarth)
    .repeat 4
        .word .loword(noMapEvent)
    .endrepeat
    .word $f247, $f39e, $f39f, $f3a0, $f3a1, $f44b, $f488
    .repeat 4
        .word $f4ad
    .endrepeat
    .word $f4ae
    .repeat 7
        .word $f560
    .endrepeat
    .word $f561
    .repeat 9
        .word $f582
    .endrepeat
    .word $f583
    .repeat 13
        .word $f5a2
    .endrepeat
    .word $f5a3, $f5cb

; See raditz_approaches in engine/party.c.
checkEarth:
    lda #11
    jsl $03aeac
    lda $0170,x
    and $11
    bne @done
    lda $0170
    and #8
    beq @done
    lda #0
    jsl findActivePath
    lda $0b02,y
    cmp #5
    bcs @approach
    lda #2
    jsl findActivePath
    lda $0b02,y
    cmp #4
    bcc @done
@approach:
    lda #2
    jmp $f7de
@done:
    rtl
noMapEvent:
    rtl
.assert * = $03f247, error, "map event section size changed"

.segment "NAMEK_EVENTS"
.org $03f3a1
.a8
.i16
namekEvents:
    lda $0170
    bmi @afterVillage
    rep #$20
    lda $01a2
    cmp #808
    bcc @outside
    cmp #960
    bcs @outside
    lda $01a4
    cmp #256
    bcc @outside
    cmp #400
    bcs @outside
    sep #$20
    lda #22
    bra @start
@outside:
    sep #$20
@afterVillage:
    lda $0173
    and #$20
    bne @ship
    lda $0170
    lsr
    bcc @ship
    lda $0173
    and #$40
    beq @ship
    lda #11
    sta $01d3
    lda #25
@start:
    sta $01d8
    lda #$80
    sta $1648
    rtl
@ship:
    lda $0173
    and #8
    beq @return
    lda $0170
    and #$89
    cmp #$89
    bne @return
    rep #$20
    lda $01a2
    sec
    sbc #336
    clc
    adc #24
    cmp #48
    bcs @far
    lda $01a4
    sec
    sbc #896
    clc
    adc #24
    cmp #48
    sep #$20
    bcs @far
    lda $0173
    lsr
    bcs @done
    lda $0173
    ora #1
    sta $0173
    lda #26
    bra @start
@done:
    rtl
@far:
    sep #$20
@tick:
    inc $1649
    bpl @return
    stz $1649
    ldy #$d1
    jsl $0089ac
    lda #1
    sta $25
@return:
    rtl
.assert * = $03f44b, error, "Namek events size changed"
