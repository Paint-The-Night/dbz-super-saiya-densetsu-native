; Text box setup and printing, bank $01. The low nibble of mode
; selects the next operation. Inserted names have their own cursor.
.scope TextPrinter
.a8
.i16
mode = $071b
streamIndex = $071d
row = $071e
column = $071f
origin = $0721
message = $0723
timer = $0725
hold = $0726
cursor = $0728
indent = $0731
bankIndex = $0733
speed = $01d0
savedSpeed = $01d1
tileMap = $7e3000
glyph = $04

.segment "TEXT_OPEN"
.org $01cbde
update:
    sep #$20
    lda mode
    bpl @done
    lda $072e
    bpl @dispatch
    jsl $01d433
@done:
    rtl
@dispatch:
    lda #0
    xba
    lda mode
    and #15
    asl
    tax
    jmp (.loword(states),x)
states:
    .addr openBox,printText,waitForPage,finishText,restartText,insert,waitForClear
.assert * = $01cc0a, error, "printer dispatch size changed"
openBox:
    lda timer
    bne @wait
    jsl $01d3dd
@wait:
    inc timer
    lda timer
    cmp #8
    bcs @ready
    rtl
@ready:
    stz timer
    stz streamIndex
    stz row
    stz column
    stz indent
    stz indent+1
    stz $0734
    inc mode
    lda speed
    sta savedSpeed
    lda mode
    and #$40
    beq @lookup
    lda $0d7c
    sta message
    stz message+1
    bra setOrigin
@lookup:
    jsl $01d37a
    lda $13
    cmp #$e0
    bne @other
    jmp .loword(specialText)
@other:
    cmp #$f0
    bne setOrigin
    jmp .loword(closeBox)

setOrigin:
    lda #0
    xba
    lda bankIndex
    cmp #7
    beq @special
    lda #0
    xba
    lda bankIndex
    asl
    rep #$20
    tax
    lda f:$01ccb4,x
    sta origin
@speed:
    sep #$20
    lda $071c
    bpl @normal
    lda speed
    sta savedSpeed
    lda #4
    sta speed
@normal:
    lda mode
    and #$60
    beq @done
    lda speed
    sta savedSpeed
    lda #5
    sta speed
@done:
    rtl
@special:
    rep #$20
    lda message
    asl
    tax
    lda f:$078f06,x
    sta origin
    sep #$20
    bra @speed
    .a8
.assert * = $01ccb4, error, "text origin table moved"

; A confirm press selects the fastest speed until the next page.
.macro dispatchSpeed table
    jsl locate
    lda speed
    beq :+
    lda a:$0047
    bpl :+
    stz speed
    stz timer
:
    lda #0
    xba
    lda speed
    asl
    tax
    jmp (.loword(table),x)
.endmacro
.macro stopAtControl done
    lda mode
    and #15
    cmp #5
    beq done
    cmp #4
    beq done
    lda glyph
    cmp #$ff
    beq done
    cmp #$fe
    beq done
.endmacro

.segment "TEXT_SPEED"
.org $01ccc4
printText:
    dispatchSpeed @table
@table:
    .addr triple, double, single, delayed, delayed, instant
delayed:
    jsl getDelay
    inc timer
    lda timer
    cmp glyph
    bcc @done
    jsl printFirst
    jsl $01b67a
    stz timer
@done:
    rtl
delays:
    .byte 0,2,4,6
getDelay:
    lda #0
    xba
    lda speed
    sec
    sbc #2
    tax
    lda delays,x
    sta glyph
    rtl
single:
    jsl printFirst
    jsl $01b67a
    rtl
double:
    jsl printFirst
    stopAtControl @done
    jsl printNext
    jsl $01b67a
@done:
    rtl
triple:
    jsl printFirst
    stopAtControl @done
    jsl printNext
    stopAtControl @done
    jsl printNext
    jsl $01b67a
@done:
    rtl
instant:
    jsl printFirst
    lda mode
    and #15
    cmp #5
    beq @done
    cmp #4
    beq @done
@more:
    jsl printNext
    lda glyph
    cmp #$ff
    bne @more
    lda mode
    and #3
    cmp #3
    beq @done
    jsl locate
    bra instant
@done:
    rtl

; A page break waits for A. The final page also accepts B.
waitForPage:
    jsl pagePrompt
    lda a:$0047
    bpl waitInput
    lda #2
    jsl $0485b6
    jsl setOrigin
    jsl $01b72b
    jsl $01d33a
    lda mode
    and #$f0
    ora #1
    sta mode
    rtl
finishText:
    lda mode
    and #$60
    bne closeBox
    lda mode
    and #$10
    beq @manual
    jmp .loword(timed)
@manual:
    jsl pagePrompt
    lda a:$0047
    bmi @accept
    lda a:$0048
    bpl waitInput
@accept:
    lda #2
    jsl $0485b6
    jmp .loword(clearPage)
closeBox:
    stz mode
    ldy #0
    sty $072a
    stz $0730
    lda bankIndex
    cmp #2
    bne @reset
    lda $07b3
    bmi @reset
    stz $0d00
@reset:
    stz $07b3
    stz $07b5
    lda a:$0047
    bpl waitInput
    and #$80
    sta $0730
waitInput:
    rtl
specialText:
    lda [$00],y
    ora #$80
    sta $072e
    rtl
clearPage:
    jsl $01b72b
    jsl $01d33a
    jsl $01b67a
    lda mode
    and #$f0
    sta mode
    rtl
timed:
    lda mode
    and #$f0
    ora #6
    sta mode
    rtl
restartText:
    stz timer
    jsl $01d33a
    jsl $01b67a
    lda mode
    and #$f0
    ora #1
    sta mode
    rtl
.assert * = $01ce6d, error, "page controls size changed"

.segment "TEXT_INSERT"
.org $01ce6d
insert:
    dispatchSpeed @table
@table:
    .addr fastInsert, singleInsert, slowInsert, slowInsert, slowInsert
fastInsert:
    jsl firstInsert
    lda mode
    and #15
    cmp #1
    beq @done
    jsl nextInsert
    jsl $01b67a
@done:
    rtl
slowInsert:
    jsl getDelay
    inc timer
    lda timer
    cmp glyph
    bcc insertDone
singleInsert:
    jsl firstInsert
    jsl $01b67a
    stz timer
insertDone:
    rtl
firstInsert:
    ldx a:$0020
nextInsert:
    ldy $1646
    lda $1600,y
    cmp #$ff
    beq @end
    cmp #$a0
    bcc @plain
    jsl $01bc88
@plain:
    sta tileMap,x
    inx
    lda #$24
    sta tileMap,x
    inx
    lda indent+1
    bmi @negative
    inc indent
    inc indent
@advance:
    inc $1646
    rtl
@end:
    lda mode
    and #$f0
    ora #1
    sta mode
    inc streamIndex
    rtl
