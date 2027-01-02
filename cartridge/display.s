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
; One layout starts with a size bit and continues with four-byte
; records (Y, tile, attributes, X). Y=$80 terminates the list.
.scope SpriteWriter
.a8
.i16
.macro cameraOrigin
    rep #$20
    lda $0a
    sec
    sbc $35
    sta $12
    lda $0c
    sec
    sbc $33
    sta $14
    sep #$20
.endmacro

.macro beginLayout
    ldy #0
    lda [$00],y
    and #1
    asl
    sta $04
    ldx $55
.endmacro

; Four sprites share each high-table byte. The low two bits
; of the lookup index select the X extension and size.
.macro packSprite
    iny
    phx
    phy
    rep #$20
    .a16
    txa
    .repeat 4
        lsr
    .endrepeat
    tay
    txa
    ora $06
    ora $04
    and #15
    tax
    sep #$20
    .a8
    lda $0600,y
    and preserveBits,x
    ora highBits,x
    sta $0600,y
    ply
    plx
    .repeat 4
        inx
    .endrepeat
.endmacro

.macro addOffset base
    .local negative, ready
    bcs negative
    adc base
    sta $10
    lda base+1
    adc #0
    bra ready
negative:
    eor #$ff
    inc
    sta $05
    lda base
    sec
    sbc $05
    sta $10
    lda base+1
    sbc #0
ready:
.endmacro

world:
    cameraOrigin
    phx
    stz $09
    lda #240
    sta $0e
drawWorld:
    beginLayout
    bra worldNext
worldSkip:
    iny
    iny
    iny
worldNext:
    iny
worldCheck:
    cpx #512
    bcs @done
    lda [$00],y
    cmp #$80
    bne @row
@done:
    stx $55
    plx
    rtl
@row:
    sta $08
    bit $03
    bpl :+
    lda #$f8
    sec
    sbc $08
    sta $08
:   cmp #$80
    addOffset $12
    bne worldSkip
    lda $10
    cmp $0e
    bcs worldSkip
    sta $0401,x
    iny
    lda [$00],y
    sta $0402,x
    iny
    lda $03
    and #$fe
    eor [$00],y
    ora $09
    sta $0403,x
    iny
    stz $06
    bit $03
    lda [$00],y
    bvc :+
    lda #$f8
    sec
    sbc [$00],y
:   clc
    bmi @negative
    adc $14
    sta $10
    lda $15
    adc #0
    bra @clip
@negative:
    eor #$ff
    inc
    sta $05
    lda $14
    sec
    sbc $05
    sta $10
    lda $15
    sbc #0
@clip:
    beq @visible
    cmp #$ff
    beq @left
    lda #240
    sta $0401,x
    jmp worldNext
@left:
    inc $06
@visible:
    lda $10
    sta $0400,x
    packSprite
    jmp worldCheck
highBits:
    .repeat 16, i
        .byte (i & 3) << ((i >> 2)*2)
    .endrepeat
preserveBits:
    .repeat 16, i
        .byte $ff ^ (3 << ((i >> 2)*2))
    .endrepeat
; Separate low/high masks used by the 16-bit OAM updates.
    .repeat 2, bank
        .repeat 4, i
            .word $ffff ^ (3 << (8*bank+2*i))
        .endrepeat
    .endrepeat
.assert * = $85b9, error, "sprite masks moved"
clipped:
    cameraOrigin
    phx
    jmp drawWorld
tinted:
    cameraOrigin
    lda #240
    sta $0e
    phx
    jmp drawWorld

screen:
    stz $12
    stz $10
    bra drawScreen
secondPage:
    lda #1
    sta $10
    stz $12
drawScreen:
    phx
    beginLayout
    bra @next
@skip:
    iny
    iny
    iny
@next:
    iny
@check:
    cpx #512
    bcs @done
    lda [$00],y
    cmp #$80
    bne @row
@done:
    stx $55
    plx
    rtl
@row:
    bcs @above
    adc $0a
    bcs @skip
    bcc @clip
@above:
    clc
    adc $0a
    bcc @skip
@clip:
    cmp #240
    bcs @skip
    sta $0401,x
    iny
    lda [$00],y
    clc
    adc $12
    sta $0402,x
    iny
    lda [$00],y
    and #1
    sta $05
    lda [$00],y
    eor $03
    and #$fe
    ora $05
    ora $10
    sta $0403,x
    iny
    stz $06
    bit $03
    lda [$00],y
    bvc :+
    lda #$f8
    sec
    sbc [$00],y
:   clc
    bmi @negative
    adc $0c
    bcc @visible
    lda #240
    sta $0401,x
    bcs @next
