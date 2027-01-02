; Event interpreter. The portable engine decodes these commands into
; StoryCommand records before play. See story.c and engine/story.c.
.segment "STORY_DISPATCH"
.org $03ab4d
.a8
.i16
; giveSupport in text.s enters mode $82 when all 24 slots are full.
; Open the inventory for a discard or decline the incoming card.
.scope FullInventory
phase = $07b0
mode = $07af
    lda phase
    jsr $8000
    .addr prompt, choose, openBag, waitBag, finish, decline
prompt:
    jsl $008996
    stz $110b
    ldy #91
    jmp $a3eb
choose:
    ldx #$066a
    jsl $01d54f
    lda $47
    bpl @done
    lda $0734
    bne @no
    inc phase
    rtl
@no:
    lda $1641
    and #16
    beq @ordinary
    ldy #93
    jmp $a3eb
@ordinary:
    ldy #92
    jsl $0089ac
    lda #5
    sta phase
@done:
    rtl
openBag:
    lda mode
    ora #$40
    sta mode
    jsl $01b61e
    ldy #0
    sty $0d7d
    lda #255
    sta $7e4810
    lda #1
    sta $4f
    lda #2
    jsl $01be70
    inc phase
    rtl
waitBag:
    jsl $01881f
    lda a:$0026
    cmp #1
    bne @waiting
    stz a:$0026
    inc phase
    jsl $01c671
@waiting:
    rtl
finish:
    jsl $01b6ac
    jsl $01b6bf
    lda $1648
    bmi @story
    lda #1
    sta a:$0025
    sta a:$0026
    stz $0d60
@clear:
    stz mode
    stz phase
    rtl
@story:
    lda #5
    sta a:$0025
    stz a:$0026
    bra @clear
decline:
    jsl $01b61e
    jsl $01b67a
    dec phase
    rtl
.endscope
.assert * = $03ac0b, error, "full inventory prompt size"

.scope Story
eventId = $01d8
command = $01d9
phase = $01da
offset = $01dc
stream = $a5
status = $1648
actors = $1671
flags = $0170
actorIndex = $164b
pathId = $164c
pathOffset = $164d
direction = $164f
speed = $1650
duration = $1652

fetch:
    jsl readByte
    sta command
    lda status
    and #$bf
    sta status
    rtl
readByte:
    lda #0
    xba
    ldy offset
    lda [stream],y
    rep #$20
    inc offset
    sep #$20
    rtl

; An unfinished command keeps its phase and runs again next frame.
update:
    jsl drawActors
    jsl drawScenery
    lda status
    bpl @done
    and #$40
    beq dispatch
    jsl fetch
@done:
    rtl
dispatch:
    lda #0
    xba
    lda command
    asl
    tax
    jmp (.loword(handlers),x)
handlers:
    .addr beginEvent, endEvent, menu, placeActor, moveActor, dialogue, sound, music
    .addr unused, unused, unused, ifFlag, setFlag, clearFlag
    .addr showScreenActor, moveScreenActor, delay, battle, jump, assignment
    .addr endWithMessage, moveWalker, clearWindow, walk
    .addr transition, placePlayer, clearField, scene, recruit, insert, loadBackdrop
    .addr callFirst, returnFirst, setMode, saveView, restoreView, actorArt
    .addr callSecond, returnSecond, followWalk, screenEffect, startScene
    .addr removeWalker, restoreHero, mapChange, keepWindow, changeEvent
    .addr incrementField, trainingBattle, saveOrder, beginEvent

beginEvent:
    lda #6
    sta $02
    sta a:stream+2
    lda #0
    xba
    lda eventId
    rep #$20
    asl
    clc
    adc #$d109
    sta $00
    lda [$00]
    sta stream
    stz offset
    stz $1649
    stz actors
    sep #$20
complete:
    lda status
    ora #$40
    sta status
    stz phase
    rtl
endEvent:
    stz status
    stz command
    lda #$80
    sta $0d67
    stz $0d60
    stz $07af
    lda #1
    sta $25
    sta $26
    stz $0c41
    stz $0ea2
    jsl $01b61e
    jsl $01b67a
    rtl
menu:
    lda $0d66
    pha
    jsl readByte
    sta $0d66
    jsl $01a4eb
    jsl $01b67a
    pla
    sta $0d66
    jmp .loword(complete)

; Each actor occupies seven bytes. Leave the command pending if all
; slots are occupied.
placeActor:
    ldx #0
@find:
    lda actors,x
    bpl @free
    jsl $008b0e
    inx
    cpx #48
    bcc @find
    rtl
@free:
    lda #$80
    sta actors,x
    jsl readByte
    sta actors+1,x
    ora actors,x
    sta actors,x
    ldy offset
    rep #$20
    lda [stream],y
    sta actors+2,x
    iny
    iny
    lda [stream],y
    sta actors+4,x
    iny
    iny
    sep #$20
    sty offset
    lda #0
    sta actors+6,x
    jmp .loword(complete)

