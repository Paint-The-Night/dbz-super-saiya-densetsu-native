; Shared chapter scene setup. The display lists select scanline effects,
; then the scene saves the pieces of field state it will overwrite.
.segment "BANK04_START"
.org $049235
.a8
.i16
.scope ChapterSetup
sceneId = $121f
phase = $1220
    lda #$8a
    sta $24
    rtl
sceneOffset:
    jsr .loword(sceneIndex)
    asl
    tax
    rts
sceneIndex:
    lda #0
    xba
    lda sceneId
    and #31
    tax
    rts
phaseOffset:
    lda $48
    and #127
    sta $48
    lda #0
    xba
    lda phase
    asl
    tax
    rts

; Program HDMA channels 2 through 7. Each channel takes a transfer
; mode, a PPU register and a table address in bank $7e.
scanlines:
    and #7
    asl
    xba
    lda #0
    xba
    tax
    phx
    rep #$20
    lda f:channels,x
    sta $00
    sep #$20
    lda #4
    sta $02
    ldx #$20
    ldy #0
@channel:
    lda [$00],y
    sta $4300,x
    iny
    lda [$00],y
    sta $4301,x
    iny
    rep #$20
    lda [$00],y
    sta $4302,x
    sep #$20
    iny
    iny
    lda #$7e
    sta $4304,x
    rep #$20
    txa
    clc
    adc #16
    sep #$20
    cmp #128
    bcs @tables
    tax
    bra @channel
@tables:
    plx
    phx
    lda #4
    sta $02
    lda #$7e
    sta $05
    rep #$20
    lda f:initializers,x
    sta $00
    ldx #4
@next:
    phx
    rep #$20
    lda f:destinations,x
    sta $03
    sep #$20
    lda [$00]
    beq @skip
    cmp #255
    beq @colors
    rep #$20
    and #255
    sta $06
    inc $00
    ldy #0
@copy:
    lda [$00]
    sta [$03],y
    inc $00
    iny
    cpy $06
    bcc @copy
    bra @advance
@skip:
    rep #$20
    inc $00
@advance:
    sep #$20
    plx
    inx
    inx
    bra @next
@colors:
    plx
    plx
    phx
    lda #$7e
    sta $05
    lda #4
    sta $02
    rep #$20
    lda f:palettes,x
    sta $00
    lda #$7c00
    sta $03
    sep #$20
    phy
    ldy #2
    lda [$00],y
    sta $08
    ply
    rep #$20
    ldx #0
    lda [$00]
    sta $06
@pair:
    lda [$06]
    sta [$03],y
    inc $06
    inc $06
    iny
    iny
    inx
    inx
    cpx #30
    bcc @pair
    sep #$20
    lda #0
    sta [$03],y
    plx
    cpx #0
    bne @settings
    phx
    jsr .loword(gradient)
    plx
@settings:
    lda #4
    sta $02
    rep #$20
    lda f:settings,x
    sta $00
    ldy #0
@write:
    rep #$20
    lda [$00],y
    bmi @finish
    sta $03
    sep #$20
    iny
    iny
    lda [$00],y
    sta ($03)
    iny
    bra @write
@finish:
    sep #$20
    rtl
gradient:
    ldx #0
@prefix:
    lda f:gradientHeader,x
    sta [$03],y
    iny
    inx
    cpx #4
    bcc @prefix
    ldx #$dd46
    stx $06
    lda #8
    sta $08
    ldx #60
    rep #$20
@colors:
    lda [$06]
    sta [$03],y
    inc $06
    inc $06
    iny
    iny
    dex
    dex
    bpl @colors
    sep #$20
    lda #0
    sta [$03],y
    rts

gradientHeader:
    .byte 127,0,0,$9f
channels:
    .addr sky, splitPlane, window, window, window, window, layers, window
.macro hdmaChannel mode, port, address
    .byte mode,port
    .word address
