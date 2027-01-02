; Scene 15. The five member entries share a zoom curve but have
; individual camera paths. See step_force_camera in story_assets.c.
.segment "SHIP_SHAKE"
.org $04bfc7
.scope Force
.a8
.i16
angle = $1200
scale = $1202
scaleY = $1204
panX = $1210
panY = $1214
pivotX = $1216
pivotY = $1218
phase = $1220
timer = $1221
balls = $122a
frame = $4f
message = $071b
layers = $212c
fade = $0716
entries = $04c0a4

begin:
    jsl $049d63
    bmi @done
    lda #$82
    sta balls
    jsl $049904
    jsl $049677
    jsl $049a7e
    jsl $049569
    jsl $049b99
    lda #3
    jsl $049ca9
    jsl $008324
    lda #3
    jsl $0497b1
    jsl $049add
@done:
    rtl
loadMember:
    lda #0
    xba
    lda phase
    asl
    asl
    tax
    lda f:entries,x
    inx
    phx
    sta $121b
    lda #1
    sta $121c
    lda phase
    cmp #3
    bne @next
    jsl $008299
    jsl $04990b
    jsl $0090c1
    ldy #$4000
    sty $2116
    jsl $0090e6
    jsl $048674
    jsl $00828f
    stz balls
    bra @camera
@next:
    jsl $04871e
    rep #$20
    stz panX
    stz panY
    jsr $8a5f
    stz frame
    stz $121d
    sep #$20
    stz balls
@camera:
    plx
    rep #$20
    lda f:entries,x
    sta scale
    sta scaleY
    inx
    inx
    lda f:entries,x
    sta pivotX
    inx
    inx
    lda f:entries,x
    sta pivotY
    stz timer
    lda $08de86
    sta $0200
    sep #$20
    jsl $0480a9
    jsl $01b61e
    lda #0
    jsl $049259
    ldx #0
    jsl $049ae0
    stz layers
    stz $133d
    stz $1249
    lda #1
    sta $01d0
    rts
.assert * = entries, error, "force camera setup"

.org $04c0d8
loadTeam:
    jsl $04990b
    ldy #$bfa0
    lda #$13
    ldx #$7000
    jsl $049ef2
    ldy #$a6eb
    sty $83
    lda #14
    sta $85
    jsl $00c559
    jsl $00c68c
    ldy #$9000
    sty $00
    lda #$7e
    sta $02
    rep #$20
    ldx #$1ffe
@clear:
    lda #0
    sta $7f0000,x
    dex
    dex
    bpl @clear
    ldy #0
    ldx #0
@row:
    lda [$00],y
    sta $7f0000,x
    inx
    inx
    iny
    iny
    cpy #$1000
    bcs @send
    tya
    and #15
    bne @row
    txa
    clc
    adc #16
    tax
    bra @row
@send:
    sep #$20
    jsl $008711
    jsl $008724
    lda #$80
    sta $0800,x
    rep #$20
    lda #$3000
    sta $0801,x
    lda #0
    sta $0803,x
    lda #$2000
    sta $0806,x
    sep #$20
    lda #$7f
    sta $0805,x
    jsl $008324
    ldy #$b7b6
    lda #9
    ldx #$5000
    jsl $049ef2
    jsl $0090c1
    jsl $01b6ac
    ldy #$4000
    sty $10
    lda #$7e
    sta $12
    lda #4
    sta $18
    ldy #$e83f
    lda #4
    jsl $048353
    jsl $01b6bf
    ldx #62
@background:
    rep #$20
    lda $08e984,x
    sta $0280,x
    dex
    dex
    bpl @background
    ldx #126
@front:
    lda $13e4e2,x
    sta $0380,x
    dex
    dex
    bpl @front
    stz $0200
    sep #$20
    inc $0715
    jsl $049a98
    lda #61
    sta $0d66
    inc $07b4
    jsl $01b72b
    jsl $01b67a
    jsl reflect
    jsl $01b700
    jsl $008324
    lda #7
    jsl $049259
    jsl $049add
    lda #4
    sta layers
    lda #3
    sta $2101
    lda #$60
    sta $2108
    ldy #$fffc
    sty panY
    ldy #$fff4
    sty $124c
    ldy #0
    sty a:$0033
    sty a:$0035
    ldy #105
    jsl $0089ac
    rep #$20
    lda #$2fff
    sta $0200
    sep #$20
    rts

tick:
    jsl $048000
    jsr $924a
    jmp (.loword(actions),x)
actions:
    .addr opening, waitText, pause, fadeField, fly
    .repeat 4
    .addr nextMember, fly
    .endrepeat
    .addr nextTeam, team, fadeField, fly, nextMember
