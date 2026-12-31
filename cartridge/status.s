; Party and fighter pages. See party_status_tiles and fighter_status_tiles.
.scope Status
.a8
.i16
slot = $22
dest = $20
origin = $18
column = $0d62
row = $0d63
step = $0d68
page = $0d66
state = $0d60
count = $01bb
member = $0c20
records = $0b00
tiles = $7e3000

.segment "STAT_GRID"
.org $0190c4
    lda step
    jsr $bf44
    .addr active, vacant, selectMember, selectMove, $939a
active:
    ldy #0
    sty slot
    lda #0
    xba
    lda count
    rep #$20
    .a16
    .repeat 5
        asl
    .endrepeat
    sta $1c
next:
    lda slot
    sta member
    .repeat 4
        lsr
    .endrepeat
    tax
    lda $019158,x
figures:
    sta dest
    sta origin
    tax
    phx
    sep #$20
    .a8
    ldy slot
    lda records,y
    bpl mask
    and #$40
    beq mask
    jsl values
mask:
    lda #13
    sta $00
    rep #$20
    .a16
    plx
    txa
    sec
    sbc #$38
    sta $10
    lda page
    cmp #16
    bne :+
    lda #$058c
    sta $10
:
    sep #$20
    .a8
    stz $0f
    jsl $009cde
    ldy slot
    lda records,y
    bpl advanceSlot
    and #$40
    bne advanceSlot
    lda step
    bne advanceSlot
    jsl fallen
advanceSlot:
    rep #$20
    .a16
    lda slot
    clc
    adc #32
    sta slot
    cmp $1c
    bcc next
    sep #$20
    .a8
    inc step
    rtl
.assert * = $019158, error, "status grid moved"

.segment "STAT_VALUES"
.org $01916a
.macro moveRow delta, source
    rep #$20
    .a16
    lda source
    clc
    adc #delta
    sta origin
    sta dest
    sep #$20
    .a8
.endmacro
values:
    jsl $01bf8b
    rep #$20
    .a16
    lda dest
    clc
    adc #$80
    sta dest
    sta origin
    sep #$20
    .a8
    jsl $01bfa9
    moveRow $40, dest
    ldx dest
    jsl slash
    stx dest
    jsl $01bfeb
    moveRow $80, origin
    jsl $01bffb
    jsl slash
    stx dest
    jsl $01c01f
    rep #$20
    .a16
    lda origin
    clc
    adc #$40
    sta dest
    sta origin
    sep #$20
    .a8
    jsl $01c02f
    rtl

; Print digit pairs without leading zeroes. $1f counts visible digits.
pair:
    jsr .loword(skipDigit)
    lda $0d6d,y
    cmp $00
    beq units
    inc $1f
    sta tiles,x
    lda #$7f
    sta $00
    inx
    lda #$24
    sta tiles,x
    inx
units:
    lda $0d6c,y
    cmp $00
    beq finished
    inc $1f
    sta tiles,x
    inx
    lda #$24
    sta tiles,x
    inx
finished:
    rts
power:
    jsr .loword(skipDigit)
    ldy #6
    lda $0d6c,y
    cmp $00
    beq lower
    sta tiles,x
    inc $1f
    inx
    lda #$24
    sta tiles,x
    inx
lower:
    ldy #4
    jsr .loword(pair)
    ldy #2
    jsr .loword(pair)
    ldy #0
    jsr .loword(pair)
    rtl
slash:
    lda #$8f
    sta tiles,x
    inx
    lda #$24
    sta tiles,x
    inx
    rtl
skipDigit:
    lda $1f
    beq leading
    lda #$7f
    bra save
leading:
    lda #$80
save:
    sta $00
    rts
vacant:
    lda #0
    xba
    lda count
    rep #$20
    .a16
    .repeat 5
        asl
    .endrepeat
    sta slot
    lda #9*32
    sta $1c
    jsl next
    rep #$20
    lda #0
portraitLoop:
    pha
    tax
portrait:
    phx
    .repeat 4
        lsr
    .endrepeat
    tax
    lda $0192e9,x
    sta dest
    plx
    lda #0
    sep #$20
    .a8
    lda records,x
    beq skip
    rep #$20
    txa
    tay
    .repeat 4
        lsr
    .endrepeat
    tax
    sep #$20
    jsl $01c75b
skip:
    rep #$20
    .a16
    pla
    clc
    adc #32
    cmp #9*32
    bcc portraitLoop
    sep #$20
    .a8
    lda $0d69
    beq refresh
    jsl $01b67a
done:
    rtl
