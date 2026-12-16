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
