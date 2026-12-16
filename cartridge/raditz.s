; Card menu permissions. Group 5 temporarily enables the story Gohan card.
.segment "CARD_MENU"
.org $01c535
.a8
.i16
refreshCardMenu:
    ldx #0
    ldy #0
    lda $01b2
    dec
    sta $00
@card:
    lda #0
    xba
    lda $0100,y
    tax
    cpx #26
    bne @ordinary
    lda $0ea3
    cmp #5
    bne @ordinary
    lda #$84
    bra @save
@ordinary:
    lda f:cardAttributes,x
@save:
    sta $0101,y
    lda a:$0061
    bne @lockField
    lda #$80
    bra @check
@lockField:
    lda #$40
@check:
    sta $10
    lda $0101,y
    and #$c0
    cmp $10
    bne @next
    lda $0101,y
    ora #1
    sta $0101,y
@next:
    iny
    iny
    dec $00
    bpl @card
    rtl
cardAttributes:
.assert * = $01c584, error, "card attribute address changed"

.segment "RADITZ"
.org $03b969
; Event 2 resumes at the victory path of event 1 after the battle.
returnToRaditz:
    lda $01dc
    clc
    adc #12
    sta $01dc
    lda #1
    sta $01d8
    lda #2
    sta $25
    rep #$20
    .a16
    lda #632
    sta $01aa
    sec
    sbc #128
    sta $01a6
    lda #648
    sta $01ac
    sec
    sbc #120
    sta $01a8
    stz $0d7d
    sep #$20
    .a8
    stz $0d67
    stz $164b
    lda #1
    sta $0d59
    rtl

separatePortraits:
    lda $1669
    and #$7f
    jsr $8000
    .word .loword(@goku), .loword(@piccolo), .loword(@slow), .loword(@fast)
@goku:
    lda #$80
    sta $1669
    lda #$a1
    sta $0d75
    stz $0d05
    ldy #$1000
    sty $0d7a
    ldy #$c070
    sty $0d06
    inc $1669
    jsl $01c987
    rtl
@piccolo:
    lda #$a2
    sta $0d75
    lda #1
    sta $0d09
    ldy #$1080
    sty $0d7a
    ldy #$4070
    sty $0d0a
    inc $1669
    jsl $01c987
    rtl
@slow:
    lda #$ab
    sta $0d04
    lda #$a9
    sta $0d08
    dec $0d07
    inc $0d0b
    lda $0d0b
    cmp #144
    bcc @pause
    inc $1669
@pause:
    rtl
@fast:
    .repeat 4
        dec $0d07
    .endrepeat
    .repeat 4
        inc $0d0b
    .endrepeat
    lda $0d0b
    cmp #192
    bcc @done
    stz $1669
    lda #2
    sta a:$0027
@done:
    rtl
.assert * = $03ba3a, error, "portrait separation size changed"

.segment "GOHAN_CARD"
.org $01ec9d
useGohan:
    lda $0c35
    ora #$20
    sta $0c35
    jsl $01eb73
    rtl

.segment "GOHAN_ATTACK"
.org $0584e5
checkGohan:
    lda $0c35
    and #$30
    cmp #$20
    bne nextGuest
    ora #$10
    sta $0c35
    lda $0c42
    ora #$40
    sta $0c42
    ldx #31
@copy:
    lda f:$1d9502,x
    sta $1400,x
    dex
    bpl @copy
    lda #2
    ldy #66
    bra $05854a
nextGuest:

.segment "BEAM"
.org $05a394
checkBeam:
    cmp #$28
    bne otherTechnique
    lda $14e8
    cmp #2
    bne otherTechnique
    lda #3
    sta $14cc
    sta $14cd
    ldy #$ffff
    sty $14cf
    rts
otherTechnique:

.segment "GRAB"
.org $05ac03
prepareHold:
    lda $14e8
    bne @done
    lda $0c42
    bpl @return
    lda #0
    jsr $ae95
    bne @return
    lda #$3c
    sta $0b12,y
    lda $0c42
    ora #8
    sta $0c42
    inc $14e8
@return:
    rts
@done:
    rts

.segment "RADITZ_GRADE"
.org $05b9d3
adjustImpact:
    lda $0ea3
    cmp #5
    bne @done
    lda $14c2
    lsr
    bcs @done
    lda $14e8
    cmp #2
    bne @free
    lda $14cd
    cmp #2
    bcs @damage
    lda #1
    bra @save
@damage:
    lda #3
    bra @save
@free:
    bcs @done
    lda $14cd
    and #1
@save:
    sta $10
    sta $14cd
    rtl
@done:
    rtl
