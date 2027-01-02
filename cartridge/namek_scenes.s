; Scene commands 33–53. The portable equivalents are in scenes.c,
; story.c, dialogue.c and the field player.
.segment "CAVE_SWITCHES"
.org $03bf58
.a8
.i16
.scope NamekScene
step = $1669
actor = $1671
actorX = $1673
actorY = $1675
pose = $1677
mode = $24
timer = $164d
message = $0089ac
text = $071b
effect = $0716
nextActor = $008b0e
sound = $0485b6
.macro dispatchStep
    lda step
    and #$7f
    jsr $8000
.endmacro

refreshRoom:
    jsl $039336
    rtl
ascent:
    dispatchStep
    .addr @start, @rise, @wait
@start:
    lda #$81
    sta step
    ldy $01a2
    sty $0d5a
    ldy $01a4
    sty $0d5c
    lda $01bc
    and #$f0
    ora #2
    sta $01bc
    lda #1
    sta $0d59
    lda #6
    sta $01e3
    rtl
@rise:
    dec $0d5c
    lda $0d5c
    cmp #4
    bcs @done
    lda #$80
    sta $01a1
    lda #50
    sta $01bd
    lda #$a1
    sta effect
    stz mode
    lda #3
    sta $25
    inc step
@done:
    rtl
@wait:
    lda effect
    bne :+
    stz step
:   rtl
enterBuilding:
    lda #$80
    sta $01a1
    lda #63
    sta $01bd
    lda #$a1
    sta effect
    stz mode
    lda #3
    sta $25
    rtl
exitBuilding:
    lda #63
    sta $01bd
    lda #1
    sta mode
    lda #3
    sta $25
    lda #$a1
    sta effect
    lda #3
    sta $0d87
    stz $01d9
    stz $1648
    rtl

flyIn:
    dispatchStep
    .addr launch, fly, pauseFlight, land
launch:
    lda #19
    jsl $01c69b
    stz $2130
    lda #$81
    sta step
    ldy #948
    sty actorY
    sty actorY+14
    ldy #984
    sty actorY+7
    ldy #1000
    sty actorX
    sty actorX+7
    sty actorX+14
    inc actorX+8
    lda #$b4
    sta actor
    lda #$83
    sta actor+7
    lda #$b4
    sta actor+14
    lda #2
    sta pose
    lda #$c2
    sta pose+7
    lda #$c4
    sta pose+14
    rtl
fly:
    ldx #0
@next:
    lda #4
    jsl moveLeft
    jsl nextActor
    inx
    cpx #3*7
    bcc @next
    ldy actorX
    cpy #876
    bcs blink
    inc step
    lda #48
    sta $1649
    lda #$80
    sta pose
    lda #$c5
    sta pose+14
blink:
    lda a:$004f
    lsr
    bcc :+
    stz actor+7
    stz actor+14
    rtl
:   lda #$83
    sta actor+7
    lda #$b4
    sta actor+14
    rtl
moveLeft:
    sta $14
    stz $15
    rep #$20
    lda actorX,x
    sec
    sbc $14
    sta actorX,x
    sep #$20
    rtl
pauseFlight:
    jsl $03be3b
    jmp .loword(blink)
land:
    stz actor+14
    lda #$81
    sta pose
    rep #$20
.a16
    inc actorY
    lda actorY
    cmp #984
    sep #$20
.a8
    bcc :+
    lda #$93
    sta actor
    lda #$84
    sta pose
    stz step
    stz actor+7
:   rtl

lockedArrival:
    dispatchStep
    .addr @start, @wait
@start:
    lda #$a1
    sta effect
    stz mode
    lda #$81
    sta step
    rtl
@wait:
    lda mode
    bpl :+
    ldy #1792
    sty $01a6
    ldy #768
    sty $01a8
    ldy #1920
    sty $01aa
    ldy #896
    sty $01ac
    lda #16
    sta $01a0
    stz step
    lda #$80
    sta $01db
    lda #17
    sta $01d3
:   rtl
.assert * = $03c11a, error, "flight scene size changed"

descend:
    dispatchStep
    .addr @start, @move, finishDescent
@start:
    .repeat 5, i
        ldy #1856+32*i
        sty actorX+7*i
    .endrepeat
    ldy #672
    sty actorY
    sty actorY+28
    ldy #688
    sty actorY+7
    sty actorY+21
    ldy #704
    sty actorY+14
    ldx #0
