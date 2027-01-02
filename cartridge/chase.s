; Dodoria's pursuit. See src/engine/chase.c for the portable rules.
; The graphics and pattern tables between routines come from C.
.segment "BANK_ZERO_TAIL"
.org $c08a
.a8
.i16
.scope Chase
timer = $73
playerX = $75
playerY = $77
enemyX = $78
enemyY = $7a
shotX = $7b
shotY = $7c
pattern = $7d
age = $7e
hits = $7f
enter:
    phb
    phk
    plb
    jsr Ending::resetScene
    jsr Ending::loadCast
    lda #$82
    sta $1303
    jsl $04844a
    lda #4
    sta $2140
    ldx #$e194
    lda #12
    jsr Title::unpack
    ldx #$1000
    jsr Title::uploadTitle
    ldx #$f610
    lda #10
    jsr Title::unpack
    ldx #0
    jsr Title::uploadTitle
    rep #$20
    .a16
    phb
    ldx #$dd46
    ldy #$0202
    lda #61
    mvn $080000,0
    ldx #$c3d3
    ldy #$0300
    lda #63
    mvn 0,0
    ldx #$bd7f
    ldy #$03a0
    lda #7
    mvn 0,0
    stz $89
    plb
    ldx #$7fe
    lda #0
:   sta $7e3000,x
    dex
    dex
    bpl :-
    stz timer
    sep #$20
    .a8
    lda #255
    sta $81
    stz hits
    stz pattern
    lda #64
    sta playerY
    sta enemyY
    ldx #288
    stx playerX
    stx enemyX
    ldx #$ffa8
    stx $3d
    ldx #280
    stx $41
    lda #1
    sta $4200
frame:
    jsr Ending::nextFrame
    cpx #3528
    bne :+
    ldx #8192
    stx timer
:   rep #$20
    .repeat 3
        dec $3b
    .endrepeat
    dec $3f
    dec $3f
    sep #$20
    jsr readControllers
    jsr opponent
    jsr projectile
    jsr player
    jsl hideSprites
    jsr panel
    jsr Ending::fade
    bra frame

player:
    ldx timer
    cpx #64
    bcc @done
    cpx #384
    bcs @control
    ldx playerX
    cpx #64
    beq @draw
    dex
    stx playerX
    bra @draw
@control:
    lda $44
    sta $00
    lsr $00
    bcc :+
    lda playerX
    cmp #96
    bcs :+
    inc playerX
:   lsr $00
    bcc :+
    lda playerX
    cmp #32
    bcc :+
    dec playerX
:   lsr $00
    bcc :+
    lda playerY
    cmp #152
    bcs :+
    inc playerY
:   lsr $00
    bcc @draw
    lda playerY
    cmp #24
    bcc @draw
    dec playerY
@draw:
    ldx #$c53b
    lda #0
    stx $00
    sta $02
    lda #2
    sta $03
    lda #0
    jsr Ending::bob
    dec
    dec
    clc
    adc playerY
    sta $0a
    stz $0b
    ldx playerX
    stx $0c
    jsl $00849c
@done:
    rts

opponent:
    ldx timer
    cpx #256
    bcc @draw
    cpx #448
    bcs @pursue
    ldx enemyX
    cpx #216
    beq @draw
    dex
    stx enemyX
    bra @draw
@pursue:
    cpx #3400
    bcc @attack
    ldx enemyX
    cpx #288
    beq @draw
    inx
    stx enemyX
    bra @draw
@attack:
    lda pattern
    bne @track
    jsl firstRandom
    and #3
    sta $00
    lda timer+1
    dec
    asl
    and #$fc
    clc
    adc $00
    sep #$10
    tax
    lda $c259,x
    sta pattern
    rep #$10
    beq @track
    stz age
    lda #174
    sta shotX
    lda playerY
    cmp enemyY
    bcc @track
    lda #128
    tsb pattern
