; Nappa and Vegeta, from the falling pods to the flight over Earth.
.segment "SHIP_APPROACH"
.org $04aa32
.a8
.i16
.scope SaiyanArrival
phase = $1220
timer = $1221
hover = $1222
frame = $4f
message = $071b
fade = $0716
layers = $212c
flightPhase = $122a
drift = $122b
vegetaX = $122c
vegetaY = $122e
nappaX = $1230
nappaY = $1232
groundY = $1250
skyY = $1254

begin:
    jsl $049d63
    bmi @done
    jsl $049904
    jsl $049677
    stz $01e7
    ldx #7
    jsl $05990f
    jsl $059a4a
    stz $01a1
    lda #5
    sta $01a0
    jsl $00877e
    jsl $008921
    inc $0715
    jsl $008324
    lda #15
    jsl $0485b6
    jsl $048514
    lda #1
    jsl $049874
    ldy #0
    sty a:$0033
    sty a:$0035
    ldy #$ff38
    sty groundY
    lda #2
    jsl $049259
    jsl $049add
    lda #$1c
    sta layers
    ldx #0
@delay:
    inx
    cpx #$c000
    bne @delay
    lda #16
    jsl $0485b6
@done:
    rtl

rockyField:
    jsl $04990b
    stz $2127
    stz $2124
    stz $2125
    jsl $049b99
    rep #$20
    ldx #6
@soil:
    lda f:$04b096,x
    sta $0298,x
    dex
    dex
    bpl @soil
    sep #$20
    inc $0715
    lda #3
    jsl $0496fa
    lda #2
    jsl $049874
    ldx #2
    jsl $049ae0
    rts
prepareZoom:
    lda #11
    sta $121b
    lda #$80
    sta $121c
    lda #12
    jsl $048eba
    lda #$41
    sta fade
    stz $29
    stz timer
    rts
prepareFlight:
    jsl $04990b
    jsl $0090c1
    ldx #7
    jsl $05990f
    jsl $059a4a
    jsl $049add
    inc $0715
    jsl $008324
    lda #2
    jsl $049ddb
    ldx #511
@copy:
    lda $7f6000,x
    sta $7e7c00,x
    txa
    and #3
    cmp #3
    bne @next
    lda $7e7c00,x
    ora #$33
    sta $7e7c00,x
@next:
    dex
    bpl @copy
    sep #$20
    lda #1
    jsl $049ddb
    lda #$1d
    sta layers
    ldy #$ffb0
    sty groundY
    ldy #272
    sty skyY
    ldy #0
    sty flightPhase
    ldy #288
    sty vegetaX
    ldy #88
    sty vegetaY
    ldy #320
    sty nappaX
    ldy #56
    sty nappaY
    jsl $01b61e
    jsl $01b67a
    jsl $008324
    rts

.macro changeView setup
    jsl $008282
    jsl $008299
    stz a:$0055
    jsl $0086a0
    stz $0800
    jsr .loword(setup)
    inc phase
    jsl $008275
    jsl $00828f
    rtl
.endmacro
tick:
    jsl $048000
    jsr $924a
    jmp (.loword(actions),x)
actions:
    .addr descent, landed, zoom, fly
descent:
    rep #$20
    lda groundY
    cmp #$ffa0
    bcs impact
    inc $1004
    inc $1004
    inc $100a
    inc $100a
    dec $1002
    dec $1008
    .repeat 4
    inc skyY
    .endrepeat
    lda skyY
    cmp #200
    bcc @draw
    lda groundY
    clc
    adc #6
    sta groundY
    sep #$20
    ldy #$6000
    sty $00
    lda #$7e
    sta $02
    ldy #$1000
    jsr .loword(shorten)
    bpl @second
    iny
    iny
    jsr .loword(shorten)
@second:
    ldy #$1400
    jsr .loword(shorten)
    bpl @draw
    iny
    iny
    jsr .loword(shorten)
@draw:
    sep #$20
    jsl $039158
    rtl
impact:
    sep #$20
    lda timer
    cmp #64
    bcs @land
    sta $03
    jsl $049576
    ldy #0
    jsl $0495a3
    inc timer
    rtl
@land:
    changeView rockyField
landed:
    lda hover
    cmp #96
    bcs @rise
    inc hover
    cmp #64
    bcs @bob
    bra @pods
