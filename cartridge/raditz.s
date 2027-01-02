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
.scope HitResults
.a8
.i16
    cmp #$40
    bne @done
    lda $14cc
    beq @minimum
    lda $14cd
    cmp #2
    bcs @strong
@minimum:
    lda #1
    sta $14cc
    sta $14cd
@strong:
    rts
@done:
    rts

; During gravity training the message depends on who moved,
; whether they connected and the strength of the hit.
gravityMessage:
    bit $01d6
    bpl @keep
    ldx #0
    cpy #4
    beq @side
    cpy #7
    beq @side
    inx
    cpy #3
    beq @side
    cpy #1
    bne @final
    inx
    lda $14cd
    cmp #4
    bne @side
    inx
@side:
    lda $14c2
    lsr
    bcc @lookup
    inx
    inx
    inx
@lookup:
    lda #0
    xba
    lda f:gravityLines,x
    tay
@keep:
    rts
@final:
    ldy #$ffff
    lda $14c2
    lsr
    bcc @done
    jsr .loword(multiplier)
    ldy #167
@done:
    rts
gravityLines:
    .byte 169,170,171,172,171,170,169
multiplier:
    lda $1441
    sec
    sbc #85
    bne @scale
    lda #1
@scale:
    asl
    sta $00
    asl
    asl
    clc
    adc $00
    sta $00
    ldy #0
    sty $01
    jsl $1c8044
    rts

message:
    jsr $b124
    stz $1527
    stz $1528
    lda $01d6
    bmi @classify
    jsr .loword(revertApe)
@classify:
    ldy #4
    lda $14cc
    beq done
    lda $14cd
    bne @grade
    ldy #7
    bra done
@grade:
    ldy #3
    cmp #1
    beq done
    lda $14cf
    ora $14d0
    ora $14d1
    bne applyDamage
done:
    rts
applyDamage:
    jsr $bddc
    bcc knockout
    lda $0003,y
    ora $0004,y
    beq knockout
    cpy #$1400
    beq ordinaryHit
    jsr .loword(holdAtThreshold)
ordinaryHit:
    ldy #1
resultDone:
    rts

; In the duel, keep Ginyu at one HP until Body Change completes.
knockout:
    jsr $b6c0
    cpy #$1440
    bne @remove
    lda $0ea3
    cmp #81
    bne @remove
    lda $15f1
    cmp #2
    beq @remove
    rep #$20
.a16
    lda #1
    sta $0003,y
    sep #$20
.a8
    ldy #1
    rts
@remove:
    jsl $05a9aa
    ldy #2
    lda $14c2
    and #1
    bne resultDone
    ldy #103
    lda $0ea3
    cmp #86
    beq @hold
    cmp #89
    beq ordinaryHit
    cmp #88
    bcs @hold
    cmp #83
    bcs ordinaryHit
@hold:
    lda $14e8
    cmp #2
    bne resultDone
    jsr .loword(removeGoku)
    lda #$8f
    sta $1489
    ldy #74
    rts
removeGoku:
    lda #0
    jsr $ae95
    lda $0b00,y
    and #$bf
    sta $0b00,y
    lda #0
    sta $0b03,y
    sta $0b04,y
    rts

holdAtThreshold:
    ldy $1443
    lda $1441
    cmp #53
    bne @second
    ldy #300
    bra @compare
@second:
    cmp #54
    bne @third
    ldy #20
    bra @compare
@third:
    cmp #30
    bne @fourth
    ldy #30
    bra @compare
@fourth:
    cmp #55
    bne @done
    ldy #50
@compare:
    cpy $1443
    bcc @done
    sty $1443
    stz $1440
    jsl $1d8c33
    rts
@done:
    rts

; Replacing the pending message also discards the caller's return.
revertApe:
    jsr $b6c0
    lda $0001,y
    jsr $b582
    bne technique
    lda $0020,y
    jsr $b582
    beq technique
    plx
    lda $0020,y
    sta $0001,y
    rep #$20
.a16
    lda $0007,y
    sta $17ea
    stz $17ed
    lda #10
    sta $17ef
    stz $17f1
    sep #$20
.a8
    lda $0009,y
    sta $17ec
    stz $17f3
    phy
    jsl $1c8136
    ply
    rep #$20
.a16
    lda $17ea
    sta $0007,y
    sep #$20
.a8
    lda $17ec
    sta $0009,y
    ldy #64
    rts

technique:
    jsr $b6b2
    lda $b7
    cmp #$23
    beq @disable
    cmp #$3e
    bne @power
@disable:
    lda $152c
    beq @report
    sta $00
    lda #1
    jsr $a90d
@report:
    ldx #128
    ldy #$0b0c
    jmp $a8e9
@power:
    cmp #$2a
    bne @copy
    ldx #64
    lda #4
    sta $b6
    jsr $b6b2
    lda $0001,y
    ldy #$ffff
    cmp #55
    bne @show
    ldy #62
@show:
    jmp $a907
@copy:
    cmp #$5f
    bne @other
    lda #5
    sta $b6
    jsr $b6b2
    lda #0
    sta $0005,y
    sta $0006,y
    ldx #64
    ldy #$4d4d
    jmp $a8e9
@other:
    cmp #$36
    beq @flag
    cmp #$37
    beq @flag
    cmp #$5e
    bne @single
    lda $0001,y
    cmp #33
    bne @done
@flag:
    ldx #32
    stx $1527
@done:
    rts
@single:
    cmp #$39
    bne @next
    lda $152c
    beq @text
    lda #1
    sta $00
    lda #2
    jsr $a90d
@text:
    ldx #16
    ldy #$210c
    jmp $a8e9
@next:
.assert * = $05a612, error, "hit and technique results"
.endscope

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