.endmacro
sky:
    hdmaChannel 0,0,$6800
    hdmaChannel 0,0,$6c00
    hdmaChannel 0,$2c,$7000
    hdmaChannel 0,5,$7400
    hdmaChannel 0,$21,$7800
    hdmaChannel 2,$22,$7c00
splitPlane:
    hdmaChannel 3,$0d,$6800
    hdmaChannel 3,$1b,$6c00
    hdmaChannel 3,$1d,$7000
    hdmaChannel 3,$1f,$7400
    hdmaChannel 0,$21,$7800
    hdmaChannel 0,$22,$7c00
window:
    hdmaChannel 0,0,$6800
    hdmaChannel 0,0,$6c00
    hdmaChannel 1,$26,$7000
layers:
    hdmaChannel 0,0,$6800
    hdmaChannel 0,$2e,$6c00
    hdmaChannel 1,$26,$7000
initializers:
    .addr skyRows, splitRows, narrow, left, wide, right, inset, wide
skyRows:
    .byte 0,0
    .byte 7,127,17,32,17,1,20,0
    .byte 7,127,7,32,7,1,9,0
    .byte 7,15,1,127,16,1,1,0
    .byte 1,$8f,255
splitRows:
    .repeat 4
        .byte 11,128
        .word 0,0,1,0
        .byte 0,0
    .endrepeat
    .byte 5,128,16,1,1,0
    .byte 3,128,0,190,255
narrow:
    .byte 0,0,10,95,0,255,127,0,255,1,255,0,0,0,0,1,0,255
left:
    .byte 0,0,27,20,255,0,$83,32,119,31,119,30,121
    .byte 127,29,122,65,29,122,$83,31,120,32,119,32,119
    .byte 1,255,0,0,0,0,1,0,255
.macro windowRows top, edge, farEdge, height, corner
    .byte 0,0,24,top,255,0,$83,edge,farEdge,edge-1,farEdge,edge-2,farEdge+2
    .byte height,edge-3,farEdge+3,$83,edge-1,corner,edge,farEdge,edge,farEdge
    .byte 1,255,0,0,0,0,1,0,255
.endmacro
wide:
    windowRows 28,32,223,120,224
right:
    windowRows 28,56,199,112,202
inset:
    windowRows 20,56,199,112,200
destinations:
    .repeat 8, channel
        .word $6000+channel*$400
    .endrepeat
palettes:
    .addr background, foreground, background, background
    .addr background, background, background, background
background:
    .byte 2,2,4
foreground:
    .byte 130,2,4
settings:
    .addr none, split, mask, inside, outside, inverse, inside, inside
split:
    .word $62
    .byte $3c
none:
    .word $ffff
.macro sceneRegister port, value
    .word port
    .byte value
.endmacro
mask:
    sceneRegister $62,16
    sceneRegister $2129,0
    sceneRegister $2128,0
    sceneRegister $2124,2
    sceneRegister $2125,3
    sceneRegister $212e,28
    .word $ffff
inside:
    sceneRegister $62,16
    sceneRegister $2123,$33
    sceneRegister $2124,2
    sceneRegister $212e,7
    .word $ffff
outside:
    sceneRegister $62,16
    sceneRegister $2123,$32
    sceneRegister $2124,3
    sceneRegister $2125,3
    sceneRegister $212e,23
    .word $ffff
inverse:
    sceneRegister $62,16
    sceneRegister $2123,$33
    sceneRegister $2124,6
    sceneRegister $212e,7
    .word $ffff
.assert * = $049569, error, "scene register lists moved"
clearPortraits:
    ldx #60
@slot:
    stz $0d00,x
    .repeat 4
        dex
    .endrepeat
    bpl @slot
    rtl

flash:
    ldy #$0200
    sty $00
    stz $02
    lda #4
    sta $04
    ldy #128
    ldx #0
    stx $06
    lda $03
    and #8
    bne @color
    ldx #$ffff
    stx $06
@color:
    jsl fade
    iny
    iny
    cpy #256
    bcc @color
    inc $0715
    rtl