@rise:
    lda hover
    bmi @bob
    lda $1675
    cmp #104
    bcc @bob
    bne @lift
    ldy #68
    jsl $0089ac
    inc timer
    lda #$80
    sta hover
@lift:
    lda frame
    lsr
    bcc @bob
    dec $1675
    dec $167c
@bob:
    jsr .loword(bob)
    jsl $049b7b
@pods:
    jsl $039158
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    lda message
    bne @done
    lda timer
    bne @wait
@done:
    rtl
@wait:
    lda timer
    cmp #32
    bcs @transition
    cmp #31
    bcc @next
    lda #$81
    sta fade
@next:
    inc timer
    lda #$13
    sta layers
@return:
    rtl
@transition:
    lda fade
    bne @return
    lda $24
    and #$7f
    sta $24
    changeView prepareZoom
bob:
    lda hover
    bpl @done
    and #$7f
    cmp #32
    bcc @delay
    lda frame
    and #15
    bne @done
    lda frame
    and #32
    bne @up
    inc $1675
    lda frame
    and #16
    bne @done
    dec $167c
    rts
@up:
    dec $1675
    lda frame
    and #16
    bne @done
    inc $167c
@done:
    rts
@delay:
    inc hover
    rts
zoom:
    jsl project
    cmp #0
    beq @done
    lda timer
    bne @wait
    lda #$81
    sta fade
    inc timer
@done:
    rtl
@wait:
    lda fade
    bne @done
    lda $24
    and #$7f
    sta $24
    changeView prepareFlight
.assert * = $04ad48, error, "arrival phases"

.macro drawFighter sheet, bank, posX, posY
    ldy #sheet
    sty $00
    lda #bank
    sta $02
    ldy posY
    sty $0a
    ldy posX
    sty $0c
    lda #64
    sta $03
    jsl $00849c
.endmacro
fly:
    rep #$20
    dec $124e
    dec $124e
    dec $1252
    sep #$20
    lda #0
    xba
    lda flightPhase
    asl
    tax
    jsr (.loword(flightActions),x)
    jsl $01cbe0
    drawFighter $6000,$7f,vegetaX,vegetaY
    drawFighter $7c00,$7e,nappaX,nappaY
    rtl
flightActions:
    .addr enter, talk, depart, finish
enter:
    jsr .loword(formation)
    lda fade
    bne @done
    ldy #122
    jsl $0089ac
    inc flightPhase
@done:
    rts
talk:
    lda message
    bne @move
    inc flightPhase
    lda #15
    jsl $0485b6
    lda #$1c
    sta layers
@move:
    jsr .loword(formation)
    rts
depart:
    jsr .loword(forward)
    jsr .loword(forward)
    ldy vegetaX
    bpl @done
    cpy #$ffc0
    bcs @done
    inc flightPhase
    lda #$8f
    jsl $0485b6
@done:
    rts
finish:
    jsr .loword(forward)
    jsr .loword(forward)
    jsl $04997c
    rts

; The pair drift apart and together once Vegeta crosses x=104.
formation:
    lda drift
    bmi @hover
    ldy vegetaX
    cpy #104
    bcs @enter
    lda drift
    ora #$80
    sta drift
    rts
@enter:
    jmp .loword(forward)
@hover:
    lda frame
    and #31
    bne @move
    inc drift
    lda drift
    and #$f1
    sta drift
@move:
    lda drift
    lsr
    bcs @apart
    lda frame
    and #7
    bne @vertical
    rep #$20
    inc vegetaX
    dec nappaX
    bra @height
@apart:
.a8
    lda frame
    and #7
    bne @vertical
    rep #$20
    dec vegetaX
    inc nappaX
@height:
    sep #$20
@vertical:
    lda frame
    and #32
    bne @second
    lda frame
    and #15
    bne @second
    lda frame
    and #16
    bne @down
    rep #$20
    dec vegetaY
    bra @second
@down:
    rep #$20
    inc vegetaY
@second:
    sep #$20
    lda frame
    clc
    adc #8
    sta $00
    and #32
    bne @done
    lda $00
    and #15
    bne @done
    lda $00
    and #16
    bne @lower
    rep #$20
    dec nappaY
    bra @done
@lower:
    rep #$20
    inc nappaY
