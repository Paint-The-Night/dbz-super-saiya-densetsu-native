; Story-specific setup after the battle cards and field snapshot are ready.
; Portable rules live in field_battle.c and engine/encounter.c.
.segment "STORY_BATTLE"
.org $03d4bf
.a8
.i16
.scope BattleEntry
round = $0c40
groupId = $0ea3
stage = $1661
mode = $0027
facing = $0d59
travel = $01bc
trainingTime = $01b6
playerX = $01a2
playerY = $01a4
cameraX = $01a6
cameraY = $01a8
savedX = $01aa
savedY = $01ac
enemies = $0ea1
resume:
    lda $1648
    bmi @dispatch
    rtl
@dispatch:
    lda $01d8
    jsr $8000
    .addr room, opening, alternate, shiftDown ; 0
    .addr sparring, hidePair, done, done ; 4
    .addr done, done, returnField, checkDuration ; 8
    .addr checkDuration, checkDuration, returnField, returnField ; 12
    .addr returnField, invasion, done, done ; 16
    .addr clearColor, done, done, movePair ; 20
    .addr pairIntro, done, done, done ; 24
    .addr done, done, done, done ; 28
    .addr done, done, done, done ; 32
    .addr done, done, done, done ; 36
    .addr done, placeActor, done, done ; 40
    .addr done, done, land, done ; 44
    .addr done, done, ginyu, checkDelay ; 48
    .addr nail, done, land, done ; 52
    .addr done, done, frieza, done ; 56
    .addr done, pursuit, intercept, finalForm ; 60
    .addr aftermath, done, showGroup, gokuLesson ; 64
    .addr done, done, done, done ; 68
    .addr done, showAndWaitAgain, done, checkTraining ; 72
    .addr piccoloLesson, done, done, done ; 76

room:
    lda #112
    sta playerY
    lda #1
    sta facing
    stz travel
    rtl
done:
    rtl

opening:
    lda #$40
    sta $0c41
    lda #$82
    sta $01d4
    lda $01d3
    sta $01d5
    lda #$80
    sta enemies
    jsl $01b6bf
    jsl $008324
    lda round
    bne @done
    lda #$a2
    sta $0d75
    stz $0d09
    lda #$a5
    sta $0d08
    ldy #$1200
    sty $0d7a
    jsl $01c987
    jsl $008324
    ldy #$4070
    sty $0d0a
    lda #$a3
    sta $0d75
    lda #1
    sta $0d0d
    lda #$a7
    sta $0d0c
    ldy #$1280
    sty $0d7a
    jsl $01c987
    jsl $008324
    ldy #$c070
    sty $0d0e
    jsl $01b67a
    jsl $008324
@done:
    rtl

alternate:
    lda #$40
    sta $0c41
    lda #5
    sta a:mode
    jsl $01b61e
    jsl $01b67a
    jsl $008324
    lda #$82
    sta $01d4
    lda $01d3
    sta $01d5
    rtl

shiftDown:
    lda round
    bne @done
    rep #$20
    lda savedY
    clc
    adc #24
    sta savedY
    lda cameraY
    clc
    adc #24
    sta cameraY
@done:
    sep #$20
    rtl

sparring:
    lda #$e0
    sta $2132
    lda round
    bne sparringDone
loadOpponent:
    rep #$20
.a16
    lda $0e0f
    sta $10
    lda $0e14
    sta $14
    lda $0e16
    sta $16
    lda #31
    ldy #$0e00
    ldx #$2b00
    mvn #$7e, #$00
    sep #$20
.a8
    lda #0
    pha
    plb
    ldy $10
    sty $0e0f
    stz $0e11
    ldy $14
    sty $0e14
    lda $16
    sta $0e16
    lda #1
    sta $0e1c
sparringDone:
    rtl

hidePair:
    stz $167f
    stz $1686
    rtl
returnField:
    lda #5
    sta a:mode
    stz $071b
    rtl
checkDuration:
    lda $1652
    bpl returnField
    jsl $03b301
    rtl