opening:
    ldy #150
    jsl $0089ac
    inc phase
    bra drawField
waitText:
    lda message
    beq @next
    cmp #$82
    bne @draw
    lda $47
    bpl @draw
    lda #7
    jsl $03f021
    bcc @draw
@next:
    inc phase
    stz message
    jsl $049569
@draw:
    bra drawField
pause:
    lda #$13
    sta layers
    jsl $049569
    lda timer
    cmp #64
    bcc @wait
    lda #$a1
    sta fade
    inc phase
@wait:
    inc timer
drawField:
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    jsl $01822b
    ldy #80
    ldx #136
    jsl drawBalls
    rtl
fadeField:
    lda fade
    bne drawField
    lda $24
    and #$7f
    sta $24
nextMember:
    jsl $008282
    jsr .loword(loadMember)
    inc phase
    stz timer
    jsl $008275
    rtl
fly:
    jsl $048974
    jsl $0480a9
    jsl $01cbe0
    rep #$20
    lda $0801,x
    cmp #$2c00
    bne @update
    lda #$5c00
    sta $0801,x
@update:
    sep #$20
    jsr .loword(holdName)
    bmi endFrame
    jsr .loword(zoom)
    tya
    bmi finishFlight
    jsr $924a
    txa
    lsr
    tax
    jmp (.loword(paths),x)
paths:
    .addr opening,pause,guldo,recoome,burter,jeice,ginyu
finishFlight:
    inc phase
    stz pivotX
    stz pivotY
endFrame:
    rtl

guldo:
    rep #$20
    lda #$ffe0
    sta panX
    lda #16
    sta panY
    lda scale
    cmp #288
    bcs @done
    dec pivotX
    inc pivotY
    inc pivotY
@done:
    sep #$20
    rtl

; Recoome and Burter turn in opposite directions as they converge.
.macro converge fromLeft
    .local leavePath, moveY, checkX, ready, increase, done, addX, settled
    rep #$20
    lda #16
    sta panY
    lda angle
    .if fromLeft
    bpl leavePath
    .else
    beq leavePath
    .endif
    ldy #0
    lda pivotY
    bmi moveY
    cmp #128
    bcs checkX
moveY:
    lda pivotY
    clc
    adc #4
    sta pivotY
    iny
checkX:
    lda pivotX
    .if fromLeft
    bmi addX
    cmp #128
    bcs ready
addX:
    lda pivotX
    clc
    adc #4
    .else
    cmp #128
    bcc ready
    lda pivotX
    sec
    sbc #4
    .endif
    sta pivotX
    iny
ready:
    lda scale
    cmp #240
    bcs settled
    cpy #0
    bne settled
    lda angle
    bmi increase
    beq settled
    dec angle
    bra settled
increase:
    inc angle
settled:
    bra done
leavePath:
    .if fromLeft
    lda pivotX
    sec
    sbc #3
    sta pivotX
    .else
    lda pivotY
    sec
    sbc #3
    sta pivotY
    lda pivotX
    clc
    adc #3
    sta pivotX
    .endif
done:
    sep #$20
    rtl
.endmacro
recoome:
    converge 1
burter:
    converge 0
jeice:
    rep #$20
    lda #32
    sta panY
    lda scale
    cmp #224
    bcs @up
    lda pivotX
    bmi @right
    cmp #120
    bcs @done
@right:
    lda pivotX
    clc
    adc #4
    sta pivotX
    bra @done
@up:
    lda pivotY
    sec
    sbc #3
    sta pivotY
@done:
    sep #$20
    rtl
ginyu:
    rep #$20
    lda #16
    sta panY
    lda scale
    cmp #224
    bcs @done
    lda angle
    clc
    adc #12
    sta angle
@done:
    sep #$20
    rtl
.assert * = $04c453, error, "team flight paths"

nextTeam:
    jsl $008282
    jsl $008299
    jsr .loword(loadTeam)
    inc phase
    stz timer
    jsl $008275
    jsl $00828f
    rtl
team:
    lda timer
    beq @text
    cmp #2
    bcs @check
    bra @open
@text:
    lda message
    cmp #$83
    beq @open
    jsl $01cbe0
    rtl
@check:
    lda message
    bne @draw
    jsl $04997c
    lda #$80
    sta $1648
    lda #47
    sta $01d8
@draw:
    jsl $01cbe0
    jsr .loword(highlight)
    inc $0715
    .repeat 3, i
    lda #(i+1)
    jsl $13eb47
    .endrepeat
    rtl
@open:
    lda timer
    bne @show
    inc timer
    bra @draw
@show:
    lda #$17
    sta layers
    inc timer
    bra @draw