@done:
    sep #$20
    rts
forward:
    rep #$20
    lda vegetaX
    sec
    sbc #4
    sta vegetaX
    lda nappaX
    sec
    sbc #4
    sta nappaX
    sep #$20
    rts
project:
    php
    sep #$20
    jsl advance
    bmi @done
    jsl cameras
    ldy $1202
    cpy #$340
    bcs @draw
    lda $133d
    bne @draw
    lda $1303
    and #15
    beq @normal
    lda #44
    jsl $0485b6
    inc $133d
    bra @draw
@normal:
    lda #15
    jsl $0485b6
    inc $133d
@draw:
    jsl $048d9e
    jsl $048f1e
    inc $0715
    lda #0
@done:
    plp
    rtl
shorten:
    lda [$00],y
    cmp #2
    bcc @next
    sec
    sbc #6
    sta [$00],y
    bpl @done
    lda #1
    sta [$00],y
@done:
    lda #0
    rts
@next:
    lda #1
    sta [$00],y
    lda #255
    rts
initCameras:
    rep #$20
    ldx #0
@copy:
    lda f:$04af16,x
    sta $122a,x
    inx
    inx
    cpx #32
    bcc @copy
    sep #$20
    rtl
.assert * = $04af16, error, "flight phases"

; The two camera records at $04:AF16 are packed from saiyanCameras.
.segment "SAIYAN_CAMERAS"
.org $04af36
cameras:
    ldx #0
@view:
    rep #$20
    lda $122a,x
    sta $1200
    lda $122c,x
    sta $1202
    sta $1204
    lda $122e,x
    sta $1216
    lda $1230,x
    sta $1218
    lda $1232,x
    sta $120e
    lda $1234,x
    sta $1210
    lda $1236,x
    sta $1212
    lda $1238,x
    sta $1214
    sep #$20
    phx
    jsl $0480a9
    plx
    phx
    jsl storeView
    plx
    rep #$20
    txa
    clc
    adc #16
    tax
    sep #$20
    cpx #32
    bcc @view
    rtl

; See advance_approach in field_opening.c.
advance:
    rep #$20
    lda a:$004f
    and #3
    bne @zoom
    lda $122a
    cmp #16
    bcs @zoom
    inc $122a
    bra @zoom
@zoom:
    lda $122c
    bmi @hide
    cmp #96
    beq @hide
    bcc @hide
    sec
    sbc #8
    sta $122c
    cmp #512
    bcs @secondView
    cmp #160
    bne @shrink
    sep #$20
    lda #48
    bra @split
@shrink:
    ldx #$800
@line:
    sep #$20
    lda $7e6000,x
    cmp #2
    bcc @next
    lda $7e6000,x
    dec
    sta $7e6000,x
@next:
    rep #$20
    txa
    clc
    adc #$400
    cmp #$2000
    bcs @secondView
    tax
    bra @line
@hide:
    ldx #30
    rep #$20
@palette:
    lda $0282,x
    sta $0202,x
    dex
    dex
    bpl @palette
    sep #$20
    lda #1
@split:
    sta $7e6800
    sta $7e6c00
    sta $7e7000
    sta $7e7400
    sta $7e7800
    sta $7e7c00
@vegeta:
    rep #$20
@secondView:
    lda $123c
    cmp #48
    bcc @done
    sec
    sbc #7
    sta $123c
    cmp #512
    bcs @pan
    lda frame
    lsr
    bcc @pan
    dec $123a
@pan:
    lda $123e
    cmp #128
    bcs @down
    inc $123e
@down:
    inc $1240
    sep #$20
    lda #0
    rtl
@done:
    sep #$20
    lda #255
    rtl
storeView:
    cpx #0
    bne @lower
    ldx #1
    bra @write
@lower:
    ldx #6
@write:
    rep #$20
    lda $1210
    sta $7e6800,x
    lda $1214
    sta $7e6802,x
    lda $1206
    sta $7e6c00,x
    lda $1208
    sta $7e6c02,x
    lda $120a
    sta $7e7000,x
    lda $120c
    sta $7e7002,x
    lda $1216
    sta $7e7400,x
    lda $1218
    sta $7e7402,x
    sep #$20
    rtl
.assert * = $04b096, error, "split camera size"
.endscope