@negative:
    dec indent
    dec indent
    bne @advance
    stz indent+1
    bra @advance

; A completed message counts down before the box disappears.
waitForClear:
    rep #$20
    lda hold
    bmi @return
    dec hold
    bmi @clear
    bne @return
    sep #$20
    jsl $01b67a
    jsl $01b72b
@clear:
    rep #$20
    stz hold
    lda mode
    and #$00f0
    sta mode
@return:
    sep #$20
    rtl

; Load the text pointer and the output position on a 32-column page.
locate:
    lda #0
    xba
    lda bankIndex
    asl
    clc
    adc bankIndex
    tax
    rep #$20
    lda f:$078f16,x
    sta $00
    sep #$20
    inx
    inx
    lda f:$078f16,x
    sta $02
    rep #$20
    lda message
    asl
    tay
    lda [$00],y
    sta $00
    sep #$20
    lda row
    sta $4202
    lda #128
    sta $4203
    xba
    xba
    nop
    ldy $4216
    sty $03
    lda #0
    xba
    lda streamIndex
    rep #$20
    tay
    sep #$20
    lda column
    rep #$20
    asl
    clc
    adc origin
    adc $03
    sta $20
    lda indent
    bmi @subtract
    lda $20
    clc
    adc indent
    sta $20
    sep #$20
    rtl
@subtract:
    rep #$20
    and #$7fff
    sta $10
    lda $20
    sec
    sbc $10
    sta $20
    sep #$20
    rtl

.assert * = $01cfb2, error, "text lookup size changed"
printFirst:
    ldx $20
printNext:
    lda [$00],y
    sta glyph
    iny
    cmp #1
    bne @decode
    inx
    jsl advanceColumn
    bra printNext
@decode:
    cmp #$ff
    beq newline
    cmp #$fe
    bne @notPage
    jmp .loword(nextPage)
@notPage:
    cmp #$fd
    beq finish
    cmp #$fc
    beq specialTile
    cmp #$f6
    bcc @notInsert
    jmp $d0a1
@notInsert:
    cmp #$f4
    bne @notPortrait
    jmp $d293
@notPortrait:
    cmp #$c8
    bcc @ordinary
    cmp #$cd
    bcs @ordinary
    jmp .loword(punctuation)
@ordinary:
    cmp #$a0
    bcc @write
    cmp #$e8
    bcs @write
    cmp #$e0
    bcs symbol
    jsl $01bc88
@write:
    sta tileMap,x
    inx
    lda #$24
    sta tileMap,x
advanceColumn:
    inx
advanceInput:
    inc streamIndex
    inc column
    rtl
specialTile:
    rep #$20
    lda #$2532
    sta tileMap,x
    sep #$20
    inx
    bra advanceColumn
newline:
    stz indent
    stz indent+1
    lda [$00],y
    cmp #$ff
    beq saveCursor
    stz column
    inc streamIndex
    inc row
    rtl
finish:
    lda mode
    ora #$10
    sta mode
saveCursor:
    stx cursor
    lda savedSpeed
    sta speed
    lda mode
    and #$f0
    ora #3
    sta mode
    rtl
nextPage:
    stx cursor
    inc streamIndex
    inc streamIndex
    lda savedSpeed
    sta speed
    stz column
    stz row
    lda mode
    and #$f0
    ora #2
    sta mode
    rtl
symbol:
    phy
    jsl $01d18e
    ply
    jmp .loword(advanceInput)
punctuation:
    phx
    sec
    sbc #$c8
    xba
    lda #0
    xba
    asl
    tax
    rep #$20
    lda f:extraTiles,x
    plx
    sta tileMap,x
    sep #$20
    inx
    jmp .loword(advanceColumn)
extraTiles:
    .word $250c,$250d,$250e,$2550,$2551
.assert * = $01d0a1, error, "text decoder size changed"

; $F6..$F8 select one of the three formatted amounts in reverse order.
; $F9..$FB select name tokens. Bit priority matches dialogue_insert.
buffer = $1600
sliceLength = $22
variable:
    sec
    sbc #$f6
    and #7
    ldx #0
    jsr $bf44
    .addr amount3, amount2, amount1, name3, name2, name1

.macro copyAmount address
    ldy #0
:
    lda address,y
    sta buffer,x
    iny
    inx
    cmp #$ff
    bne :-
    jmp .loword(ready)
.endmacro
amount1:
    copyAmount $1610
amount2:
    copyAmount $1620
amount3:
    copyAmount $1630

.macro readName address
    lda #0
    xba
    lda address
    asl
    tay
    lda address+1
.endmacro
name1:
    readName $1640
    jmp .loword(selectTable)
name2:
    readName $1642
    jmp .loword(selectTable)
name3:
    readName $1644
selectTable:
    asl
    bcc :+
    jmp .loword(fighterName)
:
    asl
    bcc :+
    jmp .loword(cardName)
:
    asl
    bcc :+
    jmp .loword(moveName)
:
    asl
    bcc @invalid
    lda #2
    sta $02
    rep #$20
    lda #$b204
    bra lookup
@invalid:
    sep #$20
    rtl
moveName:
    lda #2
    sta $02
    rep #$20
    lda #$aea6
    bra lookup
fighterName:
    sep #$20
    lda #2
    sta $02
    rep #$20
    lda #$ace8
    bra lookup
cardName:
    sep #$20
    lda #2
    sta $02
    rep #$20
    lda #$b0d9
lookup:
    sta $00
    lda [$00],y
    sta $00
    sep #$20
    stz sliceLength
    ldy #0
    lda [$00],y
    dec
    sta sliceLength
@copy:
    iny
    lda [$00],y
    sta buffer,x
    inx
    dec sliceLength
    bpl @copy
    lda #$ff
    sta buffer,x
ready:
    lda mode
    and #$f0
    ora #5
    sta mode
    stz $1646
    stz $1647
    rtl

; $E0..$E7 expand a short phrase from the shared bank 7 directory.
shortPhrase:
    and #15
    asl
    sta $10
    stz $11
    lda #7
    sta $12
    rep #$20
    lda #$939e
    clc
    adc $10
    sta $10
    lda [$10]
    sta $10
    sep #$20
    ldy #0
@next:
    lda [$10],y
    cmp #$ff
    beq @done
    cmp #$fc
    beq @special
    cmp #$a0
    bcc @write
    jsl $01bc88
@write:
    sta tileMap,x
    inx
    lda #$24
    sta tileMap,x
@advance:
    inx
    iny
    bra @next
@done:
    rtl
@special:
    rep #$20
    lda #$2532
    sta tileMap,x
    sep #$20
    inx
    bra @advance

; Animate the page prompt and the current selection at eight-frame intervals.
selection = $0734
pagePrompt:
    lda $4f
    and #7
    bne @done
    ldx cursor
    lda a:$004f
    and #8
    bne @second
    lda #$29
    bra @paint
