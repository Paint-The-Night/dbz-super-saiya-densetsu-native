; Text box setup and printing, bank $01. The low nibble of mode
; selects the next operation. Inserted names have their own cursor.
.scope TextPrinter
.a8
.i16
mode = $071b
streamIndex = $071d
row = $071e
column = $071f
origin = $0721
message = $0723
timer = $0725
hold = $0726
cursor = $0728
indent = $0731
bankIndex = $0733
speed = $01d0
savedSpeed = $01d1
tileMap = $7e3000
glyph = $04

.segment "TEXT_OPEN"
.org $01cc0a
openBox:
    lda timer
    bne @wait
    jsl $01d3dd
@wait:
    inc timer
    lda timer
    cmp #8
    bcs @ready
    rtl
@ready:
    stz timer
    stz streamIndex
    stz row
    stz column
    stz indent
    stz indent+1
    stz $0734
    inc mode
    lda speed
    sta savedSpeed
    lda mode
    and #$40
    beq @lookup
    lda $0d7c
    sta message
    stz message+1
    bra setOrigin
@lookup:
    jsl $01d37a
    lda $13
    cmp #$e0
    bne @other
    jmp $ce2f
@other:
    cmp #$f0
    bne setOrigin
    jmp $ce03

setOrigin:
    lda #0
    xba
    lda bankIndex
    cmp #7
    beq @special
    lda #0
    xba
    lda bankIndex
    asl
    rep #$20
    tax
    lda f:$01ccb4,x
    sta origin
@speed:
    sep #$20
    lda $071c
    bpl @normal
    lda speed
    sta savedSpeed
    lda #4
    sta speed
@normal:
    lda mode
    and #$60
    beq @done
    lda speed
    sta savedSpeed
    lda #5
    sta speed
@done:
    rtl
@special:
    rep #$20
    lda message
    asl
    tax
    lda f:$078f06,x
    sta origin
    sep #$20
    bra @speed
    .a8
.assert * = $01ccb4, error, "text origin table moved"

; A confirm press selects the fastest speed until the next page.
.macro dispatchSpeed table
    jsl locate
    lda speed
    beq :+
    lda a:$0047
    bpl :+
    stz speed
    stz timer
:
    lda #0
    xba
    lda speed
    asl
    tax
    jmp (.loword(table),x)
.endmacro
.macro stopAtControl done
    lda mode
    and #15
    cmp #5
    beq done
    cmp #4
    beq done
    lda glyph
    cmp #$ff
    beq done
    cmp #$fe
    beq done
.endmacro

.segment "TEXT_SPEED"
.org $01ccc4
printText:
    dispatchSpeed @table
@table:
    .addr triple, double, single, delayed, delayed, instant
delayed:
    jsl getDelay
    inc timer
    lda timer
    cmp glyph
    bcc @done
    jsl printFirst
    jsl $01b67a
    stz timer
@done:
    rtl
delays:
    .byte 0,2,4,6
getDelay:
    lda #0
    xba
    lda speed
    sec
    sbc #2
    tax
    lda delays,x
    sta glyph
    rtl
single:
    jsl printFirst
    jsl $01b67a
    rtl
double:
    jsl printFirst
    stopAtControl @done
    jsl printNext
    jsl $01b67a
@done:
    rtl
triple:
    jsl printFirst
    stopAtControl @done
    jsl printNext
    stopAtControl @done
    jsl printNext
    jsl $01b67a
@done:
    rtl
instant:
    jsl printFirst
    lda mode
    and #15
    cmp #5
    beq @done
    cmp #4
    beq @done
@more:
    jsl printNext
    lda glyph
    cmp #$ff
    bne @more
    lda mode
    and #3
    cmp #3
    beq @done
    jsl locate
    bra instant
@done:
    rtl

.segment "TEXT_INSERT"
.org $01ce6d
insert:
    dispatchSpeed @table
@table:
    .addr fastInsert, singleInsert, slowInsert, slowInsert, slowInsert
fastInsert:
    jsl firstInsert
    lda mode
    and #15
    cmp #1
    beq @done
    jsl nextInsert
    jsl $01b67a
@done:
    rtl
slowInsert:
    jsl getDelay
    inc timer
    lda timer
    cmp glyph
    bcc insertDone
singleInsert:
    jsl firstInsert
    jsl $01b67a
    stz timer
insertDone:
    rtl
firstInsert:
    ldx a:$0020
nextInsert:
    ldy $1646
    lda $1600,y
    cmp #$ff
    beq @end
    cmp #$a0
    bcc @plain
    jsl $01bc88
@plain:
    sta tileMap,x
    inx
    lda #$24
    sta tileMap,x
    inx
    lda indent+1
    bmi @negative
    inc indent
    inc indent
@advance:
    inc $1646
    rtl
@end:
    lda mode
    and #$f0
    ora #1
    sta mode
    inc streamIndex
    rtl
@negative:
    dec indent
    dec indent
    bne @advance
    stz indent+1
    bra @advance

; A completed message counts down before the box disappears.
waitForClear:
    rep #$20
    lda hold
    bmi @return
    dec hold
    bmi @clear
    bne @return
    sep #$20
    jsl $01b67a
    jsl $01b72b
