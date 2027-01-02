; Display transfers and affine transforms used by the flight scenes.
; See flight_matrix in src/engine/impact.c for the portable calculation.
.segment "BANK04_START"
.org $048000
.scope FlightPlane
.a8
.i16
angle = $1200
widthScale = $1202
heightScale = $1204
matrix = $1206

; Each scroll or matrix port latches two consecutive writes.
.macro latchPair value, port
    lda value
    sta port
    lda value+1
    sta port
.endmacro
upload:
    latchPair $1210,$210d
    latchPair $1214,$210e
    .repeat 6, axis
        latchPair $124a+2*axis,$210f+axis
    .endrepeat
    .repeat 4, coefficient
        latchPair matrix+2*coefficient,$211b+coefficient
    .endrepeat
    latchPair $1216,$211f
    latchPair $1218,$2120
    rtl

; The sample table covers half a turn. The high bit determines sign.
; A quarter turn needs the full scale instead of the 8-bit peak.
.macro coefficient input, result, cosine, negate
    .local multiply, store, done
    lda angle
    .if cosine
        clc
        adc #64
    .endif
    pha
    rep #$20
    and #127
    sep #$20
    tax
    cmp #64
    bne multiply
    rep #$20
    lda input
    bra store
multiply:
    .a8
    lda $0481fe,x
    sta $4202
    lda input
    sta $4203
    xba
    xba
    nop
    lda $4217
    sta $00
    lda input+1
    sta $4203
    xba
    xba
    nop
    rep #$20
    lda $4216
    clc
    adc $00
store:
    sta result
    sep #$20
    pla
    .if negate
        bmi done
    .else
        bpl done
    .endif
    rep #$20
    lda #0
    sec
    sbc result
    sta result
    sep #$20
done:
.endmacro

rotate:
    stz $01
    coefficient widthScale,  matrix,   1,0
    coefficient widthScale,  matrix+2, 0,0
    coefficient heightScale, matrix+4, 0,1
    coefficient heightScale, matrix+6, 1,0
    rtl
.assert * = $0481fe, error, "flight arc moved"
; The C builder supplies the half-turn table.
.org $04827e

; Decode an offset and run header into the low bytes of tilemap words.
.scope TileRuns
stream = $73
tiles = $76
remaining = $79
base = $7b
    rep #$20
    rep #$10
    stz base
header:
    lda [stream]
    bmi command
    tay
    inc stream
    inc stream
    lda [stream]
command:
    inc stream
    inc stream
    pha
    and #255
    sta remaining
    pla
    xba
    and #3
    asl
    tax
    jmp (.loword(commands),x)
commands:
    .addr literal, fill, sequence, done
literal:
    sep #$20
    lda [stream]
    clc
    adc base
    sta [tiles],y
    rep #$20
    iny
    iny
    inc stream
    dec remaining
    bne literal
    bra header
fill:
    lda [stream]
    clc
    adc base
    inc stream
@tile:
    sep #$20
    sta [tiles],y
    rep #$20
    iny
    iny
    dec remaining
    bne @tile
    bra header
sequence:
    lda [stream]
    clc
    adc base
    inc stream
@tile:
    sep #$20
    sta [tiles],y
    rep #$20
    inc
    iny
    iny
    dec remaining
    bne @tile
    bra header
done:
    rtl
.endscope

; Save a list of regions as address, size and original contents.
.scope Backups
.a8
used = $125b
buffer = $125c
save:
    sty $00
    sta $04
    stz $05
    lda #0
    xba
    lda used
    tax
    rep #$20
    lda $00
    sta buffer,x
    inx
    inx
    sep #$20
    lda $04
    sta buffer,x
    inx
    ldy #0
@copy:
    lda ($00),y
    sta buffer,x
    inx
    iny
    cpy $04
    bcc @copy
    txa
    sta used
    rtl
restore:
    lda used
    beq @done
    ldx #0
@region:
    rep #$20
    lda buffer,x
    sta $00
    inx
    inx
    lda buffer,x
    and #255
    sta $04
    sep #$20
    inx
    ldy #0
@copy:
    lda buffer,x
    sta ($00),y
    inx
    iny
    cpy $04
    bcc @copy
    txa
    cmp used
    bcc @region
    stz used
@done:
    rtl
.endscope

; Word tilemaps have literal and repeated runs, with optional attributes.
.scope TileWords
stream = $13
tiles = $10
attributes = $17
    stz attributes+1
withAttributes:
    php
    sep #$20
    rep #$10
    sty stream
    sta stream+2
    lda #0
    asl attributes+1
    ror
    lsr
    lsr
    asl attributes+1
    ora attributes+1
    sta attributes+1
    stz attributes
    rep #$20
header:
    lda [stream]
    bmi done
    tay
    inc stream
    inc stream
    lda [stream]
    and #255
    cmp #128
    bcs fill
    tax
    inc stream
literal:
    lda [stream]
    ora attributes
    sta [tiles],y
    inc stream
    inc stream
    iny
    iny
    dex
    bne literal
    bra header
fill:
    lda [stream]
    and #$ff7f
    xba
    tax
    inc stream
    inc stream
    lda [stream]
    ora attributes
@write:
    sta [tiles],y
    iny
    iny
    dex
    bne @write
    inc stream
    inc stream
    bra header
done:
    plp
    rtl
.endscope

; Expand four bit planes into the odd bytes of Mode 7 video memory.
expandTiles:
    php
    phb
    sep #$20
    rep #$10
    ldy $86
    lda $88
    pha
    plb
    rep #$20
    lda $89
    clc
    adc $86
    sta $8d
    lda #15
    sta $73
    lda #16
    sta $75
@row:
    lda a:$0000,y
    sta $91
    lda a:$0010,y
    sta $93
    sep #$20
    lda #7
    sta $8f
@pixel:
    .repeat 4, plane
        asl $94-plane
        rol
    .endrepeat
    and $73
    sta $7f0001,x
    inx
    inx
    dec $8f
    bpl @pixel
    rep #$20
    iny
    iny
    tya
    and #15
    bne @row
    tya
    clc
    adc $75
    tay
    cpy $8d
    bcc @row
    asl $89
    plb
    plp
    rtl

; Copy a 32 by 32 map to the even bytes, with a 128-tile row stride.
copyMap:
    php
    sep #$20
    rep #$10
    phx
    phy
    ldy #$9000
    sty $73
    lda #$7e
    sta $75
    ldy #0
    ldx #0
@cell:
    lda [$73],y
    sta $7f0000,x
    iny
    iny
    inx
    inx
    rep #$20
    txa
    and #63
    bne @next
    txa
    clc
    adc #192
    tax
@next:
    sep #$20
    cpy #2048
    bcc @cell
    ply
    plx
    plp
    rtl
.assert * = $04844a, error, "flight plane utilities size"
.endscope