@second:
    lda #$2a
@paint:
    sta tileMap,x
    inx
    lda #$29
    sta tileMap,x
    jsl $01b67a
@done:
    rtl
choicePrompt:
    jsl choiceAddress
    lda a:$004f
    and #7
    bne @done
    lda a:$004f
    and #8
    bne @second
    lda #$27
    bra @paint
@second:
    lda #$28
@paint:
    sta tileMap,x
    inx
    lda #$29
    sta tileMap,x
    jsl $01b67a
@done:
    rtl
choiceAddress:
    lda selection
    sta $4202
    lda #128
    sta $4203
    rep #$20
    xba
    xba
    nop
    lda $4216
    clc
    adc cursor
    tax
    sep #$20
    rtl
moveChoice:
    sta $10
    jsl $0188eb
    lda $48
    and #12
    beq @done
    lda #1
    jsl $0485b6
    lda $48
    lsr
    lsr
    lsr
    bcs @down
    lsr
    bcc @done
    jsl eraseChoice
    dec selection
    bpl @done
    lda $10
    dec
    sta selection
@done:
    rtl
@down:
    jsl eraseChoice
    inc selection
    lda selection
    cmp $10
    bcc :+
    stz selection
:
    rtl
eraseChoice:
    jsl choiceAddress
    rep #$20
    lda #$2801
    sta tileMap,x
    sep #$20
    rtl

; $F4 sets the speaker. Battle dialogue carries a second argument for
; the side of the screen. Other banks reserve a tile for the portrait.
speaker = $0d01
portraitPosition = $0d02
paired = $07b5
side = $07b6
setSpeaker:
    phx
    rep #$20
    lda #$30b0
    sta portraitPosition
    lda #$0e00
    sta $0d7a
    sep #$20
    lda a:$0061
    lsr
    bcc @normal
    lda #2
    sta $0d7b
@normal:
    lda [$00],y
    sta speaker
    jsl alternateFace
    iny
    lda #$a0
    sta $0d75
    sta $0d00
    inc streamIndex
    lda #2
    sta indent
    lda #$80
    sta indent+1
    lda mode
    and #$f0
    ora #4
    sta mode
    plx
    lda bankIndex
    cmp #1
    beq @battle
    jmp .loword(advanceInput)
@battle:
    inc streamIndex
    stz indent
    stz indent+1
    lda #$80
    sta paired
    lda [$00],y
    sta side
    bmi @right
    phy
    ldy #$05f4
    jsl portraitFrame
    ply
    rep #$20
    lda #$20c8
    bra @place
@right:
    .a8
    phy
    ldy #$05c4
    jsl portraitFrame
    ply
    rep #$20
    lda #$e0c8
@place:
    sta portraitPosition
    sep #$20
    iny
    inc streamIndex
    rtl
alternateFace:
    lda $01e7
    lsr
    bcc @done
    lda $01a0
    cmp #48
    bne @done
    lda speaker
    cmp #$74
    bne @done
    lda #$93
    sta speaker
@done:
    rtl
refreshFrame:
    phy
    lda paired
    bmi @battle
    lda $0d66
    cmp #8
    bne @done
    ldy #$0508
    sty $10
    lda #$2e
    jsl $01a74e
@done:
    ply
    rtl
@battle:
    lda side
    bmi @right
    jsl $03b7cb
    bra @done
@right:
    jsl $03b7f4
    bra @done
portraitFrame:
    sty $10
    lda #$19
    sta a:$000f
    lda #$38
    sta a:$0000
    jsl $009cde
    jsl $01b67a
    rtl
.endscope

; Script cues and the shared Yes/No selector used by the title load
; prompt as well as dialogue. See apply_dialogue_action in dialogue.c.
.scope Dialogue
.segment "DIALOGUE_ACTIONS"
.org $01d37a
.a8
.i16
cue = $072a
script = $072c
action = $072e
choice = $0734
mode = $071b
message = $0723
window = $0d66
closeBox = $01ce37

readCue:
    jsl locateCue
    rep #$20
    inc cue
    lda [$00],y
    sta $10
    and #$f000
    sta $12
    sep #$20
    lda $13
    beq regular
    cmp #$d0
    bne done
    lda $10
    sta $0733
    rep #$20
    lda cue
    asl
    tay
    inc cue
    lda [$00],y
    and #$f000
    sta $12
    bne :+
    lda [$00],y
    sta message
:   sep #$20
done:
    rtl
regular:
    rep #$20
    lda $10
    sta message
    sep #$20
    rtl

locateCue:
    lda $073a
    sta $02
    rep #$20
    lda script
    asl
    clc
    adc $0738
    sta $00
    lda [$00]
    sta $00
    lda cue
    asl
    tay
    sep #$20
    rtl

openWindow:
    jsl locateCue
    rep #$20
    lda [$00],y
    sta $10
    and #$f000
    cmp #$d000
    bne skip
    sep #$20
    lda #0
    xba
    lda $10
    and #15
    cmp #5
    bcs skip
    cmp #2
    bcc skip
    tax
    lda f:windows,x
    sta window
    cmp #9
    bne draw
    lda $25
    cmp #7
    beq draw
    jsl $01b61e
draw:
    jsl $01b72b
    jsl $01b67a
    lda window
    cmp #9
    beq clear
skip:
    sep #$20
    rtl
clear:
    sep #$20
    stz $0d00
    rtl
windows:
    .byte 0,0,8,9,60

dispatch:
    lda action
    and #$7f
    jsr $bf44
    .addr battleIntro,refresh,opening,retreat,offer,search,training,stake
    .addr showBalance,chooseTrade,shopResult,chooseService,giveSupport,healWithFade,healWithFlash,storyBattle
    .addr eventFive,scriptEvent,hideCompanions,eventFour,payReward,tradeLaunch,tradeStoryFrog,eventTwenty
    .addr eventTwentyOne,rescueOffer,resumeEvent,askMachine,askSwitch,acknowledge,eventSixty,askFusion
    .addr transformFrieza,restoreField,resumeField,unusedAction,changeLeader,robotOffer,fieldDamage,consumeSelection
    .addr openObject,searchReward,nextMatch,leaveTraining,checkSessions,chooseGravity,initialGravity,timedSound
    .addr stopSwitch,completeTraining,saveParty,endFlight
battleIntro:
    jsl closeBox
    lda #$80
    sta $0ea1
    sta $0d74
    stz action
    rtl
refresh:
    lda #27
    sta $0d01
    lda #$90
    sta $0d75
    ldy #$1000
    sty $0d7a
    lda $071c
    and #$7f
    sta $071c
    stz action
    jmp $ce37
opening:
    jsl closeBox
    lda $0ea2
    and #$20
    bne @end
    lda $0ea2
    bmi @power
    and #$40
    beq @end
    ldy #12
    bra @select
@power:
    ldy #11
