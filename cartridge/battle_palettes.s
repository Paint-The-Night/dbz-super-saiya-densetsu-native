; Four battle layers select from the palette handlers at $05:FA51.
.segment "ACTION_NEXT"
.org $05f9b0
.scope BattlePalettes
.a8
.i16
effects = $1502
flash = $153d
frame = $51
colors = $0200
dirty = $0715
length = $10

update:
    ldy #3
@layer:
    lda effects,y
    beq @next
    phy
    rep #$20
    .a16
    tya
    .repeat 6
        asl
    .endrepeat
    clc
    adc #colors
    sta $04
    sep #$20
    .a8
    jsr .loword(select)
    cmp #$ff
    beq @skip
    sty $00
    sta $02
    stz $06
    ldy #0
@copy:
    lda [$00],y
    sta [$04],y
    iny
    cpy length
    bcc @copy
    inc dirty
@skip:
    ply
@next:
    dey
    bpl @layer

    lda $b0
    and #$0e
    beq @flash
    ldx #192
    bit #8
    bne @backdrop
    ldx #128
    bit #4
    bne @backdrop
    ldx #64
@backdrop:
    rep #$20
    lda f:$050200,x
    sta colors
    sep #$20
@flash:
    lda flash
    beq @done
    ldy #$ffff
    cmp #$ff
    beq @fill
    dec flash
    lda frame
    and #4
    beq @fill
    ldy #$cccc
@fill:
    rep #$20
    tya
    ldy #64
:   sta colors,y
    iny
    iny
    cpy #256
    bcc :-
    sta colors
    sep #$20
    inc dirty
@done:
    rts
select:
    lda #0
    xba
    lda effects,y
    rep #$20
    asl
    tax
    sep #$20
    ldy #64
    sty length
    jmp (.loword(handlers),x)
handlers:
    .addr skip,base,alternate,fixed,conditional,conditional,stage,group0
    .addr group0,group1,group2,group2,group1,group0,group2,group3
    .addr cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors
    .addr cycleColors,cycleColors,cycleColors,cycleColors,conditional,conditional,conditional,sparks
    .addr overlay,overlay,overlay,overlay,special,overlay,overlay,overlay
    .addr group4,group4,group4,group4,group4,overlay,overlay,overlay
    .addr cycleColors,cycleColors,cycleColors,cycleColors,familyB,familyB,familyB,cycleColors
    .addr cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors
    .addr cycleColors,familyB,familyB,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors
    .addr cycleColors,cycleColors,cycleColors,familyA,cycleColors,cycleColors,cycleColors,cycleColors
    .addr familyB,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors
    .addr cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,cycleColors
    .addr cycleColors,cycleColors,cycleColors,cycleColors,cycleColors,overlay,overlay,overlay
    .addr overlay,overlay,overlay,overlay,overlay,overlay,overlay,overlay
    .addr overlay,overlay,overlay,overlay,overlay,overlay,cycleColors,overlay
    .addr stageAlt,stageAlt,stageAlt,overlay,overlay,checkType,bright,bright
    .addr skip,overlay,overlay,beamA,beamB,pulseA,pulseB,pulseB
    .addr pulseB,pulseB,cycleColors,cycleColors,overlay,overlay,overlay,overlay
    .addr overlay,none,none,none,none,highlight,0,none
    .addr none,shadow,cycleColors,overlay
none:
    lda #$ff
    rts
shadow:
    ldy #$8acd
    bra half
highlight:
    ldy #$8abd
half:
    ldx #$03e0
    stx $04
    lsr length
    lda #$10
    rts
beamA:
    ldy #$ee00
    lda #8
    rts
beamB:
    ldy #$ee08
    lda #8
    rts
pulseA:
    ldy #$ee00
    lda #8
    jmp .loword(blink)
pulseB:
    ldy #$ee00
    lda #8
    jmp .loword(blink)
sparks:
    jsr $b6b2
    jsr $b568
    bne :+
    lda #4
    bra @color
:   jsr .loword(fighter)
    txa
    and #3
@color:
    asl
    asl
    xba
    lda #0
    xba
    rep #$20
    .a16
    clc
    adc #.loword(sparkColors)
    tay
    sep #$20
    .a8
    lda #5
    rts
sparkColors:
    .word 0,$017f,0,$7ca5,0,$7d37,0,$03e0,0,$7fff
skip:
    lda #$ff
    rts
base:
    ldy #$8a5d
    lda #$10
    rts
alternate:
    ldy #$87dd
    lda $01e7
    lsr
    bcs paletteReturn
    ldy #$87fd
    bra paletteReturn
