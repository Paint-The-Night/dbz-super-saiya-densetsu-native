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

; Brighten the full background palette before the stars fade in.
whiteSky:
    ldy #$200
    sty $00
    stz $02
    lda #1
    sta $04
    ldy #128
    ldx #$ffff
    stx $06
@color:
    jsl $0495a3
    iny
    iny
    cpy #256
    bcc @color
    inc $0715
    rts
.assert * = $04baf9, error, "white sky size"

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
    jsl drawSceneGroup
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
    jsl drawSceneGroup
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

; Vertical parallax during the capsule flight.
scrollCapsuleSky:
    rep #$20
    lda $1214
    clc
    adc #4
    sta $1214
    lda $124c
    clc
    adc #2
    sta $124c
    sep #$20
    rts
.assert * = $04c91e, error, "capsule scroll size"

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
    jsl loadShipScenery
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

.segment "SHIP_APPROACH"
.org $04aa08
prepareApproach:
    jsl $01b700
    rep #$20
    lda #$0800
    sta $0806,x
    sep #$20
    jsl loadStarColors
    inc $0715
    jsl $008324
    lda #$55
    sta $210b
    lda #$17
    sta $212c
    ldy #0
    sty $122c
    rtl
.assert * = $04aa32, error, "ship preparation size changed"

.segment "NAMEK_FADE"
.org $04bb25
fadeToNamek:
    ldy #$0200
    sty $00
    stz $02
    lda #2
    sta $04
    ldy #$80
@color:
    rep #$20
    tya
    and #$7f
    tax
    lda f:$7f0000,x
    sta $06
    sep #$20
    jsl $0495a3
    iny
    iny
    cpy #$100
    bcc @color
    inc $0715
    rtl
.assert * = $04bb51, error, "Namek palette size changed"

.segment "CAPSULE_LANDING"
.org $04c715
initLanding:
    jsl loadShipScenery
    jsl prepareApproach
    rtl
loadLandingField:
    jsl $04990b
    jsl $049b99
    lda #4
    jsl $049ca9
    lda #4
    jsl $0497b1
    lda #4
    jsl $049874
    jsl $049add
    rts
tickLanding:
    jsl $048000
    jsr $924a
    jmp (.loword(landingPhases),x)
landingPhases:
    .addr approach, descend, openHatch, awaitNarration, changeScene
    .addr awaitFieldText, startWalking, crossField, awaitField, leaveField
approach:
    jsl cruiseLeft
    inc $1221
    lda $1221
    cmp #32
    bcc @draw
    inc $1220
    stz $1221
    stz $4f
@draw:
    jmp .loword(drawLanding)
descend:
    jsl updateDescent
    lda $1220
    cmp #2
    bcc @draw
    ldy #159
    jsl $0089ac
@draw:
    jmp .loword(drawLanding)
openHatch:
    lda $1221
    cmp #96
    bcc waitHatch
    and #7
    bne waitHatch
    inc $122c
    lda $122c
    cmp #72
    bcs nextLandingPhase
waitHatch:
    inc $1221
    jmp .loword(drawLanding)
nextLandingPhase:
    inc $1220
    stz $1221
    jmp .loword(drawLanding)
awaitNarration:
    lda $071b
    bne waitHatch
    lda #$81
    sta $0716
    bra nextLandingPhase
changeScene:
    lda $0716
    beq @ready
    jmp .loword(drawLanding)
@ready:
    lda a:$0024
    and #$7f
    sta a:$0024
    lda #$ff
    sta $2126
    stz $212e
    jsl $008282
    jsl $008299
    stz a:$0055
    jsl $0086a0
    stz $0800
    jsr .loword(loadLandingField)
    inc $1220
    ldy #160
    jsl $0089ac
    jsl $008275
    jsl $00828f
    rtl
awaitFieldText:
    lda $071b
    bne @draw
    inc $1220
    stz $1221
@draw:
    jmp .loword(drawLandingField)