moveActor:
    lda phase
    jsr $8000
    .addr selectPath, readSegment, stepSegment
selectPath:
    jsl readByte
    sta $4202
    lda #7
    sta $4203
    xba
    xba
    nop
    ldy $4216
    sty actorIndex
    jsl readByte
    sta pathId
    stz pathOffset
    stz pathOffset+1
    inc phase
    rtl
readSegment:
    lda #6
    sta $02
    lda #0
    xba
    lda pathId
    rep #$20
    asl
    clc
    adc #$dfae
    sta $00
    lda [$00]
    sta $00
    sep #$20
    ldy pathOffset
    lda [$00],y
    cmp #$ff
    beq @end
    sta direction
    iny
    lda [$00],y
    sta speed
    stz speed+1
    iny
    lda [$00],y
    sta duration
    iny
    sty pathOffset
    inc phase
    rtl
@end:
    stz phase
    stz phase+1
    jmp .loword(complete)
stepSegment:
    dec duration
    lda duration
    cmp #$f1
    bcc @move
    dec phase
    rtl
@move:
    lda #0
    xba
    lda actorIndex
    tax
    lda direction
    asl
    sta actors+6,x
    lda direction
    jsr $8000
    .addr down, up, left, right
down:
    rep #$20
    lda actors+4,x
    clc
    adc speed
    bra storeY
up:
    rep #$20
    lda actors+4,x
    sec
    sbc speed
storeY:
    sta actors+4,x
    sep #$20
    rtl
left:
    rep #$20
    lda actors+2,x
    sec
    sbc speed
    bra storeX
right:
    rep #$20
    lda actors+2,x
    clc
    adc speed
storeX:
    sta actors+2,x
    sep #$20
    rtl

dialogue:
    lda phase
    bne @wait
    ldy offset
    rep #$20
    lda [stream],y
    tay
    sep #$20
    jsl $0089ac
    inc phase
    rep #$20
    inc offset
    inc offset
    sep #$20
@return:
    rtl
@wait:
    lda $071b
    bmi @return
    jmp .loword(complete)

sound:
    jsl readByte
    jsl $0485b6
    jmp .loword(complete)
music:
    jsl readByte
    jsl $0485a1
    jmp .loword(complete)
unused:
    rtl

; Absolute branch destinations in bank 6 become offsets in the event.
ifFlag:
    jsl readByte
    jsl locateFlag
    lda flags,x
    and $11
    beq skipBranch
    iny
branch:
    rep #$20
    lda stream
    sta $10
    lda [stream],y
    sec
    sbc $10
    sta offset
branchDone:
    sep #$20
    jmp .loword(complete)
skipBranch:
    rep #$20
    inc offset
    inc offset
    sep #$20
    bra branchDone
locateFlag:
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
    lda f:$039b9b,x
    sta $11
    ldx $12
    rtl
setFlag:
    jsl readByte
    jsl locateFlag
    lda flags,x
    ora $11
    sta flags,x
    jmp .loword(complete)
clearFlag:
    jsl readByte
    jsl locateFlag
    lda #$ff
    eor $11
    sta $11
    lda flags,x
    and $11
    sta flags,x
    jmp .loword(complete)
.assert * = $03aef2, error, "Event dispatch size changed"

; Stage tile graphics before enabling the screen actor. Screen
; coordinates are stored in Y, X order beginning at slot byte 2.
screenActors = $0d00
showScreenActor:
    lda phase
    bne @show
    ldy #0
@scan:
    lda screenActors,y
    bpl @found
    .repeat 4
        iny
    .endrepeat
    bra @scan
@found:
    sty actorIndex
    tya
    lsr
    lsr
    ora #$c0
    sta $0d75
    jsl readByte
    ldy actorIndex
    sta screenActors+1,y
    jsl readByte
    ldy actorIndex
    and #$7f
    sta screenActors,y
    ldy offset
    rep #$20
    lda [stream],y
    sta $0d7a
    inc offset
    inc offset
    ldy offset
    lda [stream],y
    ldy actorIndex
    sta screenActors+2,y
    inc offset
    inc offset
    sep #$20
    jsl $01c987
    inc phase
    rtl
@show:
    ldy actorIndex
    lda screenActors,y
    ora #$80
    sta screenActors,y
    lda #0
    xba
    lda screenActors+2,y
    sec
    sbc #16
    rep #$20
    asl
    asl
    sta $10
    sep #$20
    lda #0
    xba
    lda screenActors+3,y
    sec
    sbc #16
    lsr
    lsr
    lsr
    rep #$20
    clc
    adc $10
    asl
    sta $10
    sep #$20
    lda #$2e
    jsl $01a74e
    stz phase
    jmp .loword(complete)