refresh:
    lda #3
    sta $25
    lda #$81
    sta $0716
    lda #3
    sta $24
    stz $0d74
    stz $0800
    rtl
fallen:
    rep #$20
    .a16
    tya
    .repeat 4
        lsr
    .endrepeat
    tax
    lda $0192e9,x
    pha
    clc
    adc #$38
    sta $10
    sep #$20
    .a8
    lda #$30
    sta $00
    stz $0f
    jsl $009cde
    rep #$20
    .a16
    pla
    clc
    adc #$42
    sta $10
    sep #$20
    .a8
    lda #$31
    sta $00
    jsl $009cd8
    rtl
.assert * = $0192e9, error, "portrait offsets moved"

.segment "STAT_INPUT"
.org $0192fb
selectMember:
    lda a:$0061
    lsr
    bcs :+
    jsl $0188eb
:
    jsl $01bccd
    lda #1
    sta $0d69
    lda $47
    bpl back
    jsr .loword(selectedSlot)
    ldy member
    lda records,y
    bpl unoccupied
    lda column
    pha
    lda #12
    jsl $01be70
    pla
    sta column
    jsl $01a3db
    jsl $01b61e
    inc step
    stz state
    rtl
back:
    lda $48
    bpl unoccupied
    jsl $01c715
    jsl $0196bf
    stz row
    jmp .loword(refresh)
unoccupied:
    rtl
selectMove:
    jsl $0188eb
    lda $47
    bpl moveBack
    stz row
    jsl $01b6ac
    lda a:$0061
    bne closeParty
    jsl $01894a
    bra finish
moveBack:
    lda $48
    bpl costChange
    stz state
    stz step
    jsl $01bead
    jsl $01c715
    stz $0d74
    rtl
closeParty:
    jsl $019537
finish:
    inc $0d69
    jmp .loword(refresh)
costChange:
    and #12
    beq unchanged
    ldy member
    jsl $03876c
    ldx #$02b4
    jsl $01a9b4
    rtl
unchanged:
    rtl
.assert * = $01939b, error, "status input size changed"

.segment "STAT_PAGES"
.org $01a77b
grid:
    jsl clearLower
    ldx #0
block:
    lda f:layouts,x
    sta $00
    inx
    rep #$20
    lda f:layouts,x
    sta $10
    sep #$20
    cpx #6
    bcc divider
    phx
    stz $0f
    jsl $009cde
    plx
nextBlock:
    inx
    inx
    cpx #21
    bcc block
    lda #1
    sta state
    jsl $01b6ac
    jsl $01a4b7
    jsl $01a3db
    rtl
divider:
    ldy #25
    phx
    ldx $10
    rep #$20
    .a16
    lda #$2525
line:
    sta tiles,x
    inx
    inx
    dey
    bpl line
    sep #$20
    .a8
    plx
    bra nextBlock
layouts:
    .repeat 2, i
        .byte 10
        .word 2*(32*(10+i*8)+3)
    .endrepeat
    .repeat 2, i
        .byte 11
        .word 2*(32*3+13+i*8)
    .endrepeat
    .repeat 3, i
        .byte 12
        .word 2*(32*(3+i*8)+3)
    .endrepeat
clearLower:
    ldx #$07fe
    lda a:$0061
    lsr
    rep #$20
    .a16
    bcc field
    lda #$3d40
    bra clear
field:
    lda #$2400
clear:
    sta tiles,x
    dex
    dex
    cpx #$06c0
    bcs clear
    sep #$20
    .a8
    rtl
.assert * = $01a808, error, "fighter detail moved"

.macro fixedLabel id, position
    lda #id
    sta $03
    ldx #position
    jsl $01bc0b
.endmacro
.macro statusTilePair position, firstTile, secondTile
    rep #$20
    .a16
    ldx #position
    lda #firstTile
    sta tiles,x
    inx
    inx
    lda #secondTile
    sta tiles,x
.endmacro
.macro statusExperience
    jsl $06e969
    jsl $06ea27
    jsl sevenDigits
.endmacro
fighter:
    lda #12
    sta $00
    rep #$20
    .a16
    lda #$00c6
    sta $10
    sep #$20
    .a8
    stz $0f
    jsl $009cde
    jsr .loword(selectedSlot)
    rep #$20
    .a16
    sta slot
    lda #32
    sta $1c
    lda #$00cc
    jsl figures
    sep #$20
    .a8
    fixedLabel 18, $0306
    fixedLabel 19, $0406
    statusTilePair $040c, $24ee, $24ef
    sep #$20
    .a8
    ldy member
    lda records+14,y
    sta $00
    stz $01
    stz $03
    ldx #$0310
    jsl $01bf98
    statusTilePair $0386, $24eb, $250e
    .repeat 4
        inx
    .endrepeat
    ldy member
    lda records+15,y
    sta $00
    sep #$20
    .a8
    lda records+17,y
    sta $02
    statusExperience

