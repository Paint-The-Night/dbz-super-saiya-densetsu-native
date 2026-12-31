; Map population and sprite submission. See engine/scenery.c,
; engine/residents.c and engine/cast.c for the portable implementation.
.scope Population
.a8
.i16
scenery = $1000
walkers = $1180
map = $01a0
inside = $01a1
building = $01bd
kind = $0d87
environment = $01e7
cameraX = $33
cameraY = $35
spriteX = $0c
spriteY = $0a
story = $0170
stepX = $008b0e
stepY = $008b07
flagMask = $039b7f

; Look up a word in a bank 2 pointer table using the accumulator.
.macro lookup table
    rep #$20
.a16
    asl
    clc
    adc #table
    sta $00
    lda [$00]
    sta $00
.endmacro

.macro spriteBank
    lda #2
    sta $02
    lda #0
    xba
.endmacro

.macro shape
    spriteBank
    lda scenery,x
    and #31
    lookup $802e
.endmacro

.macro submit
    lda #1
    sta $10
    stz $12
    jsl $0085f5
.endmacro

.segment "MAP_SCENERY"
.org $039158
drawScenery:
    lda environment
    bmi @parts
    ldx #0
@anchor:
    lda scenery,x
    bpl @next
    rep #$20
.a16
    lda scenery+2,x
    sec
    sbc cameraX
    sta spriteX
    cmp #255
    bcs @next
    lda scenery+4,x
    sec
    sbc cameraY
    sta spriteY
    cmp #255
    bcs @next
    sep #$20
.a8
    jsl drawShape
@next:
    sep #$20
    jsl stepX
    cpx #32*6
    bcc @anchor
    rtl
@parts:
    ; Clip each part independently, using the caller's lower boundary.
    ldx #0
@object:
    lda scenery,x
    bpl @advance
    shape
    lda scenery+2,x
    sta spriteX
    lda scenery+4,x
    sta spriteY
    sep #$20
.a8
    stz $03
    lda #1
    sta $09
    jsl $0085b9
@advance:
    jsl stepX
    cpx #32*6
    bcc @object
    rtl
drawShape:
    shape
    sep #$20
.a8
    stz $03
    submit
    rtl

.macro recordIndex source, stride
    lda source,y
    sta $4202
    lda #stride
    sta $4203
    xba
    xba
    nop
    ldx $4216
.endmacro

.assert * = $0391fc, error, "load scenery"
loadScenery:
    jsl clearScenery
    jsl listScenery
    ldy #0
@object:
    lda scenery,y
    bpl @done
    recordIndex scenery+1, 5
    lda $02e629,x
    ora scenery,y
    sta scenery,y
    and #31
    cmp #18
    bcc @solid
    lda #$40
    ora scenery,y
    sta scenery,y
@solid:
    inx
    rep #$20
.a16
    lda $02e629,x
    sta scenery+2,y
    inx
    inx
    lda $02e629,x
    sta scenery+4,y
    sep #$20
.a8
    jsl changeObject
    jsl stepY
    bra @object
@done:
    rtl
clearScenery:
    ldy #0
@slot:
    lda #0
    sta scenery,y
    jsl stepY
    cpy #32*6
    bcc @slot
    rtl

; Opened objects change shape or leave a vacant slot.
changeObject:
    phx
    lda scenery,y
    and #31
    cmp #15
    bne @done
    lda #0
    xba
    lda scenery+1,y
    sec
    sbc #184
    sta $1f
    tax
    lda $0392af,x
    jsl flagMask
    lda story,x
    and $11
    beq @done
    lda $1f
    .repeat 4, i
        cmp #11+3*i
        beq @remove
    .endrepeat
    cmp #24
    beq @remove
    lda scenery,y
    inc
@store:
    sta scenery,y
@done:
    plx
    rtl
@remove:
    lda #0
    bra @store
.assert * = $0392af, error, "scenery flag table"

.segment "RESIDENTS"
.org $0392cf
listScenery:
    ldx #0
    lda #0
    xba
    lda #2
    sta $02
    lda map
    cmp #48
    bcc @outdoor
    jsl roomList
@outdoor:
    lookup $e4c8
    sep #$20
.a8
    ldy #0
@entry:
    lda [$00],y
    cmp #$ff
    beq @end
    sta scenery+1,x
    lda #$80
    sta scenery,x
    iny
    jsl stepX
    bra @entry
