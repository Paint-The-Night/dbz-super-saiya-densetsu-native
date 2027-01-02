; Frieza's pod at the village. Scene 10 returns here between battles.
.segment "SHIP_SHAKE"
.org $04bb71
.a8
.i16
.scope Village
phase = $1220
timer = $1221
podY = $122a
message = $071b
fade = $0716
frame = $4f

enter:
    lda $121f
    bpl @load
    jsl $04990b
    lda phase
    cmp #3
    beq @restore
    cmp #8
    bne @done
    jmp .loword(leave)
@done:
    rtl
@load:
    jsl $049904
    jsl $049677
@restore:
    jsl $0090c1
    jsl $049e7e
    ldy #$c87d
    lda #$13
    ldx #0
    jsl $049ef2
    ldy #$83fa
    lda #9
    ldx #$3000
    jsl $049ef2
    lda #1
    sta $01bc
    sta $01e7
    jsl $06ead4
    jsl $06eb52
    ldy #$b7b6
    lda #9
    ldx #$5000
    jsl $049ef2
    ldy #$4000
    sty $10
    lda #$7e
    sta $12
    lda #4
    sta $18
    ldy #$e972
    lda #4
    jsl $048353
    jsl $01b6bf
    ldx #62
@background:
    rep #$20
    lda $08e9c4,x
    sta f:$0402c0,x
    dex
    dex
    bpl @background
    ldx #62
@sprites:
    lda $13e542,x
    sta f:$040380,x
    dex
    dex
    bpl @sprites
    sep #$20
    inc $0715
    jsl $049a98
    lda #62
    sta $0d66
    inc $07b4
    jsl $01b72b
    lda #1
    jsl $049aab
    jsl $01b67a
    jsl $008324
    lda #6
    jsl $049259
    jsl $049add
    lda #$60
    sta $2108
    ldy #$fffc
    sty $1214
    ldy #96
    sty podY
    ldy #0
    sta $0d85
    rtl
leave:
    jsl $0499f0
    rtl

.macro villageFade
    inc phase
    lda #$81
    sta fade
    lda #$83
    jsl $0485a1
    lda #2
    jsl $0485b6
    stz message
.endmacro
.macro villageBattle group
    jsl $008282
    lda #$80
    sta $2140
    jsl $049fc2
    lda #1
    jsl $0485a1
    lda #group
    jsl $049f9d
    rtl
.endmacro
tick:
    jsl $048000
    jsr $924a
    jmp (.loword(actions),x)
actions:
    .addr first, waitFirst, battle1, second, waitSecond, darken, waitLast, battle2, drawPod
first:
    ldy #99
    jsl $0089ac
    inc phase
    stz timer
waitFirst:
    lda message
    cmp #$83
    bne @draw
    lda $47
    bpl @draw
    inc timer
    lda timer
    cmp #3
    bcc @draw
    villageFade
@draw:
    jsr .loword(hover)
    jmp .loword(draw)
battle1:
    lda fade
    bne @draw
    villageBattle 17
@draw:
    jmp .loword(draw)
second:
    ldy #100
    jsl $0089ac
    inc phase
    jmp .loword(draw)
waitSecond:
    lda message
    cmp #$83
    bne @draw
    lda $47
    bpl @draw
    inc timer
    lda timer
    cmp #3
    bcc @draw
    inc phase
    lda #5
    jsl $0485b6
    lda #11
    jsl $0485b6
@draw:
    jsr .loword(hover)
    jmp .loword(draw)
darken:
    lda message
    cmp #$83
    beq @input
    cmp #$82
    beq @input
@shade:
    jsr .loword(hover)
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    jsr .loword(shade)
    jmp .loword(drawPod)
@draw:
    jsr .loword(hover)
    jmp .loword(draw)
@input:
    lda $47
    bpl @shade
    inc phase
    bra @draw
waitLast:
    lda message
    cmp #$83
    bne @draw
    lda $47
    bpl @draw
    villageFade
@draw:
    jsr .loword(hover)
    jmp .loword(draw)
battle2:
    lda fade
    bne @draw
    villageBattle 18
@draw:
    jsr .loword(hover)
draw:
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
drawPod:
    ldy #0
    sty a:$0033
    sty a:$0035
    ldy #$f4c3
    sty $00
    lda #4
    sta $02
    ldy podY
    sty $0a
    ldy #128
    sty $0c
    lda #8
    sta $03
    jsl $00849c
    ldy #$f5b9
    sty $00
    lda #4
    sta $02
    rep #$20
    lda podY
    clc
    adc #56
    sta $0a
    sep #$20
    ldy #128
    sty $0c
    lda #8
    sta $03
    jsl $00849c
    rtl
