; Original development menu, kept separate from normal field entry.
; The second page points at two unused text records in this revision.
.segment "BANK02_SUPPORT"
.org $02efe1
.a8
.i16
.scope DebugMenu
page = $10c8
row = $0d62
map = $01a0
room = $01bd
portrait = $0d01
enemy = $0e01
    rep #$20
    stz $01a6
    stz $01a8
    lda #112
    sta $01aa
    sta $01ac
    sep #$20
    lda #0
    sta $01a1
    xba
    lda page
    asl
    tax
    jmp (.loword(setup),x)
setup:
    .addr initialize, alternate
initialize:
    jsl $009c4b
    lda #0
    sta $0800
    sta $10ca
    sta $10cb
    lda #$80
    sta $0d02
    sta $0d03
    lda #9
    sta $2105
    lda #$2c
    sta $2109
    lda #2
    sta $210c
    lda #4
    sta $2133
    lda #$14
    sta $212c
    jsl $0090c1
    ldy #$8000
    sty $00
    lda #$16
    sta $02
    ldy #$2000
    sty $04
    ldy #$1000
    sty $06
    lda #$80
    sta $2115
    jsl $008732
    jsl $01b61e
    lda #9
    sta $00
    jsl $009c67
    jsl $01b67a
    jsl $008324
    lda #31
    sta $0d66
    lda #9
    sta $01bb
    jsl $01c236
    jsl fillBag
    rep #$20
    lda #$9600
    sta $7e2bbe
    sep #$20
    jsr .loword(createParty)
    lda #255
    sta $0ea3
    lda #32
    sta a:$0043
    jsl $01f692
    lda #24
    sta $01b6
    ldx #0
    lda #0
@order:
    sta $0190,x
    inc
    inx
    cpx #7
    bcc @order
    lda #255
    sta $0190,x
    rtl
alternate:
    jsl $008b7a
    lda #10
    sta a:$0027
    rtl

update:
    lda #0
    xba
    lda page
    asl
    tax
    jmp (.loword(pages),x)
pages:
    .addr select, textPointers
select:
    lda a:$0048
    and #16
    beq adjust
    lda #0
    xba
    lda row
    tax
    cmp #1
    bne @launch
    lda #1
    sta page
@launch:
    lda f:scenes,x
    sta a:$0024
    stz $0d66
    rtl
scenes:
    .byte $86,$8e,$81,$80,$80,$82,$8a,$8b,$8c,$87
adjust:
    jsl $01b7c4
    lda #0
    xba
    lda row
    asl
    tax
    jmp (.loword(choices),x)
choices:
    .addr chooseMap, idle, chooseRoom, chooseMode, choosePortrait
    .addr chooseStage, preview, chooseEffect, chooseAction, chooseScene

.macro showNumber value, position
    lda value
    sta $00
    stz $01
    stz $02
    jsl $06e969
    ldy #position
    sty $00
    jsr .loword(drawDigits)
.endmacro
chooseMap:
    stz page
    lda a:$0047
    asl
    bcc @reverse
    inc map
    lda map
    cmp #26
    bcc @show
    lda #0
    sta map
    bra @show
@reverse:
    lda a:$0048
    bpl @show
    dec map
    bpl @show
    lda #27
    sta map
@show:
    showNumber map, $96
    rtl
idle:
    rtl
chooseRoom:
    lda a:$0047
    asl
    bcc @show
    inc room
    lda room
    cmp #16
    bcc @show
    stz $01a1
@show:
    showNumber room, $196
    rtl
chooseMode:
    lda a:$0047
    asl
    bcc @show
    lda #0
    xba
    inc $01bb
    lda $01bb
    cmp #10
    bcc @show
    lda #1
    sta $01bb
@show:
    showNumber $01bb, $216
    rtl
choosePortrait:
    lda a:$0047
    bpl @reverse
    inc portrait
    lda portrait
    cmp #152
    bcc @load
    stz portrait
@load:
    lda #$c0
    sta $0d75
    ldy #0
    sty $0d7a
    jsl $01c987
    bra @paint
@reverse:
    lda a:$0048
    bpl @paint
    dec portrait
    lda portrait
    cmp #$f0
    bcc @load
    lda #151
    sta portrait
    bra @load
