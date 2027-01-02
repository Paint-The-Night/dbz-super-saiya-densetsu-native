; Battle screen split and the two status windows.
.segment "BATTLE_WINDOWS"
.org $1d8000
.scope BattleWindows
.a8
.i16
page = $7e3000
hero = $1400
foe = $1440
queue = $008724
freeSlot = $008711
.macro split channel, mode, table, source, bank
    ldx #mode
    stx channel
    ldx #.loword(table)
    stx channel+2
    lda #$1d
    sta channel+4
    ldx #source
    stx channel+5
    lda #bank
    sta channel+7
.endmacro
enable:
    sep #$20
    rep #$10
    split $4330, $2c40, layers, $b3, $20
    split $4340, $0140, tiles, $ae, $1d
    lda a:$62
    ora #$18
    sta a:$62
    rtl
layers:
    .byte 40
    .word $b3
    .byte 127
    .word $b3
    .byte 8
    .word $b4
    .byte 1
    .word $b5
    .byte 0
tiles:
    .byte 40
    .word $ae
    .byte 127
    .word $ae
    .byte 1
    .word $af
    .byte 0

.macro stream address
    ldy #.loword(address)
    lda #.bankbyte(address)
    jsr .loword(unpack)
.endmacro
.macro transfer destination, source, size
    jsl queue
    rep #$20
    lda #destination
    sta $0801,x
    lda #source
    sta $0803,x
    lda #size
    sta $0806,x
    sep #$20
    lda #$80
    sta $0800,x
    lda #$7e
    sta $0805,x
.endmacro
setup:
    stream $08eb84
    .repeat 2, copy
        ldy #$0f70+copy*$1000
        sty $2116
        jsl $0090e6
    .endrepeat
    ldx #31
:
    lda $10827d,x
    sta $0300,x
    dex
    bpl :-
    stream $088000
    ldy #$2000
    sty $2116
    jsl $0090e6
    ldx #63
:
    lda $08dd44,x
    sta $0200,x
    dex
    bpl :-
.assert * = $1d80a4, error, "Battle font setup"
layout:
    rep #$20
    ldx #0
    lda #$3d40
:
    sta page,x
    inx
    inx
    cpx #$800
    bcc :-
    sep #$20
    ldx #0
row:
    lda #$1d
    sta $02
    rep #$20
    lda $1d813b,x
    sta $00
    lda $1d815b,x
    clc
    adc #$3000
    sta $06
    sep #$20
    lda #$7e
    sta $08
    lda $06
    and #31
    sta $04
    lda #32
    sec
    sbc $04
    asl
    sta $04
    stz $05
    ldy #0
:
    lda [$00],y
    sta [$06],y
    iny
    cpy $04
    bcc :-
    inx
    inx
    cpx #32
    bcc row
.assert * = $1d80fb, error, "Battle panel layout"
    rep #$20
    lda #154
    sta $0141
    lda #30
    sta $0147
    sep #$20
    lda #5
    sta $b6
    ldx #0
    transfer $3c00, $3000, $800
    jsl $008324
    rtl
.assert * = $1d813b, error, "Window upload"

.org $1d82b3
.macro marker offset
    rep #$20
    lda #$24
    sta page+offset
    lda #$16
    sta page+offset+2
    lda #$0a
    sta page+offset+4
    sep #$20
.endmacro
update:
    lda $1700
    bpl refresh
    lda $b7
    sta $00
    stz $01
    stz $02
    ldy #$300c
    sty $10
    lda #$7e
    sta $12
    jsr .loword(number)
    lda $1700
    lsr
    bcc :+
    marker 2
:
    lda $1700
    and #2
    beq refresh
    marker $38
refresh:
    lda $ab
    cmp #1
    beq position
    cmp #2
    beq position
    jsl freeSlot
    cpx #0
    bne position
    transfer $3c00, $3000, $280
    jsl freeSlot
    transfer $3ec0, $3580, $280
position:
    ldx #8
    lda $b6
    and #15
    cmp #2
    bcs :+
    ldx #88
:
    stx $17d9
    ldx #$a600
    cmp #3
    beq place
    ldx #$a8
    cmp #4
    beq place
    ldx #0
    cmp #5
    beq place
    ldx #$a6a8
place:
    rep #$20
    txa
    sep #$20
    sta $0d04
    xba
    sta $0d00
    lda $0143
    beq :+
    jsl $1d83d0
:
    rtl
cards:
    stz $0140
    .repeat 2, side
        rep #$20
        lda hero+$14+64*side
        sta $0143+6*side
        sep #$20
        lda hero+$16+64*side
        sta $0145+6*side
        .if side = 0
            stz $0146
        .endif
    .endrepeat
    rtl
drawCards:
    lda $14c2
    lsr
    bcs :+
    jsl $1d83e5
    ldx #0
    jml $01c18a
:
    jsl $1d83da
    ldx #6
    jml $01c18a
