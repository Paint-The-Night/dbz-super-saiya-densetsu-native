; Brightness transition. The low five bits set the frame interval.
fade = $0716
brightness = $0718
countdown = $0719
phase = $071a
mosaicLayers = $0d8c

updateFade:
    lda fade
    beq fadeReturn
    lda #0
    xba
    lda phase
    asl
    tax
    jmp (fadeSteps,x)
fadeSteps:
    .word beginFade, brighten, darken, finishFade

beginFade:
    lda fade
    and #31
    sta countdown
    lda display
    and #15
    sta brightness
    lda fade
    bmi @out
    lda #1
    bra @start
@out:
    lda #2
@start:
    sta phase
fadeReturn:
    rtl

brighten:
    dec countdown
    bne fadeStepReturn
    inc brightness
    jsl writeBrightness
    lda brightness
    cmp #15
    bcc fadeStepReturn
    bra holdFade


darken:
    dec countdown
    bne fadeStepReturn
    dec brightness
    jsl writeBrightness
    lda brightness
    bne fadeStepReturn
holdFade:
    lda #3
    sta phase
    lda #16
    sta countdown
fadeStepReturn:
    rtl

finishFade:
    dec countdown
    bpl @return
    lda fade
    bmi @out
    lda $27
    sta $25
    bra @clear
@out:
    lda $0717
    bmi @keep
    lda scene
    ora #$80
    sta scene
@keep:
    stz $0717
@clear:
    lda #0
    sta mosaicLayers
    sta countdown
    sta fade
    sta phase
@return:
    rtl

writeBrightness:
    lda fade
    and #31
    sta countdown
    lda brightness
    sta display
    sta $2100
    rtl

updateMosaic:
    lda fade
    and #$20
    beq @return
    lda brightness
    inc
    sta $00
    lda mosaicLayers
    bpl @all
    and #15
    bra @apply
@all:
    lda #15
@apply:
    sta $10
    lda #0
    sec
    sbc $00
    and #15
    .repeat 4
        asl
    .endrepeat
    ora $10
    sta $2106
@return:
    rtl
.assert * = $849c, error, "fade routine size changed"

.segment "SPRITES"
.org $86a0
hideSprites:
    ldx $55
    cpx #$200
    beq @done
@next:
    lda #$f0
    sta $0401,x
    .repeat 4
        inx
    .endrepeat
    cpx #$200
    bcc @next
@done:
    rtl

clearPalette:
    ldx #$1fe
    rep #$20
@next:
    lda #0
    sta $0200,x
    dex
    dex
    bpl @next
    sep #$20
    rtl
.assert * = $86c8, error, "sprite routine size changed"

.segment "FILL"
.org $8887
fillVram:
    lda #$80
    sta $2115
    lda #9
    sta $4310
    lda #$18
    sta $4311
    stz $4314
    stz $4317
    rep #$20
    stz $4312
    lda $02
    sta $4315
    sep #$20
    lda #2
    sta $420b
    rtl
.assert * = $88ae, error, "VRAM fill size changed"
