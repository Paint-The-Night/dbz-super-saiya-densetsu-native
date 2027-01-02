; Shared Shenron and Porunga summoning sequence.
.segment "VEGETA_RETREAT"
.org $04b29b
.scope Wishes
.a8
.i16
dragon = $122a
stage = $122b
age = $122c
savedText = $122e
phase = $1220
timer = $1221
message = $071b
frame = $4f
bodyY = $1214
skyY = $124c
layers = $212c
faceFrames = $04b538
attachments = $04b540

.macro wishMap dest
    ldy #dest
    sty $10
    lda #$7e
    sta $12
    lda #4
    sta $18
.endmacro

earth:
    jsl $049d63
    bpl @init
    rtl
@init:
    stz dragon
load:
    jsl $049677
    jsl $049904
    jsl $0090c1
    ldy #$8000
    lda #9
    ldx #$7000
    jsl $049ef2
    ldy #$83fa
    lda #9
    ldx #$3000
    jsl $049ef2
    ldy #$b98e
    lda #$13
    ldx #0
    jsl $049ef2
    lda dragon
    bne @porunga
    stz $01a0
    ldy #$aa7a
    lda #9
    bra @body
@porunga:
    lda #9
    sta $01a0
    ldy #$cb70
    lda #8
@body:
    ldx #$5000
    jsl $049ef2
    lda #1
    sta $01bc
    stz $01e7
    lda dragon
    beq @sky
    inc $01e7
@sky:
    jsl $06ead4
    jsl $06eb52
    jsl $01b6ac
    jsl $01b6bf
    rep #$20
    lda #$6c00
    sta $0801,x
    sep #$20
    jsl $008324
    wishMap $4000
    lda dragon
    bne @village
    ldy #$e40d
    lda #4
    bra @scenery
@village:
    ldy #$e674
    lda #4
@scenery:
    jsl $048353
    jsl $01b6bf
    ldx #62
    lda dragon
    bne @colors
@island:
    rep #$20
    lda $08e7a4,x
    sta f:$0402a0,x
    dex
    dex
    bpl @island
    bra @faces
@colors:
    rep #$20
    lda $08e8a4,x
    sta f:$0402a0,x
    dex
    dex
    bpl @colors
    lda f:$040282
    sta f:$0402be
@faces:
    ldx #62
@copy:
    lda $13e4a1,x
    sta f:$040300,x
    dex
    dex
    bpl @copy
    lda #0
    sta f:$040200
    sep #$20
    inc $0715
    jsl $049a98
    lda #60
    sta $0d66
    inc $07b4
    jsl $01b72b
    lda #0
    jsl $049aab
    jsl $01b67a
    jsl $008324
    lda #3
    jsl $049259
    jsl $049add
    ldy #4
    sty bodyY
    ldy #4
    sty $1210
    ldy #16
    sty $124a
    sty a:$0033
    ldy #$ffec
    sty skyY
    lda #$60
    sta $2108
    ldy #0
    sty a:$0035
    sty stage
    rtl

tick:
    jsl $048000
    jsr $924a
    jmp (.loword(actions),x)
actions:
    .addr call, waitCall, summon, reply, finish
call:
    ldy #86
    jsl $0089ac
    inc phase
    jmp .loword(draw)
waitCall:
    lda message
    cmp #$83
    bne @draw
    lda $47
    bpl @draw
    inc phase
    stz timer
@draw:
    jmp .loword(draw)
summon:
    jsl animate
    bpl @draw
    inc phase
@draw:
    jmp .loword(draw)
reply:
    lda message
    bne @draw
    inc phase
    stz timer
    lda #$84
    jsl $0485a1
@draw:
    jmp .loword(draw)
finish:
    jsl $04997c
draw:
    jsl $01cbe0
    lda dragon
    bmi face
    rtl
face:
    lda stage
    cmp $03
    beq @pose
    lda dragon
    lsr
    bcs @pose
    lda frame
    and #15
    bne @pose
    lda frame
    and #32
    bne @down
    dec bodyY
    bra @pose
@down:
    inc bodyY
@pose:
    ldy bodyY
    sty a:$0035
    lda #0
    xba
    lda dragon
    and #3
    asl
    pha
    lda frame
    and #16
    bne @select
    pla
    inc
    pha