; Reflect a single 16 by 16 tile quadrant around both axes.
reflect:
    ldy #0
    sty $00
    ldy #62
    sty $02
    ldy #$7c0
    sty $04
    ldy #$7fe
    sty $06
    ldy #$1c00
    rep #$20
@tile:
    ldx $00
    tya
    sta $7e8000,x
    ldx $02
    tya
    ora #$4000
    sta $7e8000,x
    ldx $06
    ora #$8000
    sta $7e8000,x
    ldx $04
    tya
    ora #$8000
    sta $7e8000,x
    iny
    cpy #$1d00
    bcs @done
    inc $04
    inc $04
    dec $02
    dec $02
    dec $06
    dec $06
    inc $00
    inc $00
    lda $00
    and #31
    bne @tile
    lda $00
    clc
    adc #32
    sta $00
    lda $02
    clc
    adc #96
    sta $02
    lda $04
    sec
    sbc #96
    sta $04
    lda $06
    sec
    sbc #32
    sta $06
    bra @tile
@done:
    sep #$20
    rtl
highlight:
    lda frame
    and #6
    xba
    lda #0
    xba
    tax
    jmp (.loword(colors),x)
colors:
    .addr reset, first, second, third
reset:
    ldy $0200
    sty $02e6
    rts
first:
    ldy #$6bff
    sty $02e2
    rts
second:
    ldy $0200
    sty $02e2
    ldy #$6bff
    sty $02e4
    rts
third:
    ldy $0200
    sty $02e4
    ldy #$6bff
    sty $02e6
    rts

drawBalls:
    php
    rep #$20
    tya
    sec
    sbc #16
    sta $122c
    txa
    sec
    sbc #8
    sta $122e
    sep #$20
    lda #0
    xba
    lda balls
    bpl @done
    and #7
    beq @done
    asl
    sta $1230
    stz $1231
    ldx #0
@ball:
    phx
    rep #$20
    lda f:offsets,x
    and #255
    clc
    adc $122c
    tay
    lda f:offsets,x
    xba
    and #255
    clc
    adc $122e
    tax
    sep #$20
    jsr .loword(drawBall)
    plx
    inx
    inx
    cpx $1230
    bcc @ball
@done:
    plp
    rtl
offsets:
    .byte 12,4, 24,8, 21,1, 6,8, 0,0, 7,1, 17,7
drawBall:
    sty $0a
    stx $0c
    ldy a:$0033
    phy
    ldy a:$0035
    phy
    lda $25
    cmp #7
    bne @draw
    ldy #0
    sty a:$0033
    sty a:$0035
@draw:
    ldy #.loword(ball)
    sty $00
    lda #4
    sta $02
    lda #8
    sta $03
    jsl $00849c
    ply
    sty a:$0035
    ply
    sty a:$0033
    rts
ball:
    .byte 0,0,$5a,$f3,0,$80

zoom:
    rep #$20
    lda scale
    bmi @finished
    beq @finished
    lda #$c678
    sta $00
    lda #4
    sta $02
    lda scale
    cmp #256
    bcs @step
    cmp #240
    bcc @step
    lda frame
    lsr
    bcs @check
@step:
    jsr $8c50
@check:
    lda scale
    bmi @finished
    ldy #0
    bra @cue
@finished:
    stz scale
    stz scaleY
    ldy #$ffff
@cue:
    sep #$20
    phy
    ldy scale
    cpy #248
    bcs @done
    lda $133d
    bne @done
    lda #15
    jsl $0485b6
    inc $133d
@done:
    ply
    rts
.assert * = $04c678, error, "force team pose"

; The zoom directory and curve come from pack_force_cameras.
.org $04c69d
holdName:
    lda $1249
    beq @lines
    stz message
    stz $1249
@lines:
    ldy scale
    cpy #32
    bcc @check
    jsl $048f1e
@check:
    ldy scale
    cpy #224
    beq @hold
    lda #0
    rts
@hold:
    ldy timer
    beq @name
    cpy #64
    bcs @release
    lda message
    cmp #$83
    bne @shake
    inc $1249
@shake:
    jsl $04a187
    bra @wait
@name:
    lda #0
    xba
    lda phase
    lsr
    tax
    lda f:names,x
    tay
    jsl $0089ac
    lda #$f0
    sta $62
@wait:
    rep #$20
    inc timer
    sep #$20
    inc $0715
    lda #$ff
    rts
@release:
    stz $420c
    jsl $04a1be
    dec scale
    dec scaleY
    inc $0715
    lda #$ff
    rts
names:
    .byte 0,0,197,198,199,200,201
.assert * = $04c715, error, "force name hold"
.endscope
