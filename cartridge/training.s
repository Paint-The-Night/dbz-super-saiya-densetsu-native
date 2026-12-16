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