invasion:
    jsl Story::Cast::checkPiccolo
    stz $071b
    lda stage
    jsr $8000
    .addr site, site, introduction, firstWait, nextWave, secondWait
    .addr lastWave, resumeWave, thirdWait, site, restore, restore
restore:
    lda #$80
    sta enemies
    inc $166e
    lda round
    bne @camera
    lda $166e
    beq @camera
    lda $7e2ae1
    sta round
@camera:
    rep #$20
    lda $7e2ae6
    sec
    sbc #128
    sta cameraX
    lda $7e2ae8
    sec
    sbc #120
    sta cameraY
    stz $0d7d
    lda #$2122
    sta $7e4800
    sep #$20
    ldx #$0400
    jsl $01b65d
    stz $0d62
    stz $0d67
    stz $0d60
    jsl $01b6bf
    rtl
site:
    lda round
    bne @done
    ldy #1192
    sty cameraX
    ldy #1052
    sty cameraY
    jsl $03fb68
    ldy #0
    sty a:$0033
    sty a:$0035
    lda #1
    sta facing
    stz $0d7d
    stz $0d7e
    stz $0d67
@done:
    rtl
introduction:
    lda $1664
    bmi drawWave
    lda round
    bne drawWave
drawWaveStart:
    jsl $03b301
    jsl prepareWave
    jsl $03b7f4
drawWave:
    jsl site
showWave:
    jsl Story::Cast::showEnemies
    rtl
firstWait:
    lda #1
waitForFlag:
    jsl Entry::testFlag
    bcc @done
    lda round
    beq drawWaveStart
    cmp #3
    bcc @show
    lda $1664
    bmi @done
    stz $1662
    stz $1663
    lda #$80
    sta $1664
@show:
    jsl Story::Cast::showEnemies
    stz $0d89
    stz $0d67
    rep #$20
    stz $0d7d
    lda #$2122
    sta $7e4800
    sep #$20
@done:
    rtl
nextWave:
    jsl $03b301
    lda round
    bne @show
    lda $1664
    bmi @show
    jsl prepareWave
    jsl $03b7f4
@show:
    jsl site
    jsl Story::Cast::showEnemies
    rtl
secondWait:
    jsl $03b301
    lda #3
    jsl waitForFlag
    jsl prepareWave
    jsl Story::Cast::showEnemies
    lda round
    cmp #3
    bcc @done
    stz $1662
    stz $1663
@done:
    rtl
lastWave:
    jsl $03b301
    jsl prepareWave
    jsl Story::Cast::showEnemies
    lda round
    cmp #7
    bcc clearWave
    lda #$80
    sta $1664
    stz $1663
    rtl
clearWave:
    stz $0d67
    rep #$20
    stz $0d7d
    lda #$2122
    sta $7e4800
    sep #$20
    jsl $008324
    rtl
resumeWave:
    lda $1664
    bpl @done
    jsl drawWave
@done:
    rtl
thirdWait:
    jsl Story::Cast::showEnemies
    lda round
    cmp #3
    bcc @done
    stz $1663
@done:
    rtl
prepareWave:
    jsl $03de03
    ldy #$e0c8
    sty $0d02
    lda #14
    sta $0d01
    jsl $01c987
    jsl $01b6bf
    jsl $008324
    lda #$a1
    sta $0d00
    rtl
clearColor:
    lda #$e0
    sta $2132
    rtl

movePair:
    lda round
    bne showPair
    rep #$20
    lda playerY
    clc
    adc #32
    sta savedY
    sec
    sbc #120
    sta cameraY
    sep #$20
showPair:
    lda #$80
    sta enemies
    jsl $01b6bf
    jsl $008324
    lda $0d7c
    cmp #19
    beq @message
    rtl
@message:
    stz $0d7c
    lda #32
    sta $0d66
    jsl $01b61e
    jsl $01b72b
    jsl $01b67a
    jsl $008324
    ldy #204
    jsl $0089ac
    inc $0d60
    stz $0d67
    rtl
pairIntro:
    jmp .loword(showPair)
