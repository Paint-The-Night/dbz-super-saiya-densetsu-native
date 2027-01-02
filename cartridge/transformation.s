; Frieza's transformation. The map, pose lists, cues and flash pattern
; come from the portable scene via pack_transformation.
.segment "TRANSFORMATION"
.org $1af8ba
.scope Transformation
.a8
.i16
frame = $4f
fade = $071b
phase = $1220
pose = $122a
hold = $122b
scrollY = $124c
playCue = $0485b6
drawPart = $13eb47

.macro loadTiles address, destination
    ldy #.loword(address)
    lda #.bankbyte(address)
    ldx #destination
    jsl $049ef2
.endmacro
.macro loadMap address, buffer, mode
    ldy #buffer
    sty $10
    lda #$7e
    sta $12
    lda #mode
    sta $18
    ldy #.loword(address)
    lda #.bankbyte(address)
    jsl $048353
.endmacro
.macro palette source, target
    ldx #30
:
    lda source,x
    sta target,x
    dex
    dex
    bpl :-
.endmacro
setup:
    jsl $049904
    jsl $049677
    loadTiles $13d1ba, 0
    loadTiles $09c6cd, $5000
    jsl $01b6ac
    loadMap $04ea64, $4000, $84
    jsl $01b6bf
    loadTiles $098000, $3000
    loadMap $1af981, $8000, 5
    jsl $01b700
    lda #1
    sta a:$61
    jsl $01b61e
    lda #$20
    sta $0d66
    jsl $01b72b
    jsl $01b67a
    rep #$20
    palette $08ea84, $0280
    palette $08e684, $02a0
    palette $13e562, $0300
    sep #$20
    inc $0715
    jsl $008324
    jsl $049add
    ldy #.loword(-48)
    sty $124a
    ldy #154
    jsl $0089ac
    ldy #0
    sty pose
    rtl
.assert * = $1af981, error, "Transformation setup size changed"

.org $1af989
tick:
    jsl $048000
    rep #$20
    lda scrollY
    sec
    sbc #16
    sta scrollY
    sep #$20
    lda #0
    xba
    lda phase
    asl
    tax
    jmp (.loword(phases),x)
phases:
    .addr enter, grow, leave, finish
enter:
    lda fade
    cmp #$83
    bne entered
    lda $47
    bpl entered
    stz fade
    rep #$20
    ldx #$630
    lda #$2801
    sta $7e3000,x
    stz phase+1
    sep #$20
    jsl $01b67a
    inc phase
    lda #2
    jsl playCue
entered:
    bra draw
grow:
    lda hold
    bne lastPose
    lda frame
    and #3
    bne unchanged
    lda pose
    cmp #54
    bcs lastPose
    inc pose
    lda #0
    xba
    lda pose
    tax
    lda $1afaf9,x
    beq unchanged
    jsl playCue
unchanged:
    jmp .loword(draw)
lastPose:
    lda hold
    cmp #32
    bcs fadeOut
    inc hold
    bra draw
fadeOut:
    lda #$80
    sta $47
    lda #$83
    sta fade
    inc phase
    inc $133d
    bra draw
leave:
    lda fade
    bne waitFade
    inc phase
    stz phase+1
    lda #$59
    sta $0ea3
waitFade:
    bra draw
finish:
    jsl $04997c
draw:
    jsr .loword(flash)
    jsl $01cbe0
    jsl $049faf
    lda #0
    xba
    lda pose
    and #63
    asl
    tax
    rep #$20
    lda $1afa89,x
    tax
    sep #$20
nextPart:
    txy
    sty $00
    lda #$1a
    sta $02
    lda [$00]
    bmi feet
    phx
    jsl drawPart
    plx
    inx
    bra nextPart
feet:
    lda frame
    lsr
    lsr
    lsr
    and #7
    tax
    lda $1afb66,x
    pha
    jsl drawPart
    pla
    inc
    inc
    jsl drawPart
    lda #9
    jsl drawPart
    rtl
.assert * = $1afa89, error, "Transformation tick size changed"

.org $1afb6e
flash:
    ldy #$0200
    sty $00
    stz $02
    lda #4
    sta $04
    ldy #$be
    lda #0
    xba
    lda frame
    lsr
    lsr
    and #14
    tax
    jmp ($fb89,x)
.assert * = $1afb89, error, "Flash dispatch size changed"

.org $1afb99
normal:
    rep #$20
    lda $08e6a2
    sta $06
    sep #$20
    jsl $0495a3
    inc $0715
    rts
white:
    ldx #$7fff
    stx $06
    jsl $0495a3
    inc $0715
    rts
.assert * = $1afbb8, error, "Flash palette size changed"
.endscope