@paint:
    lda #$c0
    sta $0d00
    and #15
    sta $03
    lda portrait
    sta $04
    ldx #0
    jsl $01c95a
    inc $0715
    ldx #0
    jsl $01c91f
    showNumber portrait, $296
    lda a:$0047
    bmi @done
    lda a:$0048
    bmi @done
    lda portrait
    cmp #15
    bcs @other
    clc
    adc #48
    bra @name
@other:
    cmp #63
    bcs @done
    sec
    sbc #15
@name:
    sta enemy
    ldy #0
    ldx #$049c
    jsl $01c0c0
    jsl $01b67a
@done:
    rtl
chooseStage:
    lda a:$0047
    bpl @show
    inc map
    lda map
    cmp #8
    bcc @show
    stz map
@show:
    showNumber map, $316
    rtl
preview:
    jml $05956a
; Older preview code remains after the unconditional long jump.
    lda a:$0047
    bpl @show
    inc enemy
    lda enemy
    cmp #57
    bcc @load
    stz enemy
@load:
    lda #$8f
    sta $2100
    jsl $01f4b2
    lda #15
    sta $2100
@show:
    showNumber enemy, $396
    ldy #$80c0
    sty $0e0f
    lda #64
    sta $0e00
    jsl $01f91f
    rtl
chooseScene:
    lda $121f
    and #31
    sta $121f
    lda a:$0047
    bpl @reverse
    inc $121f
    lda $121f
    cmp #27
    bcc @show
    stz $121f
    bra @show
@reverse:
    lda a:$0048
    bpl @show
    dec $121f
    lda $121f
    bpl @show
    lda #26
    sta $121f
@show:
    showNumber $121f, $516
    lda #10
    sta $121e
    rtl
chooseEffect:
    lda a:$0047
    bpl @show
    inc $1303
    inc $1303
    lda $1303
    cmp #3
    bcc @show
    stz $1303
@show:
    showNumber $1303, $416
    jsl $0488c6
    rtl
chooseAction:
    lda a:$0047
    bpl @show
    inc $121a
    lda $121a
    cmp #56
    bcc @show
    stz $121a
@show:
    showNumber $121a, $496
    jsl $0488c6
    lda #10
    sta $121e
    rtl

drawDigits:
    lda $03
    and #$f0
    .repeat 4
        asl
        rol $04
    .endrepeat
    lda $03
    and #15
    sta $03
    ldx $00
    .repeat 2, digit
        lda $04-digit
        ora #$80
        sta $7e3000,x
        inx
        lda #$24
        sta $7e3000,x
        .if digit = 0
            inx
        .endif
    .endrepeat
    rts
textPointers:
    .addr firstLine, secondLine
firstLine:
    .byte 10,102,45
    .word $04a6,$049a,$04a9,$0401,$0401
secondLine:
    .byte 10,102,46
    .word $04a6,$049a,$04a9,$0401,$0401
    .byte 42,23,32,18,55,49,49,18,18,18,13
levels:
    .byte 1,5,1,8,8,8,8,8,8
createParty:
    ldy #$11e
    rep #$20
    lda #0
@clear:
    sta $0b00,y
    dey
    dey
    bpl @clear
    sep #$20
    stz $20
    ldy #0
@member:
    lda #0
    xba
    lda $20
    sta $0b1c,y
    tax
    lda f:levels,x
    sta $0b02,y
    lda #$c0
    sta $0b00,y
    jsl $008ad6
    jsl $01c0fd
    phy
    jsl $0089b8
    ply
    rep #$20
    lda $0b0a,y
    sta $0b03,y
    lda $0b0c,y
    sta $0b05,y
    sep #$20
    jsl $008af1
    inc $20
    cpy #$120
    bcc @member
    rep #$20
    lda #$11f
    ldy #$2800
    ldx #$0b00
    mvn #$00,#$7e
    sep #$20
    lda #0
    pha
    plb
    lda #0
    .repeat 4, slot
        sta $7e2920+32*slot
    .endrepeat
    rts
fillBag:
    ldx #0
    lda #0
    sta $01b2
@card:
    sta $0100,x
    inx
    inx
    inc $01b2
    inc
    cmp #24
    bcc @card
    rtl
    rtl
    rtl
.assert * = $02f464, error, "debug menu length changed"
.endscope