@select:
    sty script
    stz cue
    stz cue+1
    lda #$80
    sta mode
@end:
    stz action
    rtl
retreat:
    stz action
    stz mode
    stz cue
    stz cue+1
    stz $0d60
    jsl $0198bc
    rtl
offer:
    jsl yesNo
    lda a:$47
    bpl @done
    lda choice
    bne @refuse
    lda $07ad
    beq @accept
    jsl $039b7f
    cpx #16
    bcs @accept
    lda $0170,x
    ora $11
    sta $0170,x
@accept:
    lda #$80
    sta mode
    stz action
    jmp $ce37
@refuse:
    stz mode
    stz action
    stz choice
@done:
    rtl
yesNo:
    ldx #$0668
loadYesNo:
    stx $0728
    jsl $01d202
    lda #2
    jsl $01d245
    rtl
search:
    jsl $03977c
    lda $1000,x
    and #$e0
    ora #$10
    sta $1000,x
continueText:
    stz action
    lda #$80
    sta mode
    rtl
finish:
    stz action
    stz mode
    rtl
training:
    jsl yesNo
    lda a:$47
    bpl @back
    lda choice
    bne @no
    lda #$80
    sta $07af
    sta $0d67
    jmp .loword(finish)
@no:
    stz $01d6
    jsl closeBox
    jmp .loword(continueText)
@back:
    lda a:$48
    bmi @no
    rtl
stake:
    stz action
    lda $10c6
    asl
    sta $10
    stz $11
    rep #$20
    lda $01b4
    cmp $10
    sep #$20
    bcs @enough
    stz $07af
    stz $07b0
    stz $01d6
    lda #$80
    sta mode
    rtl
@enough:
    ldy #66
    jsl $0089ac
    rtl
.assert * = $01d5d1, error, "dialogue actions length"

; Actions 8–12. The sell menu operates on a snapshot of the bag.
showBalance:
    stz $0c3f
    stz action
    jsl printBalance
    jmp .loword(continueText)
printBalance:
    ldx #$0646
    lda #15
    sta $03
    jsl $01bc0b
    ldx #$06c8
    ldy $01b4
    sty $00
    stz $03
    stz $04
    stz $05
    jsl $01a9b4
    rep #$20
    lda #$288b
    sta f:$7e3000,x
    sep #$20
    rtl

chooseTrade:
    ldx #$0630
    jsl loadYesNo
    lda a:$47
    bpl @cancel
    lda #$80
    sta $0d67
    lda choice
    beq @buy
    ldy $01b4
    cpy #999
    bcc @sell
    lda #11
    jsl $0485b6
    rtl
@sell:
    rep #$20
    lda #63
    ldx #$0100
    ldy #$2220
    mvn #$00,#$7e
    sep #$20
    lda #0
    pha
    plb
    lda $01b2
    beq @empty
    sta f:$7e2261
    lda #$81
    sta $07af
    jsl closeBox
    jsl showBalance
    stz mode
    rtl
@empty:
    stz action
    jsl $01b72b
    inc $0725
    stz mode
    jsl showBalance
    ldy #366
    jsl $0089ac
    rtl
@buy:
    jsl loadStock
    lda #5
    sta $07b0
    lda #$81
    sta $07af
    jsl closeBox
    jsl showBalance
    stz mode
    rtl
@cancel:
    lda a:$48
    bmi :+
    rtl
:   jsl closeBox
    jmp .loword(showBalance)

shopResult:
    jsl showBalance
    stz $0d04
    ldx #$0350
    stx $10
    lda #$2e
    jsl $01a74e
    jsl $01b67a
    rtl

chooseService:
    ldx #$0620
    jsl loadYesNo
    lda a:$47
    bpl @done
    stz action
    stz mode
    lda choice
    beq :+
    ldy #27
    bra @open
:   ldy #28
@open:
    jsl $0089ac
@done:
    rtl

giveSupport:
    lda $01b2
    cmp #24
    bcc @space
    lda #$82
    sta $07af
    sta $0d67
@done:
    stz mode
    stz action
    rtl
@space:
    jsl $01c671
    bra @done
.assert * = $01d6f1, error, "counter actions length"

; Actions 13 and 14 share the refill. The robot offer (37) uses
; the same fade waits, then requests the completion dialogue.
.org $01d6f1
step = $072f
delay = $0725
healWithFade:
    lda step
    jsr $bf44
    .addr darkenRoom, waitFade, waitDark, waitFade, endRecovery
darkenRoom:
    jsl healParty
    lda #$a1
    sta $0716
    lda #$80
    sta $0717
    inc step
    lda #64
    sta delay
    rtl
healParty:
    ldy #0
@next:
    lda $0b00,y
    and #$c0
    cmp #$c0
    bne @skip
    rep #$20
    lda $0b0a,y
    sta $0b03,y
    lda $0b0c,y
    sta $0b05,y
@skip:
    sep #$20
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl
waitFade:
    lda $0716
    bne :+
    inc step
:   rtl
waitDark:
    dec delay
    bne :+
    lda #$61
    sta $0716
    lda a:$25
    sta a:$27
    inc step
:   rtl
endRecovery:
    stz step
    stz delay
    jmp .loword(continueText)

healWithFlash:
    lda step
    jsr $bf44
    .addr beginFlash, flash, endFlash
beginFlash:
    jsl healParty
    lda #96
    sta delay
    inc step
    lda #$22
    sta $2131
    rtl
flash:
    lda #0
    xba
    lda a:$4f
    and #3
    bne @tick
    lda a:$4f
    lsr
    lsr
    and #3
    tax
    lda #$e0
    sta $2132
    lda f:flashColors,x
    sta $2132
@tick:
    dec delay
    bne :+
    inc step
:   rtl
flashColors:
    .byte $3f,$5f,$7f,$9f
endFlash:
    lda #$e0
    sta $2132
    jmp .loword(endRecovery)
.assert * = $01d7b5, error, "healing action length"

; Dialogue actions 15–24. Trades return to the script to issue the reward.
storyBattle:
    lda #2
    sta a:$25
    lda #$84
    sta a:$24
    jmp .loword(finish)
eventFive:
    lda #5
    sta $01d8
    lda #$80
    sta $1648
    jmp .loword(finish)
scriptEvent:
    lda $072c
    sec
    sbc #102
    sta $01d8
    lda #$80
    sta $1648
    jmp .loword(finish)
hideCompanions:
    stz $0d08
    stz $0d04
    stz $0d0c
    jmp .loword(finish)
eventFour:
    lda #4
queueEvent:
    sta $01d8
    lda #$80
    sta $1648
    jmp .loword(finish)
payReward:
    rep #$20
    lda $01b4
    clc
    adc $0d53
    cmp #999
    bcc :+
    lda #999
:   sta $01b4
    sep #$20
    jmp .loword(finish)

