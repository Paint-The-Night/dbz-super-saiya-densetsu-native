; Title screen input and layer updates. The portable player uses
; offer_continue, choose_start and title_choice in field_opening.c.
.scope Title
.a8
.i16
timer = $73
scale = $76
centerX = $78
centerY = $7a
atTitle = $7c
choice = $82
marker = $aad9
options = $aae1
map = $7e9000
layers = $7e6000

; Startup animation and unattended title loop. The title art switches
; from Mode 7 to ordinary tile layers before the input window.
.segment "TITLE_SEQUENCE"
.org $9d97
.scope Opening
.macro expandPlane address
    ldx #address
    lda #0
    stx $83
    sta $85
    ldx #0
    lda #$7f
    stx $86
    sta $88
    jsl $00c5ed
    jsl $00c707
    jsl $00c782
.endmacro
.macro uploadPlane source, dest, length, mode
    .if mode
        lda #1
        sta $4340
        lda #$18
    .else
        stz $4340
        lda #$19
    .endif
    sta $4341
    ldx #source
    lda #$7e
    stx $4342
    sta $4344
    ldx #length
    stx $4345
    ldx #dest
    stx $2116
    jsr waitTransfer
.endmacro
.macro loadPlane address, bank
    ldx #address
    lda #bank
    jsr unpack
.endmacro
.macro copyPlane dest, length
    ldx #dest
    .ifnblank length
        ldy #length
    .endif
    jsr uploadTitle
.endmacro
.macro writeMatrix value, port
    lda value
    sta port
    lda value+1
    sta port
.endmacro
.macro pauseEight
    lda #8
    sta $00
:   jsr frame
    dec $00
    bne :-
.endmacro
enter:
    lda #$80
    sta $1303
    jsl $04844a
restart:
    jsr $a8f0
    stz $75
    lda #1
    sta $4200
    expandPlane $d13b
    uploadPlane $9000, 0, $2000, 0
    loadPlane $ee97, 0
    jsr $ab2c
    jsr $ab5f
    rep #$20
    .a16
    phb
    ldx #$af13
    ldy #$0200
    lda #31
    pha
    mvn 0,0
    pla
    ldx #$af33
    ldy #$0300
    mvn 0,0
    plb
    sep #$20
    .a8
    loadPlane $d6c0, 0
    copyPlane $4000
    lda #1
    sta $2140
    stz atTitle
    ldx #$4000
    stx scale
    jsr initStars
starsFrame:
    jsr frame
    ldx timer
    inx
    stx timer
    cpx #648
    bcc :+
    jmp logo
:   cpx #448
    bcs :+
    jmp showStars
:   bne :+
    lda #$11
    sta $212c
:   cpx #509
    beq :+
    jmp zoom
:   lda #32
    sta $8d
:   jsr frame
    inc timer
    jsr drawStars
    jsl $0086a0
    dec $8d
    bne :-
    stz $7d
    ldx #256
    stx $00
    ldx #0
    stx $02
    stx $04
; Rotate one full turn in 32 frames using opposite off-diagonal terms.
rotate:
    jsr frame
    writeMatrix $00,$211b
    writeMatrix $02,$211c
    writeMatrix $04,$211d
    writeMatrix $00,$211e
    inc timer
    jsr drawStars
    jsl $0086a0
    lda $7d
    jsr sine
    ldx $0a
    stx $02
    rep #$20
    .a16
    lda $0a
    eor #$ffff
    inc
    sta $04
    sep #$20
    .a8
    lda $7d
    clc
    adc #64
    jsr sine
    ldx $0a
    stx $00
    lda $7d
    clc
    adc #8
    sta $7d
    bne rotate
    ldx #509
    stx timer
    bra showStars
zoom:
    rep #$20
    .a16
    lda scale
    .repeat 4
        lsr
    .endrepeat
    inc
    inc
    inc
    eor #$ffff
    clc
    adc scale
    sta scale
    sep #$20
    .a8
    bpl showStars
    lda #16
    sta $212c
showStars:
    jsr drawStars
    jsl $0086a0
    jmp starsFrame

