; Dragon Radar. The C engine supplies the sites, radius table, object
; layouts, palettes and compressed tiles. Coordinates are relative to
; the dial center at (128,128).
.scope Radar
.a8
.i16
phase = $133e
zoom = $133f
tileBase = $1340
palette = $1342
local = $1343
world = $135f
dots = $137b
heroX = $01a2
heroY = $01a4
entryX = $01de
entryY = $01e0
.segment "RADAR_CARD"
.org $01ebe4
    lda $073c
    jsr $bf44
    .word .loword(open), .loword(update)
open:
    stz $0d00
    jsl $1af3fc
    lda #$80
    sta phase
    ldy #$0c00
    sty tileBase
    lda $0d85
    sta palette
    inc $073c
    lda #$e0
    sta $2132
    rtl
update:
    ldx #0
    stx a:$0055
    jsl display
    jsl $039158
    jsl $0394a7
    jsl $03994c
    lda phase
    bmi @done
    stz a:$0025
    stz $0d60
    stz $0d68
    stz $073b
    stz $073c
    stz $0d62
    stz $0d63
    jsl $01b6ac
    jsl $01b6bf
    jsl $01c116
@done:
    rtl
.assert * = $01ec4c, error, "Radar card size changed"

.segment "RADAR_VIEW"
.org $1af11a
display:
    php
    sep #$20
    lda phase
    bmi @active
    plp
    rtl
@active:
    rep #$10
    lda #0
    xba
    lda phase
    and #15
    asl
    tax
    jsr (.loword(steps),x)
    plp
    rtl
steps:
    .word .loword(unpack), .loword(upload), .loword(start)
    .word .loword(scan), .loword(change), .loword(refresh)
unpack:
    lda $071b
    sta dots
    stz $071b
    stz zoom
    ldy #$ebe6
    sty $83
    lda #12
    sta $85
    jsl $00c559
    jsl $00c68c
    inc phase
    rts
upload:
    jsl $008711
    jsl $008724
    sep #$20
    lda #$80
    sta $0800,x
    rep #$20
    .a16
    lda tileBase
    sta $0801,x
    lda #$9000
    sta $0803,x
    lda #$0600
    sta $0806,x
    sep #$20
    .a8
    lda #$7e
    sta $0805,x
    stz zoom
    jsr .loword(colors)
    inc phase
    rts
start:
    lda dots
    sta $071b
    jsr .loword(project)
    inc phase
    rts
scan:
    lda $48
    bmi @exit
    lda $47
    bpl @center
    inc phase
    lda #12
    jsl $0485b6
@center:
    ldy #$f844
    sty $00
    lda #$1a
    sta $02
    jsr .loword(center)
    jsr .loword(blink)
    lda $43
    bpl @normal
    ldy #$f73c
    sty $00
    lda #$1a
    sta $02
    bra @draw
@normal:
    ldy #$f63a
    sty $00
    lda #$1a
    sta $02
@draw:
    jmp .loword(center)
@exit:
    stz phase
    rts
change:
    inc zoom
    lda zoom
    and #3
    sta zoom
    jsr .loword(colors)
    inc phase
    ldy #$f73c
    sty $00
    lda #$1a
    sta $02
    jmp .loword(center)
refresh:
    jsr .loword(project)
    dec phase
    dec phase
    ldy #$f73c
    sty $00
    lda #$1a
    sta $02
    jmp .loword(center)
    rts
colors:
    lda #0
    xba
    lda zoom
    asl
    clc
    adc zoom
    tax
    rep #$20
    .a16
    lda f:$1af252,x
    sta $00
    lda f:$1af254,x
    sta $02
    lda palette
    and #7
    .repeat 5
        asl
    .endrepeat
    tax
    ldy #0
@copy:
    lda [$00],y
    sta $0300,x
    inx
    inx
    iny
    iny
    cpy #32
    bcc @copy
    sep #$20
    .a8
    inc $0715
    rts
    .faraddr $1af89e,$1af882,$1af866,$1af84a

project:
    ldy #0
    lda #255
@clear:
    sta dots,y
    iny
    cpy #14
    bcc @clear
    ldy heroX
    phy
    ldy heroY
    phy
    lda $01e7
    bmi @inside
    lda $01a1
    bpl @outdoors
@inside:
    rep #$20
    .a16
    ldx #26
    stz $00
@check:
    lda local,x
    bmi @select
    inc $00
    .repeat 4
        dex
    .endrepeat
    bra @check
@select:
    lda $00
    beq @entrance
    lda #local
    sta $00
    bra @begin
@entrance:
    ldy entryX
    sty heroX
    ldy entryY
    sty heroY
@outdoors:
    rep #$20
    lda #world
    sta $00
@begin:
    ldy #0
    ldx #0
@next:
    phy
    lda ($00),y
    bmi @skip
    jsr .loword(plot)
@skip:
    ply
    tya
    clc
    adc #4
    tay
    cpy #28
    bcc @next
    sep #$20
    .a8
    ply
    sty heroY
    ply
    sty heroX
    rts

.a16
plot:
    lda ($00),y
    sec
    sbc heroX
    sta dots,x
    bpl @east
    eor #$ffff
@east:
    sta $02
    iny
    iny
    lda ($00),y
    sec
    sbc heroY
    sta dots+2,x
    bpl @south
    eor #$ffff
@south:
    sta $04
    lda zoom
    and #3
    inc
    inc
    inc
    tay
@scale:
    lsr $02
    lsr $04
    dey
    bpl @scale
    lda $04
    cmp #24
    bcs @outside
    phx
    tax
    lda f:$1af35f,x
    plx
    and #255
    sec
    sbc #3
    sta $06
    lda $02
    cmp $06
    bcs @outside
    .repeat 2, axis
        lda dots+2*axis,x
        bpl :+
        lda #128
        sec
        sbc $02+2*axis
        bra :++