tradeLaunch:
    lda #9
    jsl takeCard
    jmp .loword(continueText)
tradeStoryFrog:
    lda #32
    jsl takeCard
    jmp .loword(continueText)
takeCard:
    sta $10
    ldx #0
@scan:
    lda $0100,x
    cmp $10
    beq @remove
    inx
    inx
    cpx #48
    bcc @scan
    rtl
@remove:
    lda #0
    sta $0100,x
    sta $0101,x
    jsl $01c639
    rtl
eventTwenty:
    lda #20
    jmp .loword(queueEvent)
eventTwentyOne:
    lda #21
    jmp .loword(queueEvent)
.assert * = $01d84f, error, "reward and trade length"

; Actions 25–36. Confirm with A. A declined machine visit also
; drops the active side event and turns the player toward the exit.
rescueOffer:
    jsl yesNo
    lda a:$47
    bmi :+
    rtl
:   lda choice
    bne @decline
    stz $11
    lda $01b2
    asl
    sta $10
    ldy #0
@scan:
    lda $0100,y
    cmp #5
    bcc @select
    cmp #8
    beq @select
    cmp #14
    beq @select
    cmp #15
    beq @select
    iny
    iny
    cpy $10
    bcc @scan
@decline:
    lda #32
    jsl $03aeac
    lda $0170,x
    ora $11
    sta $0170,x
    jmp .loword(finish)
@select:
    rep #$20
    lda #63
    ldx #$0100
    ldy #$2220
    mvn #$00,#$7e
    sep #$20
    lda #0
    pha
    plb
    lda $01b2
    sta f:$7e2261
    jmp .loword(finish)

resumeEvent:
    jsl $01b61e
    jsl $01b67a
    stz a:$25
    jmp .loword(finish)
askMachine:
    ldx #$0662
    jsl loadYesNo
    lda a:$47
    bmi :+
    rtl
:   jsl $01b61e
    jsl $01b67a
    lda choice
    beq @done
    stz $1648
    stz a:$25
    stz $0d59
    stz $01d9
@done:
    jmp .loword(finish)

askSwitch:
    jsl yesNo
    lda a:$47
    bpl @done
    lda choice
    bne @close
    lda #$80
    sta $1648
    lda $01a0
    sec
    sbc #2
    sta $01d8
@close:
    stz mode
    stz action
    stz choice
@done:
    rtl
acknowledge:
    jsl yesNo
    lda a:$47
    bpl @done
    jsl $01b72b
    jmp .loword(continueText)
@done:
    rtl
eventSixty:
    lda #60
    sta $01d8
    lda #$80
    sta $1648
    jmp .loword(finish)
askFusion:
    ldx #$06a0
    jsl loadYesNo
    lda a:$47
    bpl @done
    lda choice
    beq @continue
    stz choice
    lda $0170
    ora #8
    sta $0170
@continue:
    jmp .loword(continueText)
@done:
    rtl
transformFrieza:
    lda #89
    sta $0ea3
    lda #26
    sta $121f
    lda #7
    sta $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
    stz $07b5
    jmp .loword(finish)
restoreField:
    jsl $03b301
fadeToField:
    lda #$a1
    sta $0716
    stz $24
    lda #3
    sta $25
    stz $07b5
    jmp .loword(finish)
resumeField:
    jmp .loword(fadeToField)
unusedAction:
    rtl
changeLeader:
    lda #57
    sta $0b01
    stz $0b1b
    jmp .loword(continueText)
.assert * = $01d98d, error, "dialogue choices length"

.org $01d98d
robotOffer:
    lda step
    jsr $bf44
    .addr askRobot, darkenRoom, waitFade, waitDark, waitFade, finishRobot
askRobot:
    ldx #$0664
    jsl loadYesNo
    lda a:$47
    bpl @cancel
    lda choice
    beq @heal
@decline:
    stz choice
    jsl $01b61e
    jsl $01b72b
    jsl $01b67a
    jmp .loword(continueText)
@cancel:
    lda a:$48
    bmi @decline
    rtl
@heal:
    inc step
    rtl
finishRobot:
    jsl finish
    stz step
    lda #68
    sta $01d8
    lda #$80
    sta $1648
    jmp .loword(finish)
.assert * = $01d9e0, error, "robot offer length"

; Actions 38–41. Consume the chosen item or open the searched object.
fieldDamage:
    lda #70
requestEvent:
    jsl $03f7de
    jmp .loword(finish)
consumeSelection:
    lda #0
    xba
    lda $7e2262
    tax
    lda #0
    sta $0100,x
    sta $0101,x
    jsl $01c639
    lda #14
    jsl $039b7f
    lda $0170,x
    ora $11
    sta $0170,x
    jmp .loword(continueText)
openObject:
    jsl $03977c
    lda $1000,x
    and #$e0
    ora #$10
    sta $1000,x
    lda #71
startSearch:
    jsl requestEvent
    stz action
    stz mode
    rtl
searchReward:
    jsl $03977c
    lda #74
    jmp .loword(startSearch)

; Battle training and the gravity selector.
nextMatch:
    ldx #$0622
    jsl loadYesNo
    lda a:$47
    bpl @done
    stz $1661
    lda choice
    beq @again
    jsl $01b72b
    jsl $03a636
    jmp .loword(continueText)
@again:
    stz $0c40
    jsl finish
    inc $10c5
    lda #2
    sta $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
    stz $15fa
@done:
    rtl
leaveTraining:
    jsl finish
    stz $01d6
    stz $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
    rtl
checkSessions:
    lda $01e4
    bne @available
    jsl finish
    ldy #334
    jsl $0089ac
    stz $01d6
    rtl
@available:
    jmp .loword(continueText)

chooseGravity:
    ldx #$06ea
    lda a:$47
    bpl @move
    lda choice
    cmp #9
    beq @hundred
    lda #$ff
    sta $1612
    bra @confirm
@hundred:
    ldy #$8081
    sty $1610
    ldy #$ff80
    sty $1612
@confirm:
    jmp .loword(continueText)
@move:
    lda a:$48
    and #12
    beq @done
    cmp #8
    beq @up
    inc choice
    lda choice
    cmp #10
    bcc @draw
    stz choice
    bra @draw
@up:
    dec choice
    bpl @draw
    lda #9
    sta choice
@draw:
    lda choice
    cmp #9
    beq @drawHundred
    inc
    ora #$80
    pha
    rep #$20
    lda #$2401
    sta $7e3000,x
    inx
    inx
    sep #$20
    pla
    sta $7e3000,x
    sta $1610
    lda #$24
    sta $7e3001,x
    bra @zero
@done:
    rtl
@drawHundred:
    rep #$20
    lda #$2481
    sta $7e3000,x
    inx
    inx
    lda #$2480
    sta $7e3000,x
@zero:
    rep #$20
    inx
    inx
    lda #$2480
    sta $7e3000,x
    sta $1611
    sep #$20
    jsl $01b67a
    lda choice
    cmp #10
    bcc :+
    lda #9
    sta choice