; Fixed-stat guests and fighters at their cap show zero remaining XP.
    stz $00
    stz $01
    stz $02
    ldy member
    jsl $0384ee
    stz $00
    bcc remaining
    lda records+28,y
    cmp #11
    beq threshold
    cmp #8
    bcs remaining
threshold:
    jsl $008a28
    rep #$20
    .a16
    tya
    clc
    adc #14
    tay
    lda [$00],y
    sta $03
    iny
    iny
    lda [$00],y
    sta $05
    ldy member
    lda $03
    sec
    sbc records+15,y
    sta $00
    sep #$20
    .a8
    lda $05
    sbc records+17,y
    sta $02
remaining:
    ldx #$048c
    statusExperience
    ldy member
    ldx #$00d6
    jsl $01c06c
    inx
    inx
    jsl $01c07b
    lda #17
    sta page
    stz $0d67
    stz column
    rtl

.macro printDigit
    sta tiles,x
    inx
    lda #$24
    sta tiles,x
    inx
.endmacro
twoDigits:
    lda $0d6d,y
    printDigit
    lda $0d6c,y
    printDigit
    rtl
sevenDigits:
    ldy #6
    lda $0d6c,y
    printDigit
    ldy #4
    jsl twoDigits
    ldy #2
    jsl twoDigits
lastDigits:
    ldy #0
    jmp .loword(twoDigits)
selectedSlot:
    lda #0
    xba
    lda row
    asl
    clc
    adc row
    clc
    adc column
    rep #$20
    .repeat 5
        asl
    .endrepeat
    sta member
    sep #$20
    rts
owner:
    lda #14
    sta $00
    jsl $009c67
    ldy member
    lda records+28,y
    sta $03
    ldx #$0120
    jsl $01bc0b
    rep #$20
    .a16
    lda #$241c
    sta tiles,x
    sep #$20
    .a8
    rtl
kiLabel:
    fixedLabel 20, $02a0
    jsl $01938b
    lda #19
    sta page
    stz $0d67
    sta state
    rtl
kiDigits:
    jsl $06e9db
    jsl $06ea7d
    lda $0d6e
    printDigit
    jsl lastDigits
    rtl
techniques:
    lda #3
    sta step
    jsl $01b6ac
    ldx #$058c
    stx dest
    ldy member
    lda #0
    xba
    lda records+28,y
    asl
    tax
    phy
    rep #$20
    tya
    .repeat 4
        lsr
    .endrepeat
    tax
    sep #$20
    jsl $01c75b
    ply
    ldx #$068c
    jsl $01c0ce
    ldx #$03a2
    stx dest
    ldy member
    jsl $01b179
    jsl $038717
    ldy member
    jsl $01b191
    rtl
.assert * = $01aa18, error, "status pages size changed"

.segment "STAT_CURSOR"
.org $01bccd
cursor:
    jsl $01b86a
    lda $48
    and #15
    beq blink
    lda #1
    jsl $0485b6
    lda #1
    jsl paint
    jsr .loword(move)
    bra dark
blink:
    lda $51
    and #7
    bne idle
    lda $51
    and #8
    beq bright
dark:
    lda #$28
    bra paint
bright:
    lda #$27
paint:
    sta $00
    lda #0
    xba
    lda row
    asl
    clc
    adc row
    clc
    adc column
    asl
    tax
    rep #$20
    lda $01bd32,x
    tax
    sep #$20
    lda $00
    sta tiles,x
    inx
    lda $00
    cmp #1
    beq erase
    lda #$29
    bra palette
erase:
    lda #$28
palette:
    sta tiles,x
    jsl $01b67a
idle:
    rtl
.assert * = $01bd32, error, "cursor table moved"
.segment "STAT_MOVE"
.org $01bd44
move:
    lda $48
    lsr
    bcc left
    inc column
    lda column
    cmp #3
    bcc moved
    stz column
    rts
left:
    lsr
    bcc down
    dec column
    bpl moved
    lda #2
    sta column
    rts
down:
    lsr
    bcc up
    inc row
    lda row
    cmp #3
    bcc moved
    stz row
    rts
up:
    lsr
    bcc moved
    dec row
    bpl moved
    lda #2
    sta row
moved:
    rts
.assert * = $01bd84, error, "status movement size changed"
.endscope
