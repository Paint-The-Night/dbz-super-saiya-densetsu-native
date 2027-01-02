; Scene 18. The summoning itself is shared with Shenron in wishes.s.
.segment "CAPSULE_DESCENT"
.org $04cdbf
.scope NamekWishes
.a8
.i16
phase = $1220
timer = $1221
dragon = $122a
choice = $122e
shake = $1230
flash = $1232
confirmed = $123a
message = $071b
fade = $0716
layers = $212c
palette = $0200
savedSky = $7f0000
frame = $4f

skin:
    .word $52db,$4658,$3aaf
begin:
    lda #1
    sta dragon
    jsl $049677
    jsl $04b2a9
    ldx #62
    rep #$20
    .a16
:   lda palette+$80,x
    sta savedSky,x
    dex
    dex
    bpl :-
    sep #$20
    .a8
    stz shake
    stz flash
    rtl

landing:
    jsl $04990b
    jsl $049b99
    lda #3
    jsl $049ca9
    lda #9
    jsl $0496fa
    lda #9
    jsl $0497b1
    ldy #$eb84
    lda #8
    ldx #$800
    jsl $049ef2
    stz confirmed
    lda #7
    ora #$80
    sta dragon
    jsl $049add
    rep #$20
    .a16
    .repeat 3, i
        lda f:skin+2*i
        sta palette+$1aa+2*i
    .endrepeat
    sep #$20
    .a8
    inc $0715
    rts

vegeta:
    jsl $04990b
    ldy #$83fa
    lda #9
    ldx #$3000
    jsl $049ef2
    stz $01bc
    lda #4
    sta $01e7
    jsl $06ead4
    jsl $06eb52
    jsl $01b6ac
    jsl $01b6bf
    lda #1
    sta a:$0061
    jsl $01b61e
    lda #$20
    sta $0d66
    jsl $01b72b
    jsl $01b67a
    jsl $008324
    lda #$15
    sta $0ea3
    jsl $01f4a2
    jsl $008324
    jsl $049add
    rts

tick:
    jsl $048000
    jsr $924a
    jmp (.loword(actions),x)
actions:
    .addr opening,waitOpening,summon,firstWish,appear,waitChoice,openMenu,menu
    .addr closeMenu,finalWish,transfer,settle,waitLanding,explain,waitVegeta
    .addr resume,pause,rise,depart,finish
opening:
    ldy #172
    jsl $0089ac
    inc phase
    jmp .loword(draw)
waitOpening:
    lda message
    cmp #$83
    bne :+
    lda $47
    bpl :+
    inc phase
    stz timer
:   jmp .loword(draw)
summon:
    jsl $04b558
    bpl :+
    inc phase
:   jmp .loword(draw)

; Suspend the message after the tenth character during the first flash.
firstWish:
    lda flash
    cmp #1
    beq @hold
    lda message
    bne @check
    lda #0
    jsl $039b7f
    lda $0170,x
    and $11
    beq :+
    ldy #174
    jsl $0089ac
    inc phase
    inc phase
:   inc phase
    stz timer
    jsl $04b884
@check:
    lda flash
    bne @draw
    lda message
    cmp #$81
    bne @draw
    lda $071e
    cmp #10
    bne @draw
    lda message
    sta choice
    stz message
    inc flash
@draw:
    jmp .loword(draw)
@hold:
    inc timer
    lda timer
    cmp #160
    bcs @restore
    cmp #128
    bcs @normal
    cmp #112
    bcc @normal
    and #4
    bne @normal
    lda #4
    sta layers
    stz $2121
    lda #$ff
    sta $2122
    sta $2122
    jmp .loword(draw)
@restore:
    lda choice
    sta message
    inc flash
@normal:
    lda #$17
    sta layers
    stz $2121
    lda #0
    sta $2122
    sta $2122
    jmp .loword(draw)

; Oscillate three times before completing the transition.
appear:
    lda timer
    cmp #160
    bcc @shake
    inc phase
    ldy #173
    jsl $0089ac