moveScreenActor:
    lda phase
    jsr $8000
    .addr selectPath, readSegment, stepScreen
stepScreen:
    dec speed+1
    bpl @step
    dec phase
    rtl
@step:
    lda #0
    xba
    lda actorIndex
    tax
    lda direction
    jsr $8000
    .addr screenDown, screenUp, screenRight, screenLeft
screenDown:
    rep #$20
    lda screenActors+2,x
    clc
    adc speed
    bra screenY
screenUp:
    rep #$20
    lda screenActors+2,x
    sec
    sbc speed
screenY:
    sta screenActors+2,x
    sep #$20
    rtl
screenRight:
    rep #$20
    lda screenActors+3,x
    clc
    adc speed
    bra screenX
screenLeft:
    rep #$20
    lda screenActors+3,x
    sec
    sbc speed
screenX:
    sta screenActors+3,x
    sep #$20
    rtl

; The counter wraps, so a zero operand waits 256 frames.
delay:
    lda phase
    bne @count
    jsl readByte
    sta actorIndex
    inc phase
@return:
    rtl
@count:
    dec actorIndex
    bne @return
    jmp .loword(complete)
battle:
    lda phase
    bne battleResult
    jsl readByte
    sta $0ea3
    jsl readByte
    sta actorIndex
    inc phase
    lda #$84
    jsl $0485a1
    jsl $0097e9
    jsl $02d314
    rtl
battleResult:
    lda $15fa
    cmp #$80
    bne @skip
    ldy offset
    jmp .loword(branch)
@skip:
    rep #$20
    inc offset
    inc offset
    sep #$20
    jmp .loword(complete)
jump:
    ldy offset
    jmp .loword(branch)
; The portable decoder maps these addresses to named story operations.
assignment:
    ldy offset
    rep #$20
    lda [stream],y
    sta $00
    inc offset
    inc offset
    sep #$20
    stz $02
    jsl readByte
    sta [$00]
    jmp .loword(complete)
endWithMessage:
    jsl endEvent
    lda #1
    sta $25
    ldy #94
    jsl $0089ac
    rtl

; Move one of the seven-byte field walkers into the story cast.
moveWalker:
    .repeat 2, slot
        jsl readByte
        sta $4202
        lda #7
        sta $4203
        xba
        xba
        nop
        .if slot = 0
            ldx $4216
        .else
            ldy $4216
        .endif
    .endrepeat
    lda #6
    sta $10
    stx $12
@copy:
    lda $1180,x
    sta actors,y
    inx
    iny
    dec $10
    bpl @copy
    ldx $12
    lda #0
    sta $1180,x
    jmp .loword(complete)
clearWindow:
    jsl $01b61e
    jsl $01b67a
    lda #$e0
    sta $2132
    jmp .loword(complete)

; Unlike actors, the player stops before moving on the zero tick.
walk:
    lda phase
    jsr $8000
    .addr playerPath, readSegment, playerStep
playerPath:
    jsl readByte
    sta pathId
    stz pathOffset
    stz pathOffset+1
    inc phase
    rtl
playerStep:
    dec duration
    bne @step
    dec phase
    rtl
@step:
    lda #0
    xba
    lda actorIndex
    tax
    lda direction
    asl
    clc
    adc #4
    cmp #10
    bne @pose
    lda #8
@pose:
    sta $01e3
    lda a:$004f
    lsr
    lsr
    and #1
    ora $01e3
    sta $01e3
    lda direction
    sta $0d59
    jsr $8000
    .addr playerDown, playerUp, playerLeft, playerRight
playerDown:
    rep #$20
    lda $01a4
    clc
    adc speed
    bra playerY
playerUp:
    rep #$20
    lda $01a4
    sec
    sbc speed
playerY:
    sta $01a4
    sep #$20
    rtl
playerLeft:
    rep #$20
    lda $01a2
    sec
    sbc speed
    bra playerX
playerRight:
    rep #$20
    lda $01a2
    clc
    adc speed
playerX:
    sta $01a2
    sep #$20
    rtl
.assert * = $03b155, error, "Story walk size changed"

transition:
    lda #5
    sta $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
    jmp .loword(complete)
placePlayer:
    lda #0
    sta $10
    stz $11
@copy:
    jsl readByte
    ldy $10
    sta $01aa,y
    inc $10
    lda $10
    cmp #4
    bcc @copy
    rep #$20
    lda $01aa
    sec
    sbc #128
    sta $01a6
    lda $01ac
    sec
    sbc #120
    sta $01a8
    sep #$20
    jmp .loword(complete)
clearField:
    ldy offset
    rep #$20
    lda [stream],y
    sta $00
    inc offset
    inc offset
    sep #$20
    lda #0
    sta $02
    sta [$00]
    jmp .loword(complete)
