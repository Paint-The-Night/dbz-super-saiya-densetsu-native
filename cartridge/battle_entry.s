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
    jsl centerChapterPlayer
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
    jsl Story::Cast::drawDialogueBorder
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
    jsl Story::Cast::drawDialogueBorder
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
    jsl firstInvasionPortrait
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
    jmp .loword(checkDendeIntro)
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

; Battle text selection. See select_battle_intro in engine/dialogue.c.
.scope BattleIntro
step = $0d60
stage = $1661
groupId = $0ea3
message = $0089ac
dispatch:
    lda $1648
    bmi @active
    rtl
@active:
    lda $01d8
    jsr $8000
    .addr standard, opening, hold, standard ; 0
    .addr standard, standard, standard, standard ; 4
    .addr standard, standard, standard, standard ; 8
    .addr standard, standard, standard, standard ; 12
    .addr standard, invasion, standard, standard ; 16
    .addr standard, standard, standard, pair ; 20
    .addr standard, standard, standard, standard ; 24
    .addr standard, standard, standard, standard ; 28
    .addr standard, standard, standard, standard ; 32
    .addr standard, standard, standard, standard ; 36
    .addr standard, standard, standard, standard ; 40
    .addr standard, standard, arrival, standard ; 44
    .addr standard, standard, ginyu, standard ; 48
    .addr standard, standard, checkVegeta, standard ; 52
    .addr standard, standard, firstForm, standard ; 56
    .addr standard, standard, interception, finalForm ; 60
    .addr standard, standard, pursuit, standard ; 64
    .addr standard, standard, standard, standard ; 68
    .addr standard, challenge, standard, trainee ; 72
    .addr standard, standard, standard, standard ; 76

standard:
    inc step
    ldy #0
    jsl message
    rtl
opening:
    inc step
    lda $1665
    bmi @alternate
    ldy #96
    bra @show
@alternate:
    ldy #168
@show:
    jsl message
    stz $1665
    rtl
hold:
    rtl

invasion:
    lda stage
    jsr $8000
    .addr @first, standard, @first, @first, @second, @second
    .addr @skip, @skip, standard, @hold, @hold, @hold
@first:
    lda $1664
    bpl @firstText
    lda #5
    sta a:$0025
    rtl
@firstText:
    jsl Story::Cast::drawDialogueBorder
    ldy #152
    jsl message
    inc step
    rtl
@second:
    lda $1662
    bpl @secondText
    lda #5
    sta a:$0025
    rtl
@secondText:
    jsl Story::Cast::drawDialogueBorder
    ldy #153
    jsl message
    inc step
    rtl
@skip:
    lda #5
    sta a:$0025
    rtl
@hold:
    rtl
pair:
    inc step
    ldy #202
    jsl message
    rtl
arrival:
    inc step
    ldy #236
    jsl message
    rtl

; Group 81 is Goku's duel. The rematch depends on Body Change.
ginyu:
    lda groupId
    cmp #81
    beq @ordinary
    lda groupId
    cmp #104
    bcs @unchanged
    ldy #363
    bra @show
@unchanged:
    ldy #364
@show:
    jsl message
    inc step
    rtl
@ordinary:
    jmp .loword(standard)
checkVegeta:
    lda #7
    jsl findActivePath
    bcc @present
    ldy #367
    bra animate
@present:
    ldy #252
animate:
    jsl message
    inc step
    lda #26
    sta $15e8
    rtl
firstForm:
    lda groupId
    cmp #84
    bne @ordinary
    inc step
    ldy #271
    jsl message
    rtl
@ordinary:
    jmp .loword(standard)
interception:
    lda groupId
    cmp #89
    beq @ordinary
    cmp #84
    bne @ordinary
    inc step
    ldy #276
    jsl message
    rtl
@ordinary:
    jmp .loword(standard)
finalForm:
    lda stage
    jsr $8000
    .addr @challenge, @reply, checkDende, wait, wait
@challenge:
    ldy #279
    jsl message
    rtl
@reply:
    ldy #280