@track:
    lda timer
    and #3
    bne @draw
    lda playerY
    cmp enemyY
    beq @draw
    bcs :+
    dec enemyY
    bra @draw
:   inc enemyY
@draw:
    ldx #$c4bb
    lda age
    beq :+
    cmp #32
    bcs :+
    ldx #$c4f9
:   lda #0
    stx $00
    sta $02
    stz $03
    jsr Ending::bob
    lsr
    dec
    clc
    adc enemyY
    sta $0a
    stz $0b
    ldx enemyX
    stx $0c
    jsl $00849c
@done:
    rts
.assert * = $c259, error, "chase movement length"

.org $c26d
projectile:
    lda pattern
    beq @done
    inc age
    lda age
    cmp #32
    beq @release
    bcs @move
    lda enemyY
    sec
    sbc #8
    sta shotY
    bra @collision
@release:
    lda #21
    jsl $0485b6
@move:
    lda pattern
    and #7
    cmp #1
    beq @straight
    cmp #2
    beq @curve
    ldy #0
    lda age
    bra @turn
@curve:
    ldy #3
    lda age
    cmp #40
    bcc @apply
    dey
    dey
    cmp #48
    bcc @apply
    dey
@turn:
    cmp #52
    bcc @apply
    dey
    cmp #56
    bcc @apply
    dey
@apply:
    tya
    bit pattern
    bpl :+
    eor #255
    inc
:   clc
    adc shotY
    sta shotY
@straight:
    lda shotX
    sec
    sbc #3
    sta shotX
    cmp #240
    bcc @collision
    stz pattern
@done:
    rts
@collision:
    lda playerX
    sec
    sbc #16
    sec
    sbc shotX
    bpl :+
    eor #255
    inc
:   cmp #16
    bcs @draw
    lda playerY
    sec
    sbc shotY
    bpl :+
    eor #255
    inc
:   cmp #10
    bcs @draw
    lda #8
    jsl $0485b6
    inc hits
    stz pattern
    rts
@draw:
    lda #0
    xba
    lda age
    lsr
    lsr
    lsr
    and #$fe
    cmp #4
    bcc :+
    lda #4
:   tax
    ldy $fa73,x
    lda #0
    sty $00
    sta $02
    lda #10
    sta $03
    lda shotY
    cmp #240
    bcs @outside
    sta $0a
    stz $0b
    lda shotX
    sta $0c
    stz $0d
    jsl $00849c
    rts
@outside:
    stz pattern
    rts

; Progress bar and two decimal digits. The panel appears when control begins.
panel:
    ldx timer
    cpx #384
    bcc @done
    beq @init
    cpx #3400
    bcs @digits
    rep #$20
    .a16
    txa
    sec
    sbc #384
    sta $4204
    sep #$20
    .a8
    lda #150
    sta $4206
    .repeat 6
        nop
    .endrepeat
    lda #0
    xba
    lda $4214
    and #$fe
    sec
    sbc #20
    eor #255
    inc
    tax
    beq @last
    lda timer
    lsr
    lsr
    lsr
    and #1
    clc
    adc #151
    sta $7e35d4,x
    cpx #20
    beq @digits
@last:
    lda #152
    sta $7e35d6,x
@digits:
    lda hits
    sta $4204
    stz $4205
    lda #10
    sta $4206
    .repeat 8
        nop
    .endrepeat
    lda $4214
    ora #128
    sta $7e3664
    lda $4216
    ora #128
    sta $7e3666
@done:
    rts
@init:
    ldx #$592
    ldy #0
    lda #6
    sta $00
@row:
    lda #28
    sta $01
:   lda $c413,y
    sta $7e3000,x
    iny
    inx
    dec $01
    bne :-
    rep #$20
    .a16
    txa
    clc
    adc #36
    tax
    sep #$20
    .a8
    dec $00
    bne @row
    rts
.assert * = $c3d3, error, "chase projectile and panel length"
.endscope