scene:
    lda phase
    bmi @run
    jsl readByte
    sta $166a
    lda #$80
    sta phase
    stz $1669
@return:
    rtl
@run:
    jsl runScene
    lda $1669
    bmi @return
    jmp .loword(complete)

; Recruit by growth path and level. Initialize current HP and KI
; from the calculated maxima, then look up the character attribute.
heroes = $0b00
recruit:
    jsl readByte
    sta $10
    jsl readByte
    sta $11
    jsl addMember
    rtl
addMember:
    ldx #0
@find:
    lda heroes,x
    and #$c0
    beq @found
    jsl $008afc
    cpx #$120
    bcc @find
    ldx #0
@found:
    jsl initializeHero
    inc $01bb
    jmp .loword(complete)
initializeHero:
    lda #0
    sta heroes+7,x
    sta heroes+8,x
    sta heroes+9,x
    sta heroes+12,x
    sta heroes+13,x
    lda $10
    sta heroes+28,x
    lda $11
    sta heroes+2,x
    lda #$c0
    sta heroes,x
    rep #$20
    txa
    tay
    sep #$20
    phy
    jsl $0089b8
    ply
    jsl $008ad6
    jsl $01c0fd
    rep #$20
    lda heroes+10,y
    sta heroes+3,y
    lda heroes+12,y
    sta heroes+5,y
    sep #$20
    lda heroes+1,y
    sta $4202
    lda #14
    sta $4203
    xba
    xba
    nop
    ldx $4216
    lda f:$02b21d,x
    sta heroes+23,y
    rtl
insert:
    jsl readByte
    asl
    tax
    jsl readByte
    sta $1641,x
    jsl readByte
    sta $1640,x
    jmp .loword(complete)
loadBackdrop:
    lda phase
    bmi @done
    jsl readByte
    sta $121b
    jsl readByte
    sta $121c
    jsl readByte
    sta $121e
    lda #$8c
    sta $24
    lda #$80
    sta phase
    rtl
@done:
    jmp .loword(complete)

; The bytecode has two independent return slots, not a call stack.
.macro callStorySlot slot
    ldy offset
    rep #$20
    lda [stream],y
    iny
    iny
    sty slot
    sec
    sbc stream
    sta offset
    sep #$20
    jmp .loword(complete)
.endmacro
callFirst:
    callStorySlot $1653
returnFirst:
    ldy $1653
    sty offset
    jmp .loword(complete)
setMode:
    jsl readByte
    sta $24
    lda #$84
    jsl $0485a1
    lda #3
    sta $25
    lda #$a1
    sta $0716
    jmp .loword(complete)
saveView:
    jsl rememberView
    jmp .loword(complete)
rememberView:
    rep #$20
    lda $01aa
    sta $1657
    lda $01ac
    sta $1659
    lda $01a6
    sta $165b
    lda $01a8
    sta $165d
    sep #$20
    rtl
restoreView:
    jsl recallView
    jmp .loword(complete)
recallView:
    rep #$20
    lda $1657
    sta $01aa
    lda $1659
    sta $01ac
    lda $165b
    sta $01a6
    lda $165d
    sta $01a8
    sep #$20
    rtl

; Both fades queue a VRAM transfer and advance the same mask timer.
.macro fadeStep
    .local waiting
    stx $15e9
    ldx #0
    stz $1421
    jsl $05c20d
    lda $1429
    and #15
    bne waiting
    jmp .loword(complete)
waiting:
    rtl
.endmacro
actorArt:
    lda phase
    bne @load
    jsl readByte
    sta $1429
    jsl readByte
    sta $164c
    lda #1
    sta phase
@load:
    lda #0
    xba
    lda $164c
    rep #$20
    asl
    asl
    tax
    lda f:$0283c4,x
    sta a:$0083
    inx
    inx
    lda f:$0283c4,x
    sta $20
    sep #$20
    lda #15
    sta a:$0085
    jsl $00c559
    jsl $00c68c
    jsl $008711
    jsl $008724
    lda #$80
    sta $0800,x
    rep #$20
    lda $20
    sta $0801,x
    lda #$9000
    sta $0803,x
    lda $89
    sta $0806,x
    sep #$20
    lda #$7e
    sta $0805,x
    fadeStep
callSecond:
    callStorySlot $1655
returnSecond:
    ldy $1655
    sty offset
    jmp .loword(complete)
followWalk:
    lda #0
    xba
    lda $0d59
    tax
    lda f:$0183a0,x
    sta $0700
    lda phase
    cmp #2
    bne @walk
    lda phase+1
    bmi @walk
    jsl $06ed69
@walk:
    lda phase
    jsr $8000
    .addr playerPath, readSegment, playerStep
screenEffect:
    lda phase
    bne @copy
    jsl readByte
    sta $1429
    lda #$80
    sta $0ea1
    lda #1
    sta phase