:   sta $1651
    clc
    adc #91
    sta $0ea3
    rtl
initialGravity:
    ldy #$8081
    sty $1610
    lda #$ff
    sta $1612
    jmp .loword(continueText)

; Keep the motor running through the reward pause. Stop the cave
; switch immediately when the first message is acknowledged.
timedSound:
    lda step
    jsr $bf44
    .addr startMotor,waitMotor
startMotor:
    lda #17
    jsl $0485b6
    inc step
    lda #96
    sta $0726
    rtl
waitMotor:
    dec $0726
    bpl @done
    stz $0726
    stz step
    jsl continueText
    lda #$91
    jsl $0485b6
@done:
    rtl
stopSwitch:
    lda #$92
    jsl $0485b6
    jmp .loword(continueText)
completeTraining:
    jsl finish
    lda #3
    sta $25
    lda #$a1
    sta $0716
    stz $24
    stz $01d6
    rtl
saveParty:
    lda #20
    jsl removeTail
    jsl $03e419
    lda $01bb
    cmp #1
    beq :+
    jsl $03e4d1
:   jmp .loword(continueText)
removeTail:
    sta $00
    ldy #0
@scan:
    lda $0100,y
    cmp $00
    beq @remove
    iny
    iny
    cpy #48
    bcc @scan
    rtl
@remove:
    lda #0
    sta $0100,y
    sta $0101,y
    jsl $01c639
    rtl
endFlight:
    stz $01bc
    jmp .loword(continueText)
.assert * = $01dbdc, error, "end of dialogue handlers"
.endscope


; Player-facing probe and interaction with buildings, ladders and chests.
.segment "FIELD_CONTACT"
.org $03953e
.a8
.i16
.scope Contact
; The half-open hit box is centered on the probe. Adding the radius
; before the unsigned comparison rejects either side in one branch.
.macro insideProbe slot, miss
    rep #$20
    lda slot+2,x
    sec
    sbc $00
    clc
    adc $04
    cmp $14
    bcs miss
    lda slot+4,x
    sec
    sbc $02
    clc
    adc $06
    cmp $16
    bcs miss
    sep #$20
.endmacro

talk:
    lda $01bc
    lsr
    bcs @none
    jsl facingPoint
    ldx #0
@resident:
    lda $1180,x
    bpl @miss
    jsl residentBounds
    insideProbe $1180, @miss
    phx
    jsl $03f0a7
    plx
    clc
    rtl
@miss:
    sep #$20
@advance:
    jsl $008b0e
    inx
    cpx #$70
    bcs @none
    bra @resident
@none:
    sec
    rtl

.macro playerPoint
    ldy $01a2
    sty $00
    ldy $01a4
    sty $02
.endmacro

facingPoint:
    playerPoint
    lda $0d59
    and #3
    jsr $8000
    .addr @down, @up, @left, @right
@down:
    rep #$20
    lda $02
    clc
    adc #4
    bra @vertical
@up:
    rep #$20
    lda $02
    sec
    sbc #8
@vertical:
    sta $02
    sep #$20
    rtl
@left:
    rep #$20
    lda $00
    sec
    sbc #4
    bra @horizontal
@right:
    rep #$20
    lda $00
    clc
    adc #4
@horizontal:
    sta $00
    sep #$20
    rtl

residentBounds:
    phx
    and #63
    xba
    lda #0
    sta $05
    sta $15
    sta $07
    sta $17
    xba
    rep #$20
    asl
    tax
    sep #$20
    lda $039a28,x
    sta $04
    asl
    sta $14
    inx
    lda $039a28,x
    sta $06
    asl
    sta $16
    plx
    rtl

; A match returns with carry clear. Scenery takes priority over residents.
atPlayer:
    playerPoint
    jsl bounds
    ldx #0
@object:
    lda $1000,x
    bpl @outside
    insideProbe $1000, @outside
    rtl
@outside:
    sep #$20
@nextObject:
    jsl $008b0e
    cpx #$c0
    bcc @object
    playerPoint
    ldx #0
@person:
    lda $1180,x
    bpl @far
    jsl residentBounds
    insideProbe $1180, @far
    rtl
@far:
    sep #$20
@nextPerson:
    jsl $008b0e
    inx
    cpx #$70
    bcc @person
    rtl

door:
    jsl facingPoint
    lda $01bc
    lsr
    bcc scan
    sec
    rtl
scan:
    ldx #0
scanNext:
    lda $1000,x
    bmi :+
    jmp .loword(nextObject)
:   jsl bounds
    rep #$20
    lda $1002,x
    sec
    sbc $00
    clc
    adc $04
    cmp $14
    bcs @miss
    lda $1004,x
    sec
    sbc $02
    clc
    adc $06
    cmp $16
    bcc @hit
@miss:
    jmp .loword(nextObject)
@hit:
    sep #$20
    lda $1000,x
    and #31
    cmp #25
    bne @ladder
    lda $0d59
    lsr
    bcc @action
    jmp .loword(deck21)
@ladder:
    cmp #26
    bne @action
    jmp .loword(deck20)
@action:
    lda $1000,x
    cmp #$c0
    bcs @blocked
    lda $1001,x
    cmp #160
    bcs @blocked
    lda a:$44
    and #15
    cmp #8
    bne @blocked
    lda $1000,x
    and #31
    cmp #10
    beq @blocked
    cmp #5
    bne @enter
    lda $01a0
    cmp #11
    bne @enter
    lda #44
    sta $01d8
    lda #$80
    sta $1648
    clc
    rtl
@enter:
    lda #$84
    jsl $0485a1
    lda $1001,x
    sta $01bd
    lda #1
    sta $24
    lda #3
    sta $25
    lda #$a1
    sta $0716
    lda $1000,x
    and #63
    sta $0d87
@blocked:
    clc
    rtl
repeatScan:
    jmp .loword(scanNext)
nextObject:
    sep #$20
    jsl $008b0e
    cpx #192
    bcc repeatScan
    sec
    rtl
deck21:
    lda #21
    bra changeDeck
deck20:
    lda #20
changeDeck:
    sta $01a0
    lda #3
    sta $25
    stz $24
    lda #$a1
    sta $0716
    rtl

bounds:
    phx
    and #63
    xba
    lda #0
    sta $05
    sta $15
    sta $07
    sta $17
    xba
    rep #$20
    asl
    tax
    sep #$20
    lda $039aa8,x
    sta $04
    asl
    sta $14
    inx
    lda $039aa8,x
    sta $06
    asl
    sta $16
    plx
    rtl

; Search accepts scenery IDs 160–210 within a twelve-pixel radius.
findSearchObject:
    jsl facingPoint
    ldx #0
