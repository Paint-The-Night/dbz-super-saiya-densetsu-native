; Scene 17. Bring Goku aboard, cross the corridor and seal the chamber.
.segment "CAPSULE_DESCENT"
.org $04ca53
.a8
.i16
.scope RecoveryShip
phase = $1220
timer = $1221
leg = $122a
glow = $122c
message = $071b
fade = $0716
frame = $4f
playerX = $01a2
playerY = $01a4
carryX = $1673
carryY = $1675
carryPose = $1677
lid = $1004

begin:
    jsl $049904
    jsl $049677
    jsl $049b99
    lda #3
    jsl $049ca9
    lda #6
    jsl $0496fa
    lda #5
    jsl $0497b1
    lda #5
    jsl $049874
    jsl $049add
    jsl $1af3ea
    rtl
corridor:
    jsl $04990b
    ldx #0
    jsl $049c1c
    lda #3
    jsl $049ca9
    lda #7
    jsl $0496fa
    lda #6
    jsl $0497b1
    stz $1000
    ldy #0
    sty a:$0033
    sty a:$0035
    sty leg
    rts
chamber:
    jsl $04990b
    ldx #4
    jsl $049c1c
    lda #5
    jsl $049ca9
    lda #8
    jsl $0496fa
    lda #7
    jsl $0497b1
    lda #6
    jsl $049874
    ldy #0
    sty a:$0033
    sty a:$0035
    sty $0d85
    lda #$17
    sta $212c
    stz glow
    rts
outside:
    jsl $04990b
    jsl $049b99
    lda #3
    jsl $049ca9
    stz $1671
    lda #8
    jsl $0497b1
    lda #5
    jsl $049874
    lda #$17
    sta $212c
    stz glow
    rts

.macro recoveryTransfer setup, resetCue, render
    .local waiting
    lda fade
    bne waiting
    lda $24
    and #$7f
    sta $24
    jsl $008282
    jsl $008299
    stz a:$0055
    jsl $0086a0
    stz $0800
    jsr .loword(setup)
    inc phase
    .if resetCue
    stz $133d
    .endif
    jsl $008275
    jsl $00828f
    rtl
waiting:
    jmp .loword(render)
.endmacro
tick:
    jsl $048000
    jsr $924a
    jmp (.loword(actions),x)
actions:
    .addr opening, waitFirst, board, enterHall, cross, enterRoom, lower
    .addr waitRoom, returnOutside, speak, waitPage, waitLast, pause, finish
opening:
    lda timer
    cmp #64
    bcc @wait
    ldy #163
    jsl $0089ac
    inc phase
@wait:
    inc timer
    jmp .loword(draw)
waitFirst:
    lda message
    bne @draw
    lda #$13
    sta $212c
    inc phase
@draw:
    jmp .loword(draw)
board:
    lda #1
    jsl $04a45e
    rep #$20
    dec carryY
    lda playerY
    sec
    sbc #10
    cmp lid
    bcs @draw
    inc phase
    lda #$81
    sta fade
@draw:
    sep #$20
    jmp .loword(draw)
enterHall:
    recoveryTransfer corridor,0,draw
cross:
    lda leg
    bpl @move
    inc phase
    lda #$81
    sta fade
@move:
    jsr .loword(walk)
    jmp .loword(draw)
enterRoom:
    recoveryTransfer chamber,1,draw
lower:
    lda timer
    cmp #32
    bcc @wait
    lda frame
    lsr
    bcs @wait
    lda $133d
    bne @step
    lda #17
    jsl $0485b6
    inc $133d
@step:
    rep #$20
    inc lid
    lda lid
    sta $00
    sep #$20
    lda #4
    jsl $049f13
    cmp #$80
    bne @wait
    inc phase
    ldy #164
    jsl $0089ac
    lda #$80
    jsl $0485b6
@wait:
    inc timer
    jmp .loword(drawRoom)
waitRoom:
    lda message
    bne @check
    lda #$13
    sta $212c
    inc phase
    lda #$81
    sta fade
    jmp .loword(drawRoom)
@check:
    cmp #$82
    bne @draw
    lda $47
    bpl @draw
    inc glow
@draw:
    jmp .loword(drawRoom)
returnOutside:
    recoveryTransfer outside,0,drawRoom
speak:
    lda timer
    cmp #32
    bcc @wait
    inc phase
    ldy #165
    jsl $0089ac
@wait:
    inc timer
    bra draw
waitPage:
    lda message
    cmp #$82
    bne @draw
    lda $47
    bpl @draw
    inc phase
@draw:
    bra draw
waitLast:
    lda message
    bne @cue
    lda #$13
    sta $212c
    inc phase
    stz timer