@copy:
    rep #$20
    lda #$07ff
    ldy #$3000
    ldx #0
    mvn #$7f,#$7f
    sep #$20
    lda #0
    pha
    plb
    rep #$20
    lda #$0410
    sta $20
    lda #$3000
    sta $10
    sep #$20
    jsl $008711
    jsl $008724
    lda #$80
    sta $0800,x
    rep #$20
    lda $20
    sta $0801,x
    lda $10
    sta $0803,x
    lda #$0800
    sta $0806,x
    sep #$20
    lda #$7f
    sta $0805,x
    fadeStep
.assert * = $03b45d, error, "Story screen effects size changed"

; Story command 41 hands control to the scene player.
.a8
.i16
startScene:
    lda #$e0
    sta $2132
    stz $2130
    jsl readByte
    sta $121f
    lda #7
    sta $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
    jmp .loword(complete)

removeWalker:
    jsl readByte
    sta $00
    ldx #0
@scan:
    lda $1180,x
    and #63
    cmp $00
    bne @next
    lda #0
    sta $1180,x
    bra @done
@next:
    jsl $008b0e
    inx
    cpx #64
    bcc @scan
@done:
    jmp .loword(complete)
restoreHero:
    jsl readByte
    pha
    xba
    lda #0
    xba
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tax
    sep #$20
    lda #$c0
    sta f:$7e2800,x
    ldy #0
@scan:
    lda heroes,y
    bpl @found
    jsl $008af1
    cpy #$120
    bcc @scan
    pla
    rtl
@found:
    pla
    jsl $03e461
    inc $01bb
    jmp .loword(complete)
mapChange:
    lda phase
    bne @done
    jsl readByte
    sta actorIndex
    jsl readByte
    sta $01a0
    jsl readWord
    rep #$20
    sta $01a6
    clc
    adc #128
    sta $01aa
    sep #$20
    jsl readWord
    rep #$20
    sta $01a8
    clc
    adc #120
    sta $01ac
    sep #$20
    inc phase
    lda #$a1
    sta $0716
    lda #3
    sta a:$0025
    stz a:$0024
    rtl
@done:
    jmp .loword(complete)
readWord:
    ldy offset
    rep #$20
    lda [stream],y
    iny
    iny
    sty offset
    sep #$20
    rtl
keepWindow:
    lda #$80
    sta $07b3
    jmp .loword(complete)
changeEvent:
    jsl readByte
    sta eventId
    stz command
    stz offset
    stz offset+1
    rtl
incrementField:
    ldy offset
    rep #$20
    lda [stream],y
    sta $00
    inc offset
    inc offset
    sep #$20
    stz $02
    lda [$00]
    inc
    sta [$00]
    jmp .loword(complete)
trainingBattle:
    lda phase
    bne @result
    inc phase
    lda #$84
    jsl $0485a1
    jsl $0097e9
    lda #15
    sta $24
    rtl
@result:
    jmp .loword(battleResult)
saveOrder:
    jsl $03e4d1
    jmp .loword(complete)
.assert * = $03b588, error, "Story handler size changed"

; The actor list ends at the first free slot. Each kind has a pose
; list in bank 2. Fixed poses ignore the 16-frame walking clock.
.scope Cast
scenery = $16b1
drawActors:
    ldx #0
@next:
    lda actors,x
    bmi @present
    rtl
@present:
    lda #2
    sta $02
    lda #0
    xba
    lda actors,x
    and #$3f
    rep #$20
    asl
    clc
    adc #$806c
    sta $00
    lda [$00]
    sta $00
    sep #$20
    lda #0
    xba
    lda actors+6,x
    bpl @walk
    and #$3f
    asl
    rep #$20
    bra @pose
@walk:
    sep #$20
    lda actors+6,x
    and #$3f
    asl
    sta $10
    stz $11
    rep #$20
    lda a:$004f
    lsr
    lsr
    lsr
    and #2
    clc
    adc $10
@pose:
    tay
    lda [$00],y
    sta $00
    lda actors+2,x
    sec
    sbc $33
    sta $0c
    cmp #255
    bcs @advance
    lda actors+4,x
    sec
    sbc $35
    sta $0a
    cmp #255
    bcs @advance
    sep #$20
    stz $03
    lda actors+6,x
    and #$3f
    cmp #6
    bcc @sheet
    lda #$40
    sta $03
@sheet:
    lda actors+6,x
    and #$40
    beq @alternate
    lda #0
    bra @draw
@alternate:
    lda #1
@draw:
    sta $10
    stz $12
    jsl $0085f5
@advance:
    sep #$20
    jsl $008b0e
    inx
    jmp .loword(@next)
    rtl

drawScenery:
    ldx #0
@next:
    lda scenery,x
    bpl @done
    rep #$20
    lda scenery+2,x
    sec
    sbc $33
    sta $0c
    cmp #255
    bcs @advance
    lda scenery+4,x
    sec
    sbc $35
    sta $0a
    cmp #255
    bcs @advance
    sep #$20
    jsl drawObject