@end:
    lda #0
    sta scenery,x
    rtl
roomList:
    lda kind
    cmp #4
    bne :+
    lda #48
    rtl
:   cmp #12
    bne :+
    lda #50
    rtl
:   lda building
    cmp #158
    bne :+
    lda #21
    rtl
:   cmp #159
    bne :+
    lda #20
    rtl
:   lda #49
    rtl

; Both loaders filter a terminated ID list into consecutive seven-byte
; slots. Indoor coordinates use one byte per axis, outdoor ones use two.
.macro loadIDs source, table
    .local clear, entry, skip, end
    ldy #0
clear:
    lda #0
    sta walkers,y
    jsl stepY
    iny
    cpy #16*7
    bcc clear
    spriteBank
    lda source
    lookup table
    sep #$20
.a8
    ldy #0
    ldx #0
entry:
    lda [$00],y
    cmp #$ff
    beq end
    sta walkers+1,x
    jsl hidden
    bcs skip
    lda #$80
    sta walkers,x
    stz walkers+6,x
    jsl stepX
    inx
skip:
    iny
    bra entry
end:
    lda #0
    sta walkers,x
    ldy #0
.endmacro

.assert * = $039336, error, "indoor residents"
indoor:
    loadIDs building, $ed17
@person:
    lda walkers,y
    beq @done
    recordIndex walkers+1, 3
    lda $02eea2,x
    sta walkers+2,y
    lda #0
    sta walkers+3,y
    inx
    lda $02eea2,x
    sta walkers+4,y
    lda #0
    sta walkers+5,y
    inx
    lda $02eea2,x
    ora walkers,y
    sta walkers,y
    jsl stepY
    iny
    bra @person
@done:
    rtl
hidden:
    phx
    xba
    lda #0
    xba
    tax
    lda inside
    bmi @room
    lda $02eccf,x
    bra @check
@room:
    lda $02ef23,x
@check:
    cmp #$ff
    beq @visible
    jsl flagMask
    lda story,x
    and $11
    beq @visible
    plx
    sec
    rtl
@visible:
    plx
    clc
    rtl

.assert * = $0393fa, error, "outdoor residents"
outdoor:
    loadIDs map, $eaac
@person:
    lda walkers,y
    beq @done
    recordIndex walkers+1, 5
    lda $02eb67,x
    sta $10
    and #$7f
    ora walkers,y
    sta walkers,y
    lda $10
    bpl @id
    lda #2
    sta walkers+6,y
@id:
    lda walkers+1,y
    clc
    adc #48
    sta walkers+1,y
    inx
    rep #$20
.a16
    lda $02eb67,x
    sta walkers+2,y
    inx
    inx
    lda $02eb67,x
    sta walkers+4,y
    inx
    inx
    sep #$20
.a8
    jsl stepY
    iny
    bra @person
@done:
    rtl

.assert * = $0394a7, error, "draw residents"
drawResidents:
    ldx #0
@slot:
    lda walkers,x
    bmi @active
    jmp .loword(@next)
@active:
    spriteBank
    lda walkers,x
    and #63
    lookup $806c
    sep #$20
.a8
    lda #0
    xba
    lda walkers+6,x
    bpl @animated
    and #$7f
    asl
    rep #$20
    bra @pose
@animated:
    sep #$20
    lda walkers+6,x
    asl
    sta $10
    stz $11
    rep #$20
.a16
    lda a:$004f
    lsr
    lsr
    lsr
    and #2
    clc
    adc $10
@pose:
    tay
    lda [$00],y
    sta $00
    lda walkers+2,x
    sec
    sbc cameraX
    sta spriteX
    cmp #255
    bcs @next
    lda walkers+4,x
    sec
    sbc cameraY
    sta spriteY
    cmp #255
    bcs @next
    sep #$20
.a8
    stz $03
    lda walkers+6,x
    and #$7f
    cmp #6
    bcc @draw
    lda #$40
    sta $03
@draw:
    submit
@next:
    sep #$20
    jsl stepX
    inx
    cpx #16*7
    bcs @done
    jmp .loword(@slot)
@done:
    rtl
.assert * = $03953e, error, "resident drawing length"
.delmacro lookup
.delmacro spriteBank
.delmacro shape
.delmacro submit
.delmacro recordIndex
.delmacro loadIDs
.endscope