@cue:
    lda frame
    and #15
    bne @draw
    lda #10
    jsl $0485b6
@draw:
    bra draw
pause:
    lda timer
    cmp #32
    bcs @next
    inc timer
    bra draw
@next:
    inc phase
    stz timer
    bra draw
finish:
    jsl $04997c
draw:
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    jsl $01822b
    jsl $049b7b
    jsl $039158
    rtl
drawRoom:
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    jsl tint
    jsl $039158
    jsl $01822b
    jsl $049b7b
    rtl

; Alternate up and left. Only the first leg waits for the room fade.
walk:
    lda #0
    xba
    lda leg
    and #15
    asl
    tax
    jmp (.loword(directions),x)
directions:
    .addr waitWalk, left, up, left, arrived
waitWalk:
    lda timer
    cmp #32
    bcc count
up:
    lda #1
    jsl $04a45e
    dec carryY
    ldy playerY
    sty $00
    lda leg
    jsl $049f13
    bpl count
    inc leg
    lda #6
    jsl $04a45e
    lda #$84
    sta carryPose
count:
    inc timer
    rts
left:
    lda #1
    jsl $04a45e
    dec carryX
    ldy playerX
    sty $00
    lda leg
    jsl $049f13
    bpl @done
    inc leg
    lda #5
    jsl $04a45e
    lda #$82
    sta carryPose
@done:
    rts
arrived:
    lda leg
    ora #128
    sta leg
    rts
.assert * = $04cd91, error, "recovery route"

; Four turn coordinates and the chamber stop are packed from recoveryStops.
.org $04cd9b
tint:
    lda glow
    beq @done
    ldy #$200
    sty $00
    stz $02
    lda #1
    sta $04
    ldy #$7c1f
    sty $06
    ldy #$100
@color:
    jsl $0495a3
    iny
    iny
    cpy #$120
    bcc @color
@done:
    rtl
.assert * = $04cdbf, error, "recovery chamber tint"
.endscope

; Scene 25. Goku awakens and rejoins the action.
.segment "CAPSULE_LAUNCH"
.org $04d709
.scope WakeGoku
.a8
.i16
phase = $1220
timer = $1221
glow = $122c
lid = $1004
fade = $0716
begin:
    lda $121f
    bpl :+
    jsl $0499f0
    rtl
:   jsl $049d63
    bmi @done
    jsl $049904
    jsl $049677
    ldx #4
    jsl $049c1c
    lda #7
    jsl $049ca9
    lda #11
    jsl $0497b1
    lda #6
    jsl $049874
    jsl $049add
    ldy #88
    sty lid
    ldy #0
    sty a:$0033
    sty a:$0035
    sty $0d85
    lda #$17
    sta $212c
    lda #1
    sta glow
@done:
    rtl
tick:
    jsl $048000
    jsr $924a
    jmp (.loword(actions),x)
actions:
    .addr settle,waitMessage,open,fly,finish,draw
settle:
    jsr .loword(hold)
    lda timer
    cmp #32
    bcc :+
    ldy #102
    jsl $0089ac
    inc phase
:   inc timer
    jmp .loword(draw)
waitMessage:
    jsr .loword(hold)
    lda $071b
    bne :+
    lda #$13
    sta $212c
    inc phase
    stz timer
    stz glow
    lda #17
    jsl $0485b6
:   jmp .loword(draw)
open:
    jsr .loword(hold)
    ldy lid
    cpy #64
    bcc @pause
    lda $4f
    lsr
    bcs @wait
    rep #$20
    dec lid
    sep #$20
    ldy lid
    cpy #64
    bne :+
    lda #$80
    jsl $0485b6
:   bra draw
@pause:
    inc timer
    lda timer
    cmp #64
    bcc @wait
    lda #$90
    jsl $04a45e
    inc phase
    stz timer
    lda #$83
    jsl $0485a1
    lda #15
    jsl $0485b6
@wait:
    bra draw
fly:
    rep #$20
    .a16
    lda $0d5c
    sec
    sbc #3
    sta $0d5c
    sep #$20
    .a8
    inc timer
    lda timer
    cmp #40
    bcc :+
    inc phase
    lda #$81
    sta fade
:   bra draw
finish:
    lda fade
    bne :+
    jsl $008282
    lda #$80
    sta $2140
    sta $2141
    jsl $049fc2
    lda #7
    jsl $0485a1
    lda #20
    jsl $049f9d
    rtl
:   bra draw
draw:
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    jsl RecoveryShip::tint
    jsl $01822b
    jsl $039158
    rtl
hold:
    ldy #$8014
    sty a:$00a8
    rts
.assert * = $04d85b, error, "recovery chamber exit length"
.endscope
