; See training_group in src/engine/encounter.c. The builder replaces
; each CMP operand with training_opponents.buildings[house].
.segment "TRAINING"
.org $02d8a5
.a8
.i16
chooseTrainingGroup:
    lda $01d6
    and #$40
    bne @training
    rtl
@training:
    stz $00
    stz $01
    lda $01bd
    .repeat 12, house
        cmp #house
        beq @select
        inc $00
    .endrepeat
@select:
    asl $00
    asl $00
    asl $00
    lda #0
    xba
    lda seed1
    and #7
    clc
    adc $00
    tax
    lda f:trainingGroups,x
    sta $0ea3
    rtl
trainingGroups:
.assert * = $02d915, error, "training selector size changed"

; See advance_ship_training in src/engine/encounter.c.
.segment "SHIP_LEVELS"
.org $058e38
.a8
.i16
shipVictory:
    lda $01e7
    and #2
    bne @ordinaryRewards
    ldx #0
    jsr .loword(nextThreshold)
    jsr .loword(nextThreshold)
    ; Restore the previous level before applying both growth rows.
    dec $0b02
    dec $0b02
    ldy #0
    jsl $03841e
    lda $0b02
    sta $00
    stz $01
    stz $02
    jsl $1c8044
    ldy #101
    jsl $0593a9
    lda #5
    sta $ac
    lda #3
    jsl $0485a1
    rtl
@ordinaryRewards:
.assert * = $058e74, error, "Ship level award size changed"

.segment "NEXT_THRESHOLD"
.org $05c93a
nextThreshold:
    jsl $0385d6
    lda $0b02,x
    jsl $0385c7
    iny
    iny
    iny
    lda [$00],y
    sta $0b0f,x
    iny
    rep #$20
    lda [$00],y
    sta $0b10,x
    sep #$20
    inc $0b02,x
    rts
.assert * = $05c95b, error, "Growth threshold size changed"