@place:
    lda #$85
    sta actor,x
    lda #$82
    sta pose,x
    jsl nextActor
    inx
    cpx #5*7
    bcc @place
    lda #$81
    sta step
    rtl
@move:
    ldy #$8018
    sty $a8
    ldx #0
@next:
    lda #2
    jsl moveDown
    jsl nextActor
    inx
    cpx #5*7
    bcc @next
    ldy actorY+14
    cpy #896
    bcc :+
    lda #8
    sta mode
    lda #8
    sta $1228
    lda #$82
    sta effect
    inc step
:   rtl
moveDown:
    sta $15
    stz $16
    rep #$20
    lda actorY,x
    clc
    adc $15
    sta actorY,x
    sep #$20
    rtl
finishDescent:
    lda mode
    bpl :+
    .repeat 5, i
        stz actor+7*i
    .endrepeat
    stz step
    stz $1648
    stz $01d9
:   rtl

flank:
    rep #$20
.a16
    lda $01a2
    sec
    sbc #8
    sta $1182
    clc
    adc #16
    sta $1189
    lda $01a4
    sec
    sbc #24
    sta $1184
    sta $118b
    sep #$20
.a8
    lda #$80
    sta $1641
    lda $0173
    and #16
    beq :+
    lda #46
    bra @name
:   lda #43
@name:
    sta $1640
    rtl
soloLeader:
    jsl savePartyOrder
    jsl storeTeam
    jsl $03efd7
    jsl $03efea
    jsl $03b8cd
    rtl
snapshot:
    jsl savePartyOrder
    jsl storeTeam
    rtl
.assert * = $03c232, error, "ship scene size changed"

; Replace the disguise without spawning a second opponent.
copyMan:
    lda #5
    sta f:$7f0000
    sta $0e01
    jsl $05be54
    jsl $01fa86
    ldy #0
    jsl $01f9a0
    rtl
raiseWalker:
    dispatchStep
    .addr @start, @move
@start:
    lda #$81
    sta step
    lda #96
    sta timer
    rtl
@move:
    dec timer
    bpl :+
    stz timer
    stz step
    rtl
:   rep #$20
.a16
    lda $1184
    sec
    sbc #6
    sta $1184
    sep #$20
.a8
    rtl
clearWalkers:
    ldy #0
@next:
    lda #0
    sta $1180,y
    jsl $008b07
    iny
    cpy #16*7
    bcc @next
    rtl
countBalls:
    dispatchStep
    .addr @first, @next, @next, @next, @next, @next, @finish
@first:
    lda #$81
    sta step
    lda #$10
    sta $1641
    lda #34
    sta $1640
    lda #130
    sta $1610
    lda #$ff
    sta $1611
@show:
    ldy #242
    jsl message
    rtl
@next:
    lda text
    bmi :+
    inc step
    inc $1640
    inc $1610
    jmp .loword(@show)
:   rtl
@finish:
    lda text
    bmi :+
    stz step
:   rtl
transition:
    lda #8
    sta a:mode
    lda #$82
    sta effect
    lda #3
    sta a:$0025
    rtl

nailDuel:
    dispatchStep
    .addr @start, @return
@start:
    lda #$81
    sta step
    jsl storeTeam
    jsl clearFieldTeam
    ldy #$2408
    sty $10
    ldx #0
    jsl $03b203
    lda #1
    sta $01bb
    lda #$81
    sta effect
    lda #2
    sta mode
    lda #87
    sta $0ea3
    rtl
@return:
    lda effect
    bne @done
    rep #$20
.a16
    lda #512
    sta a:$0033
    clc
    adc #128
    sta $01aa
    sta $01a2
    lda #1024
    sta a:$0035
    clc
    adc #120
    sta $01ac
    sta $01a4
    sep #$20
.a8
    stz step
    lda #3
    sta $165f
    stz $15fa
    lda #4
    sta $164b
    lda #16
    stz $01bc
@done:
    rtl
.assert * = $03c36a, error, "Nail duel size changed"

scatter:
    dispatchStep
    .addr @start, @shake, @place, @move
@start:
    lda #$81
    sta step
    lda #64
    sta timer
    ldy a:$0033
    sty $164e
    rtl
@shake:
    dec timer
    bpl @shift
    stz timer
    ldy $164e
    sty a:$0033
    inc step
    lda #$80
    jsl sound
    rtl
