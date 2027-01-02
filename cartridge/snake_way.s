; Scene 20. Fly left along Snake Way while two layers scroll at 2:1.
.segment "CAPSULE_DESCENT"
.org $04d39b
.scope SnakeWay
.a8
.i16
phase = $1220
timer = $1221
flightX = $1673
road = $124a
clouds = $124e

.macro snakeMap dest, source, upload
    ldy #dest
    sty $10
    lda #$7e
    sta $12
    ldy #source
    lda #4
    jsl $048351
    jsl upload
.endmacro

begin:
    jsl $049d63
    bpl :+
    rtl
:   jsl $049904
    jsl $049677
    jsl $0090c1
    jsl $008324
    ldy #$e92a
    sty $83
    lda #$13
    sta $85
    lda #$80
    sta $2115
    jsl $00c559
    jsl $00c68c
    ldy #$3000
    sty $2116
    jsl $0090e6
    lda #8
    sta $01d3
    jsl $0087f1
    jsl $008324
    jsl $008921
    lda #0
    jsl $049ddb
    lda #5
    jsl $0496fa
    snakeMap $4000,$e774,$01b6bf
    snakeMap $8000,$e754,$01b700
    jsl $049a98
    lda #61
    sta $0d66
    inc $07b4
    jsl $01b72b
    jsl $01b67a
    rep #$20
    .a16
    ldx #0
:   lda $13e9c9,x
    sta $0240,x
    inx
    inx
    cpx #128
    bcc :-
    sep #$20
    .a8
    inc $0715
    jsl $008324
    lda #4
    jsl $049259
    jsl $049add
    ldy #0
    sty a:$0033
    sty a:$0035
    ldy #$ffec
    sty $124c
    sty $1250
    rtl

tick:
    jsl $048000
    rep #$20
    dec road
    dec road
    dec clouds
    sep #$20
    jsr $924a
    jmp (.loword(actions),x)
actions:
    .addr approach,narrate,hover,depart,finish
approach:
    rep #$20
    .a16
    lda flightX
    cmp #112
    bcc @arrived
    sec
    sbc #3
    sta flightX
    sep #$20
    jmp .loword(draw)
@arrived:
    sep #$20
    .a8
    ldy #88
    jsl $0089ac
    inc phase
    bra draw
narrate:
    inc timer
    lda timer
    cmp #32
    bcc :+
    jsr .loword(drift)
:   lda $071b
    bne draw
    inc phase
    stz timer
    bra draw
hover:
    inc timer
    jsr .loword(drift)
    lda timer
    cmp #32
    bcc draw
    inc phase
    bra draw
depart:
    rep #$20
    .a16
    lda flightX
    sec
    sbc #4
    sta flightX
    bmi :+
    sep #$20
    bra draw
:   sep #$20
    .a8
    inc phase
    bra draw
finish:
    rep #$20
    .a16
    lda flightX
    sec
    sbc #4
    sta flightX
    sep #$20
    .a8
    jsl $04997c
draw:
    jsl $01cbe0
    jsl $049b7b
    ldy #$6000
    sty $00
    lda #$7f
    sta $02
    ldy #72
    lda $4f
    and #$30
    bne :+
    ldy #73
:   sty $0a
    rep #$20
    .a16
    lda flightX
    clc
    adc #24
    sta $0c
    sep #$20
    .a8
    lda #64
    sta $03
    jsl $00849c
    rtl
drift:
    ldy #flightX
    sty $00
    ldy #$167a
    sty $02
    jmp $a7fb
.assert * = $04d546, error, "Snake Way flight length"
.endscope