@select:
    pla
    asl
    tax
    rep #$20
    lda f:faceFrames,x
    sta $00
    sep #$20
    lda #4
    sta $02
    ldy #56
    sty $0a
    ldy #80
    sty $0c
    stz $03
    jsl $00849c
    lda dragon
    and #3
    bne horns
    lda frame
    lsr
    bcc @done
    ldy skyY
    sty a:$0035
    lda #4
    jsl $13eb47
@done:
    rtl
horns:
    ldx #0
@part:
    rep #$20
    ; Read the pose address, bank, y and x in cartridge order.
    lda f:attachments,x
    sta $00
    inx
    inx
    lda f:attachments,x
    sta $02
    inx
    inx
    lda f:attachments,x
    sta $0a
    inx
    inx
    lda f:attachments,x
    sta $0c
    inx
    inx
    sep #$20
    phx
    lda stage
    cmp #3
    bne @draw
    lda age
    cmp #32
    bcs @draw
    eor #255
    rep #$20
    and #31
    clc
    adc $0a
    sta $0a
    sep #$20
@draw:
    stz $03
    jsl $00849c
    plx
    cpx #24
    bcc @part
    ldy #$200
    sty $00
    stz $02
    lda #4
    sta $04
    ldy #$9a
    lda frame
    and #4
    bne @dim
    ldx #$7fff
    stx $06
    bra @glow
@dim:
    rep #$20
    lda $08e89e
    sta $06
    sep #$20
@glow:
    jsl $0495a3
    inc $0715
    rtl
.assert * = faceFrames, error, "dragon sprite dispatch"

; Face pointers and attachments come from pack_dragons in story.c.
.org $04b558
animate:
    lda #0
    xba
    lda stage
    asl
    tax
    jmp (.loword(stages),x)
stages:
    .addr darken, beam, flashes, reveal, brighten
darken:
    lda message
    beq @dispatch
    sta savedText
    stz message
@dispatch:
    lda age
    beq @fade
    cmp #1
    beq @hide
    cmp #2
    beq @column
    cmp #3
    beq @colors
    cmp #4
    beq @streaks
    cmp #48
    bcc @wait
    jmp .loword(startBeam)
@wait:
    jmp .loword(advance)
@fade:
    lda timer
    cmp #48
    bcs @wait
    jsr .loword(fadeSky)
    inc timer
    jmp .loword(hold)
@hide:
    lda #$15
    sta layers
    lda #1
    sta $2105
    jmp .loword(advance)
@column:
    jsl $01b6ac
    wishMap $4000
    ldy #$de9f
    lda dragon
    and #15
    beq @load
    ldy #$eb4b
@load:
    lda #4
    jsl $048353
    jmp .loword(advance)
@colors:
    jsl $01b6ed
    stz skyY
    lda #4
    sta $124a
    sta a:$0033
    rep #$20
    ldx #30
@copy:
    lda $08e684,x
    sta f:$040280,x
    dex
    dex
    bpl @copy
    sep #$20
    bra advance
@streaks:
    wishMap $8000
    ldy #$df67
    lda #4
    jsl $048353
    jsl $01b700
    rep #$20
    lda #$6400
    sta $0801,x
    lda #$800
    sta $0806,x
    sep #$20
    bra advance
startBeam:
    lda #$6a
    sta $2107
    lda #$64
    sta $2108
    ldy #312
    sty bodyY
    jsl $01b6bf
    inc $0715
    inc stage
    stz age
    lda #8
    jsl $0485b6
    jmp .loword(busy)
advance:
    inc age
hold:
    jmp .loword(busy)

; Retain the fractional part while closing 1/16 of the distance.
beam:
    lda #$17
    sta layers
    lda #$77
    sta $210b
    stz message
    rep #$20
    lda skyY
    sec
    sbc #16
    sta skyY
    sep #$20
    lda age
    cmp #2
    bcs @hover
    ldy bodyY
    cpy #512
    bcs @hover
    rep #$20
    lda #512
    sec
    sbc bodyY
    .repeat 4
    asl
    .endrepeat
    clc
    adc bodyY-1
    sta bodyY-1
    sep #$20
    lda bodyY+1
    adc #0
    sta bodyY+1
    lda age
    bne @cycle
    jsl clearColumn
    jsl $01b67a
    inc age
@cycle:
    jsr .loword(rotate)
    jmp .loword(busy)
@hover:
    inc age
    lda age
    cmp #64
    bcc @bob
    inc stage
    stz age
    lda #$88
    jsl $0485b6
    lda #14
    jsl $0485b6
    bra @cycle