schools:
    rep #$20
    lda hero+$1b
    ldx #$144
    jsr .loword(symbol)
.a8
    lda foe+$1b
    ldx #$174
    jsr .loword(symbol)
    sep #$20
    rtl
symbol:
    rep #$20
    phx
    and #255
    asl
    tax
    lda $1d8445,x
    plx
    sta page+2,x
    inc
    sta page+4,x
    clc
    adc #13
    sta page+66,x
    inc
    sta page+68,x
    lda #$0d17
    sta page,x
    lda #$0c95
    sta page+6,x
    lda #$0ca2
    sta page+64,x
    lda #$0d18
    sta page+70,x
    sep #$20
    rts
.assert * = $1d8445, error, "School symbols"

.org $1d8453
.macro stats fighter, base
    .repeat 3, stat
        ldy fighter+3+2*stat
        sty $00
        .if stat = 2
            lda fighter+9
            sta $02
        .else
            stz $02
        .endif
        ldy #base+128*stat
        sty $10
        lda #$7e
        sta $12
        jsr .loword(number)
    .endrepeat
    rep #$20
    lda #$8d
    sta $7e0040+base
    lda #$8e
    sta $7e0042+base
    lda #$8c
    sta $7e00c0+base
    lda #$8b
    sta $7e00c2+base
    sep #$20
    rtl
.endmacro
heroStats:
    stats hero, $308c
number:
    jsl $06e969
    jsl $06ea27
    ldx #7
skipZero:
    lda $0d6c,x
    cmp #$80
    bne digits
    dex
    bne skipZero
digits:
    ldy #0
:
    lda $0d6c,x
    sta [$10],y
    iny
    lda #4
    sta [$10],y
    iny
    dex
    bpl :-
pad:
    cpy #14
    bcs :+
    lda #1
    sta [$10],y
    iny
    lda #0
    sta [$10],y
    iny
    bra pad
:
    rts
enemyStats:
    lda $01ae
    bmi :+
    jmp .loword(healthBar)
:
    stats foe, $30a6
healthBar:
    ldy $14c5
    sty $22
    rep #$20
    lda $0e0a,y
    pha
    lda foe+10
    sta $0e0a,y
    lda $0e03,y
    pha
    lda foe+3
    sta $0e03,y
    sep #$20
    ldx #$a6
    stx $20
    jsl $01afe4
    rep #$20
    ldy $14c5
    pla
    sta $0e03,y
    pla
    sta $0e0a,y
    sep #$20
    rtl
leftPortrait:
    ldx #$2c00
    stx $0d7a
    lda #$a0
    sta $0d75
    ldy #0
    lda #32
    sta $0d03,y
    lda hero+$20
    bra portrait
rightPortrait:
    ldx #$2c80
    stx $0d7a
    lda #$a1
    sta $0d75
    ldy #4
    lda #224
    sta $0d03,y
    lda $01d6
    bpl :+
    lda $01e7
    and #2
    bne :+
    lda #$96
    bra load
:
    lda foe+$20
portrait:
    cmp #$ff
    bne :+
    lda #$81
    bra load
:
    cmp #$fe
    bne :+
    lda #$83
    bra load
:
    and #$7f
load:
    sta $0d01,y
    lda #192
    sta $0d02,y
    jml $01c987
unpack:
    sty $83
    sta $85
    lda #$80
    sta $2115
    jsl $00c559
    jsl $00c68c
    rts
.assert * = $1d85f1, error, "Battle windows size"
.endscope

; The extra actor in slot $1480 moves between both combatants while
; alternating its two poses. Near the turn boundary it pauses.
.segment "GUEST_MOTION"
.org $1d8abd
.scope GuestMotion
.a8
.i16
frame = $4f
pose = $1481
flags = $1482
posX = $1484
stop = $15fa
tick:
    lda $01d6
    bmi :+
    rtl
:
    lda $01e7
    and #2
    beq done
    lda stop
    cmp #$80
    beq animate
    lda frame+1
    lsr
    bcs moving
    lda frame
    cmp #64
    bcc animate
moving:
    lda frame
    lsr
    bcs animate
    bit flags
    bvs left
    rep #$20
    inc posX
    sep #$20
    lda posX+1
    bne animate
    lda posX
    cmp #192
    bcs turn
    bcc animate
left:
    rep #$20
    dec posX
    lda posX
    cmp #64
    sep #$20
    bcs animate
turn:
    lda flags
    eor #$40
    sta flags
animate:
    stz $00
    lda stop
    cmp #$80
    beq resting
    lda frame+1
    lsr
    lda frame
    bcs checkFrame
    bne :+
    lda #3
    sta pose
:
    cmp #64
    bcs checkFrame
resting:
    inc $00
    inc $00
    lda frame
checkFrame:
    and #15
    bne done
    lda pose
    eor #1
    and #1
    ora $00
    ora #$80
    sta pose
done:
    rtl
.assert * = $1d8b46, error, "Guest movement size"
.endscope