startWalking:
    lda #$13
    sta $212c
    lda #$90
    jsl $04a45e
    lda $01bc
    cmp #$e1
    beq @pause
    bra finishWalk
@pause:
    lda $1221
    cmp #32
    bcc @wait
    lda #2
    sta $0d59
    inc $1220
    stz $1221
    lda #$0f
    jsl $0485b6
@wait:
    inc $1221
finishWalk:
    bra drawLandingField
crossField:
    lda #$82
    jsl $04a45e
    rep #$20
    lda $01a2
    cmp #$c0
    bcs @draw
    sep #$20
    inc $1220
    lda #$8f
    jsl $0485b6
@draw:
    sep #$20
    bra drawLandingField
awaitField:
    jsl $04997c
    lda $0716
    beq drawLandingField
    lda #$81
    sta $0716
    inc $1220
    bra drawLandingField
leaveField:
    jsl $04997c
    lda a:$0024
    bpl drawLandingField
    lda #0
    sta $121b
    lda #$83
    sta $121c
    lda #0
    sta $121e
drawLandingField:
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    jsl $01822b
    jsl $039158
    lda $01a1
    pha
    stz $01a1
    jsl $06ebc1
    pla
    sta $01a1
    rtl
drawLanding:
    jsl $01cbe0
    jsl drawCapsule
    rtl
.assert * = $04c8af, error, "landing scene size changed"

.segment "CAPSULE_DESCENT"
.org $04c945
lowerShip:
    ldy $124c
    bmi @move
    cpy #108
    bcs @done
@move:
    rep #$20
    inc $124c
    sep #$20
@done:
    rts
updateDescent:
    lda $4f
    and #31
    bne @select
    inc $1221
@select:
    lda #0
    xba
    lda $1221
    asl
    tax
    jmp (.loword(descentMotion),x)
descentMotion:
    .addr clearSkyFlag, approachLeft, approachLeft, easeLeft, pauseShip
    .addr accelerateStars, accelerateStars, accelerateStars, accelerateStars, accelerateStars
    .addr tintStars, swapScenery, lowerFast, lowerFast, lowerSlow, touchDown
clearSkyFlag:
    stz $133d
approachLeft:
    jsl cruiseLeft
    rtl
easeLeft:
    rep #$20
    dec $1210
    dec $1210
    dec $124a
    sep #$20
    rtl
pauseShip:
    rtl
touchDown:
    inc $1220
lowerFast:
    jsr .loword(lowerShip)
lowerSlow:
    jsr .loword(lowerShip)
    ldy $124c
    bmi @fade
    cpy #16
    bcc @fade
    lda $122c
    cmp #64
    bcs @fade
    inc $122c
    cmp #52
    bcc @fade
    lda $4f
    and #2
    bne @up
    rep #$20
    inc $124c
    sep #$20
    bra @fade
@up:
    rep #$20
    dec $124c
    sep #$20
@fade:
    jsl fadeToNamek
    rtl
swapScenery:
    lda $133d
    bne @load
    lda #$0f
    jsl $0485b6
    inc $133d
@load:
    lda #$16
    sta $212c
    lda #$35
    sta $210b
    ldy #$ffe8
    sty $124c
    ldy #0
    sty $124a
    jsl $01b700
    rep #$20
    lda #$8800
    sta $0803,x
    lda #$0800
    sta $0806,x
    sep #$20
    jsl fadeLaunchSky
    rtl
tintStars:
    jsl fadeLaunchSky
accelerateStars:
    rep #$20
    lda $124c
    .repeat 7
        lsr
    .endrepeat
    inc
    sta $00
    lda $124c
    clc
    adc $00
    sta $124c
    lda $1214
    .repeat 6
        lsr
    .endrepeat
    inc
    cmp $00
    bcc @move
    sta $00
@move:
    lda $1214
    clc
    adc $00
    sta $1214
    sep #$20
    rtl
.assert * = $04ca53, error, "descent size changed"

.segment "SHIP_COLORS"
.org $049d4d
loadStarColors:
    rep #$20
    ldx #0