@bob:
    lda age
    and #7
    bne @cycle
    lda age
    and #16
    bne @down
    rep #$20
    dec bodyY
    sep #$20
    bra @cycle
@down:
    rep #$20
    inc bodyY
    sep #$20
    bra @cycle

flashes:
    lda #$16
    sta layers
    lda age
    cmp #64
    bcs @save
    sta $03
    jsl $049576
    inc age
    bra @done
@save:
    lda #2
    sta $2130
    lda #$83
    sta $2131
    lda #255
    sta $2132
    ldx #0
    rep #$20
@copy:
    lda f:$040300,x
    sta f:$040380,x
    lda #0
    sta f:$040300,x
    inx
    inx
    cpx #128
    bcc @copy
    sep #$20
    inc $0715
    lda #$68
    sta $2107
    ldy #0
    ldy #$fffa
    sty bodyY
    ldy #4
    sty skyY
    inc stage
    stz age
@done:
    jmp .loword(busy)
reveal:
    lda dragon
    ora #$80
    sta dragon
    lda age
    beq body
    cmp #1
    beq uploadBody
    cmp #2
    bne @wait
    jmp .loword(ground)
@wait:
    cmp #32
    bcs restoreColors
nextReveal:
    inc age
endReveal:
    jmp .loword(busy)
uploadBody:
    jsl $01b6ed
    jmp .loword(nextReveal)
restoreColors:
    ldy #$e784
    sty $00
    lda #8
    sta $02
    lda dragon
    and #$7f
    beq @load
    ldy #$e884
    sty $00
    lda #8
    sta $02
@load:
    rep #$20
    ldy #94
@copy:
    tyx
    lda [$00],y
    sta f:$040280,x
    dey
    dey
    bpl @copy
    sep #$20
    inc $0715
    jsl $01b700
    rep #$20
    lda #$6400
    sta $0801,x
    lda #$800
    sta $0806,x
    sep #$20
    inc stage
    stz age
    bra endReveal
body:
    jsl $01b6ac
    wishMap $4000
    lda dragon
    and #$7f
    bne @porunga
    ldy #$e2cf
    lda #4
    bra @load
@porunga:
    ldy #10
    sty bodyY
    ldy #$e4b1
    lda #4
@load:
    jsl $048353
    jsl $01b6bf
advanceMap:
    jmp .loword(nextReveal)
ground:
    wishMap $8000
    lda dragon
    and #$7f
    bne @namek
    ldy #$e40d
    lda #4
    bra @load
@namek:
    ldy #$e674
    lda #4
@load:
    jsl $048353
    bra advanceMap

brighten:
    lda #$17
    sta layers
    lda #$55
    sta $210b
    lda age
    cmp #32
    bcs @wait
    eor #255
    sta $2132
    ldy #$200
    sty $00
    stz $02
    lda #1
    sta $04
    ldy #$100
@restore:
    tyx
    rep #$20
    lda f:$040280,x
    sta $06
    sep #$20
    jsl $0495a3
    iny
    iny
    cpy #$180
    bcc @restore
    inc $0715
    inc age
    bra busy
@wait:
    inc age
    lda age
    cmp #96
    bcc busy
    ldy #$ffff
    sty stage
    bra resume
busy:
    lda #0
    rtl
resume:
    lda savedText
    sta message
    lda #255
    rtl

clearColumn:
    rep #$20
    ldx #$e2
    ldy #0
@tile:
    lda #$2801
    sta $7e3000,x
    inx
    inx
    iny
    cpy #11
    bcc @tile
    ldy #0
    txa
    clc
    adc #42
    tax
    cpx #$6e2
    bcc @tile
    sep #$20
    rtl
fadeSky:
    ldy #$200
    sty $00
    stz $02
    lda #1
    sta $04
    ldy #0
    sty $06
    ldy #128
@color:
    jsl $0495a3
    iny
    iny
    cpy #160
    bcc @color
    lda dragon
    beq @done
    rep #$20
    lda $0282
    sta $02be
    sep #$20
@done:
    inc $0715
    rts
rotate:
    lda frame
    and #3
    bne @done
    rep #$20
    lda $0286
    sta $0280
    lda $0284
    sta $0286
    lda $0282
    sta $0284
    lda $0280
    sta $0282
    stz $0280
    sep #$20
    inc $0715
@done:
    rts
.assert * = $04b906, error, "dragon animation"
.endscope