@slot:
    lda $1000,x
    bpl @advance
    lda $1001,x
    cmp #160
    bcc @advance
    cmp #211
    bcs @advance
    rep #$20
    lda $1002,x
    sec
    sbc $00
    clc
    adc #12
    cmp #24
    bcs @advance
    lda $1004,x
    sec
    sbc $02
    clc
    adc #12
    cmp #24
    bcs @advance
    sep #$20
    rtl
@advance:
    sep #$20
    jsl $008b0e
    cpx #192
    bcc @slot
    sep #$20
    sec
    rtl
.assert * = $0397c5, error, "field contact length"
.endscope
.segment "SHOP_STOCK"
.org $0397c5
.a8
.i16
cards = $7e2220
count = $7e2261
loadStock:
.scope Counters
    lda #3
    sta $02
    ldx #0
@find:
    lda $03982f,x
    cmp $01bd
    beq @stock
    inx
    bra @find
@stock:
    rep #$20
    txa
    asl
    clc
    adc #$9851
    sta $00
    lda [$00]
    sta $00
    sep #$20
    lda #0
    sta count
    ldx #0
    ldy #0
@copy:
    lda [$00],y
    cmp #$ff
    beq @attributes
    sta cards,x
    lda count
    inc
    sta count
    iny
    inx
    inx
    bra @copy
@attributes:
    lda count
    sta $00
    ldx #0
@next:
    lda cards,x
    phx
    xba
    lda #0
    xba
    tax
    lda $01c584,x
    plx
    sta cards+1,x
    inx
    inx
    dec $00
    bpl @next
    rtl
.assert * = $03982f, error, "shop stock length"

.segment "TALK"
.org $039ae8
talk:
    jsl findSpeaker
    bcc @found
    ldy #49
    jsl $0089ac
    rtl
@found:
    phx
    jsl prepareReply
    plx
    lda $1181,x
    cmp #103
    bne :+
    jmp .loword(firstEvent)
:   cmp #108
    bne :+
    jmp .loword(secondEvent)
:   asl
    sta a:$00
    stz a:$01
    lda #3
    sta $02
    rep #$20
    lda #$9df1
    clc
    adc $00
    sta $00
    lda [$00]
    sta $00
    sep #$20
    ldy #0
@rule:
    lda [$00],y
    bmi @test
    and #$40
    bne @set
    jmp .loword(openScript)
@test:
    and #31
    sta $07ad
    jsl flagMask
    lda $0170,x
    and $11
    bne @jump
    iny
    iny
    iny
    bra @rule
@jump:
    iny
    lda [$00],y
    sec
    sbc $00
    tay
    bra @rule
@set:
    lda [$00],y
    and #31
    sta $07ae
    jsl flagMask
    lda $0170,x
    ora $11
    sta $0170,x
    iny
    bra @rule
openScript:
    rep #$20
    iny
    lda [$00],y
    cmp #$ffff
    beq @silent
    tay
    sep #$20
    jsl $0089ac
    rtl
@silent:
    sep #$20
    rtl

flagMask:
    and #31
    sta $10
    lsr
    lsr
    lsr
    sta $12
    stz $13
    lda #0
    xba
    lda $10
    and #7
    tax
    lda f:masks,x
    sta $11
    ldx $12
    rtl
masks:
    .byte 1,2,4,8,16,32,64,128
firstEvent:
    lda #67
    jsl $03f7de
    rtl
secondEvent:
    lda #76
    jsl $03f7de
    rtl

; Only counter tiles borrow one extra step for the interaction probe.
findSpeaker:
    lda $0d88
    cmp #$44
    bne @near
    ldy $01a2
    sty $0d5a
    ldy $01a4
    sty $0d5c
    jsl stepForward
    jsl Contact::talk
    php
    ldy $0d5a
    sty $01a2
    ldy $0d5c
    sty $01a4
    plp
    rtl
@near:
    jsl Contact::talk
    rtl

stepForward:
    lda $0d59
    jsr $8000
    .addr down,up,left,right
down:
    rep #$20
    lda $01a4
    clc
    adc #16
    bra setY
up:
    rep #$20
    lda $01a4
    sec
    sbc #16
setY:
    sta $01a4
    sep #$20
    rtl
left:
    rep #$20
    lda $01a2
    sec
    sbc #16
    bra setX
right:
    rep #$20
    lda $01a2
    clc
    adc #16
setX:
    sta $01a2
    sep #$20
    rtl
.assert * = $039c22, error, "talk length"

; Each speaker can prepare a reward, update conditions, or start an event
; before the shared dialogue rules at $03:9DF1 select a line.
prepareReply:
    lda #0
    xba
    lda $1181,x
    cmp #96
    bcs @done
    asl
    tax
    jmp (.loword(speakerActions),x)
@done:
    rtl
speakerActions:
    .addr turtle,credits,radar,idle,idle,idle,idle,idle
    .addr idle,gohan,idle2,idle2,idle2,idle2,idle2,training
    .addr idle3,partyCheck,partyCheck,partyCheck,partyCheck,oolong,idle4,idle4
    .addr idle4,kiCard,training,idle5,idle5,idle5,training,piccolo
    .addr yajirobe,yajirobe,yajirobe,yajirobe,yajirobe,yajirobe,yajirobe,idle
    .addr yajirobe,scouterTrade,idle,idle,idle,idle,idle,idle
    .repeat 8
        .addr outdoor
    .endrepeat
    .addr healthCheck,outdoor,outdoor,outdoor,names,names,outdoor,outdoor
    .repeat 28
        .addr outdoor
    .endrepeat
    .addr start55,outdoor,outdoor,outdoor
turtle:
    lda #25
card:
    sta $1640
    lda #$40
    sta $1641
    rtl
credits:
    lda #$84
    sta $1610
    lda #$80
    sta $1611
    lda #$ff
    sta $1612
    lda #40
    sta $0d53
    stz $0d54
    rtl
radar:
    lda #23
radarStoryCard:
    sta $1640
    lda #$50
    sta $1641
    rtl
idle:
    rtl
gohan:
    lda #26
    bra radarStoryCard
idle2:
    rtl
training:
    lda #$40
    sta $01d6
    lda #1
    sta $0725
    rtl
idle3:
    rtl
partyCheck:
    lda #5
    jsl $03f021
    bcc @clear
    lda $0172
    and #2
    beq @clear
    lda $0172
    ora #$20
    sta $0172
    bra @give
@clear:
    lda $0172
    and #$df
    sta $0172
@give:
    lda #4
    jmp .loword(card)

; Oolong remembers seeing Launch in the bag (story flag 13).
oolong:
    ldx #0
    lda $01b2
    dec
    sta $00
@check:
    lda $0100,x
    cmp #9
    bne @next
    lda #13
    jsl flagMask
    lda $0170,x
    ora $11
    sta $0170,x
    bra @food
@next:
    inx
    inx
    dec $00
    bpl @check
@food:
    lda #32
    jmp .loword(card)