:
        lda #128
        clc
        adc $02+2*axis
:
        sta dots+2*axis,x
    .endrepeat
    txa
    clc
    adc #4
    tax
    rts
@outside:
    lda #$ffff
    sta dots,x
    rts
.assert * = $1af35f, error, "Radar projection size changed"

.segment "RADAR_DRAW"
.org $1af37e
.a8
center:
    ldy #128
    sty $0c
    sty $0a
sprite:
    lda palette
    and #7
    asl
    sta $03
    rep #$20
    lda tileBase
    .repeat 4
        lsr
    .endrepeat
    sep #$20
    sta $12
    xba
    sta $10
    jsl $0085f5
    rts
blink:
    lda $4f
    and #8
    bne @end
    lda $4f
    and #7
    bne @show
    lda #10
    jsl $0485b6
@show:
    ldx #0
@next:
    rep #$20
    .a16
    lda dots,x
    cmp #$ffff
    beq @end
    sta $0c
    lda dots+2,x
    sta $0a
    sep #$20
    .a8
    ldy #$f83e
    sty $00
    lda #$1a
    sta $02
    phx
    jsr .loword(sprite)
    plx
    rep #$20
    .a16
    txa
    clc
    adc #4
    tax
    sep #$20
    .a8
    cpx #28
    bcc @next
@end:
    sep #$20
@done:
    rts
clearSites:
    php
    rep #$20
    .a16
    ldx #$52
    lda #$ffff
@clear:
    sta local,x
    dex
    dex
    bpl @clear
    plp
    rtl
.assert * = $1af3fc, error, "Radar drawing size changed"

.a8
sites:
    jsl clearSites
    lda $01a1
    bpl @field
    lda $01a0
    cmp #51
    beq @single
    cmp #52
    bne @room
@single:
    ldy #128
    sty local
    ldy #32
    sty local+2
    lda #1
    jsl carrying
    bcs @done
    rep #$20
    lda heroX
    sta local
    lda heroY
    sta local+2
    sep #$20
@done:
    rtl
@field:
    lda $01a0
    cmp #16
    beq @story
    cmp #17
    bne @cave
@story:
    jmp .loword(storySites)
@cave:
    cmp #10
    bne @list
    ldy heroX
    sty entryX
    ldy heroY
    sty entryY
@list:
    lda #0
    xba
    lda $01a0
    tax
    lda f:$1af60a,x
    jsl readList
    rtl
@room:
    lda #0
    xba
    lda $01bd
    tax
    lda f:$06f98d,x
    cmp #16
    beq @storyRoom
    cmp #17
    bne @regularRoom
@storyRoom:
    jsl storySites
    bra @copy
@regularRoom:
    tax
    lda f:$1af60a,x
    jsl readList
@copy:
    ldx #0
    rep #$20
@point:
    lda world,x
    sta local,x
    inx
    inx
    cpx #28
    bcc @point
    sep #$20
    rtl

storySites:
    cmp #16
    beq @outside
    cmp #17
    bne @done
    ldx #0
    lda $0173
    and #4
    bne @entry
    lda $0173
    and #64
    beq @outside
    ldy #352
    sty world
    ldy #1456
    sty world+2
    ldy heroX
    sty entryX
    ldy heroY
    sty entryY
    bra @second
@done:
    rtl
@outside:
    lda $0173
    and #64
    bne @moved
    ldy #1920
    sty world
    ldy #896
    sty world+2
    rtl
@moved:
    ldy #1840
    sty world
    ldy #688
    sty world+2
    lda $01a1
    bpl @inventory
@second:
    ldx #4
@entry:
    rep #$20
    lda entryX
    sta world,x
    lda entryY
    sta world+2,x
    sep #$20
    rtl
@inventory:
    lda #1
    jsl carrying
    bcs @finish
    ldx #4
    rep #$20
    lda heroX
    sta world,x
    lda heroY
    sta world+2,x
    sep #$20
@finish:
    rtl

carrying:
    sta $10
    ora #32
    sta $11
    ldx #0
@slot:
    lda $0100,x
    cmp $11
    beq @yes
    inx
    inx
    cpx #48
    bcc @slot
    rtl
@yes:
    clc
    rtl

readList:
    pha
    lda #$1a
    sta $02
    lda #0
    xba
    pla
    asl
    rep #$20
    .a16
    clc
    adc #$f5c6
    sta $00
    lda [$00]
    sta $00
    sep #$20
    .a8
    ldx #0
    ldy #0
@next:
    lda #0
    xba
    lda [$00],y
    bpl @ball
    lda $0183
    and #2
    beq @done
    ldy #$ffff
    sty world+8
    sty world+10
@done:
    rtl
@ball:
    phx
    jsl carrying
    plx
    iny
    bcc @carried
    rep #$20
    lda [$00],y
    sta world,x
@readY:
    iny
    iny
    inx
    inx
    lda [$00],y
    sta world,x
@skipY:
    inx
    inx
    iny
    iny
    sep #$20
    bra @next
@carried:
    lda $01a1
    bpl @checkMap
@entrance:
    rep #$20
    lda entryX
    sta world,x
    lda entryY
    sta world+2,x
    bra @advance
@checkMap:
    sep #$20
    lda $01e7
    bmi @entrance
    rep #$20
    lda heroX
    sta world,x
    lda heroY
    sta world+2,x
@advance:
    sep #$20
    iny
    iny
    inx
    inx
    bra @skipY
.assert * = $1af5c6, error, "Radar site lookup size changed"
.endscope