@shift:
    lda $4f
    lsr
    lsr
    bcc :+
    lda a:$0033
    ora #1
    sta a:$0033
    rtl
:   lda $164e
    and #$fe
    sta a:$0033
    lda $4f
    and #3
    bne :+
    lda #18
    jsl sound
:   rtl
@place:
    ldy #648
    sty actorX+14
    sty actorX+28
    ldy #656
    sty actorX+21
    sty actorX+35
    ldy #1144
    sty actorY+14
    sty actorY+21
    ldy #1152
    sty actorY+28
    sty actorY+35
    lda #$87
    .repeat 4, i
        sta actor+14+7*i
    .endrepeat
    lda #$82
    .repeat 4, i
        .if i
            inc
        .endif
        sta pose+14+7*i
    .endrepeat
    inc step
    lda #16
    sta $1652
    rtl
@move:
    dec $1652
    bmi @done
    ldx #14
    ldy #$0201
    jsl moveCorner
    ldx #21
    ldy #$0301
    jsl moveCorner
    ldx #28
    ldy #$0200
    jsl moveCorner
    ldx #35
    ldy #$0300
    jsl moveCorner
    rtl
@done:
    stz step
    .repeat 4, i
        stz actor+14+7*i
    .endrepeat
    rtl
moveAxis:
    pha
    lda #4
    sta $1650
    stz $1651
    pla
    jsl $03adfe
    rtl
moveCorner:
    sty $00
    lda $00
    jsl moveAxis
    lda $01
    jsl moveAxis
    rtl

guest:
    dispatchStep
    .addr @start, @wait
@start:
    lda #$a9
    sta actor
    ldy #1264
    sty actorX
    ldy #248
    sty actorY
    lda #$81
    sta step
    ldy #251
    jsl message
    rtl
@wait:
    lda text
    bmi :+
    stz step
    rtl
:   lda #$87
    sta $122a
    ldx #1280
    ldy #272
    jsl $04c583
    rtl
checkPiccolo:
    ldx #0
@next:
    lda $0b00,x
    bpl @skip
    lda $0b1c,x
    cmp #2
    beq @found
@skip:
    jsl $008afc
    cpx #9*32
    bcc @next
    rtl
@found:
    lda $0170
    ora #2
    sta $0170
    rtl

fusion:
    dispatchStep
    .addr @start, @toggle
@start:
    lda #0
    sta $2130
    lda #$82
    sta $2131
    lda #$ec
    sta $2132
    lda #$81
    sta step
    lda #64
    sta $164e
    lda $01a3
    sta $164f
    rtl
@toggle:
    dec $164e
    bmi @finish
    lda a:$004f
    lsr
    lsr
    bcs @show
    stz $1187
    stz $01a3
    rtl
@finish:
    stz step
@show:
    lda #$a8
    sta $1187
    lda $164f
    sta $01a3
    rtl
.assert * = $03c522, error, "fusion scene size changed"

; Bring back the fallen companions recorded before the first Frieza
; fight. The level-dependent power belongs to the active leader only.
regroupPiccolo:
    jsl $06e837
    jsl storeTeam
    jsl clearFieldTeam
    ldx #0
    lda #2
    sta $0190
@append:
    lda f:$7e29a0,x
    sta $0191,x
    inx
    cmp #$ff
    bne @append
    ldy #0
@heal:
    lda #0
    xba
    lda $0190,y
    cmp #$ff
    beq @ready
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tax
    sep #$20
    lda #$c0
    sta f:$7e2800,x
    rep #$20
    lda f:$7e280a,x
    sta f:$7e2803,x
    lda f:$7e280c,x
    sta f:$7e2805,x
    sep #$20
    iny
    bra @heal
@ready:
    jsl restorePartyOrder
    lda $10
    sta $01bb
    jsl $06e8ee
    jsl clearPartyEffects
    ldy #0
    lda #0
    xba
    lda $0b02,y
    sec
    sbc #33
    sta $00
    asl
    clc
    adc $00
    tax
    rep #$20
    lda f:$03c5ba,x
    sta $0b07,y
    iny
    iny
    sep #$20
    lda f:$03c5bc,x
    sta $0b07,y
    lda #$82
    sta $01d4
    lda $01d3
    sta $01d5
    rtl
.assert * = $03c5ba, error, "Piccolo power table offset changed"
.endscope