fixed:
    ldy #$87bd
paletteReturn:
    lda #$10
    jmp .loword(fourFrames)
special:
    lda $b7
    cmp #$48
    bne overlay
    jmp .loword(bright)
overlay:
    ldx #$03e0
    stx $04
    lsr length
    jmp .loword(cycleColors)
checkType:
    jsr $b6b2
    ldx #16
    lda a:$0020,y
    cmp #$2b
    beq drawBright
    ldx #0
    bra drawBright
bright:
    ldx #32
drawBright:
    ldy #$03e0
    sty $04
    lsr length
    jmp .loword(cycleFromX)

.macro family origin, animate
    jsr .loword(fighter)
    rep #$20
    .a16
    txa
    and #$30
    asl
    clc
    adc #origin
    tay
    sep #$20
    .a8
    lda #$10
    jmp .loword(animate)
.endmacro
familyA:
    family $88fd,blink
familyB:
    family $897d,blink
conditional:
    lda $b0
    and #2
    bne cycleColors
    rts
cycleColors:
    jsr .loword(fighter)
cycleFromX:
    rep #$20
    .a16
    txa
    and #$30
    asl
    clc
    adc #$89fd
    tay
    sep #$20
    .a8
    lda #$10
    jmp .loword(threeFrames)
stageAlt:
    ldx #$03e0
    bra :+
stage:
    ldx #$03e0
:   stx $04
    lsr length
    lda $01e7
    lsr
    bcs :+
    ldy #$8a7d
    lda #$10
    rts
:   ldy #$8a9d
    lda #$10
    rts

.macro group index, animate
    ldx #index*8
    jsr .loword(lookup)
    jmp .loword(animate)
.endmacro
group0:
    group 0,slowBlink
group1:
    group 1,fourFrames
group2:
    group 2,reverse
group3:
    group 3,slowBlink
group4:
    group 4,fourFrames
lookup:
    stx $00
    jsr .loword(fighter)
    rep #$20
    .a16
    txa
    and #3
    asl
    clc
    adc $00
    tax
    lda f:groups,x
    tay
    sep #$20
    .a8
    lda #$10
    rts
groups:
    .word $82bd,$82dd,$833d,$835d
    .word $83bd,$841d,$83dd,$83fd
    .word $843d,$849d,$84fd,$855d
    .word $85bd,$863d,$86bd,$873d
    .word $889d,$887d,$885d,$883d
fighter:
    jsr $b6b2
    ldx #$22
    lda a:$0012,y
    cmp #$29
    beq @done
    ldx #0
    lda a:$0020,y
    cmp #$4b
    beq @done
    cmp #$4f
    beq @done
    lda #0
    xba
    lda a:$0034,y
    tax
    lda $1d95cd,x
    tax
@done:
    rts

blink:
    pha
    lda frame
    and #4
    bra halfOffset
threeFrames:
    pha
    lda frame
    sta $4204
    stz $4205
    lda #3
    sta $4206
    .repeat 8
        nop
    .endrepeat
    lda $4216
    asl
    bra offset
fourFrames:
    pha
    lda frame
    and #6
offset:
    asl
halfOffset:
    asl
    sta $00
    stz $01
    rep #$20
    tya
    clc
    adc $00
    tay
    sep #$20
    pla
    rts
reverse:
    pha
    lda frame
    and #12
    cmp #4
    beq scale
    eor #8
    bra scale
slowBlink:
    pha
    lda frame
    and #4
    asl
scale:
    asl
    asl
    asl
    sta $00
    stz $01
    rep #$20
    tya
    clc
    adc $00
    tay
    sep #$20
    pla
    rts
.assert * = $05fd9f, error, "battle palette handlers length"
.endscope

; Build a battle effect layer over successive frames. Y selects the layer record.
.scope EffectLayer
.a8
.i16
record = $22
phase = $1507
kind = $1508
layer = $150a
posX = $150b
posY = $150d
flags = $150f
mode = $1540
target = $1541
sprite = $1560
dirty = $0715
step:
    sty record
    lda #0
    xba
    lda phase,y
    asl
    tax
    jmp (.loword(actions),x)
actions:
    .addr idle,loadTiles,loadMap,transferMap,position,animate
idle:
    rts
loadTiles:
    ldx mode
    phx
    lda layer,y
    sta target
    lda kind,y
    clc
    adc #$91
    jsr $e018
    ldy record
    lda kind,y
    ldx #$ed80
    cmp #2
    bcc :+
    ldx #$edc0