logo:
    stz $55
    sep #$20
    jsl $0086a0
    stz $212c
    expandPlane $c7da
    .repeat 4, part
        uploadPlane $9000+part*$e00, part*$e00, $e00, 0
    .endrepeat
    uploadPlane $c800,$3800,$740,0
    ldx #$eb97
    lda #0
    stx $83
    sta $85
    jsl $00c559
    jsr $ab5f
    rep #$20
    .a16
    phb
    ldx #$aed3
    ldy #$0200
    lda #31
    mvn 0,0
    plb
    sep #$20
    .a8
    ldx #256
    stx scale
    ldx #$ffff
    sta $63
    ldx #128
    stx centerX
    ldx #672
    stx centerY
    ldx #512
    stx $39
    lda #$f8
    sta layers
    lda #$f8
    sta layers+3
    lda #0
    sta layers+6
    rep #$20
    .a16
    lda #$9000
    sta layers+1
    lda #$90f0
    sta layers+4
    sep #$20
    .a8
    lda #20
    jsr perspective
    lda #$42
    sta $4300
    sta $4310
    lda #$1b
    sta $4301
    lda #$1e
    sta $4311
    ldx #$6000
    stx $4302
    stx $4312
    lda #$7e
    sta $4304
    sta $4314
    lda #$7e
    sta $4307
    sta $4317
    lda #3
    sta $420c
@rise:
    jsr frame
    lda #1
    sta $212c
    rep #$20
    .a16
    lda $39
    sec
    sbc #4
    sta $39
    beq @settle
    clc
    adc #160
    sta centerY
    sep #$20
    .a8
    bra @rise
@settle:
    sep #$20
    .a8
    pauseEight
    lda #20
    sta $8d
@flatten:
    lda timer
    lsr
    bcc :+
    jsr frame
:   jsr frame
    lda $8d
    jsr perspective
    dec $8d
    bpl @flatten
    pauseEight
:   jsr frame
    lda $39
    inc
    sta $39
    cmp #64
    bne :-
    ldx $39
    stx $35
    bra tileLayers

; Compute a separate Mode 7 scale for each scanline around line 168.
perspective:
    pha
    sta $00
    ldx #0
    ldy #$4000
    sty $4204
@line:
    lda #0
    sta map,x
    lda #$80
    sta map+1,x
    stx $01
    txa
    lsr $02
    ror
    sec
    sbc #168
    php
    bcs :+
    eor #$ff
    inc
:   sta $4202
    lda $00
    sta $4203
    .repeat 4
        nop
    .endrepeat
    ldy $4216
    sty $01
    tya
    .repeat 4
        lsr $02
        ror
    .endrepeat
    plp
    bcs @lower
    eor #$ff
    inc
    beq @lower
    clc
    adc #64
    bcc @next
    bra @divide
@lower:
    clc
    adc #64
@divide:
    sta $4206
    .repeat 8
        nop
    .endrepeat
    lda $4214
    sta map,x
    lda $4215
    sta map+1,x
@next:
    inx
    inx
    cpx #512
    bcc @line
    pla
    rts
tileLayers:
.assert * = $a146, error, "Mode 7 sequence length"
    sep #$20
    stz $420c
    ldx #256
    stx scale
    jsr frame
    loadPlane $c7da,0
    copyPlane $4000,$e00
    uploadPlane $9e00,$4700,$e00,1
    uploadPlane $ac00,$4e00,$3a0,1
    ldx #$eb97
    lda #0
    stx $83
    sta $85
    jsl $00c559
    jsr $bc3e
    copyPlane $6800,$800
    rep #$20
    .a16
    ldx #$aed3
    ldy #$0280
    lda #31
    phb
    mvn 0,0
    plb
    sep #$20
    .a8
    ldx $0280
    stx $0200
    jsr vblank
    jsr $b960
    lda #1
    sta $2105
    lda #2
    sta $212c
    loadPlane $e400,10
    copyPlane $5000
    rep #$20
    .a16
    ldx #$0ffe
    lda #$1464
:   sta map,x
    dex
    dex
    bpl :-
    sep #$20
    .a8
; Lay out five rows of twenty sequential tiles.
    ldx #0
    lda #0
@row:
    ldy #19