@copy:
    lda f:$13e582,x
    sta $0280,x
    inx
    inx
    cpx #32
    bcc @copy
    sep #$20
    rtl

; A negative result tells the caller that the transfer was deferred.
checkSceneLoad:
    jsr $9240
    lda f:$049d8d,x
    cmp #$ff
    beq @ready
    cmp $1228
    bne @request
    lda $1229
    beq @request
@ready:
    lda #0
    rtl
@request:
    lda f:$049d8d,x
    sta $1228
    lda #$88
    sta $24
    lda #$83
    jsl $0485a1
    rtl
.assert * = $049d8d, error, "scene transfer size changed"

.segment "SHIP_SCENERY"
.org $04b906
loadShipScenery:
    jsl checkSceneLoad
    bpl @load
    rtl
@load:
    jsl $049677
    jsl $049904
    jsl $0090c1
    ldy #$83fa
    lda #9
    ldx #$3000
    jsl $049ef2
    ldy #$e5a2
    lda #$13
    ldx #$5000
    jsl $049ef2
    ldy #$ae64
    lda #$13
    ldx #0
    jsl $049ef2
    ldy #$d3b7
    sty $83
    lda #10
    sta $85
    jsl $00c559
    rep #$20
    ldx #$07fe
@sky:
    lda f:$7e9000,x
    ora #$1000
    sta f:$7e9000,x
    dex
    dex
    bpl @sky
    sep #$20
    lda #$80
    sta $2115
    ldy #$6000
    sty $2116
    jsl $0090e6
    rep #$20
    ldx #$5e
@skyColors:
    lda f:$08de04,x
    sta $0280,x
    dex
    dex
    bpl @skyColors
    ldx #$3e
@shipColors:
    lda f:$13e461,x
    sta $0300,x
    dex
    dex
    bpl @shipColors
    sep #$20
    inc $0715
    jsl $049a98
    lda #$3e
    sta $0d66
    inc $07b4
    jsl $01b72b
    jsl $01b67a
    jsl $008324
    jsl $049cdb
    ldy #$d5d4
    sty $83
    lda #10
    sta $85
    jsl $00c559
    rep #$20
    ldx #$07fe
@namek:
    lda f:$7e9000,x
    ora #$1000
    sta f:$7e8800,x
    dex
    dex
    bpl @namek
    ldx #$5e
@namekColors:
    lda f:$08de84,x
    sta f:$7f0000,x
    dex
    dex
    bpl @namekColors
    ; Both sky inks share the same green during the landing.
    lda f:$7f0002
    sta f:$7f0018
    sep #$20
    jsl $01b6bf
    jsl $008324
    lda #5
    jsl $049259
    lda $121f
    pha
    lda #9
    sta $121f
    jsl $049add
    pla
    sta $121f
    lda #$60
    sta $2108
    ldy #108
    sty $124c
    ldy #0
    sty a:$0033
    sty a:$0035
    rtl
.assert * = $04ba1c, error, "ship scenery size changed"

tickFirstShip:
    jsl $048000
    jsr $924a
    jmp (.loword(firstShipPhases),x)
firstShipPhases:
    .addr beginJourney, readJourney, firstAscent, firstCruise, finishJourney
beginJourney:
    lda #$16
    sta $212c
    lda #48
    sta $122c
    ldy #89
    jsl $0089ac
    inc $1220
    jmp .loword(drawFirstShip)
readJourney:
    lda $071b
    cmp #$83
    bne @draw
    lda $47
    bpl @draw
    inc $1220
    stz $1221
@draw:
    jmp .loword(drawFirstShip)
firstAscent:
    lda $071b
    beq @launch
    sta $122e
    stz $071b
@launch:
    jsl updateLaunch
    lda $1220
    cmp #2
    beq @draw
    lda $122e
    sta $071b
@draw:
    jmp .loword(drawFirstShip)
firstCruise:
    jsl cruiseLeft
    lda $071b
    bne @draw
    inc $1220
    stz $1221
