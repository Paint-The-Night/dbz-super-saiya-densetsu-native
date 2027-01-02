; Water highlights and map boundaries. See animate_map_water in
; engine/landscape.c and map_variant, find_exit, take_exit in engine/world.c.
.scope MapTransitions
.segment "MAP_TRANSITIONS"
.org $06ebc1
.a8
.i16
currentMap = $01a0
story = $0183
environment = $01e7
playerX = $01a2
playerY = $01a4
exits = $074c

water:
    lda $01a1
    bmi @done
    lda #0
    xba
    lda $4f
    and #7
    bne @done
    lda $4f
    lsr
    lsr
    and #6
    tax
    lda #$0c
    sta $02
    stz $00
    stz $01
    lda environment
    bmi @done
    lsr
    bcc :+
    inc $01                  ; Namek palettes are one page higher
:   rep #$20
    lda f:waterPointers,x
    clc
    adc $00
    sta $00
    ldy #0
@copy:
    lda [$00],y
    sta $0280,y
    iny
    iny
    cpy #32
    bcc @copy
    sep #$20
    lda #1
    sta $0715
@done:
    rtl
waterPointers:
    .word $d140,$d1c0,$d1e0,$d1c0

; Exits belong to the incoming map, before any story substitutions.
loadExits:
    jsl exitPointer
    rep #$20
    ldy #0
@copy:
    lda [$00],y
    sta exits,y
    cmp #$ffff
    beq @variant
    iny
    iny
    bra @copy
@variant:
    sep #$20
    lda currentMap
    cmp #12
    beq @map12
    cmp #13
    beq @map13
    cmp #15
    beq @map15
    rtl
@map12:
    lda story
    bpl @done
    lda #26
@replace:
    sta currentMap
@done:
    rtl
@map13:
    lda story
    and #$40
    beq @done
    lda #27
    bra @replace
@map15:
    lda story
    and #$20
    beq @done
    lda #8
    bra @replace

exitPointer:
    lda #6
    sta $02
    lda #0
    xba
    lda currentMap
    asl
    rep #$20
    clc
    adc #$fa2d
    sta $00
    lda [$00]
    sta $00
    sep #$20
    rtl

findExit:
    lda $01bc
    lsr
    bcc :+
    rtl
:   ldy #0
@scan:
    rep #$20
    lda exits,y
    cmp #$ffff
    bne :+
    sep #$20
    rtl
:   sep #$20
    lda exits+9,y
    beq @door
    bmi @horizontal
    jmp .loword(@vertical)
@horizontal:
    and #$40
    beq @west
    rep #$20
    lda exits,y
    cmp playerX
    bcc @checkY
    bcs @next
@west:
    rep #$20
    lda exits,y
    cmp playerX
    bcs @checkY
    bcc @next
@door:
    rep #$20
    lda exits,y
    sec
    sbc playerX
    clc
    adc #8
    cmp #16
    bcs @next
@checkY:
    lda exits+2,y
    sec
    sbc playerY
    clc
    adc #8
    cmp #16
    bcs @next
@take:
    lda exits+4,y
    sta $01aa
    lda exits+6,y
    sta $01ac
    sep #$20
    lda currentMap
    sta $01e5
    lda exits+8,y
    jsl destination
    sta currentMap
    lda environment
    bmi :+
    lda currentMap
    sta $01f0
:   lda #5
    sta a:$24
    lda #$a1
    sta $0716
    lda #3
    sta a:$25
    lda #$84
    jsl $0485a1
    rtl
@next:
    rep #$20
    tya
    clc
    adc #10
    tay
    jmp .loword(@scan)
    sep #$20
    rtl
@vertical:
    and #$10
    beq @north
    rep #$20
    lda exits+2,y
    cmp playerY
    bcs @next
@checkX:
    lda exits,y
    sec
    sbc playerX
    clc
    adc #16
    cmp #32
    bcs @next
    bcc @take
@north:
    rep #$20
    lda exits+2,y
    cmp playerY
    bcs @checkX
    bcc @next
    sep #$20

destination:
    sta $10
    lda currentMap
    cmp #22
    bne @done
    lda story
    and #$40
    beq @done
    lda #11
    sta $10
@done:
    lda $10
    rtl
.assert * = $06ed69, error, "map transition length"
.endscope

; Follow the party, then queue one terrain strip. The matching C functions
; are follow_player, follow_axis and incoming_column in engine/terrain.c.
.scope Camera
.segment "CAMERA"
.org $06ed69
.a8
.i16
flags = $0700
scrollX = $33
scrollY = $35

follow:
    rep #$20
    lda scrollX
    sta $1c
    lda scrollY
    sta $1e
    stz $22
    sep #$20
    lda flags
    and #$20
    beq @vertical
    jsl followX
    jsl followY
    bra @choose