:   sta map,x
    inc
    inx
    inx
    dey
    bpl :-
    pha
    rep #$20
    .a16
    txa
    clc
    adc #24
    tax
    sep #$20
    .a8
    pla
    cpx #320
    bcc @row
    copyPlane $6000,$e00
    uploadPlane $9e00,$6700,$200,1
    loadPlane $e74a,0
    copyPlane 0
    rep #$20
    .a16
    ldx #$af45
    ldy #$02a0
    lda #31
    phb
    pha
    mvn 0,0
    pla
    ldx #$af5f
    ldy #$0300
    mvn 0,0
    plb
    sep #$20
    .a8
    loadPlane $df39,0
    copyPlane $2000,$e00
    uploadPlane $9e00,$2700,$200,1
    rep #$20
    .a16
    ldx #$afe1
    ldy #$0202
    lda #63
    phb
    mvn 0,0
    plb
    sep #$20
    .a8
    ldx $0200
    stx $0202
    ldx #$0fff
    lda #0
:   sta map,x
    dex
    bpl :-
    ldx #$060a
    ldy #0
@letter:
    lda $ae6a,y
    sta map,x
    lda #0
    sta map+1,x
    inx
    inx
    iny
    cpx #$0636
    bcc @letter
    beq @newRow
    cpx #$06b6
    bcc @letter
    beq @newRow
    cpx #$072c
    bcc @letter
    beq @ready
@newRow:
    rep #$20
    .a16
    txa
    clc
    adc #$54
    tax
    sep #$20
    .a8
    bra @letter
@ready:
    copyPlane $6c00,$0800
    copyPlane $7200,$0400
    jsr $a937
    lda #1
    sta $2105
    stz $2101
    ldx #64
    stx $35
    ldx #112
    stx $39
    ldx #$ff00
    stx $37
    ldx #$ffd0
    stx $3d
    ldx #0
    stx $55
    jsl $0086a0
    ldx #512
    stx timer
    stz $63
    ldx #272
    stx $65
    lda #1
    sta atTitle
titleFrame:
    jsr frame
    lda #$17
    sta $212c
    jsr $add3
    ldx timer
    dex
    beq timeout
    stx timer
    jsr subtitle
    jsr shine
    jsr balls
    jsl $0086a0
    ldx $37
    cpx #$ffd1
    bne titleFrame
    ldx $3d
    cpx #8
    beq titleFrame
    inx
    stx $3d
    bra titleFrame
timeout:
    jsl $0086a0
    lda #15
:   jsr vblank
    jsr vblank
    sta $2100
    dec
    bpl :-
    jsl $008299
    loadPlane $ba2c,14
    copyPlane $4000
    loadPlane $efe3,0
    copyPlane $7000
    loadPlane $f130,0
    copyPlane $6000
    uploadPlane $9800,$6800,$800,1
    rep #$20
    .a16
    phb
    ldx #$afdf
    ldy #$0200
    lda #63
    pha
    phx
    mvn 0,0
    plx
    pla
    mvn 0,0
    plb
    sep #$20
    .a8
    ldx $af7f
    stx $0200
    ldx #$07ff
    lda #0
:   sta map,x
    dex
    bpl :-
    copyPlane $6400,$800
    copyPlane $6c00,$800
    lda #0
    sta $2105
    lda #$22
    sta $210b
    lda #4
    sta $210c
    lda #$62
    sta $2107
    lda #$6a
    sta $2108
    lda #$70
    sta $2109
    lda #$17
    sta $212c
    stz atTitle
    ldx #256
    stx $35
    stx $39
    ldx #0
    stx $33
    stx $37
    ldx #1704
    stx timer
    stz $63
    stz $64
    ldx #$ffe0
    stx $65
    lda #$e0
    sta $67
    jsr spin