restart:
    jsl message
resetStep:
    lda #1
    sta step
    rtl

; Here presence alone is enough, even if Dende has fallen.
checkDende:
    ldy #0
@next:
    lda $0b00,y
    bpl @advance
    lda $0b1c,y
    cmp #11
    beq @found
@advance:
    jsl $008af1
    cpy #9*32
    bcc @next
    bcs resetStep
@found:
    ldy #281
    jmp .loword(restart)
wait:
    rtl
pursuit:
    ldy #285
    jmp .loword(animate)
challenge:
    ldy #297
    jmp .loword(restart)
trainee:
    lda $0b01
    sta $1640
    lda #$80
    sta $1641
    ldy #333
    jmp .loword(restart)
.assert * = $03dcb2, error, "battle introduction size changed"
.endscope
checkDendeIntro = BattleIntro::checkDende

; Manual commands are complete. Event 1 can open another dialogue
; before the first combat action. See raditz_round_dialogue.
.scope RoundDialogue
dispatch:
    lda $1648
    bmi @active
    rtl
@active:
    lda $01d8
    cmp #8
    bcc @select
    lda #8
@select:
    jsr $8000
    .addr attack, raditz, battleInterruption
    ; The cartridge reserves 32 entries although the index stops at 8.
    .repeat 29
    .addr attack
    .endrepeat
attack:
    lda #2
    sta a:$0025
    lda #$84
    sta a:$0024
    rtl

raditz:
    lda $0c42
    and #8
    bne @held
    lda $0c40
    cmp #2
    bcs @attack
    ldx #$0300
    jsl $01b65d
    stz a:$004f
    lda #32
    sta $0d66
    jsl $01b61e
    jsl $01b72b
    stz $0d00
    jsl $01b67a
    lda $0c40
    bne @second
    ldy #97
@show:
    jsl $0089ac
    rtl
@second:
    ldy #98
    bra @show
@held:
    lda #2
    jsl findActivePath
    bcs @attack
    lda $0b12,y
    cmp #4
    bne @attack
    ldx #32
    jsl $01b65d
    lda #32
    sta $0d66
    jsl $01b72b
    ldy #166
    bra @show
@mark:
    lda #$80
    sta $1663
    bra @attack
@attack:
    lda #2
    sta a:$0025
    lda #$84
    sta a:$0024
    rtl
.assert * = $03dd83, error, "round dialogue size changed"
.endscope

; Story interruptions polled by the message menu. The portable engine
; folds the portrait transfer steps into invasion_interlude.
.scope Interruption
stage = $1661
scene = $1662
part = $1663
skipIntro = $1664
round = $0c40
text = $071b
busy = $0d89
portrait = $0d75
tiles = $0d7a
message = $0089ac
dispatch:
    lda $1648
    bmi @active
    rtl
@active:
    lda $01d8
    cmp #17
    beq invasion
    cmp #58
    bne :+
    jmp .loword(reinforcements)
:   cmp #63
    bne :+
    jmp .loword(frieza)
:   cmp #64
    bne :+
    jmp .loword(reunion)
:   cmp #73
    bne :+
    jmp .loword(nappaCutaway)
:   rtl
invasion:
    lda stage
    jsr $8000
    .addr early, early, pause, saibamen, afterSaibamen, nappaWarning
    .addr nappa, idle, vegeta, idle, solo, leader
early:
    rtl
pause:
    rtl
saibamen:
    lda #1
    jsl Entry::testFlag
    bcs @scheduled
@done:
    rtl
@scheduled:
    lda round
    cmp #3
    bcc @done
    lda #$80
    sta busy
    lda scene
    jsr $8000
    .addr loadPair, warning, reply, transition, loadArrival
    .addr announce, join, showLeader, finish

loadPair:
    lda part
    bne secondPortrait
    jsl Story::Cast::prepareFrame
firstPortrait:
    lda #$c0
    sta portrait
    ldy #$1000
    sty tiles
    lda #9
    sta $0d01
    ldy #$20c8
    sty $0d02
    inc part
    rtl