@shake:
    lda shake
    cmp #6
    bcs @advance
    lsr
    bcs @back
    inc timer
    lda timer
    cmp #56
    bcc @show
    inc shake
    bra @show
@back:
    dec timer
    lda timer
    cmp #49
    bcs @show
    inc shake
    bra @show
@advance:
    inc timer
@show:
    lda timer
    cmp #1
    beq :+
    jsr .loword(transition)
    jmp .loword(draw)
:   jsl $01b67a
    jmp .loword(draw)
waitChoice:
    lda message
    bne :+
    lda phase
    clc
    adc #5
    sta phase
    lda #$81
    sta fade
:   jmp .loword(draw)
openMenu:
    lda message
    cmp #$83
    bne :+
    stz message
    inc phase
    stz choice
:   jmp .loword(draw)
menu:
    lda $47
    bmi @accept
    lda $48
    and #4
    bne @toggle
    lda $48
    and #8
    bne @toggle
    lda frame
    and #7
    bne @draw
    bra @blink
@toggle:
    inc choice
    lda #1
    jsl $0485b6
@blink:
    jsr .loword(cursor)
    jsl $01b67a
@draw:
    jmp .loword(draw)
@accept:
    jsr .loword(grant)
    inc phase
    jmp .loword(draw)
closeMenu:
    jsr .loword(done)
    jsr .loword(done)
    bpl :+
    inc phase
    stz timer
    lda #$83
    sta message
    lda #$80
    sta $47
    stz flash
:   jmp .loword(draw)

finalWish:
    lda flash
    cmp #64
    bcs @leave
    inc flash
    lda flash
    cmp #64
    beq @restore
    cmp #1
    beq @hold
    cmp #32
    bcc @draw
    and #4
    beq @normal
    lda #4
    sta layers
    stz $2121
    lda #$ff
    sta $2122
    sta $2122
    bra @draw
@normal:
    lda #$17
    sta layers
    stz $2121
    lda #0
    sta $2122
    sta $2122
    bra @draw
@leave:
    lda timer
    cmp #160
    bcs @wait
    inc timer
    jsr .loword(transition)
    bra @draw
@wait:
    lda message
    bne @draw
    inc phase
    lda #$81
    sta fade
@draw:
    jmp .loword(draw)
@hold:
    lda message
    sta choice
    stz message
    bra @draw
@restore:
    lda choice
    sta message
    bra @normal

.macro wishTransfer setup, reset
    jsl $008282
    jsl $008299
    stz a:$0055
    jsl $0086a0
    stz $0800
    jsr .loword(setup)
    inc phase
    .if reset
        stz $1671
    .endif
    jsl $008275
    jsl $00828f
    rtl
.endmacro

transfer:
    lda fade
    bne :+
    lda $24
    and #$7f
    sta $24
    wishTransfer landing,0
:   jmp .loword(draw)
settle:
    inc timer
    lda timer
    cmp #32
    bcc :+
    ldy #175
    jsl $0089ac
    inc phase
:   jmp .loword(drawLanding)
waitLanding:
    lda message
    beq @skip
    cmp #$83
    bne @check
    lda $47
    bpl @check
    inc confirmed
    lda #5
    jsl $04a45e
    lda #7
    jsl $039b7f
    lda $0170,x
    and $11
    beq @check
    wishTransfer vegeta,0
@skip:
    lda #$13
    sta layers
    lda phase
    clc
    adc #4
    sta phase
    stz timer
@check:
    lda confirmed
    bne :+
    lda message
    cmp #$83
    bne :+
    jsr .loword(portrait)
:   jmp .loword(drawLanding)
explain:
    ldy #176
    jsl $0089ac
    inc phase
    jmp .loword(drawVegeta)
waitVegeta:
    lda message
    bne :+
    inc phase
:   jmp .loword(drawVegeta)
resume:
    wishTransfer landing,1
    jmp .loword(draw)