@vertical:
    jsl followY
    jsl followX
@choose:
    lda flags
    and #$0a
    cmp #$0a
    beq @both
    cmp #2
    beq @column
    cmp #8
    beq @row
    rtl
@both:
    lda flags
    and #$20
    beq @row
@column:
    jsl queueColumn
    rtl
@row:
    jsl uploadRow
    rtl

; Keep the focus at (128,120), limiting each axis to four pixels.
; The leading edge changes which half of a tile needs a transfer.
.macro followAxis name, player, scroll, center, pages, backward
.local retreat, maxBack, advance, maxForward, moved, latter, done
name:
    lda player
    sec
    sbc scroll
    sta $00
    lda player+1
    sbc scroll+1
    bmi maxBack
    bne maxForward
    lda $00
    cmp #center+1
    bcs advance
    cmp #center
    bcc retreat
    rtl
retreat:
    lda #center
    sec
    sbc $00
    cmp #4
    bcc :+
maxBack:
    lda #4
:   sta $00
    lda scroll
    sec
    sbc $00
    sta $10
    lda scroll+1
    sbc #0
    bcs :+
    lda #0
    sta $10
:   sta $11
    lda #backward*3
    bne moved
advance:
    lda $00
    sec
    sbc #center
    cmp #4
    bcc :+
maxForward:
    lda #4
:   clc
    adc scroll
    sta $10
    lda #0
    adc scroll+1
    sta $11
    lda pages
    sec
    sbc #1
    cmp $11
    bne :+
    lda #0
    sta $10
:   lda #backward*2
moved:
    ora flags
    sta flags
    lda $11
    sta scroll+1
    lda $10
    sta scroll
    and #4
    bne latter
    lda flags
    .if backward = 1
    lsr
    bcc :+
    bcs done
    .else
    and #backward
    beq :+
    bne done
    .endif
latter:
    lda flags
    .if backward = 1
    lsr
    bcc done
    .else
    and #backward
    beq done
    .endif
:   lda flags
    and #($ff-backward*3)
    sta flags
done:
    rtl
.endmacro
followAxis followX, $01a2, scrollX, 128, $0703, 1
followAxis followY, $01a4, scrollY, 120, $0702, 4
.delmacro followAxis

queueColumn:
    lda flags
    and #$10
    bne @west
    lda scrollX
    clc
    adc #8
    and #$f8
    sta $00
    lda scrollX+1
    adc #1
    sta $01
    bra @top
@west:
    lda scrollX
    sec
    sbc #8
    and #$f8
    sta $00
    lda scrollX+1
    sbc #0
    sta $01
@top:
    lda scrollY
    and #$f8
    sta $02
    lda scrollY+1
    sta $03
    lda $02
    sec
    sbc #8
    sta $02
    lda $03
    sbc #0
    sta $03

; The vertical transfer uses the low five bits of the tile row as an
; index into a single 32-word buffer, wrapping at the page boundary.
uploadColumn:
    jsl $008711
    jsl $008724
    lda flags
    and #$10
    bne @west
    lda $00
    clc
    adc #8
    sta $0a
    lda $01
    adc #0
    sta $0b
    bra @queue
@west:
    lda $00
    sec
    sbc #8
    sta $0a
    lda $01
    sbc #0
    sta $0b
@queue:
    lda #$81
    sta $0800,x
    lda $00
    lsr
    lsr
    lsr
    sta $0801,x
    lda $01
    and #1
    asl
    asl
    ora #$60
    sta $0802,x
    lda #<$0880
    sta $0803,x
    lda #>$0880
    sta $0804,x
    lda #0
    sta $0805,x
    lda #64
    sta $0806,x
    lda #0
    sta $0807,x
    ldx #0
@next:
    jsl fetchTile
    rep #$20
    lda $02
    and #$f8
    lsr
    lsr
    tay
    lda $04
    sta $0880,y
    sep #$20
    inx
    cpx #32
    bcs @done
    lda $02
    clc
    adc #8
    sta $02
    lda $03
    adc #0
    sta $03
    bra @next
@done:
    rtl

; A row spans 34 tiles. Each transfer must end on its own screen,
; so a row can require a short run, a full screen and a final tile.
uploadRow:
    ldy #0
    stz $22
    lda flags
    and #4
    beq @south
    lda scrollY
    and #$f8
    sec
    sbc #8
    sta $02
    lda scrollY+1
    sbc #0
    bra @start
@south:
    lda scrollY
    and #$f8
    sec
    sbc #16
    sta $02
    lda scrollY+1
    sbc #0
    inc