secondPortrait:
    lda #$c1
    sta portrait
    ldy #$1080
    sty tiles
    lda #1
    sta $0d05
    ldy #$20c8
    sty $0d06
    stz part
    inc scene
    rtl
warning:
    jsl $03b7cb
    lda #$a1
    sta $0d00
    ldy #147
    jsl message
    inc scene
    lda #30
    sta $0d66
    lda #6
    jsl Entry::testFlag
    bcc @done
    inc scene
@done:
    rtl
reply:
    lda text
    bmi @done
    jsl Story::Cast::upperFrame
    stz $0d00
    lda #$ad
    sta $0d04
    ldy #148
    jsl message
    inc scene
@done:
    rtl
transition:
    lda text
    bmi @done
    stz $121b
    lda #3
    sta $121c
    lda #2
    sta $121e
    lda #$8c
    sta a:$0024
    lda #$80
    sta $01da
    inc scene
    stz part
@done:
    rtl

loadArrival:
    lda part
    bne @second
    stz $0d04
    jsl firstPortrait
    inc part
    rtl
@second:
    lda #$c1
    sta portrait
    ldy #$1080
    sty tiles
    stz $0d05
    ldy #$20c8
    sty $0d06
    stz part
    inc scene
    rtl
announce:
    lda part
    bne @wait
    jsl Story::Cast::upperFrame
    lda #$a1
    sta $0d00
    ldy #143
    jsl message
    inc part
    lda #30
    sta $0d66
    rtl
@wait:
    lda text
    bmi @done
    inc scene
    stz part
@done:
    rtl
join:
    lda part
    bne @wait
    jsl Story::Cast::upperFrame
    stz $0d00
    lda #$ad
    sta $0d04
    ldy #144
    inc part
    jsl message
    rtl
@wait:
    lda text
    bmi @done
    inc scene
    stz part
    ldy #$0900
    sty $10
    stz $01e2
    stz $01d2
    lda $1648
    pha
    jsl $03c8a7
    pla
    sta $1648
@done:
    rtl

showLeader:
    lda part
    bne @text
    lda #$c0
    sta portrait
    ldy #$1000
    sty tiles
    lda #15
    sta $0d01
    ldy #$e0c8
    sty $0d02
    inc part
    rtl
@text:
    jsl Story::Cast::dialogueFrame
    lda #$a1
    sta $0d00
    ldy #149
    jsl message
    stz part
    inc scene
    rtl
finish:
    lda text
    bmi finished
resume:
    stz busy
    stz scene
    stz skipIntro
    inc stage
    ldx #$0500
    jsl $01b65d
    stz $0d67
    stz $0d7d
    stz $0d7e
    lda $0170
    and #$fd
    sta $0170
finished:
    rtl
afterSaibamen:
    rtl

nappaWarning:
    lda round
    cmp #3
    bcs @ready
    rtl
@ready:
    lda #$80
    sta busy
    lda scene
    jsr $8000
    .addr loadPair, warning, reply, @advance
@advance:
    lda text
    bmi @done
    stz $121b
    lda #4
    sta $121c
    lda #2
    sta $121e
    lda #$8c
    sta a:$0024
    lda #$80
    sta $01da
    stz part
    stz scene
    stz busy
    lda #6
    sta stage
@done:
    rtl
nappa:
    lda round
    cmp #7
    bcs @ready
    rtl
@ready:
    lda #$80
    sta busy
    lda scene
    jsr $8000
    .addr transition, loadArrival, announce, join, showLeader, @finish
@finish:
    lda text
    bmi @done
    jsl resume
    lda $0170
    and #$f7
    sta $0170
@done:
    rtl
idle:
    rtl

vegeta:
    lda round
    cmp #3
    bcs @ready
    rtl
@ready:
    lda #$80
    sta busy
    lda scene
    jsr $8000
    .addr @warning, @wait, transition, loadArrival, announce, join, @end
@warning:
    lda part
    bne @show
    jsl firstPortrait
    inc part
    rtl