@negative:
    eor #$ff
    inc
    sta $05
    lda $0c
    sec
    sbc $05
    bcs @visible
    inc $06
@visible:
    sta $0400,x
    packSprite
    jmp @check
.assert * = $86a0, error, "sprite writers length"
.delmacro cameraOrigin
.delmacro beginLayout
.delmacro packSprite
.delmacro addOffset
.endscope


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

.scope FieldGraphics
; Packed pairs of map and interior palette slots, low nibble first.
selectPaletteSlot:
    lda #0
    xba
    lda $01a1
    bmi @inside
    lda $01a0
    bra @index
@inside:
    lda $01bd
    clc
    adc #48
@index:
    lsr
    tax
    lda f:$028584,x
    sta $0d85
    bcs @odd
    lda $0d85
    and #7
    sta $0d85
    rtl
@odd:
    lda $0d85
    .repeat 4
        lsr
    .endrepeat
    and #7
    sta $0d85
    rtl
multiply:
    lda $00
    sta $211b
    ldy $01
    sty $211b
    ldy $2134
    sty $00
    lda $2136
    sta $02
    rtl
findTransfer:
    ldx #0
:   lda $0800,x
    bpl :+
    .repeat 8
        inx
    .endrepeat
    bra :-
:   rtl
endTransfers:
    phx
    .repeat 8
        inx
    .endrepeat
    stz $0800,x
    plx
    rtl

; Stream full pages first and finish with the remaining word pairs.
writeTiles:
    lda $06
    sta $2116
    lda $07
    sta $2117
    ldy #0
    lda $05
    beq @partial
@page:
    ldy #0
@word:
    lda [$00],y
    sta $2118
    iny
    lda [$00],y
    sta $2119
    iny
    tya
    bne @word
    lda $01
    clc
    adc #1
    sta $01
    lda $02
    adc #0
    sta $02
    dec $05
    bne @page

    lda $04
    beq @done
    ldy #0
@partial:
    lda [$00],y
    sta $2118
    iny
    lda [$00],y
    sta $2119
    iny
    cpy $04
    bcc @partial
@done:
    rtl

; See select_field_appearance in the portable engine.
selectAppearance:
    lda $1648
    bpl @normal
    lda $01d8
    cmp #72
    bne @override
@normal:
    lda $01a1
    bmi interiorSet
    lda $01d7
    bmi @mapOnly
    lda #0
    xba
    lda $01a0
    asl
    tax
    lda f:$028484,x
    sta $01d2
    sta $01e2
    inx
    lda f:$028484,x
    sta $01d3
@override:
    lda $01d4
    bpl loadBoth
    and #7
    sta $01d2
    sta $01e2
    lda $01a1
    bmi interiorSet
@mapOnly:
    lda #0
    xba
    lda $01a0
    asl
    tax
    inx
    lda f:$028484,x
    sta $01d3
loadBoth:
    jsl loadPlayer
    jsl loadField
    rtl
interiorSet:
    lda #0
    xba
    lda $01bd
    tax
    lda f:$0284e4,x
    sta $01d3
    bra loadBoth
loadPlayer:
    lda $01d2
    jsl loadSet
    rtl
loadField:
    lda $01d3
    jsl loadSet
    rtl
loadSet:
    pha
    lda #2
    sta $02
    pla
    sta $1f
    xba
    lda #0
    xba
    asl
    rep #$20
    .a16
    clc
    adc #$8302
    sta $00
    lda [$00]
    sta $00
    sep #$20
    .a8
    ldy #0
@next:
    lda #0
    xba
    lda [$00],y
    sta $1e
    cmp #$ff
    bne :+
    rtl
:   iny
    sty $22
    rep #$20
    asl
    asl
    tax
    lda f:$0283c4,x
    sta $83
    inx
    inx
    lda f:$0283c4,x
    sta $20
    sep #$20
    lda #15
    sta $85
    lda #$80
    sta $2115
    jsl $00c559
    jsl $00c68c
    ldy $20
    sty $2116
    lda #0
    xba
    lda $1e
    cmp #38
    bcc @full
    sec
    sbc #38
    rep #$20
    .a16
    asl
    asl
    tax
    lda f:$028470,x
    sta $89
    inx
    inx
    lda f:$028470,x
    clc
    adc #$9000
    sta $4302
    sep #$20
    .a8
    jsl $0090ec
    ldy $22
    bra @next
@full:
    jsl $0090e6
    ldy $22
    bra @next
.assert * = $8887, error, "field graphics length"
.endscope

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