attract:
    jsr frame
    lda #1
    sta $4350
    lda #$18
    sta $4351
    ldx #0
    lda #$7f
    stx $4352
    sta $4354
    ldx #$0400
    stx $4355
    ldx #0
    stx $2116
    stz $4340
    lda #$22
    sta $4341
    ldx #32
    stx $4345
    .repeat 3, i
        lda $7f2800+i
        sta $4342+i
    .endrepeat
    lda #$c0
    sta $2121
    jsr $ae5d
    stz $4340
    lda #$22
    sta $4341
    ldx #32
    stx $4345
    lda $63
    rep #$20
    .a16
    and #$f8
    clc
    adc #$af7f
    sta $4342
    sep #$20
    .a8
    lda #0
    sta $4344
    lda #64
    sta $2121
    jsr transfer
    lda $63
    clc
    adc #8
    cmp #48
    bcc :+
    lda #0
:   sta $63
    lda $3d
    clc
    adc #16
    sta $3d
    jsr pan
    ldx timer
    dex
    beq @fade
    stx timer
    jsr spin
    jsl $0086a0
    jmp attract
@fade:
    jsl $0086a0
    lda #$e0
:   jsr vblank
    pha
    stz $2130
    lda #$3f
    sta $2131
    pla
    sta $2132
    inc
    bne :-
    lda #$83
    sta $2140
:   bit $2140
    bpl :-
    stz $2131
    jmp restart

; The second half of the wave negates the first, including zero.
sine:
    sta $08
    lda #0
    xba
    lda $08
    and #127
    tax
    lda f:$0481fe,x
    stz $0b
    bit $08
    bpl @done
    dec $0b
    eor #$ff
    inc
    bne @done
    inc $0b
@done:
    sta $0a
    rts
.assert * = $a568, error, "title animation length"
.delmacro expandPlane
.delmacro uploadPlane
.delmacro loadPlane
.delmacro copyPlane
.delmacro writeMatrix
.delmacro pauseEight
.endscope

.segment "TITLE_START"
.org $a956
vblank:
    bit $4212
    bmi vblank
:   bit $4212
    bpl :-
    rts
frame:
    jsr vblank
    jsr $b960
    lda scale
    sta $211b
    lda scale+1
    sta $211b
    stz $211c
    stz $211c
    stz $211d
    stz $211d
    lda scale
    sta $211e
    lda scale+1
    sta $211e
    lda centerX
    sta $211f
    lda centerX+1
    sta $211f
    lda centerY
    sta $2120
    lda centerY+1
    sta $2120
    jsr titleScroll
    jsl $00828f
    jsr $82d4
    lda $0d91
    bmi start
    lda $48
    bit #$10
    bne start
done:
    rts
start:
    lda atTitle
    bne checkSaves
    pla
    pla
    jsl $008299
    stz $2131
    jmp $a153
checkSaves:
    ldx #7
nextSlot:
    ldy #7
    phx
compareByte:
    lda $7004e0,x
    cmp marker,y
    bne absent
    dex
    dey
    bpl compareByte
    bra found
absent:
    plx
    rep #$20
    txa
    clc
    adc #$500
    tax
    sep #$20
    cpx #$f00
    bcc nextSlot
    plx
    rts
found:
    plx
    ldx $3d
    cpx #8
    bne done
    plx
    ; Clear the credits and reserve four black rows at the bottom.
    ldx #$7ff
    lda #0
:   sta map,x
    dex
    bpl :-
    ldx #$ff
:   lda #4
    sta map+$640,x
    dex
    lda #1
    sta map+$640,x
    dex
    bpl :-
    ldx #0
    txy
letter:
    lda options,y
    sta map+$688,x
    cmp #1
    beq :+
    clc
    adc #16
:   sta map+$6c8,x
    inx
    lda #4
    sta map+$688,x
    sta map+$6c8,x
    inx
    iny
    cpy #22
    bcc letter
    stz choice
    ldx #$6c00
    ldy #$800
    jsr uploadTitle
    rep #$20
    ldx #strip
    ldy #$6000
    lda #8
    phb
    mvn #$00,#$7e
    plb
    sep #$20
    lda #0
    sta $4300
    lda #$2c
    sta $4301
    ldx #$6000
    stx $4302
    lda #$7e
    sta $4304
    lda #1
    sta $420c
expand:
    jsr vblank
    lda layers+2
    dec
    sta layers+2
    lda layers+4
    inc
    inc
    sta layers+4
    cmp #32
    bcc expand
    stz $420c
    lda #$17
    sta $212c