@show:
    stz part
    inc scene
    jsl Story::Cast::upperFrame
    ldy #147
    jsl message
    lda #$a1
    sta $0d00
    lda #32
    sta $0d66
    rep #$20
    lda #$ffff
    sta $7e4800
    sep #$20
    rtl
@wait:
    lda text
    bmi @done
    stz part
    inc scene
@done:
    rtl
@end:
    jsl resume
    lda #$80
    sta a:$0024
    sta $01d4
    lda #$84
    jsl $0485a1
    lda $01d3
    sta $01d5
    lda #9
    sta stage
    lda #1
    sta $01da
    lda #$80
    sta $15fa
    rtl
solo:
    lda #$80
    sta $01d7
leader:
    lda #1
    sta $01d2
    sta $01e2
    rtl
.assert * = $03e0a1, error, "invasion interlude size changed"

partySize = $01bb
order = $0190
loadHero = $03e461
storeTeam = $03e419
saveReserve = $03e514
restoreReserve = $03e539
nextSlot = $008af1
reinforcements:
    lda stage
    jsr $8000
    .addr wait, finishText, wait, bringTeam, resumeFight
wait:
    rtl
finishText:
    lda text
    bmi :+
    stz busy
:   rtl
bringTeam:
    lda text
    bmi @done
    lda #0
    xba
    lda partySize
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tay
    sep #$20
    ldx #0
@next:
    lda order,x
    cmp #$ff
    beq @ready
    jsl loadHero
    jsl recordPower
    inc partySize
    inx
    jsl nextSlot
    bra @next
@ready:
    lda #$80
    sta busy
    inc stage
    lda #2
    sta $121b
    lda #4
    sta $121c
    lda #2
    sta $121e
    lda #$8c
    sta $24
    lda #1
    sta $0e01
@done:
    rtl

; Three bytes per growth path, independent of current party order.
recordPower:
    lda $0b1c,y
    phx
    sta $00
    asl
    clc
    adc $00
    xba
    lda #0
    xba
    tax
    lda $0b09,y
    sta f:$7e4c02,x
    rep #$20
    lda $0b07,y
    sta f:$7e4c00,x
    sep #$20
    plx
    rtl
resumeFight:
    lda text
    bmi :+
    stz busy
    lda #2
    sta stage
    lda #2
    sta $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
    lda #54
    sta $0e01
:   rtl

frieza:
    lda stage
    jsr $8000
    .addr beginFrieza, advanceStage, waitForText, checkRecovery, checkReturn
beginFrieza:
    lda text
    bmi :+
    lda #0
    sta $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
    lda #$d1
    sta $01bc
    inc stage
    lda #1
    sta $01d2
    sta $01e2
:   rtl
advanceStage:
    inc stage
    rtl
waitForText:
    lda text
    bmi :+
    inc stage
:   rtl
checkRecovery:
    lda $0ea3
    cmp #85
    beq @done
    lda round
    cmp #4
    bne @done
    lda #25
    sta $121f
    lda #135
    sta $24
    jsl splitParty
    stz $01b0
    lda round
    sta f:$7e2ae0
    lda $0171
    ora #1
    sta $0171
    lda #$80
    sta $01d4
    lda #22
    sta $01d5
@done:
    rtl
checkReturn:
    lda round
    cmp f:$7e2ae0
    bcc returnDone
    jsl splitParty
    stz $01b0
    lda #$a1
    sta $0716
    lda #3
    sta $25
    stz $24
    lda $0171
    ora #1
    sta $0171
    stz $1648
returnDone:
    rtl
restoreTeam:
    jsl storeTeam
    jsl $03effd
    jsl restoreReserve
    jsl $03f00f
    rep #$20
.a16
    lda #5*32-1
    ldy #$0e00
    ldx #$2b00
    mvn #$7e,#$00
    sep #$20
.a8
    lda #0
    pha
    plb
    rtl
reunion:
    lda stage
    jsr $8000
    .addr @done, @done
@done:
    rtl