pause:
    inc timer
    lda timer
    cmp #32
    bcc :+
    inc phase
    stz $1671
    stz timer
:   jmp .loword(drawLanding)
rise:
    lda #$90
    jsl $04a45e
    lda $01bc
    cmp #$e1
    bne :+
    inc timer
    lda timer
    cmp #32
    bcc :+
    inc phase
    lda #1
    sta $0d59
    lda #15
    jsl $0485b6
:   jmp .loword(drawLanding)
depart:
    lda #$82
    jsl $04a45e
    ldy $01a4
    bpl :+
    inc phase
    stz timer
    lda #$8f
    jsl $0485b6
:   jmp .loword(drawLanding)
finish:
    jsl $04997c
    jmp .loword(drawLanding)

draw:
    jsl $01cbe0
    jsl $04b441
    jsl $01c987
    jsl $0098d5
    rtl
drawLanding:
    jsl $01822b
    jsl $049b7b
    jsl $06ebc1
    ldy #144
    ldx #128
    jsl $04c583
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    rtl
drawVegeta:
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    jsl $01f91f
    rtl

; Mosaic the dragon, swap the two backgrounds, then restore the sky.
transition:
    lda timer
    cmp #48
    bcs :+
    rts
:   cmp #64
    beq @hide
    bcs @background
    cmp #50
    bcc @set
    lda dragon
    and #$7f
    sta dragon
    bra @mosaic
@set:
    lda dragon
    ora #$80
    sta dragon
@mosaic:
    lda timer
    and #15
    beq :+
    asl
    asl
    asl
    asl
    ora #1
    sta $2106
:   rts
@hide:
    lda #6
    sta layers
@background:
    lda timer
    cmp #80
    beq @black
    cmp #81
    beq @swap
    bcs @sky
    rts
@swap:
    lda #$60
    sta $2108
    lda #$64
    sta $2107
    lda #$35
    sta $210b
    lda #7
    sta layers
    stz $2106
    rts
@black:
    ldx #30
:   rep #$20
    .a16
    stz palette+$80,x
    dex
    dex
    bpl :-
    stz palette+$be
    sep #$20
    .a8
    inc $0715
    ldy #4
    sty $1210
    ldy #4
    sty $1214
    ldy #16
    sty $124a
    sty a:$0033
    ldy #$ffec
    sty $124c
    rts
@sky:
    lda timer
    cmp #128
    bcc @end
    ldy #palette
    sty $00
    stz $02
    lda #1
    sta $04
    ldy #$80
    ldx #0
@color:
    phx
    rep #$20
    .a16
    lda savedSky,x
    sta $06
    sep #$20
    .a8
    jsl $0495a3
    plx
    inx
    inx
    iny
    iny
    cpy #$a0
    bcc @color
    rep #$20
    .a16
    lda palette+$82
    sta palette+$be
    sep #$20
    .a8
    inc $0715
@end:
    rts

cursor:
    rep #$20
    .a16
    lda choice
    and #1
    asl
    tax
    lda f:rows,x
    tax
    phx
    lda timer
    and #1
    asl
    tax
    lda f:arrows,x
    plx
    sta $7e3000,x
    lda choice
    eor #$ffff
    and #1
    asl
    tax
    lda f:rows,x
    tax
    lda f:empty
    sta $7e3000,x
    sep #$20
    .a8
    inc timer
    rts
rows:   .word $03a6,$04a6
arrows: .word $2927,$2928
empty:  .word $2401
grant:
    lda $01b2
    beq :+
:   lda #0
    xba
    lda $01b2
    asl
    tax
    lda choice
    lsr
    bcs @second
    lda #150
    sta $7e2ba1,x
    lda #15
    bra @store
@second:
    lda #20
@store:
    sta $0100,x
    inc $01b2
    rts
done:
    lda #$ff
    rts
portrait:
    lda #60
    jsl $13eb47
    rts
.assert * = $04d39b, error, "Namek wish scene length"
.endscope