choose:
    jsr vblank
    jsr $b960
    inc timer
    ldx #$6f43
    lda choice
    beq :+
    ldx #$6f51
:   stx $2116
    jsr $82d4
    lda $48
    bit #$23               ; Select, Left or Right
    beq confirm
    lda choice
    eor #$ff
    sta choice
    ldx #$0401
    stx $2118
    bra choose
confirm:
    bit #$10
    bne accept
    lda timer
    lsr
    lsr
    lsr
    and #1
    clc
    adc #$33
    sta $2118
    lda #$10
    sta $2119
    bra choose
accept:
    lda choice
    rts
.assert * = marker, error, "title input length"
    .byte $fe,$dc,$ba,$98,$76,$54,$32,$10
.assert * = options, error, "title marker length"

.segment "TITLE_SCROLL"
.org $aaf7
strip:
    .byte 127,$13,88,$13,0,$17,127,$13,0
titleScroll:
    jsr $82fb
    .repeat 4, i
        lda $3b+2*i
        sta $2111+i
        lda $3c+2*i
        sta $2111+i
    .endrepeat
    rts
.assert * = $ab2c, error, "title scroll length"

; Mode 7 uses the low byte of VRAM for tile numbers. Clear the
; 128 by 128 plane without disturbing the interleaved pixels.
clearPlane:
    stz $2115
    stz $2116
    stz $2117
    lda #0
    sta map
    lda #8
    sta $4340
    lda #$18
    sta $4341
    ldx #$4000
    stx $4345
    ldx #$9000
    stx $4342
    lda #$7e
    sta $4344
    jsr transfer
    lda #$80
    sta $2115
    rts

; Expand a 32-column sign to the full width, two rows per frame.
uploadSign:
    stz $2115
    stz $2116
    stz $2117
    ldx #0
@row:
    ldy #32
    txa
    and #64
    bne @copy
    jsr vblank
@copy:
    lda map,x
    sta $2118
    inx
    inx
    dey
    bne @copy
    ldy #96
@pad:
    stz $2118
    dey
    bne @pad
    cpx #2048
    bcc @row
    lda #$80
    sta $2115
    rts

; Each of the five stars stores age, radius and angle. Stagger
; their first appearances by four frames. See advance_sparks.
age = $63
radius = $64
angle = $65
initStars:
    ldx #128
    stx centerX
    ldx #120
    stx centerY
    .repeat 5, i
        lda #($80+2*i)
        sta age+3*i
    .endrepeat
    rts
drawStars:
    php
    sep #$10
    ldx #0
@star:
    lda timer
    and #1
    bne @move
    inc age,x
    lda age,x
    and #$7f
    cmp #12
    bcc @move
    lda timer
    sec
    sbc #<640
    lda timer+1
    sbc #>640
    ror
    bit $75
    bpl :+
    lda #0
:   and #$80
    sta age,x
    lda #128
    sta radius,x
    jsl $0082a3
    sta angle,x
@move:
    lda age,x
    bmi @next
    lda radius,x
    sec
    sbc #8
    bcs :+
    lda #0
:   sta radius,x
    lda age,x
    cmp #6
    bcs @next
    phx
    txy
    bit $75
    bpl :+
    clc
    adc #6
:   asl
    tax
    lda $f773,x
    sta $00
    lda $f774,x
    sta $01
    lda #0
    sta $02
    stz $03
    lda angle,y
    clc
    adc #64
    jsr project
    clc
    adc #120
    sta $0a
    stz $0b
    lda angle,y
    jsr project
    clc
    adc #128
    sta $0c
    stz $0d
    rep #$10
    jsl $00849c
    sep #$10
    plx
@next:
    inx
    inx
    inx
    cpx #15
    bcs :+
    jmp @star
:   plp
    rts

; Project the radius onto one axis using a signed half-wave table.
project:
    sta $10
    and #127
    tax
    lda $0481fe,x
    sta $4202
    lda radius,y
    sta $4203
    .repeat 4
        nop
    .endrepeat
    lda $4217
    bit $10
    bpl :+
    eor #$ff
    inc
:   rts
.assert * = $ac6b, error, "star projection length"