placeActor:
    lda #$a7
    sta $1671
    ldy #128
    sty savedX
    ldy #128
    sty savedY
    ldy #128
    sty $1673
    ldy #96
    sty $1675
    lda #1
    sta facing
    lda #6
    sta $01e3
    jmp .loword(done)
land:
    stz travel
showGroup:
    lda #$80
    sta enemies
    jsl $01b6bf
    jmp .loword(done)
gokuLesson:
    lda groupId
    cmp #27
    bne @done
    inc trainingTime
@done:
    rtl
nail:
    lda round
    sta $1652
    jmp .loword(done)
ginyu:
    lda groupId
    cmp #81
    beq @done
    lda #$80
    sta enemies
    jsl $01b6bf
    jsl $008324
    lda #1
    sta $01e2
@done:
    rtl
checkDelay:
    lda round
    cmp #5
    bcc @done
    lda #5
    sta a:mode
    inc $01dc
    inc $01dc
    inc $01dc
    lda $1648
    ora #$40
    sta $1648
    lda #25
    jsl Story::locateFlag
    lda $0170,x
    ora $11
    sta $0170,x
    lda $0183
    ora #1
    sta $0183
@done:
    jmp .loword(done)

frieza:
    lda stage
    jsr $8000
    .addr @start, @check, @done, @done, @show
@start:
    rep #$20
    lda #576
    sta playerX
    sta savedX
    sec
    sbc #128
    sta cameraX
    lda #648
    sta playerY
    sta savedY
    sec
    sbc #120
    sta cameraY
    sep #$20
    lda #1
    sta facing
    lda groupId
    cmp #84
    bne @return
    inc stage
    stz round
    jsl prepareMessage
    ldy #271
    jsl $0089ac
@return:
    jmp .loword(done)
@check:
    lda round
    cmp #1
    bne @returnAgain
    lda #1
    jsl Story::locateFlag
    lda $0170,x
    and $11
    bne @advance
    jsl prepareMessage
    ldy #273
    jsl $0089ac
    inc stage
@advance:
    inc stage
@returnAgain:
    jmp .loword(done)
@done:
    rtl
@show:
    lda #$80
    sta enemies
    jsl $01b6bf
prepareMessage:
    lda #32
    sta $0d66
    jsl $01b61e
    jsl $01b72b
    jsl $01b67a
    jsl $008324
    ldy #272
    jsl $0089ac
    inc $0d60
    stz $0d67
    stz $0d89
    rtl
pursuit:
    lda round
    beq @done
    jsl prepareMessage
    ldy #274
    jsl $0089ac
    lda #48
    sta $0726
    lda #$80
    sta $1641
    lda #100
    sta $1640
@done:
    rtl
intercept:
    lda #$80
    sta enemies
    jsl $01b6bf
    jsl $008324
    lda groupId
    cmp #89
    bne @done
    lda round
    cmp #2
    bcc @done
    jsl $03d2b0
    stz $01b0
    jsl prepareMessage
    ldy #277
    jsl $0089ac
@done:
    rtl
finalForm:
    lda stage
    jsr $8000
    .addr showAndWait, showAndWait, finalMessage, skip, skip
showAndWait:
    lda #$80
    sta enemies
    jsl $01b6bf
    jsl $008324
    rtl
finalMessage:
    jsl prepareMessage
    jmp $dc74
skip:
    rtl
aftermath:
    lda stage
    jsr $8000
    .addr @advance, @clear
@advance:
    stz $071b
    lda #5
    sta mode
    stz enemies
    inc round
    rtl
@clear:
    stz $0d66
    jmp .loword(clearWave)
showAndWaitAgain:
    jmp .loword(showAndWait)
checkTraining:
    lda stage
    jsr $8000
    .addr done, @result
@result:
    jsl prepareMessage
    lda $10c5
    cmp #10
    bcs @passed
    ldy #331
    jsl $0089ac
    jsl $06e837
    rtl
@passed:
    jsl $03a636
    ldy #332
    jsl $0089ac
    rtl
piccoloLesson:
    lda groupId
    cmp #82
    bne @done
    inc trainingTime
@done:
    rtl
.assert * = $03daa4, error, "story battle setup size changed"
.endscope
