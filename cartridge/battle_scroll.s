; Bank 10 scrolls the combatants, sky and ground at different speeds.
.segment "BATTLE_SCROLL"
.org $108000
.scope BattleScroll
.a8
.i16
flags = $14ff
speed = $1500
halfSpeed = $10
frontX = $17db
middleX = $17df
middleY = $17e1
backX = $17e3
backY = $17e5
moveId = $b7
layers = $b0
frame = $4f

tick:
    sep #$20
    rep #$10
    lda $01d6
    bmi @done
    ldy speed
    sty halfSpeed
    lsr halfSpeed
    lda flags
    bne :+
@done:
    rtl
:   bit #1
    beq right
    lda $1540
    cmp #2
    rep #$20
    .a16
    bcs :+
    lda frontX
    sec
    sbc speed
    sta frontX
:   lda $1507
    ora $1517
    and #$ff
    bne :+
    lda middleX
    sec
    sbc speed
    sta middleX
:   lda backX
    sec
    sbc halfSpeed
    sta backX
    sep #$20
    .a8
    bra vertical
right:
    bit #2
    beq vertical
    lda $1540
    cmp #2
    rep #$20
    .a16
    bcs :+
    lda frontX
    clc
    adc speed
    sta frontX
:   lda $1507
    ora $1517
    and #$ff
    bne :+
    lda middleX
    clc
    adc speed
    sta middleX
:   lda backX
    clc
    adc halfSpeed
    sta backX
    sep #$20
    .a8

vertical:
    lda flags
    bit #8
    beq down
    bit #$20
    beq @sky
    rep #$20
    lda middleY
    sec
    sbc speed
    sta middleY
    sep #$20
    jmp .loword(shake)
@sky:
    rep #$20
    lda backY
    sec
    sbc speed
    sta $10
    sep #$20
    php
    lda moveId
    cmp #$20
    bcs :+
    cmp #$16
    beq :+
    lda layers
    and #$fb
    sta layers
:   plp
    bcs saveY
    lda moveId
    cmp #$20
    bcs saveY
    cmp #$16
    beq saveY
    stz flags
    lda #0
    sta $10
    bra clearY
down:
    bit #4
    beq shake
    bit #$20
    beq @sky
    rep #$20
    lda middleY
    clc
    adc speed
    sta middleY
    sep #$20
    bra shake
@sky:
    rep #$20
    .a16
    lda backY
    clc
    adc speed
    sta $10
    cmp #344
    sep #$20
    .a8
    bcc saveY
    lda moveId
    cmp #$20
    bcs saveY
    cmp #$16
    beq saveY
    stz flags
    lda layers
    ora #4
    sta layers
    rep #$20
    .a16
    lda #344
    sta $10
    sep #$20
    .a8
saveY:
    lda $11
clearY:
    sta backY+1
    lda $10
    sta backY

; With no travel direction, speed is the remaining shake duration.
.macro countShake
    lda flags
    and #15
    bne :+
    dec speed
    bne :+
    stz flags
:   lda frame
    bit #3
    bne follow
    bit #4
.endmacro
shake:
    bit flags
    bpl horizontal
    countShake
    rep #$20
    .a16
    bne :+
    lda #2
    bra @apply
:   lda #$fffe
@apply:
    pha
    clc
    adc middleY
    sta middleY
    pla
    clc
    adc backY
    tay
    sep #$20
    .a8
    lda moveId
    cmp #$20
    bcs follow
    cmp #$16
    beq follow
    sty backY
    bra follow
horizontal:
    bvc follow
    countShake
    rep #$20
    .a16
    bne :+
    lda #4
    bra @apply
:   lda #$fffc
@apply:
    pha
    clc
    adc frontX
    sta frontX
    pla
    lsr
    pha
    clc
    adc middleX
    sta middleX
    pla
    clc
    adc backX
    tay
    sep #$20
    .a8
    lda moveId
    cmp #$20
    bcs follow
    cmp #$16
    beq follow
    sty backX
follow:
    lda $14fe
    beq return8
    lda flags
    and #12
    beq return8
    rep #$20
    .a16
    lda backY
    sec
    sbc #274
    bcc done
    sta $00
    lsr
    lsr
    clc
    adc $00
    sec
    sbc #88
    sta middleY
    sep #$20
    .a8
    jsl $1c8004
    lda layers
    ora #4
    sta layers
done:
    sep #$20
return8:
    rtl
.assert * = $1081ed, error, "battle scroll length"
.endscope