; The subtitle slides in and settles after a short overshoot.
.i16
subtitle:
    lda $63
    cmp #26
    bne @done
    rep #$20
    lda $37
    cmp #$ffd1
    beq @done
    bcs @settle
    clc
    adc #8
    bra @store
@settle:
    dec
@store:
    sta $37
@done:
    sep #$20
    rts

; Play the shine once the Dragon Balls reach their row.
shine:
    ldx $65
    cpx #200
    bne @done
    lda #0
    xba
    lda $63
    cmp #26
    bcs @done
    inc
    sta $63
    asl
    tax
    lda $f86f,x
    sta $00
    lda $f870,x
    sta $01
    lda #0
    sta $02
    stz $03
    ldx #98
    stx $0a
    ldx #166
    stx $0c
    jsl $00849c
    rep #$20
    ldx #$aef3
    ldy #$0280
    lda #31
    phb
    mvn #0,#0
    plb
    sep #$20
@done:
    rts

; Fan out the ten Dragon Balls. Horizontal travel is the distance
; to each destination multiplied by the fraction of the 72-pixel rise.
balls:
    lda #0
    sta $02
    stz $03
    rep #$20
    ldx #0
    ldy #56
@ball:
    lda $fa13,x
    sta $00
    lda $65
    sta $0a
    cmp #200
    beq @position
    lda timer
    and #3
    bne @position
    lda $65
    dec
    sta $65
@position:
    phx
    phy
    sep #$10
    sty $4202
    lda #272
    sec
    sbc $0a
    tay
    sty $4203
    .repeat 5
        nop
    .endrepeat
    lda $4216
    sta $4204
    ldy #72
    sty $4206
    .repeat 9
        nop
    .endrepeat
    lda $4214
    sta $0c
    rep #$10
    php
    jsl $00849c
    plp
    ply
    plx
    tya
    clc
    adc #16
    tay
    inx
    inx
    cpx #20
    bcc @ball
    sep #$20
    rts

; Cycle Goku's poses forward and back, mirroring on the return.
spin:
    ldx $65
    cpx #112
    beq :+
    inx
    stx $65
:   lda timer
    lsr
    lsr
    bcs @draw
    lda $64
    inc
    cmp #12
    bcc :+
    lda #0
:   sta $64
@draw:
    lda #0
    sta $7f0000
    lda $64
    cmp #7
    bcc :+
    eor #15
    sec
    sbc #3
:   clc
    adc #26
    sta $7f0001
    jsl $05be12
    ldx #$6000
    stx $00
    lda #$7f
    sta $02
    lda $64
    cmp #7
    lda #$e0
    ror
    lsr
    sta $03
    rep #$20
    lda $65
    clc
    adc $35
    sta $0a
    sep #$20
    ldx #128
    stx $0c
    jsl $00849c
    rts

; Once centered, tint the background and scroll on alternate ticks.
pan:
    lda timer
    lsr
    bcc @done
    ldx $65
    cpx #112
    bne @done
    stz $2130
    lda #$bc
    sta $2131
    lda $67
    cmp #$ec
    beq :+
    inc
    sta $67
:   sta $2132
    ldx $39
    cpx #768
    beq @near
    inx
    stx $39
    cpx #512
    bcc @done
@near:
    ldx $35
    inx
    stx $35
@done:
    rts
.assert * = $add3, error, "title effects length"

.segment "TITLE_UPLOAD"
.org $add3
prompt:
    ldx $3d
    cpx #8
    beq :+
    rts
:   lda timer
    and #8
    beq blank
.macro promptLine address
    lda #1
    sta $4340
    lda #$18
    sta $4341
    ldx #address
    lda #0
    stx $4342
    sta $4344
    ldx #22
    stx $4345
    ldx #$6de5
    stx $2116
    jmp transfer
.endmacro
    promptLine $aea7
blank:
    promptLine $aebd
unpack:
    stx $83
    sta $85
    jsl $00c559
    jsl $00c68c
    ldy $89
    rts
uploadTitle:
    stx $2116
    lda #1
    sta $4340
    lda #$18
    sta $4341
    ldx #$9000
    lda #$7e
    stx $4342
    sta $4344
    sty $4345
waitTransfer:
    jsr vblank
