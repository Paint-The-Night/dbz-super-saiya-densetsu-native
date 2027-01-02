; Bank zero graphics expansion. The C equivalents are unpack_graphics,
; interleave_tiles and decode_tile_4bpp in src/engine/graphics.c.
.segment "BANK_ZERO_TAIL"
.org $c559
.a8
.i16
.scope Graphics
source = $83
destination = $86
length = $89
flags = $8b
bits = $8c
remaining = $8d
distance = $8f
buffer = $7e9000

; Both entry points keep the sliding window at $7E:9000. The second
; writes each output byte through the WRAM port as well.
.macro unpackStream stream
    .local token, take, reference, pad, found, copy, repeatByte, pop, check
    php
    phb
    sep #$20
    rep #$10
    .if stream
        ldx destination
        stx $2181
        lda destination+2
        sta $2183
    .else
        ldx #$9000
        stx destination
        lda #$7e
        sta destination+2
    .endif
    ldy source
    lda source+2
    pha
    plb
    ldx a:$0000,y
    stx length
    iny
    iny
    ldx #0
    stz bits
token:
    lda bits
    bne take
    lda a:$0000,y
    sta flags
    iny
    lda #8
    sta bits
take:
    dec bits
    lsr flags
    bcc reference
    lda a:$0000,y
    sta buffer,x
    .if stream
        sta $2180
    .endif
    iny
    inx
    bra check
reference:
    lda a:$0000,y
    and #15
    inc
    inc
    sta remaining
    rep #$20
    lda a:$0000,y
    iny
    iny
    phy
    .repeat 4
        lsr
    .endrepeat
    sta distance
    txa
    sec
    sbc distance
    bpl found
    ; A reference before the window starts with zeros.
    sep #$20
    eor #255
    sta distance
    lda #0
pad:
    sta buffer,x
    .if stream
        sta $2180
    .endif
    inx
    dec remaining
    bmi pop
    dec distance
    bpl pad
    ldy #0
    bra copy
found:
    tay
    sep #$20
copy:
    phb
    lda #$7e
    pha
    plb
repeatByte:
    lda $9000,y
    sta $9000,x
    .if stream
        sta f:$002180
    .endif
    inx
    iny
    dec remaining
    bpl repeatByte
    plb
pop:
    ply
check:
    cpx length
    bcc token
    plb
    plp
    rtl
.endmacro

unpack:
    unpackStream 0
.assert * = $c5ed, error, "unpack stream entry"
unpackToPort:
    unpackStream 1
.assert * = $c68c, error, "unpack length"

; Interleave two eight-byte planes into eight two-byte rows.
.macro arrangePlanes bank
    .local block
    php
    phb
    rep #$20
    lda length
    clc
    adc destination
    sta $8d
    sep #$20
    rep #$10
    ldx destination
    lda destination+2
    pha
    plb
block:
    .repeat 2, plane
        .repeat 8, row
            lda a:8*plane+row,x
            sta $95+2*row+plane
        .endrepeat
    .endrepeat
    rep #$20
    .a16
    txy
    ldx #$95
    lda #15
    mvn 0,bank
    sep #$20
    .a8
    tyx
    cpx $8d
    bcc block
    plb
    plp
    rtl
.endmacro
interleaveLow:
    arrangePlanes $7e0000
.assert * = $c707, error, "plane arrangement length"
interleaveHigh:
    arrangePlanes $7f0000
.assert * = $c782, error, "second plane arrangement length"

; Convert four planes to one color index per Mode 7 pixel.
decodePixels:
    php
    phb
    sep #$20
    rep #$10
    ldy destination
    lda destination+2
    pha
    plb
    ldx #0
    rep #$20
    .a16
    lda length
    clc
    adc destination
    sta $8d
@row:
    lda a:$0000,y
    sta $91
    lda a:$0010,y
    sta $93
    sep #$20
    .a8
    lda #7
    sta $8f
@pixel:
    .repeat 4, plane
        asl $94-plane
        rol
    .endrepeat
    and #15
    sta buffer,x
    inx
    dec $8f
    bpl @pixel
    rep #$20
    .a16
    iny
    iny
    tya
    and #15
    bne @row
    tya
    clc
    adc #16
    tay
    cpy $8d
    bcc @row
    asl length
    plb
    plp
    rtl
.assert * = $c7da, error, "Mode 7 decoder length"
.delmacro unpackStream
.delmacro arrangePlanes
.endscope

; Bank-zero entry points for the battle scene.
.org $fcd3
.scope BattleCalls
setup:
    jsl $058004
    rtl
frame:
    jsl $058206
    rtl
reset:
    jsl $059701
    rtl
message:
    jsl $059390
    rtl
.assert * = $fce7, error, "battle calls length"
.endscope