@advance:
    sep #$20
    jsl $008b0e
    cpx #4*6
    bcc @next
@done:
    rtl

; Bit 6 selects the alternate sheet for scenery and the primary
; sheet for walkers above.
drawObject:
    lda #2
    sta $02
    lda #0
    xba
    lda scenery,x
    and #$1f
    rep #$20
    asl
    clc
    adc #$802e
    sta $00
    lda [$00]
    sta $00
    sep #$20
    stz $03
    lda scenery,x
    and #$40
    bne @alternate
    jsl $0085e9
    rtl
@alternate:
    lda #1
    sta $10
    stz $12
    jsl $0085f5
    rtl

clearActors:
    ldx #0
@next:
    lda #0
    sta actors,x
    jsl $008b0e
    inx
    cpx #9*7
    bcc @next
    rtl

runScene:
    lda $166a
    jsr $8000
    .addr facePlayer, showEnemies, upperFrame, dialogueFrame
    .addr closeFrame, holdPair, startTransition, transition
    .addr checkPiccolo, takeOff, land, abovePlayer, swapRoster
    .addr $b969 ;  13 rejoin opening
    .addr $b9a8 ;  14 separate pair
    .addr $ba3a ;  15 select opponent
    .addr $ba44 ;  16 save opponent
    .addr $ba59 ;  17 revive leader
    .addr $ba71 ;  18 fixed battle
    .addr $ba7c ;  19 diagonal pass
    .addr $bb08 ;  20 add guest
    .addr $bb87 ;  21 offer card
    .addr $bc0e ;  22 replace kind
    .addr $bc31 ;  23 remove kind
    .addr $bc6f ;  24 remove kind
    .addr $bc75 ;  25 recruit pair
    .addr $bd54 ;  26 field burst
    .addr $bdff ;  27 healing scene
    .addr $be89 ;  28 capture view
    .addr $bea0 ;  29 remove kind
    .addr $bea5 ;  30 scene
    .addr $beae ;  31 merge flags
    .addr $beb8 ;  32 record map
    .addr NamekScene::refreshRoom ;  33 refresh room cast
    .addr NamekScene::ascent ;  34 ascend to room
    .addr NamekScene::enterBuilding ;  35 enter building
    .addr NamekScene::exitBuilding ;  36 exit building
    .addr NamekScene::flyIn ;  37 fly in
    .addr NamekScene::lockedArrival ;  38 locked arrival
    .addr NamekScene::descend ;  39 descend group
    .addr NamekScene::flank ;  40 flank player
    .addr NamekScene::soloLeader ;  41 solo leader
    .addr NamekScene::snapshot ;  42 snapshot party
    .addr NamekScene::copyMan ;  43 enemy art
    .addr NamekScene::raiseWalker ;  44 raise walker
    .addr NamekScene::clearWalkers ;  45 clear walkers
    .addr NamekScene::countBalls ;  46 count lines
    .addr NamekScene::transition ;  47 transition
    .addr NamekScene::nailDuel ;  48 solo battle
    .addr NamekScene::scatter ;  49 shake and scatter
    .addr NamekScene::guest ;  50 guest line
    .addr NamekScene::checkPiccolo ;  51 check member
    .addr NamekScene::fusion ;  52 flicker walker
    .addr NamekScene::regroupPiccolo ;  53 regroup piccolo
    .addr NamekParty::leadWithPiccolo ;  54 lead with piccolo
    .addr NamekParty::transition ;  55 transition
    .addr NamekParty::trainHero ;  56 train hero
    .addr NamekParty::setReturnView ;  57 set return view
    .addr NamekParty::gatherAllies ;  58 gather allies
    .addr NamekParty::walkToPoint ;  59 walk to point
    .addr NamekParty::reinforcements ;  60 reinforcements
    .addr NamekParty::markEarthFighters ;  61 mark Earth fighters
    .addr NamekParty::returnLeader ;  62 return leader
    .addr NamekParty::checkTrainingTime ;  63 check training time
    .addr NamekParty::fieldDamage ;  64 field damage
    .addr NamekParty::objectBurst ;  65 object burst
    .addr $ca2d ;  66 return to map
    .addr TrainingScenes::setPinkTint ;  67 pink tint
    .addr TrainingScenes::setBlueTint ;  68 blue tint
    .addr TrainingScenes::selectFighters ;  69 select fighters
    .addr TrainingScenes::recallParty ;  70 recall party
    .addr TrainingScenes::checkProgress ;  71 check progress
    .addr TrainingScenes::trainingBurst ;  72 training burst
    .addr TrainingScenes::moveGuestBack ;  73 move guest back
    .addr TrainingScenes::levelsToEleven ;  74 levels to eleven
    .addr TrainingScenes::timedTraining ;  75 timed training
    .addr TrainingScenes::checkYamcha ;  76 check member
    .addr TrainingScenes::checkKrillin ;  77 check member
    .addr TrainingScenes::sideBattle ;  78 side battle
    .addr TrainingScenes::countWin ;  79 count win
    .addr TrainingScenes::checkTrainingHp ;  80 check training hp
    .addr TrainingScenes::gravityWin ;  81 gravity win
    .addr TrainingScenes::gravityReward ;  82 gravity reward
    .addr TrainingScenes::gravityRemaining ;  83 gravity remaining
    .addr $cde7 ;  84 room fork
    .addr $ce25 ;  85 check survivors
    .addr $ce5b ;  86 replace screen leader
    .addr $ce92 ;  87 ki exercise
    .addr $cec1 ;  88 chase
    .addr $cf71 ;  89 end side event
    .addr ElderParty::removeHero ;  90 remove hero
    .addr ElderParty::trainParty ;  91 train party
    .addr FieldCast::saveFieldArt ;  92 save field art
    .addr FieldCast::centerReturnView ;  93 center return view
    .addr FieldCast::dismissWalkers ;  94 dismiss walkers
    .addr FieldCast::freezeCast ;  95 freeze cast
    .addr FieldCast::clearFrozenCast ;  96 clear frozen cast
    .addr FieldCast::resumeWalkers ;  97 resume walkers
    .addr FieldCast::stagePair ;  98 stage pair
    .addr FieldCast::refreshFieldCast ;  99 refresh field cast
    .addr FieldCast::tradePair ; 100 trade pair
    .addr $d144 ; 101 flash palette
    .addr PiccoloTraining::fusePiccolo ; 102 fuse piccolo
    .addr PiccoloTraining::trainReserves ; 103 train reserves
    .addr StoryItems::removeDragonBalls ; 104 remove dragon balls
    .addr StoryItems::saveWalkers ; 105 save walkers
    .addr StoryItems::checkCard ; 106 check card
    .addr StoryItems::restorePower ; 107 restore power
    .addr StoryItems::dismissAndRestore ; 108 dismiss walkers and restore power
    .addr resetForm ; 109 reset form
    .addr facePlayer ; 110

