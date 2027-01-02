.setcpu "65816"
.smart

; Shared launch routines. The two star fields move at a 2:1 ratio.
.segment "SHIP_PAN"
.org $04babe
.a8
.i16
cruiseLeft:
    rep #$20
.a16
    lda $1210
    sec
    sbc #4
    sta $1210
    lda $124a
    sec
    sbc #2
    sta $124a
    sep #$20
.a8
    rtl
.assert * = $04bad7, error, "cruise size changed"

.segment "STAR_FADE"
.org $04baf9
fadeToStars:
    ldy #$0200
    sty $00
    stz $02
    lda #2
    sta $04
    ldy #$80
@color:
    rep #$20
.a16
    tya
    and #$7f
    tax
    lda f:$13e582,x
    sta $06
    sep #$20
.a8
    jsl $0495a3
    iny
    iny
    cpy #$100
    bcc @color
    inc $0715
    rtl
.assert * = $04bb25, error, "star fade size changed"

.segment "SHIP_SHAKE"
.org $04bb51
shakeLaunchPad:
    rep #$20
.a16
    lda $4f
    lsr
    bcs @left
    lda $124a
    clc
    adc #4
    sta $124a
    bra @done
@left:
    lda $124a
    sec
    sbc #4
    sta $124a
@done:
    sep #$20
.a8
    rtl
.assert * = $04bb71, error, "launch pad shake size changed"

.segment "SHIP_DRAW"
.org $04c8af
drawCapsule:
    jsl selectCapsulePose
    jsl $13eb47
    lda $122c
    cmp #24
    bcc @done
    rep #$20
.a16
    lda #108
    sec
    sbc $124c
    sta $1259
    sep #$20
.a8
    lda #32
    jsl $13eb47
@done:
    rtl
.assert * = $04c8d3, error, "capsule pose table moved"

; The intervening 37 pose IDs come from capsuleSteps in C.
.segment "SHIP_POSE"
.org $04c8f8
selectCapsulePose:
    lda #0
    xba
    lda $122c
    lsr
    tax
    lda f:$04c8d3,x
    rtl
.assert * = $04c905, error, "capsule lookup size changed"

.segment "SKY_FADE"
.org $04c91e
fadeLaunchSky:
    ldy #$0200
    sty $00
    stz $02
    lda #1
    sta $04
    ldy #$80
    rep #$20
.a16
    lda f:$7f0002
    sta $06
    sep #$20
.a8
@color:
    jsl $0495a3
    iny
    iny
    cpy #$a0
    bcc @color
    inc $0715
    rtl
.assert * = $04c945, error, "launch sky fade size changed"

.segment "CAPSULE_LAUNCH"
.org $04d546
prepareCapsule:
    jsl $04b906
    ldy #72
    sty $122c
    ldy #$d200
    sty $83
    lda #10
    sta $85
    jsl $00c559
    lda #$80
    sta $2115
    ldy #$6000
    sty $2116
    jsl $0090e6
    rep #$20
.a16
    ldx #$5e
@palette:
    lda f:$08dd84,x
    sta $0280,x
    dex
    dex
    bpl @palette
    sep #$20
.a8
    inc $0715
    jsl $008324
    lda #$16
    sta $212c
    rtl

tickCapsule:
    jsl $048000
    jsr $924a
    jmp (.loword(capsulePhases),x)
capsulePhases:
    .addr closeHatch, waitOnPad, flyCapsule, waitForReader, leaveOrbit
closeHatch:
    inc $1221
    lda $1221
    cmp #64
    bcc @done
    lda $4f
    and #7
    bne @done
    dec $122c
    lda $122c
    cmp #64
    bcs @done
    ldy #126
    jsl $0089ac
    inc $1220
    lda #48
    sta $122c
    stz $1221
@done:
    jmp .loword(drawLaunch)
waitOnPad:
    inc $1221
    lda $1221
    cmp #64
    bcc @done
    inc $1220
    stz $1221
@done:
    jmp .loword(drawLaunch)
flyCapsule:
    jsl updateLaunch
    jmp .loword(drawLaunch)
waitForReader:
    jsl cruiseLeft
    lda $071b
    bne @done
    inc $1220
    stz $1221
@done:
    jmp .loword(drawLaunch)
leaveOrbit:
    jsl cruiseLeft
    jsl $04997c
drawLaunch:
    jsl $01cbe0
    jsl drawCapsule
    rtl

; Motion changes every 32 ticks. The star map upload advances one
; extra state so that the palette starts changing immediately.
updateLaunch:
    lda $4f
    and #31
    bne @dispatch
    inc $1221
@dispatch:
    lda #0
    xba
    lda $1221
    asl
    tax
    jmp (.loword(launchMotion),x)
launchMotion:
    .addr ignite, liftOff, climb, climb, enterSpace, slowStars, slowStars
    .addr drift, drift, drift, drift, hover, turnLeft, turnLeft, cruise, reachOrbit
ignite:
    jsl shakeLaunchPad
    rep #$20
.a16
    lda $0282
    sta f:$7f0002
    sep #$20
.a8
    stz $133d
    rtl
liftOff:
    lda $133d
    bne climb
    lda #15
    jsl $0485b6
    inc $133d
climb:
    lda $122c
    beq @shake
    dec $122c
@shake:
    jsl shakeLaunchPad
    rep #$20
.a16
    lda #108
    sec
    sbc $124c
    .repeat 6
        lsr
    .endrepeat
    inc
    sta $00
    lda $124c
    bmi @done
    sec
    sbc $00
    sta $124c
    sep #$20
.a8
    ldy $124c
    cmp #16
    bcs @return
@done:
    jsl fadeLaunchSky
@return:
    rtl
enterSpace:
    lda #$55
    sta $210b
    lda #$17
    sta $212c
    jsl $01b700
    rep #$20
.a16
    lda #$0800
    sta $0806,x
    lda #768
    sta $124c
    lsr
    sta $1214
    sep #$20
.a8
    inc $1221
    rtl
slowStars:
    jsl fadeToStars
drift:
    rep #$20
.a16
    lda $124c
    beq @done
    .repeat 5
        lsr
    .endrepeat
    inc
    sta $00
    lda $124c
    sec
    sbc $00
    sta $124c
    lda $1214
    beq @done
    .repeat 6
        lsr
    .endrepeat
    inc
    sta $00
    lda $1214
    sec
    sbc $00
    sta $1214
@done:
    sep #$20
.a8
    rtl
turnLeft:
    rep #$20
    dec $1210
    dec $1210
    dec $124a
    sep #$20
hover:
    rtl
reachOrbit:
    inc $1220
cruise:
    jsl cruiseLeft
    rtl
.assert * = $04d709, error, "capsule flight size changed"
