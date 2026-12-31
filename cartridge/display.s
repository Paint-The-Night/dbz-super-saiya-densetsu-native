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

.segment "COLOR_TABLES"
.org $0088ae
.scope ColorTables
.a8
.i16
field:
    rep #$20
    lda #$f876
    sta $06
    sep #$20
    lda #6
    sta $08
    jsl lookup
    ldx #$be
    ldy #$7e
copy:
    rep #$20
@word:
    lda [$00],y
    sta $0200,x
    dex
    dex
    dey
    dey
    bpl @word
    sep #$20
    inc $0715
    rtl
objects:
    rep #$20
    lda #$f945
    sta $06
    sep #$20
    lda #6
    sta $08
    jsl lookup
    rtl
lookup:
    lda #0
    xba
    lda $03
    asl
    clc
    adc $03
    tay
    lda [$06],y
    sta $00
    iny
    lda [$06],y
    sta $01
    iny
    lda [$06],y
    sta $02
    lda #1
    sta $0715
    rtl
.assert * = $008908, error, "palette transfer size changed"
.endscope

; select_battle_scene in engine/battle_screen.c. The cartridge repeats
; the selection before loading the map and before copying the palette.
.segment "SCENERY_SELECT"
.org $06ead4
.scope BattleScenery
.a8
.i16
.macro selectScene
    .local ground, earth, story, world, selected
    lda #0
    xba
    lda $01bc
    and #15
    beq ground
    lda $01e7
    lsr
    bcc earth
    lda #5
    bra selected
earth:
    lda #2
    bra selected
ground:
    lda $01e7
    and #16
    beq story
    lda #6
    bra selected
story:
    lda $1648
    bpl world
    lda $164b
    bra selected
world:
    lda $01a0
    tax
    lda f:$02e44b,x
selected:
.endmacro
.macro copyColors
    jsl ColorTables::lookup
    ldx #$fe
    ldy #$7e
    jsl ColorTables::copy
    rtl
.endmacro
palette:
    selectScene
    cmp #3
    beq cave
    asl
    tax
    lda f:$02e47b,x
    sta $03
    rep #$20
    lda #$e4aa
    sta $06
    sep #$20
    lda #2
    sta $08
    copyColors
cave:
    lda $01a0
    sta $03
    rep #$20
    lda #$f876
    sta $06
    sep #$20
    lda #6
    sta $08
    copyColors
tilemap:
    selectScene
    asl
    tax
    rep #$20
    lda f:$02e47b,x
    sta $00
    sep #$20
    lda #0
    xba
    lda $01
    asl
    clc
    adc $01
    tax
    lda f:$02e48b,x
    sta $85
    rep #$20
    lda f:$02e489,x
    sta $83
    sep #$20
    lda #$80
    sta $2115
    jsl $00c559
    ldy #$6000
    sty $2116
    jsl $0090e6
    rtl
.assert * = $06ebc1, error, "battle scenery selector size changed"
.endscope