nappaCutaway:
    lda text
    bne :+
    lda #23
    sta $15e8
    lda #$84
    sta $24
:   rtl
splitParty:
    jsl storeTeam
    jsl saveReserve
    jsl $03effd
    ldy #0
    tya
    jsl loadHero
    lda #1
    sta partySize
    rep #$20
.a16
    lda #5*32-1
    ldy #$2b00
    ldx #$0e00
    mvn #$00,#$7e
    sep #$20
.a8
    lda #0
    pha
    plb
    rtl

; Alternate control between the solo team and the companions.
.macro transferTeams outgoing, incoming, enemyFrom, enemyTo, fromBank, toBank
    rep #$20
.a16
    lda #9*32-1
    ldy #outgoing
    ldx #$0b00
    mvn #$00,#$7e
    sep #$20
    rep #$20
    lda #9*32-1
    ldy #$0b00
    ldx #incoming
    mvn #$7e,#$00
    lda #5*32-1
    ldy #enemyTo
    ldx #enemyFrom
    mvn #fromBank,#toBank
    sep #$20
.a8
    lda #0
    pha
    plb
.endmacro
.macro keep location, backup
    lda location
    sta f:backup
.endmacro
.macro recall backup, location
    lda f:backup
    sta location
.endmacro
toCompanions:
    lda $166e
    cmp $1665
    bcs :+
    rtl
:   lda $01d7
    ora #$40
    sta $01d7
    jsl storeTeam
    lda #$84
    jsl $0485a1
    transferTeams $29a0,$3a00,$0e00,$2b00,$00,$7e
    keep partySize,$7e2ac0
    recall $7e3b20,partySize
    keep $1648,$7e2ae0
    stz $1648
    keep round,$7e2ae1
    keep $0c36,$7e2aec
    keep $0c37,$7e2aed
    rep #$20
.a16
    keep $01a2,$7e2ae2
    keep $01a4,$7e2ae4
    keep $01aa,$7e2ae6
    keep $01ac,$7e2ae8
    keep $10c1,$7e2aea
    recall $7e2af0,$01a2
    sec
    sbc #128
    sta $01a6
    recall $7e2af2,$01a4
    sec
    sbc #120
    sta $01a8
    recall $7e2af4,$01aa
    recall $7e2af6,$01ac
    sep #$20
.a8
    stz $0c41
    stz $0ea2
    stz $166e
swapLeader:
    lda $01bc
    sta $00
    lda $018f
    sta $01bc
    lda $00
    sta $018f
    sec
    rtl
toSolo:
    rep #$20
.a16
    lda $166c
    cmp #$0800
    sep #$20
.a8
    bcs :+
    rtl
:   jsl $06e837
    jsl storeTeam
    jsl $03e4d1
    lda #21
    sta $0ea3
    lda #1
    sta $0ea0
    lda $01e7
    and #$fb
    sta $01e7
    transferTeams $3a00,$29a0,$2b00,$0e00,$7e,$00
    keep partySize,$7e3b20
    recall $7e2ac0,partySize
    recall $7e2ae0,$1648
    recall $7e2aec,$0c36
    recall $7e2aed,$0c37
    rep #$20
    stz $166c
    keep $01a2,$7e2af0
    keep $01a4,$7e2af2
    keep $01aa,$7e2af4
    keep $01ac,$7e2af6
    recall $7e2ae2,$01a2
    recall $7e2ae4,$01a4
    recall $7e2ae6,$01aa
    recall $7e2ae8,$01ac
    recall $7e2aea,$10c1
    sep #$20
    lda #73
    sta $0c41
    lda #32
    sta $0ea2
    lda $01d7
    and #$bf
    sta $01d7
    jmp .loword(swapLeader)
.assert * = $03e419, error, "team switching size changed"
.endscope
battleInterruption = Interruption::dispatch
firstInvasionPortrait = Interruption::firstPortrait
switchToSolo = Interruption::toSolo
switchToCompanions = Interruption::toCompanions
restoreFriezaTeams = Interruption::restoreTeam
