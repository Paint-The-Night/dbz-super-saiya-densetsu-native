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
; Game over. Draw the falling fighter and streaks for 384 frames,
; pull the camera back, then expand the last image until reset.
.segment "DEFEAT_SCENE"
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
    jsr $ae56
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
    jsr $ae56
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
    jsr $ab96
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
    jsr $abb5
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
    jsr $ab5f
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
    jsr $ab96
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
    jsr $abb5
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