@draw:
    jmp .loword(drawFirstShip)
finishJourney:
    jsl cruiseLeft
    jsl $04997c
drawFirstShip:
    jsl $01cbe0
    jsr .loword(firstShipShadow)
    rtl
firstShipShadow:
    lda #$3a
    jsl drawSceneGroup
    lda $122c
    cmp #24
    bcc @done
    rep #$20
    lda #108
    sec
    sbc $124c
    sta $1259
    sep #$20
    lda #0
    jsl drawSceneGroup
@done:
    rts
.assert * = $04babe, error, "first flight size changed"

.segment "FIRST_LANDING"
.org $04a95e
prepareFirstLanding:
    jsl loadShipScenery
    jsl prepareApproach
    rtl
tickFirstLanding:
    jsl $048000
    jsr $924a
    jmp (.loword(firstLandingPhases),x)
firstLandingPhases:
    .addr cruiseToNamek, waitFirstPage, approachSurface, awaitSecondPage
cruiseToNamek:
    lda $1221
    cmp #32
    bcc @move
    ldy #140
    jsl $0089ac
    inc $1220
@move:
    inc $1221
    jsl cruiseLeft
    bra drawFirstLanding
waitFirstPage:
    lda $071b
    cmp #$82
    bne @move
    lda $47
    bpl @move
    inc $1220
    stz $1221
@move:
    jsl cruiseLeft
    bra drawFirstLanding
approachSurface:
    lda $071b
    beq @move
    sta $122e
    stz $071b
@move:
    jsl updateDescent
    lda $1220
    cmp #2
    beq @draw
    lda $122e
    sta $071b
    stz $1221
@draw:
    bra drawFirstLanding
awaitSecondPage:
    lda $071b
    bne drawFirstLanding
    jsl $04997c
drawFirstLanding:
    jsl $01cbe0
    jsl selectCapsulePose
    cmp #31
    bne @hull
    ldy #$fffe
    sty $1259
@hull:
    lda #59
    jsl drawSceneGroup
    lda $122c
    cmp #24
    bcc @done
    rep #$20
    lda #108
    sec
    sbc $124c
    sta $1259
    sep #$20
    lda #57
    jsl drawSceneGroup
@done:
    rtl
.assert * = $04aa08, error, "first landing size changed"

; Each eight-byte entry gives the sprite list, anchor and drawing flags.
.segment "SCENE_GROUP"
.org $13eb47
drawSceneGroup:
    php
    sep #$20
    rep #$10
    xba
    lda #0
    xba
    rep #$20
    asl
    asl
    asl
    tax
    lda f:$13eb9f,x
    sta $00
    lda f:$13eba2,x
    clc
    adc $1259
    sta $0a
    lda f:$13eba4,x
    clc
    adc $1257
    sta $0c
    sep #$20
    lda f:$13eba1,x
    sta $02
    lda f:$13eba6,x
    sta $03
    lsr
    bcs @alternate
    jsl $0085e9
    ldy #0
    sty $1257
    sty $1259
    plp
    rtl
@alternate:
    jsl $0085ef
    ldy #0
    sty $1257
    sty $1259
    plp
    rtl
.assert * = $13eb9f, error, "sprite group size changed"

; The last fight on Earth ends with Vegeta boarding his pod.
.segment "VEGETA_RETREAT"
.org $04b09e
.a8
.i16
prepareRetreat:
    jsl $049904
    jsl $049677
    jsl $008dac
    jsl $049b99
    jsl $01c715
    jsl $008324
    lda #1
    jsl $049ca9
    lda #2
    jsl $0496fa
    lda #2
    jsl $0497b1
    lda #3
    jsl $049874
    jsl $049add
    rtl
loadKaiPlanet:
    jsl $04990b
    ldx #10
    jsl $049b9c
    lda #2
    jsl $049ca9
    lda #7
    sta $01a0
    jsl $0391fc
    lda #4
    jsl $0496fa
    ldy #0
    sty a:$0033
    sty a:$0035
    lda #$17
    sta $212c
    rts