; Step a BGR555 component towards its target. Blue alone falls through
; after the add and goes straight to the target. See scene_color.
.macro fadeChannel mask, last
    .local lighter, clamp, add, next
    lda $06
    and #mask
    sta $08
    lda [$00],y
    and #mask
    cmp $08
    beq next
    bcc lighter
    sec
    sbc $04
    bmi clamp
    cmp $08
    bcc clamp
    jsr .loword(subtractStep)
    bra next
lighter:
    clc
    adc $04
    cmp $08
    beq add
    bcs clamp
add:
    jsr .loword(addStep)
    .if !last
        bra next
    .endif
clamp:
    lda [$00],y
    .if last
        and #$03ff
    .else
        and #($ffff-mask)
    .endif
    ora $08
    sta [$00],y
next:
.endmacro
fade:
    php
    rep #$20
    lda $04
    pha
    and #31
    sta $04
    fadeChannel $001f,0
    jsr .loword(shiftStep)
    fadeChannel $03e0,0
    jsr .loword(shiftStep)
    fadeChannel $7c00,1
    pla
    sta $04
    plp
    rtl
shiftStep:
    .repeat 5
        asl $04
    .endrepeat
    rts
addStep:
    lda [$00],y
    clc
    adc $04
    sta [$00],y
    rts
subtractStep:
    lda [$00],y
    sec
    sbc $04
    sta [$00],y
    rts

; Each scene preserves the same two blocks except scene 8, which
; starts directly with the outdoor state.
.a8
saveField:
    stz $125b
    jsr .loword(sceneOffset)
    rep #$20
    lda f:backupLists,x
    sta $06
    lda #4
    sta $08
    ldy #0
@entry:
    lda [$06],y
    cmp #$ffff
    beq @done
    tax
    iny
    iny
    lda [$06],y
    iny
    phy
    txy
    sep #$20
    jsl FlightPlane::Backups::save
    rep #$20
    ply
    bra @entry
@done:
    sep #$20
    rtl
backupLists:
    .repeat 27, id
        .if id = 8
            .addr outdoors
        .else
            .addr common
        .endif
    .endrepeat
common:
    sceneRegister $1000,19
    sceneRegister $1671,29
outdoors:
    sceneRegister $01a0,4
    sceneRegister $01e7,1
    sceneRegister $01d2,2
    sceneRegister $01bc,17
    sceneRegister $0033,4
    sceneRegister $01d0,1
    .word $ffff

; Expand the scene cast into seven-byte actor slots.
loadCast:
    xba
    lda #0
    xba
    asl
    tax
    rep #$20
    lda $049744,x
    sta $00
    sep #$20
    lda #4
    sta $02
    ldy #0
    ldx #0
@actor:
    lda [$00],y
    bmi @end
    ora #128
    sta $1671,x
    iny
    rep #$20
    lda [$00],y
    sta $1673,x
    iny
    iny
    lda [$00],y
    and #255
    sta $1675,x
    iny
    lda [$00],y
    sta $1677,x
    iny
    txa
    clc
    adc #7
    tax
    sep #$20
    bra @actor
@end:
    stz $1671,x
    rtl
.assert * = $049744, error, "scene cast directory moved"
.endscope

.org $0497b1
.scope ChapterView
.a8
.i16
player:
    xba
    lda #0
    xba
    rep #$20
    asl
    tax
    lda $0497fc,x
    sta $00
    sep #$20
    lda #4
    sta $02
    ldx #16
@clear:
    stz $01bc,x
    dex
    bpl @clear
    ldy #0
    lda [$00],y
    sta $01bc
    iny
    rep #$20
    lda [$00],y
    sta $01a2
    sta $0d5a
    iny
    iny
    lda [$00],y
    sta $01a4
    sta $0d5c
    iny
    iny
    lda [$00],y
    sta $01e2
    iny
    iny
    sep #$20
    lda [$00],y
    sta $0d59
    rtl