@clear:
    rep #$20
    stz hold
    lda mode
    and #$00f0
    sta mode
@return:
    sep #$20
    rtl

; Load the text pointer and the output position on a 32-column page.
locate:
    lda #0
    xba
    lda bankIndex
    asl
    clc
    adc bankIndex
    tax
    rep #$20
    lda f:$078f16,x
    sta $00
    sep #$20
    inx
    inx
    lda f:$078f16,x
    sta $02
    rep #$20
    lda message
    asl
    tay
    lda [$00],y
    sta $00
    sep #$20
    lda row
    sta $4202
    lda #128
    sta $4203
    xba
    xba
    nop
    ldy $4216
    sty $03
    lda #0
    xba
    lda streamIndex
    rep #$20
    tay
    sep #$20
    lda column
    rep #$20
    asl
    clc
    adc origin
    adc $03
    sta $20
    lda indent
    bmi @subtract
    lda $20
    clc
    adc indent
    sta $20
    sep #$20
    rtl
@subtract:
    rep #$20
    and #$7fff
    sta $10
    lda $20
    sec
    sbc $10
    sta $20
    sep #$20
    rtl

.assert * = $01cfb2, error, "text lookup size changed"
printFirst:
    ldx $20
printNext:
    lda [$00],y
    sta glyph
    iny
    cmp #1
    bne @decode
    inx
    jsl advanceColumn
    bra printNext
@decode:
    cmp #$ff
    beq newline
    cmp #$fe
    bne @notPage
    jmp .loword(nextPage)
@notPage:
    cmp #$fd
    beq finish
    cmp #$fc
    beq specialTile
    cmp #$f6
    bcc @notInsert
    jmp $d0a1
@notInsert:
    cmp #$f4
    bne @notPortrait
    jmp $d293
@notPortrait:
    cmp #$c8
    bcc @ordinary
    cmp #$cd
    bcs @ordinary
    jmp .loword(punctuation)
@ordinary:
    cmp #$a0
    bcc @write
    cmp #$e8
    bcs @write
    cmp #$e0
    bcs symbol
    jsl $01bc88
@write:
    sta tileMap,x
    inx
    lda #$24
    sta tileMap,x
advanceColumn:
    inx
advanceInput:
    inc streamIndex
    inc column
    rtl
specialTile:
    rep #$20
    lda #$2532
    sta tileMap,x
    sep #$20
    inx
    bra advanceColumn
newline:
    stz indent
    stz indent+1
    lda [$00],y
    cmp #$ff
    beq saveCursor
    stz column
    inc streamIndex
    inc row
    rtl
finish:
    lda mode
    ora #$10
    sta mode
saveCursor:
    stx cursor
    lda savedSpeed
    sta speed
    lda mode
    and #$f0
    ora #3
    sta mode
    rtl
nextPage:
    stx cursor
    inc streamIndex
    inc streamIndex
    lda savedSpeed
    sta speed
    stz column
    stz row
    lda mode
    and #$f0
    ora #2
    sta mode
    rtl
symbol:
    phy
    jsl $01d18e
    ply
    jmp .loword(advanceInput)
punctuation:
    phx
    sec
    sbc #$c8
    xba
    lda #0
    xba
    asl
    tax
    rep #$20
    lda f:extraTiles,x
    plx
    sta tileMap,x
    sep #$20
    inx
    jmp .loword(advanceColumn)
extraTiles:
    .word $250c,$250d,$250e,$2550,$2551
.assert * = $01d0a1, error, "text decoder size changed"

; $F6..$F8 select one of the three formatted amounts in reverse order.
; $F9..$FB select name tokens. Bit priority matches dialogue_insert.
buffer = $1600
sliceLength = $22
variable:
    sec
    sbc #$f6
    and #7
    ldx #0
    jsr $bf44
    .addr amount3, amount2, amount1, name3, name2, name1

.macro copyAmount address
    ldy #0
:
    lda address,y
    sta buffer,x
    iny
    inx
    cmp #$ff
    bne :-
    jmp .loword(ready)
.endmacro
amount1:
    copyAmount $1610
amount2:
    copyAmount $1620
amount3:
    copyAmount $1630

.macro readName address
    lda #0
    xba
    lda address
    asl
    tay
    lda address+1
.endmacro
name1:
    readName $1640
    jmp .loword(selectTable)
name2:
    readName $1642
    jmp .loword(selectTable)
name3:
    readName $1644
selectTable:
    asl
    bcc :+
    jmp .loword(fighterName)
:
    asl
    bcc :+
    jmp .loword(cardName)
:
    asl
    bcc :+
    jmp .loword(moveName)
:
    asl
    bcc @invalid
    lda #2
    sta $02
    rep #$20
    lda #$b204
    bra lookup
@invalid:
    sep #$20
    rtl
moveName:
    lda #2
    sta $02
    rep #$20
    lda #$aea6
    bra lookup
fighterName:
    sep #$20
    lda #2
    sta $02
    rep #$20
    lda #$ace8
    bra lookup
