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