facePlayer:
    jsl $03953e
    rep #$20
    txa
    tay
    sep #$20
    lda #0
    xba
    lda $0d59
    tax
    lda f:opposite,x
    sta $1186,y
    lda $1180,y
    and #$3f
    cmp #22
    beq @following
    cmp #23
    bne @done
    lda $1186,y
    sta $117f,y
    rtl
@following:
    lda $1186,y
    sta $118d,y
@done:
    rtl
opposite:
    .byte 2,0,6,4

showEnemies:
    lda #$80
    sta $0ea1
    jsl $01b6bf
    rtl
upperFrame:
    jsl prepareFrame
    ldy #$05c4
    sty $10
    lda #$2e
    jsl $01a74e
    rtl
prepareFrame:
    ldx #$0400
    jsl $01b65d
    lda $0d66
    pha
    lda #$1d
    sta $0d66
    jsl $01b72b
    pla
    sta $0d66
    rtl
dialogueFrame:
    jsl prepareFrame
drawDialogueBorder:
    ldy #$05f4
    sty $10
    lda #$2e
    jsl $01a74e
    rtl
closeFrame:
    jsl $01c715
    rtl
holdPair:
    lda #$87
    sta actors+14
    sta actors+21
    rtl
startTransition:
    lda #20
    sta $0ea3
    lda #2
    sta $24
    lda #3
    sta $25
    lda #$a1
    sta $0716
    stz actorIndex
    rtl
transition:
    stz $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
    rtl
checkPiccolo:
    ldx #0
@next:
    lda heroes,x
    and #$40
    beq @advance
    lda heroes+28,x
    cmp #2
    beq @done
@advance:
    jsl $008afc
    cpx #9*32
    bcc @next
    lda #6
    jsl locateFlag
    lda flags,x
    ora $11
    sta flags,x
@done:
    rtl
takeOff:
    lda #$80
    sta $1669
    jsl $01a3f6
    rtl
land:
    lda #$80
    sta $1669
    jsl $01a424
    rtl
abovePlayer:
    ldx #0
    lda #19
    sta actors+1
    sta actors,x
    lda #0
    sta actors+6,x
    rep #$20
    lda $01a2
    sta actors+2,x
    lda $01a4
    sec
    sbc #40
    sta actors+4,x
    sep #$20
    lda actors,x
    ora #$80
    sta actors,x
    rtl

; Save both positions, park the companions and restore the solo party.
solo = $7e29a0
soloCount = $7e2ac0
companions = $7e3a00
companionCount = $7e3b20
swapRoster:
    lda flags
    and #$20
    beq @save
    jsl $01fe7e