cardName:
    sep #$20
    lda #2
    sta $02
    rep #$20
    lda #$b0d9
lookup:
    sta $00
    lda [$00],y
    sta $00
    sep #$20
    stz sliceLength
    ldy #0
    lda [$00],y
    dec
    sta sliceLength
@copy:
    iny
    lda [$00],y
    sta buffer,x
    inx
    dec sliceLength
    bpl @copy
    lda #$ff
    sta buffer,x
ready:
    lda mode
    and #$f0
    ora #5
    sta mode
    stz $1646
    stz $1647
    rtl

; $E0..$E7 expand a short phrase from the shared bank 7 directory.
shortPhrase:
    and #15
    asl
    sta $10
    stz $11
    lda #7
    sta $12
    rep #$20
    lda #$939e
    clc
    adc $10
    sta $10
    lda [$10]
    sta $10
    sep #$20
    ldy #0
@next:
    lda [$10],y
    cmp #$ff
    beq @done
    cmp #$fc
    beq @special
    cmp #$a0
    bcc @write
    jsl $01bc88
@write:
    sta tileMap,x
    inx
    lda #$24
    sta tileMap,x
@advance:
    inx
    iny
    bra @next
@done:
    rtl
@special:
    rep #$20
    lda #$2532
    sta tileMap,x
    sep #$20
    inx
    bra @advance

; Animate the page prompt and the current selection at eight-frame intervals.
selection = $0734
pagePrompt:
    lda $4f
    and #7
    bne @done
    ldx cursor
    lda a:$004f
    and #8
    bne @second
    lda #$29
    bra @paint
@second:
    lda #$2a
@paint:
    sta tileMap,x
    inx
    lda #$29
    sta tileMap,x
    jsl $01b67a
@done:
    rtl
choicePrompt:
    jsl choiceAddress
    lda a:$004f
    and #7
    bne @done
    lda a:$004f
    and #8
    bne @second
    lda #$27
    bra @paint
@second:
    lda #$28
@paint:
    sta tileMap,x
    inx
    lda #$29
    sta tileMap,x
    jsl $01b67a
@done:
    rtl
choiceAddress:
    lda selection
    sta $4202
    lda #128
    sta $4203
    rep #$20
    xba
    xba
    nop
    lda $4216
    clc
    adc cursor
    tax
    sep #$20
    rtl
moveChoice:
    sta $10
    jsl $0188eb
    lda $48
    and #12
    beq @done
    lda #1
    jsl $0485b6
    lda $48
    lsr
    lsr
    lsr
    bcs @down
    lsr
    bcc @done
    jsl eraseChoice
    dec selection
    bpl @done
    lda $10
    dec
    sta selection
@done:
    rtl
@down:
    jsl eraseChoice
    inc selection
    lda selection
    cmp $10
    bcc :+
    stz selection
:
    rtl
eraseChoice:
    jsl choiceAddress
    rep #$20
    lda #$2801
    sta tileMap,x
    sep #$20
    rtl

; $F4 sets the speaker. Battle dialogue carries a second argument for
; the side of the screen. Other banks reserve a tile for the portrait.
speaker = $0d01
portraitPosition = $0d02
paired = $07b5
side = $07b6
setSpeaker:
    phx
    rep #$20
    lda #$30b0
    sta portraitPosition
    lda #$0e00
    sta $0d7a
    sep #$20
    lda a:$0061
    lsr
    bcc @normal
    lda #2
    sta $0d7b
@normal:
    lda [$00],y
    sta speaker
    jsl alternateFace
    iny
    lda #$a0
    sta $0d75
    sta $0d00
    inc streamIndex
    lda #2
    sta indent
    lda #$80
    sta indent+1
    lda mode
    and #$f0
    ora #4
    sta mode
    plx
    lda bankIndex
    cmp #1
    beq @battle
    jmp .loword(advanceInput)
@battle:
    inc streamIndex
    stz indent
    stz indent+1
    lda #$80
    sta paired
    lda [$00],y
    sta side
    bmi @right
    phy
    ldy #$05f4
    jsl portraitFrame
    ply
    rep #$20
    lda #$20c8
    bra @place
@right:
    .a8
    phy
    ldy #$05c4
    jsl portraitFrame
    ply
    rep #$20
    lda #$e0c8
@place:
    sta portraitPosition
    sep #$20
    iny
    inc streamIndex
    rtl
alternateFace:
    lda $01e7
    lsr
    bcc @done
    lda $01a0
    cmp #48
    bne @done
    lda speaker
    cmp #$74
    bne @done
    lda #$93
    sta speaker
@done:
    rtl
refreshFrame:
    phy
    lda paired
    bmi @battle
    lda $0d66
    cmp #8
    bne @done
    ldy #$0508
    sty $10
    lda #$2e
    jsl $01a74e
@done:
    ply
    rtl
@battle:
    lda side
    bmi @right
    jsl $03b7cb
    bra @done
@right:
    jsl $03b7f4
    bra @done
portraitFrame:
    sty $10
    lda #$19
    sta a:$000f
    lda #$38
    sta a:$0000
    jsl $009cde
    jsl $01b67a
    rtl
.endscope