idle4:
    rtl
kiCard:
    lda #4
    jmp .loword(card)
    lda #24
    jmp .loword(card)
idle5:
    rtl
piccolo:
    lda #29
    jmp .loword(card)
yajirobe:
    lda #18
    jmp .loword(card)
scouterTrade:
    lda #65
    jsl $03f7de
    rtl
outdoor:
    rtl
healthCheck:
    rep #$20
    lda $0b03
    cmp #14
    bcs @healthy
    sep #$20
    lda $0170
    ora #4
    bra @save
@healthy:
    sep #$20
    lda $0170
    and #$fb
@save:
    sta $0170
    rtl
names:
    ldy #$8052
    sty $1640
    sty $1642
    lda #11
    jsl $03f021
    bcs :+
    ldy #$8061
    sty $1640
:   lda #12
    jsl $03f021
    bcs :+
    ldy #$8054
    sty $1642
:   rtl
start55:
    lda #$e0
    sta $2132
    lda #55
    jsl $03f7de
    rtl
.assert * = $039df1, error, "speaker actions length"
.endscope

; Search shares Talk's story flag interpreter. A missed object search
; checks the terrain, then the two rooms with hidden rewards.
.segment "SEARCH_FIELD"
.org $039fd7
.a8
.i16
.scope SearchField
    jsl Contact::findSearchObject
    bcc found
    jsl terrain
    bcs @done
    jsl rooms
    bcs @done
    ldy #6
    jsl $0089ac
@done:
    rtl
found:
    phx
    jsl prepare
    plx
    txa
    sta $7e2264
    lda $1001,x
    sec
    sbc #160
    asl
    sta a:$00
    stz a:$01
    lda #3
    sta $02
    rep #$20
    lda #$a24b
    clc
    adc $00
    sta $00
    lda [$00]
    sta $00
    sep #$20
    jmp $9b28
terrain:
    jsl $018627
    lda $0d88
    and #$40
    bne :+
    clc
    rtl
:   lda $0d88
    and #63
    beq :+
    clc
    rtl
:   lda $01a0
    cmp #12
    beq @spring
@heal:
    ldy #95
    jsl $0089ac
    sec
    rtl
@spring:
    jsl $01b61e
    lda $01a3
    cmp #7
    bne @west
    lda #16
    jsl Counters::flagMask
    lda $0170,x
    and $11
    bne @heal
    lda #$e0
    sta $2132
    lda #31
    jmp .loword(startEvent)
@west:
    lda #$e0
    sta $2132
    lda #32
    jmp .loword(startEvent)
rooms:
    lda $01a1
    bmi :+
@miss:
    clc
    rtl
:   lda $01bd
    cmp #40
    bne :+
    jmp .loword(cargo)
:   cmp #59
    bne @miss
    jmp .loword(credits)
cargo:
    lda $0d59
    lsr
    bcc @miss
    lda $01a2
    cmp #104
    bcc @miss
    cmp #112
    bcc @right
    cmp #128
    bcs @miss
    lda $0d59
    cmp #1
    bne @miss
    lda $01a4
    cmp #100
    bcc @test
@miss:
    clc
    rtl
@right:
    lda $0d59
    cmp #3
    bne @miss
    lda $01a4
    cmp #84
    bcc @miss
    cmp #100
    bcs @miss
@test:
    lda #3
    jsl Counters::flagMask
    lda $0170,x
    and $11
    bne @miss
    lda #19
startEvent:
    sta $01d8
    lda #$80
    sta $1648
    sec
    rtl
credits:
    lda $01a2
    bpl @miss
    lda $0d88
    cmp #$41
    bne @miss
    lda #22
    jsl Counters::flagMask
    lda $0170,x
    and $11
    bne @miss
    jsl $01b61e
    lda #30
    jmp .loword(startEvent)
@miss:
    clc
    rtl

prepare:
    lda #0
    xba
    lda $1001,x
    sec
    sbc #160
    asl
    tax
    jmp (.loword(rewards),x)
    rtl
rewards:
    .addr hp50,damage,empty,damage,empty,hp50,empty,shenron
    .addr damage,emptyJar,yajirobe,loseCard,damage,shenron,blank,blank
    .addr blank,blank,blank,blank,blank,blank,blank,blank
    .addr redraw,attack,flight,kai,flight,recovery,noGift,noGift
    .addr shenron,hpFull,fortyCredits,trap,empty,recovery,trap,grandpa
    .addr goku,trap,technique,recovery,trap,scouter,flight,grandpa
    .addr trap,piccolo,elder
hp50:
    lda #1
    jmp .loword(Counters::card)
damage:
    sep #$20
    lda #0
    xba
    lda a:$2f
    and #7
    tax
    lda f:tens,x
    ora #$80
    sta $1610
    lda #$80
    sta $1611
    lda #$ff
    sta $1612
    sta $1613
    lda f:amounts,x
    sta $1651
    lda #0
    sta $1652
    rtl
tens:
    .byte 1,1,1,2,2,3,4,5
amounts:
    .byte 10,10,10,20,20,30,40,50
empty:
    rtl
recovery:
    lda #8
    jmp .loword(Counters::card)
emptyJar:
    rtl
yajirobe:
    lda #18
    jmp .loword(Counters::card)

; The first unprotected card is taken. If all are protected, flag 14
; selects the empty response instead.
loseCard:
    ldx #0
    txa
    xba
    lda $01b2
    asl
    tay
    sty $10
@scan:
    lda $0101,x
    and #4
    beq @select
    inx
    inx
    cpx $10
    bcc @scan
    lda #14
    jsl Counters::flagMask
    lda $0170,x
    ora $11
    sta $0170,x
    rtl
@select:
    txa
    sta $7e2262
    lda $0100,x
    jmp .loword(Counters::card)
shenron:
    lda #14
    jmp .loword(Counters::card)
blank:
    rtl
redraw:
    lda #13
    jmp .loword(Counters::card)
attack:
    lda #10
    jmp .loword(Counters::card)
flight:
    lda #22
    jmp .loword(Counters::card)
kai:
    lda #5
    jmp .loword(Counters::card)
noGift:
    rtl
hpFull:
    lda #0
    jmp .loword(Counters::card)
fortyCredits:
    lda #$84
    sta $1610
    lda #$80
    sta $1611
    lda #$ff
    sta $1612
    lda #40
    sta $0d53
    rtl
trap:
    jmp .loword(damage)
grandpa:
    lda #7
    jmp .loword(Counters::card)
goku:
    lda #28
    jmp .loword(Counters::card)
technique:
    lda #12
    jmp .loword(Counters::card)
scouter:
    lda #17
    jmp .loword(Counters::card)
piccolo:
    lda #29
    jmp .loword(Counters::card)
elder:
    lda #6
    jmp .loword(Counters::card)
.assert * = $03a24b, error, "search length"
.endscope