.org $049874
scenery:
    xba
    lda #0
    xba
    asl
    tax
    rep #$20
    lda $0498b6,x
    sta $00
    sep #$20
    lda #4
    sta $02
    ldy #0
    ldx #0
@record:
    lda [$00],y
    bmi @done
    ora #128
    sta $1000,x
    iny
    rep #$20
    lda [$00],y
    sta $1002,x
    iny
    iny
    lda [$00],y
    sta $1004,x
    iny
    iny
    txa
    clc
    adc #6
    tax
    sep #$20
    bra @record
@done:
    stz $1000,x
    rtl
.assert * = $0498b6, error, "scenery directory moved"

.org $049904
timer = $1221
fadeState = $0716
start:
    jsl $049e7e
    stz $1220
    stz a:$0062
    stz $420c
    stz $2106
    jsr .loword(clearWindow)
    stz $0725
    stz $071b
    stz a:$0061
    stz $133e
    ldy #0
    sty timer
    .repeat 4, i
        sty $120e+2*i
    .endrepeat
    .repeat 6, i
        sty $124a+2*i
    .endrepeat
    sty $1257
    sty $1259
    lda $24
    sta $25
    sta $27
    lda #$41
    sta fadeState
    stz $29
    lda #128
    sta $ba
    jsl ChapterSetup::clearPortraits
    jsl clearTiles
    rtl
clearWindow:
    stz $2127
    lda #255
    sta $2126
    stz $2123
    stz $2124
    stz $2125
    stz $212e
    rts

; Hold for 64 frames, then wait for the fade before restoring field data.
leaveScene:
    lda timer
    cmp #64
    bcc @hold
    jsr .loword(ChapterSetup::sceneIndex)
    lda $049a2a,x
    cmp $121e
    beq @wait
    sta $121e
    sta $24
    lda $049a0e,x
    bpl @fade
    jsl $0485a1
@fade:
    lda #$82
    sta fadeState
    lda $049a46,x
    bmi @wait
    sta $1228
@wait:
    lda fadeState
    bmi @done
    jsl FlightPlane::Backups::restore
    jsr .loword(ChapterSetup::sceneIndex)
    lda $049a62,x
    bmi @keep
    sta $01a0
@keep:
    stz $420c
    jsr .loword(clearWindow)
    stz $2111
    stz $2111
    lda #15
    sta $29
    stz $62
    stz $ba
    lda $121f
    and #127
    sta $121f
    stz $1229
    lda #128
    jsl $0485b6
@done:
    rtl
@hold:
    inc timer
    lda $24
    sta $121e
    rtl
skip:
    stz timer
    jsl leaveScene
    lda #64
    sta timer
    jsl leaveScene
    stz fadeState
    jsl leaveScene
    lda $24
    ora #128
    sta $24
    rtl
.assert * = $049a0e, error, "scene exits moved"

.org $049a7e
clearTiles:
    lda #128
    sta $2115
    ldy #$5000
    sty $2116
    ldy #0
    sty $00
    ldy #$6000
    sty $02
    jsl $008887
    rtl
clearText:
    rep #$20
    ldx #$7fe
    lda #$3d40
@tile:
    sta $7e3000,x
    dex
    dex
    bpl @tile
    sep #$20
    rtl

.macro shiftTiles source, destination
    .local loop
    rep #$20
    ldx #0
loop:
    lda source,x
    sta destination,x
    inx
    inx
    cpx #$0800
    bcc loop
    sep #$20
    rtl
.endmacro
scrollText:
    cmp #0
    bne fullRow
    shiftTiles $7e3020,$7e3006
fullRow:
    shiftTiles $7e3040,$7e3000

display:
    jsr .loword(ChapterSetup::sceneOffset)
    rep #$20
    lda f:profiles,x
    sta $00
    sep #$20
    lda #4
    sta $02
    ldy #0
    lda [$00],y
    sta $2105
    iny
    lda [$00],y
    sta $2101
    iny
    ldx #0