:   stx $00
    lda #8
    sta $02
    lda #0
    xba
    lda layer,y
    dec
    .repeat 6
        asl
    .endrepeat
    tax
    ldy #0
:   lda [$00],y
    sta $0200,x
    inx
    iny
    cpy #64
    bcc :-
    inc dirty
    ldy record
    lda #2
    sta phase,y
    plx
    stx mode
    rts
loadMap:
    ldx mode
    phx
    jsr $f998
    lda #0
    xba
    lda kind,y
    asl
    tax
    lda #$17
    sta $02
    lda layer,y
    sta target
    rep #$20
    lda $17bc85,x
    jsr $eaa4
    sep #$20
    ldy #$800
    sty $0806
    ldy record
    lda flags,y
    and #$40
    beq :+
    jsr $f952
:   ldy record
    lda #0
    xba
    lda layer,y
    tax
    lda $150c,y
    beq @size
    lda #1
    bra @base
@size:
    lda kind,y
    and #1
    inc
    eor #3
@base:
    ora f:mapBases-2,x
    sta $2106,x
    lda #3
    sta phase,y
    plx
    stx mode
    rts
mapBases:
    .byte $60,$68,$70
transferMap:
    jsr $f998
    lda target
    pha
    ldy record
    lda layer,y
    sta target
    jsr $f91e
    jsr $f93d
    pla
    sta target
    rep #$20
    .a16
    lda $0801
    clc
    adc #$0400
    sta $0801
    lda #$0800
    sta $0806
    sep #$20
    .a8
    ldy record
    lda #4
    sta phase,y
    rts
position:
    jsr .loword(layerScroll)
    lda #5
    sta phase,y
    rts
animate:
    rep #$20
    tya
    lsr
    tax
    sep #$20
    lda kind,y
    lsr
    bcc @show
    stz sprite,x
    bra layerScroll
@show:
    lda $1509,y
    clc
    adc #$a8
    sta sprite,x
    lda #0
    sta sprite+1,x
    sta sprite+7,x
    lda #116
    sta $00
    lda flags,y
    and #$40
    beq :+
    lda #132
    sta $00
:   stz $01
    rep #$20
    .a16
    lda posX,y
    clc
    adc $00
    sta sprite+4,x
    lda posY,y
    clc
    adc #64
    sta sprite+2,x
    sep #$20
    .a8
    lda $1511,y
    eor $14c2
    and #1
    sta $00
    lda flags,y
    ora #12
    ora $00
    sta sprite+6,x
    jsr .loword(loadColors)
layerScroll:
    lda #0
    xba
    lda layer,y
    asl
    asl
    tax
    rep #$20
    .a16
    lda #0
    sec
    sbc posX,y
    sta $17d3,x
    lda #0
    sec
    sbc posY,y
    sta $17d5,x
    sep #$20
    .a8
    rts

; Set up a pair of sprites at the target. One rises diagonally.
pair:
    lda $1551
    bne :+
    rts
:   cmp #$80
    bne @move
    lda #$96
    jsr $e089
    jsr $b6b2
    rep #$20
    .a16
    lda #0
    cpy #$1440
    beq :+
    lda #$1000
:   sta $0801
    lda $89
    sta $0806
    lda #0
    sta $0803
    sep #$20
    .a8
    lda #$7f
    sta $0805
    inc
    sta $0800
    stz $0808
    jsr .loword(loadColors)
    ldy #104
    sty sprite+2
    sty sprite+10
    lda #$ae
    sta sprite
    lda #$ad
    sta sprite+8
    jsr $b6c0
    lda #0
    cpy #$1440
    beq :+
    lda #$40
:   ora sprite+6
    sta sprite+6
    sta sprite+14
    stz sprite+1
    stz sprite+9
    inc $1551
@move:
    lda $b9
    bpl @track
    ldx #3
    jsr $b6c0
    cpy #$1440
    beq :+
    ldx #$fffd
:   rep #$20
    txa
    clc
    adc sprite+4
    sta sprite+4
    sep #$20
    dec sprite+2
    lda sprite+2
    cmp #64
    bcs @done
    stz $1551
    stz sprite
    stz sprite+8
@done:
    rts
@track:
    jsr $b6c0
    rep #$20
    lda a:$0024,y
    sta sprite+4
    sta sprite+12
    sep #$20
    rts
loadColors:
    ldx #0
:   lda $17c159,x
    sta $03c0,x
    inx
    cpx #32
    bcc :-
    inc dirty
    rts
.assert * = $05fff9, error, "battle layer length"
.endscope