transfer:
    lda #$10
    bra trigger
    jsr vblank
    lda #$30
    bra trigger
    jsr vblank
    lda #$80
trigger:
    sta $420b
    rts
.assert * = $ae6a, error, "title upload length"
.endscope
; Game over. Draw the approaching fighter and streaks for 384 frames,
; pull the camera back, then expand the last image until reset.
.segment "TITLE_SEQUENCE"
.org $a568
.a8
.i16
.scope DefeatScene
timer = $73
scale = $76
height = $7c
fighter = $7e
stars = $0800
enter:
    lda #$80
    sta $1303
    jsl $04844a
    jsr setup
    lda #$80
    sta $75
    lda #0
    xba
    lda $82
    asl
    tax
    lda variants,x
    sta fighter
    lda variants+1,x
    sta $121b
    ldx #$eb76
    lda #0
    jsr $ae29
    ldx #$5000
    jsr $ae38
    ldx #0
    stx $0200
    rep #$20
    ldx #$b007
    ldy #$0342
    lda #5
    phb
    mvn #0,#0
    plb
    sep #$20
    ldx #30
@seed:
    jsl $0082a3
    sta stars,x
    jsl $0082a3
    sta stars+1,x
    dex
    dex
    bpl @seed
    lda #6
    sta $2140
    lda #16
    sta $212c
    ldx #0
    stx $89
    ldx #320
    stx height
@fall:
    jsr Title::frame
    lda #1
    sta $4340
    lda #$18
    sta $4341
    ldx #0
    lda #$7f
    stx $4342
    sta $4344
    ldx #$800
    stx $4345
    ldx #$4000
    stx $2116
    jsr Title::transfer
    jsr fall
    jsr streaks
    jsl $0086a0
    ldx timer
    inx
    stx timer
    cpx #384
    bcc @fall
    jsl $008299
    jsl $04871e
    ldx #0
    stx $0200
    rep #$20
    ldx #$0200
    ldy #$0300
    lda #31
    pha
    mvn #0,#0
    pla
    sep #$20
    lda #1
    sta $4340
    lda #$18
    sta $4341
    ldx #0
    lda #$7f
    stx $4342
    sta $4344
    ldx #$8000
    stx $4345
    ldx #0
    stx $2116
    jsr Title::transfer
    ldx #$4000
    ldy #$0e00
    jsr $ae38

; Build a centered sprite list from all occupied map cells.
    stz $00
    stz $01
    ldx #$8000
    stx $02
    lda #$7f
    sta $04
    ldx #0
    txy
    lda #0
    sta [$02],y
    iny
@readTile:
    lda $7f0000,x
    cmp #$ff
    beq @skip
    pha
    lda $01
    sec
    sbc #128
    sta [$02],y
    iny
    pla
    sta [$02],y
    iny
    lda #0
    sta [$02],y
    iny
    lda $00
    sec
    sbc #128
    sta [$02],y
    iny
@skip:
    inx
    inx
    lda $00
    clc
    adc #8
    sta $00
    bne @readTile
    rep #$20
    txa
    clc
    adc #192
    tax
    sep #$20
    lda $01
    clc
    adc #8
    sta $01
    bne @readTile
    lda #$80
    sta [$02],y
    lda #$80
    sta $75
    ldx #384
    stx timer
    lda #17
    sta $212c
    ldx #$4000
    stx scale
    jsr Title::initStars
    ldx #0
    stx $55
    jsl $0086a0
    lda #64
@pause:
    jsr Title::vblank
    dec
    bpl @pause
@zoom:
    jsr Title::frame
    ldx timer
    cpx #448
    bcc @draw
    rep #$20
    ldx #256
    lda scale
    cmp #256
    beq @limit
    bcc @limit
    .repeat 5
        lsr
    .endrepeat
    inc
    inc
    inc
    eor #$ffff
    clc
    adc scale
    tax
@limit:
    stx scale
    sep #$20