@layers:
    lda [$00],y
    sta $2107,x
    iny
    inx
    cpx #6
    bcc @layers
    lda [$00],y
    sta $212c
    iny
    lda [$00],y
    stz $212d
    lda #4
    sta $2133
    rtl
profiles:
    .addr plane, normal, normal, normal, layered, normal, layered
    .addr normal, normal, normal, normal, normal, normal, plane
    .addr plane, normal, normal, normal, normal, plane, special
    .addr normal, plane, plane, plane, normal, normal
; Background mode, sprite base, six tile addresses and two layer masks.
normal:
    .byte 9,0,$68,$61,$2c,0,$35,2,$17,0
layered:
    .byte 0,0,$2c,$61,$69,$73,$32,$54,$1f,0
plane:
    .byte 7,3,0,0,$5c,0,0,4,$11,0
special:
    .byte 0,0,$2c,$60,$68,$70,$32,$53,$17,0

drawAtOrigin:
    ldy a:$0033
    phy
    ldy a:$0035
    phy
    ldy #0
    sty a:$0033
    sty a:$0035
    jsl $03b588
    ply
    sty a:$0035
    ply
    sty a:$0033
    rtl
outdoor:
    jsr .loword(ChapterSetup::sceneOffset)
    phx
    ldy #$8d4c
    lda #8
    ldx #$3000
    jsl $049ef2
    plx
    stz $01a1
camera:
    rep #$20
    lda $049c32,x
    sta $00
    lda #4
    sta $02
    ldy #0
    lda [$00],y
    sta a:$0033
    sta $124a
    clc
    adc #136
    sta $01a2
    iny
    iny
    lda [$00],y
    sta a:$0035
    sta $124c
    clc
    adc #128
    sta $01a4
    sep #$20
    iny
    iny
    lda [$00],y
    sta $01a0
    lda $01a1
    bpl @field
    ldy #$fa00
    sty $0707
    lda #8
    sta $0709
    bra @load
@field:
    ldy #$efb0
    sty $0707
    lda #9
    sta $0709
@load:
    jsl $008dfa
    jsl $01b6ac
    jsl $01b6bf
    jsl $01b61e
    jsl $01b67a
    jsl $008324
    rtl
indoor:
    phx
    ldy #$bf20
    lda #8
    ldx #$3000
    jsl $049ef2
    lda #128
    sta $01a1
    plx
    jmp .loword(camera)
.assert * = $049c32, error, "chapter cameras moved"

.org $049ca9
selectArt:
    xba
    lda #0
    xba
    asl
    tax
    rep #$20
    lda f:art,x
    sta $01d2
    sep #$20
    jsl $0087e9
    jsl $0087f1
    jsl $008921
    jsl $008324
    rtl
art:
    .byte 2,5,0,9,8,8,1,17,0,13,1,21,0,9,0,21

; Separate the foreground tiles 24 through 31 from the two sky pages.
splitLayers:
    ldy #$e7bd
    sty $83
    lda #$13
    sta $85
    lda #128
    sta $2115
    jsl $00c559
    ldy #$8000
    sty $00
    lda #$7e
    sta $02
    jsr .loword(skyPage)
    ldy #$8400
    sty $00
    jsr .loword(skyPage)
    rep #$20
    ldx #0
@tile:
    lda #$1018
    sta $7e4000,x
    lda $7e9000,x
    cmp #24
    bcc @next
    cmp #32
    bcs @next
    ora #$1000
    sta $7e4000,x
@next:
    inx
    inx
    cpx #2048
    bcc @tile
    sep #$20
    rtl
skyPage:
    rep #$20
    ldx #0
@tile:
    txy
    lda $7e9000,x
    cmp #24
    bcc @write
    lda #0
@write:
    ora #$1000
    sta [$00],y
    inx
    inx
    cpx #1024
    bcc @tile
    sep #$20
    rts
.assert * = $049d4d, error, "scene setup length"
.endscope