tickRetreat:
    jsl $048000
    jsr $924a
    jmp (.loword(retreatPhases),x)
retreatPhases:
    .addr faceVegeta, awaitPodCall, lowerPod, awaitWalk, walkToPod
    .addr farewell, raisePod, switchPlanet, kaiSpeaks, awaitKai, leaveKai
faceVegeta:
    lda $1221
    cmp #96
    bcc @wait
    ldy #77
    jsl $0089ac
    inc $1220
@wait:
    inc $1221
    jmp .loword(drawRetreat)
awaitPodCall:
    lda $071b
    bne @draw
    inc $1220
@draw:
    jmp .loword(drawRetreat)
lowerPod:
    lda #$13
    sta $212c
    lda $4f
    and #7
    bne @move
    lda #11
    jsl $0485b6
@move:
    rep #$20
    inc $1004
    sep #$20
    ldy $1004
    cpy #864
    bcc @draw
    inc $1220
    ldy #78
    jsl $0089ac
    stz a:$0047
@draw:
    jmp .loword(drawRetreat)
awaitWalk:
    lda #$17
    sta $212c
    lda a:$0047
    bpl @draw
    inc $1220
    lda #6
    sta $1677
@draw:
    jmp .loword(drawRetreat)
walkToPod:
    lda $071b
    beq @move
    sta $122e
    stz $071b
@move:
    lda $1673
    cmp #136
    bcc @step
    inc $1220
    lda $122e
    sta $071b
@step:
    lda $4f
    lsr
    bcs @draw
    inc $1673
@draw:
    jmp .loword(drawRetreat)
farewell:
    lda #$86
    sta $1677
    lda $071b
    bne @draw
    stz $1671
    inc $1220
    stz $1221
@draw:
    jmp .loword(drawRetreat)
raisePod:
    lda #$13
    sta $212c
    ldy $1004
    cpy #832
    bcs @lift
    cpy #640
    bcc @fade
    lda $1221
    cmp #32
    bcs @accelerate
    inc $1221
    lda $1221
    cmp #32
    bne @pause
    lda #7
    jsl $0485b6
@pause:
    bra @draw
@accelerate:
    rep #$20
    lda $1004
    sec
    sbc #8
    sta $1004
    sep #$20
    bra @draw
@lift:
    lda $4f
    lsr
    bcs @draw
    lda $4f
    and #7
    bne @move
    lda #11
    jsl $0485b6
@move:
    rep #$20
    dec $1004
    sep #$20
@draw:
    jmp .loword(drawRetreat)
@fade:
    lda #$82
    sta $0716
    inc $1220
    jmp .loword(drawRetreat)
switchPlanet:
    lda $0716
    bne drawRetreat
    lda a:$0024
    and #$7f
    sta a:$0024
    jsl $008282
    jsl $008299
    stz a:$0055
    jsl $0086a0
    stz $0800
    jsr .loword(loadKaiPlanet)
    inc $1220
    jsl $008275
    jsl $00828f
    bra drawRetreat
kaiSpeaks:
    ldy #3
    sty $0d85
    ldy #79
    jsl $0089ac
    inc $1220
    inc $1221
    bra drawKai
awaitKai:
    lda $071b
    bne @clear
    inc $1220
@clear:
    stz $1221
    bra drawKai
leaveKai:
    lda #$13
    sta $212c
    jsl $04997c
    bra drawKai
drawRetreat:
    jsl $01822b
drawKai:
    jsl $049b7b
    jsl $039158
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    rtl
.assert * = $04b29b, error, "Vegeta retreat size changed"
.include "prologue.s"
.include "saiyan_arrival.s"
.include "wishes.s"
.include "namek_village.s"
.include "force.s"
.include "recovery_ship.s"
.include "namek_wishes.s"
.include "snake_way.s"
.include "battle_scroll.s"
.include "transformation.s"
.include "battle_windows.s"