hover:
    lda frame
    and #7
    bne @done
    lda frame
    and #32
    bne @up
    inc podY
    bra @done
@up:
    dec podY
@done:
    rts

; Keep a copy of the original sprite colors for the first 32 ticks.
shade:
    lda timer
    cmp #32
    bcc @save
    lda frame
    lsr
    bcc @copy
    ldy #0
    sty $00
    lda #$7f
    sta $02
    lda #1
    sta $04
    ldy #0
    ldx #0
    stx $06
@color:
    jsl $0495a3
    iny
    iny
    cpy #128
    bcc @color
@copy:
    ldx #126
    rep #$20
@restore:
    lda $7f0000,x
    sta $0300,x
    dex
    dex
    bpl @restore
    sep #$20
    inc $0715
    rts
@save:
    inc timer
    ldx #130
    rep #$20
@backup:
    lda $0300,x
    sta $7f0000,x
    dex
    dex
    bpl @backup
    sep #$20
    rts
.assert * = $04be3f, error, "village scene"

; Vegeta and Zarbon before battle 19.
duel:
    lda $121f
    bpl @setup
    jsl $0499f0
    rtl
@setup:
    jsl $049d63
    bmi @done
    jsl $049904
    jsl $049677
    jsl $049b99
    lda #6
    jsl $049ca9
    lda #15
    sta $01d3
    jsl $0087f1
    jsl $008921
    jsl $008324
    lda #10
    jsl $0496fa
    lda #10
    jsl $0497b1
    jsl $049add
@done:
    rtl
duelTick:
    jsl $048000
    jsr $924a
    jmp (.loword(duelActions),x)
duelActions:
    .addr descend, closeIn, speak, waitMessage, battle3, drawDuel
descend:
    ldy $167c
    cpy #80
    bcc @fall
    inc phase
    lda $167e
    ora #$80
    sta $167e
@fall:
    lda frame
    lsr
    bcs @draw
    rep #$20
    inc $167c
    sep #$20
    ldy $167c
    cpy #64
    bne @draw
    lda #15
    jsl $0485b6
@draw:
    jmp .loword(drawDuel)
closeIn:
    ldy $1673
    cpy #132
    bcs @move
    inc timer
    lda timer
    cmp #48
    bcs @lower
    lda #2
    sta $01e3
    lda #$80
    sta $1677
    lda timer
    cmp #8
    bne @draw
    lda #$80
    jsl $0485b6
@draw:
    jmp .loword(drawDuel)
@move:
    rep #$20
    lda $1673
    sec
    sbc #4
    sta $1673
    lda $01a2
    sec
    sbc #4
    sta $01a2
    sep #$20
    jmp .loword(drawDuel)
@lower:
    stz $01a3
    ldy $1675
    cpy #128
    bcs @land
    lda frame
    lsr
    bcc @pose
    rep #$20
    inc $1675
    sep #$20
@pose:
    lda #$81
    sta $1677
    jmp .loword(drawDuel)
@land:
    inc phase
    stz timer
    lda #$93
    sta $1671
    lda #$82
    sta $1677
    jmp .loword(drawDuel)
speak:
    lda timer
    cmp #32
    bcc @wait
    ldy #205
    jsl $0089ac
    inc phase
@wait:
    inc timer
    bra drawDuel
waitMessage:
    lda message
    bne @draw
    lda #$13
    sta $212c
    inc phase
    lda #$a1
    sta fade
    lda #13
    jsl $0485a1
@draw:
    bra drawDuel
battle3:
    lda fade
    bne @draw
    jsl $008282
    jsl $049fc2
    lda #1
    jsl $0485a1
    lda #19
    jsl $049f9d
    rtl
@draw:
    bra drawDuel
drawDuel:
    lda $1678
    pha
    stz $1678
    jsl $049b7b
    pla
    sta $1678
    lda frame
    lsr
    bcc @actors
    jsl $01822b
@actors:
    jsl $01cbe0
    jsl $049b7b
    jsl $01c987
    jsl $0098d5
    rtl
nextMap:
    jsl $049d63
    bmi @done
    lda #11
    sta $01a0
    jsl $00933a
@done:
    rtl
.assert * = $04bfc7, error, "Zarbon scene"
.endscope