@start:
    sta $03
    lda scrollX
    sec
    sbc #4
    sta $00
    lda scrollX+1
    sbc #0
    sta $01
@run:
    jsl $008711
    jsl $008724
    lda #$80
    sta $0800,x
    stz $04
    lda $02
    asl
    rol $04
    asl
    rol $04
    sta $05
    lda $00
    and #$f8
    sta $07
    lsr
    lsr
    lsr
    clc
    adc $05
    sta $0801,x
    lda #0
    sec
    sbc $07
    lsr
    lsr
    lsr
    bne @length
    cpy #3
    bcc @full
    lda #68
    sec
    sbc $22
    lsr
    bra @length
@full:
    lda #32
@length:
    sta $0a
    lda $01
    and #1
    asl
    asl
    ora $04
    clc
    adc #$60
    sta $0802,x
    lda #<$0900
    clc
    adc $22
    sta $0803,x
    lda #>$0900
    adc $23
    sta $0804,x
    lda #0
    sta $0805,x
    lda $0a
    asl
    sta $0806,x
    lda #0
    sta $0807,x
    ldx #0
@next:
    jsl fetchTile
    rep #$20
    lda $04
    sta $0900,y
    iny
    iny
    inx
    sep #$20
    lda $00
    clc
    adc #8
    sta $00
    lda $01
    adc #0
    sta $01
    stz $0b
    cpx $0a
    bcs @split
    cpy #68
    bcc @next
    bcs @done
@split:
    sty $22
    cpy #68
    bcs @done
    lda #34
    sec
    sbc $20
    sta $20
    jmp .loword(@run)
@done:
    rtl

; Resolve a position through the layout, page and 16-pixel cell,
; then select one of the four 8-pixel tiles. See terrain_tile.
outside:
    lda #0
    sta $04
    sta $05
    rtl
fetchTile:
    lda $01
    bmi outside
    cmp $0703
    beq outside
    lda $03
    bmi outside
    cmp $0702
    beq outside
    phy
    sta $4202
    lda $0703
    sta $4203
    xba
    xba
    nop
    lda $4216
    sta $04
    lda $4217
    sta $05
    lda $04
    clc
    adc $01
    sta $04
    sta $07
    lda $05
    adc #0
    sta $05
    sta $08
    rep #$20
    lda $04
    clc
    adc $0704
    sta $04
    sep #$20
    lda $0706
    sta $06
    lda #0
    sta $07
    xba
    lda [$04]
    sta $71
    asl
    phx
    tax
    rep #$20
    lda $06f1ee,x
    sta $08
    sep #$20
    plx
    lda $00
    lsr
    lsr
    lsr
    lsr
    sta $04
    lda $02
    and #$f0
    ora $04
    rep #$20
    and #$ff
    asl
    clc
    adc $07
    sta $07
    sep #$20
    lda $09
    adc #0
    sta $09
    ldy #0
    rep #$20
    lda [$07],y
    and #$3fde
    sta $0736
    asl
    clc
    adc $0707
    sta $07
    sep #$20
    lda $0709
    adc #0
    sta $09
    lda $00
    and #8
    lsr
    lsr
    sta $04
    lda $02
    and #8
    asl
    asl
    asl
    ora $04
    rep #$20
    and #$42
    tay
    sep #$20
    lda [$07],y
    sta $05
    iny
    lda [$07],y
    sta $04
    ply
    rtl

; Start one tile outside the viewport and preload 35 columns.
.macro initialScroll pages, player, scroll, center
    lda pages
    dec
    sta $00
    lda player
    sec
    sbc #center
    sta scroll
    lda player+1
    sbc #0
    bcc :+
    cmp $00
    bcc :++
    lda #$f8
    sta scroll
    lda $00
    dec
    bra :++
:   lda #0
    sta scroll
:   sta scroll+1
.endmacro
initialView:
    initialScroll $0702, $01a4, scrollY, 128
    initialScroll $0703, $01a2, scrollX, 136
    lda scrollX
    and #$f8
    sta $00
    lda scrollX+1
    sta $01
    stz $0800
    ldx #34
@next:
    phx
    lda scrollY
    and #$f8
    sta $02
    lda scrollY+1
    sta $03
    lda scrollX
    and #4
    beq :+
    rep #$20
    lda $02
    clc
    adc #8
    sta $02
    sep #$20
:   jsl uploadColumn
    jsl $008324
    rep #$20
    lda $00
    clc
    adc #8
    sta $00
    sep #$20
    plx
    dex
    bpl @next
    lda $01a1
    bpl :+
    stz scrollY
    stz scrollY+1
:   rtl
.delmacro initialScroll
; Unreachable accumulator mode change before the page directory.
    sep #$20
.assert * = $06f1ee, error, "camera length"
.endscope
