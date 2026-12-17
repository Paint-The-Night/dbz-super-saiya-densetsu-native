; See draw_player_card and refill_hand in src/engine/battle.c.
.segment "HAND"
.org $01c236
dealHand:
    ldy #0
@next:
    jsl drawCard
    lda $12
    sta $0145,y
    rep #$20
    lda $10
    sta $0143,y
    sep #$20
    .repeat 6
        iny
    .endrepeat
    cpy #30
    bcc @next
    rtl

.macro drawRank random, seed, result
    jsl random
    lda #0
    xba
    lda seed
    and #31
    tax
    lda f:ranks,x
    sta result
.endmacro

drawCard:
    phx
    drawRank firstRandom, seed1, $10
    drawRank secondRandom, seed2, $11
@suit:
    jsl firstRandom
    lda $51
    ; Preserve the carry from the random increment.
    sbc seed1
    and #7
    cmp #7
    beq @suit
    sta $12
    plx
    rtl
ranks:
.assert * = $01c28e, error, "hand routine size changed"

; Battle power support cards. The corresponding gameplay code lives in
; begin_power_card and tick_power_card in src/engine/encounter.c.
.scope PowerCard
phase = $073c
target = $0744
fighter = $0748
power = $0b07
card = $0d7c

.segment "POWER_CARD"
.org $01df03
.a8
.i16
    lda phase
    jsr $bf44
    .word .loword(begin), .loword(count), $dd54, $ddcf, .loword(refused)
begin:
    ldy fighter
    lda #0
    xba
    lda $0d62
    asl
    asl
    asl
    tax
    lda $0b00,y
    and #$20
    bne reject
    stz $00
    lda card
    cmp #5
    beq mark
    lda #4
    sta $00
mark:
    lda $0b00,y
    ora $00
    ora #$20
    sta $0b00,y
    lda power+2,y
    sta $02
    stz $03
    rep #$20
    lda power,y
    sta $00
    sep #$20
    lda card
    cmp #5
    bne halve
    rep #$20
    lsr $02
    ror $00
halve:
    rep #$20
    lsr $02
    ror $00
    lda power,y
    clc
    adc $00
    sta target
    sep #$20
    lda power+2,y
    adc $02
    sta target+2
    cmp #$98
    bcc startCount
    lda #$98
    sta target+2
    rep #$20
    lda #$967f
    sta target
    sep #$20
startCount:
    inc phase
    rtl
reject:
    lda #4
    sta phase
    lda $073b
    ora #$40
    sta $073b
    lda #$1c
    jsl $01be70
    rtl
count:
    ldy fighter
    jsl update
    bcc wait
    inc phase
wait:
    rtl
refused:
    lda $47
    bne dismiss
    lda $48
    beq waitForInput
dismiss:
    jsl $01bead
    stz $073b
    lda #3
    sta $0d68
    stz phase
    lda #$80
    sta $0d69
    stz $0d6a
waitForInput:
    rtl
.assert * = $01dfcc, error, "power card handler size changed"

.segment "POWER_COUNT"
.org $01e547
update:
    jsl $01f46f
    lda target+2
    sta $02
    rep #$20
    lda target
    sta $00
    sep #$20
    jsl stepIndex
    rep #$20
    txa
    asl
    tax
    lda f:steps,x
    sta $00
    lda power,y
    clc
    adc $00
    sta power,y
    sep #$20
    lda power+2,y
    adc #0
    sta power+2,y
    cmp target+2
    bcc done
    beq lowWord
    bra clamp
lowWord:
    rep #$20
    lda power,y
    cmp target
    bcc done
clamp:
    rep #$20
    lda target
    sta power,y
    sep #$20
    lda target+2
    sta power+2,y
    sec
done:
    sep #$20
    rtl
.assert * = $01e5a2, error, "power counter size changed"

.segment "POWER_STEP"
.org $01e735
.macro powerThreshold limit
    cmp #limit
    bcs found
    dex
.endmacro
stepIndex:
    ldx #8
    lda $02
    powerThreshold $4c
    powerThreshold $0f
    powerThreshold $08
    powerThreshold $02
    lda $02
    bne found
    lda $01
    powerThreshold $c3
    powerThreshold $27
    powerThreshold $14
    powerThreshold $04
found:
    rtl
steps:
.assert * = $01e769, error, "power increment table moved"
.endscope