@save:
    jsl $05b5c4
    jsl $03e419
    rep #$20
    lda $01a2
    sta $7e2af0
    lda $01a4
    sta $7e2af2
    lda $01aa
    sta $7e2af4
    lda $01ac
    sta $7e2af6
    sep #$20
    jsl splitRoster
    rep #$20
    lda #9*32-1
    ldy #heroes
    ldx #.loword(solo)
    mvn #$7e,#$00
    sep #$20
    lda #0
    pha
    plb
    lda soloCount
    sta $01bb
    rtl

splitRoster:
    ldy #0
    ldx #0
    stz $02
@next:
    stx $00
    lda heroes,y
    and #$40
    beq @skip
    lda heroes+28,y
    beq @goku
    lda #31
    sta $04
@copy:
    lda heroes,y
    sta companions,x
    inx
    iny
    dec $04
    bpl @copy
    inc $02
    bra @advance
@skip:
    jsl $008af1
@advance:
    cpy #9*32
    bcc @next
    cpx #9*32
    bcs @done
@clear:
    lda #0
    sta companions,x
    jsl $008afc
    cpx #9*32
    bcc @clear
@done:
    lda $02
    sta companionCount
    rtl
@goku:
    lda #1
    sta soloCount
    lda #31
    sta $04
    ldx #0
@saveLeader:
    lda heroes,y
    sta solo,x
    inx
    iny
    dec $04
    bpl @saveLeader
@clearSolo:
    lda #0
    sta solo,x
    jsl $008afc
    cpx #9*32
    bcc @clearSolo
    ldx $00
    bra @next
.assert * = $03b969, error, "Cast and scene handler size changed"
.endscope
drawActors = Cast::drawActors
drawScenery = Cast::drawScenery
runScene = Cast::runScene
.endscope

; The five parallel tables after this code are packed by story.c.
.segment "NARRATION"
.org $04d85b
.a8
.i16
prepareNarration:
    php
    sep #$20
    rep #$10
    jsl $04990b
    stz $ba
    jsr .loword(narrationParty)
    jsl $0090c1
    jsl $01b61e
    jsl $01b67a
    rep #$20
    stz $0200
    stz $124e
    stz $1250
    sep #$20
    inc $0715
    jsl $008324
    lda #1
    sta $2105
    lda #4
    sta $212c
    lda #$2c
    sta $2109
    lda #2
    sta $210c
.assert * = $04d89d, error, "narration setup length"
.org $04d89d
showNarration:
    jsr .loword(narrationIndex)
    asl
    tax
    rep #$20
.a16
    lda f:$04d937,x
    tay
    sep #$20
.a8
    jsl $0089ac
    jsr .loword(narrationIndex)
    lda f:$04d977,x
    sta $121e
    lda f:$04d997,x
    bmi @map
    sta $121f
@map:
    lda f:$04d9b7,x
    cmp #$ff
    beq @event
    sta $01a0
@event:
    lda f:$04d9d7,x
    cmp #$ff
    beq @done
    sta $01d8
@done:
    stz $1229
    plp
    rtl

tickNarration:
    php
    sep #$20
    rep #$10
    jsl $048000
    lda $0716
    bne @refresh
    lda $071b
    bne @refresh
    lda $1229
    bne @check
    inc $1229
    lda $121e
    sta a:$0024
    lda #$82
    sta $0716
@check:
    lda $0716
    bmi @refresh
    lda #15
    sta a:$0029
    lda $1228
    cmp #16
    beq @special
    cmp #6
    beq @special
@refresh:
    jsl $01cbe0
    plp
    rtl
@special:
    lda #$8c
    sta a:$0024
    lda #$80
    sta $121b
    lda #0
    sta $121c
    plp
    rtl
narrationIndex:
    lda #0
    xba
    lda $1228
    tax
    rts
.assert * = $04d937, error, "narration table address changed"

.segment "NARRATION"
.org $04d9f7
.a8
.i16
narrationParty:
    ldy #0
    sty $1640
    sty $1642
    sty $1644
    ldx #14
    lda #$ff
:   sta $1610,x
    dex
    dex
    bpl :-
    lda $1228
    cmp #12
    beq @check
    cmp #18
    beq @fixed
    cmp #20
    beq @fixed
    rts

    stz $00
@check:
    ldy #0
    lda #10
@member:
    pha
    phy
    jsl $049dad
    bpl @absent
    ply
    pla
    xba
    lda #$80
    xba
    inc $00
@next:
    cpy #6
    bcs @count
    cmp #13
    bcs @count
    inc
    bra @member
@absent:
    ply
    pla
    bra @next
@count:
    lda $00
    beq :+
    ldy #$1413
    sty $1610
:   rts
@fixed:
    ldy #$8009
    sty $1640
    rts
.assert * = $04da58, error, "narration party length"