@draw:
    jsr Title::drawStars
    jsl $0086a0
    ldx timer
    inx
    stx timer
    cpx #576
    bcc @zoom
    ldx #0
    stx $55
    jsr center
    jsl $0086a0
    jsr Title::frame
    lda #16
    sta $212c
    ldx #$ea09
    lda #0
    stx $83
    sta $85
    ldx #0
    lda #$7f
    stx $86
    sta $88
    jsl $00c5ed
    jsl $00c707
    jsl $00c782
    .repeat 2, i
        stz $4340
        lda #$19
        sta $4341
        ldx #($9000+i*$e00)
        lda #$7e
        stx $4342
        sta $4344
        .if i = 0
            ldx #$e00
        .else
            ldx #$3c0
        .endif
        stx $4345
        ldx #(i*$e00)
        stx $2116
        jsr $ae53
    .endrepeat
    ldx #$f608
    lda #0
    jsr $ae29
    jsr Title::uploadSign
    rep #$20
    ldx #$b00d
    ldy #$0202
    lda #5
    phb
    mvn #0,#0
    plb
    sep #$20
    ldx #0
    stx scale
    jsr Title::initStars
@expand:
    jsr Title::frame
    lda #17
    sta $212c
    ldx timer
    inx
    stx timer
    rep #$20
    lda scale
    cmp #256
    bcs :+
    clc
    adc #6
    sta scale
:   sep #$20
    jsr center
    jsr Title::drawStars
    jsl $0086a0
    bra @expand

variants:
    .byte 15,12,75,13,53,41,54,42,55,43,56,44
fall:
    lda #2
    ldx timer
    beq @pose
    cpx #224
    beq @pose
    lda #9
    cpx #144
    bne @motion
@pose:
    sta $7f0001
    lda fighter
    sta $7f0000
    jsl $05be12
    ldx #$031f
    jsr $bbbe
@motion:
    ldx timer
    cpx #128
    bcc @done
    rep #$20
    cpx #224
    bcs @rise
    lda height
    sec
    sbc #128
    jsr $b316
    asl $00
    lda height
    cmp #128
    beq @position
    sec
    sbc $00
    sta height
    bra @position
@rise:
    lda #128
    sec
    sbc height
    jsr $b316
    asl $00
    lda height
    bpl :+
    cmp #$ffc0
    bcc @position
:   sec
    sbc $00
    sta height
@position:
    sta $0c
    sep #$20
    ldx #$6000
    stx $00
    lda #$7f
    sta $02
    lda #$40
    ldx timer
    cpx #176
    bcc :+
    cpx #208
    bcs :+
    lda #0
:   sta $03
    ldx #128
    stx $0a
    jsl $00849c
@done:
    rts
center:
    ldx #$8000
    stx $00
    lda #$7f
    sta $02
    stz $03
    ldx #127
    stx $0a
    ldx #128
    stx $0c
    jsl $00849c
    rts
streaks:
    ldx #30
@star:
    txa
    and #7
    inc
    inc
    sta $00
    ldy timer
    cpy #256
    bcc :+
    asl $00
    asl $00
    asl $00
:   tya
    and #3
    clc
    adc $00
    lsr
    lsr
    clc
    adc stars+1,x
    sta stars+1,x
    bcc :+
    jsl $0082a3
    sta stars,x
:   lda $f77f,x
    sta $00
    lda $f780,x
    sta $01
    lda #0
    sta $02
    stz $03
    lda stars,x
    sta $0a
    stz $0b
    lda stars+1,x
    sta $0c
    stz $0d
    phx
    jsl $00849c
    plx
    dex
    dex
    bpl @star
    rts
setup:
    sep #$20
    rep #$10
    jsl $008282
    jsl $008299
    stz $420c
    lda #$8f
    sta $29
    lda #4
    sta $2133
    lda #7
    sta $2105
    lda #$80
    sta $211a
    lda #16
    sta $212c
    ldx #0
    stx timer
    stx $33
    stx $37
    stx $3b
    stx $35
    stx $39
    stx $55
    jsl $0086a0
    ldx #63
    lda #0
:   sta $0600,x
    dex
    bpl :-
    lda #2
    sta $2101
    lda #$45
    sta $210b
    lda #2
    sta $210c
    lda #$61
    sta $2107
    lda #$68
    sta $2108
    lda #$6e
    sta $2109
    rts
.assert * = $a956, error, "defeat scene size"
.endscope
