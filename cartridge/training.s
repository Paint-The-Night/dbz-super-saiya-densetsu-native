; See training_group in src/engine/encounter.c. The builder replaces
; each CMP operand with training_opponents.buildings[house].
.segment "TRAINING"
.org $02d8a5
.a8
.i16
chooseTrainingGroup:
    lda $01d6
    and #$40
    bne @training
    rtl
@training:
    stz $00
    stz $01
    lda $01bd
    .repeat 12, house
        cmp #house
        beq @select
        inc $00
    .endrepeat
@select:
    asl $00
    asl $00
    asl $00
    lda #0
    xba
    lda seed1
    and #7
    clc
    adc $00
    tax
    lda f:trainingGroups,x
    sta $0ea3
    rtl
trainingGroups:
.assert * = $02d915, error, "training selector size changed"

; State 13. The cave sparring event is the one defeat that branches
; directly back to the field here instead of restarting the game.
.segment "GAME_OVER"
.org $9535
.a8
.i16
.scope GameOver
    lda $01e7
    and #16
    beq @region
    lda #2
    bra @save
@region:
    lda $01e7
    lsr
    bcc @earth
    jsl $02d9d9
    bra @save
@earth:
    lda #0
@save:
    sta $82
    jsl $009569
    bcc @restart
    jmp $8b7a
@restart:
    jsl $00a568
    stz $071b
    stz $1648
    stz $01d9
    jmp $8000
sparring:
    lda $1648
    bpl :+
    lda $01d8
    cmp #4
    beq @resume
:   clc
    rtl
@resume:
    sec
    rtl
.assert * = $9579, error, "game over length"
.endscope

; $05:8DC4. Keep the original order of result messages, card drops
; and experience. The caller advances one phase at a time.
.segment "BATTLE_RESULTS"
.org $058dc4
.a8
.i16
    lda #0
    xba
    lda $ac
    asl
    tax
    jmp (.loword(resultStages),x)
resultStages:
    .addr decideResult, rewardMessage, dropCards, gainExperience, levelMessage, closeMessage
decideResult:
    jsl $01fe7e
    jsl $05b5c4
    jsr .loword(wonOrKai)
    bcs reward
    lda $0ea3
    cmp #81
    bne @other
    ; Keep Goku alive at one HP after the ship duel.
    lda $0b00
    ora #$40
    sta $0b00
    ldy #1
    sty $0b03
@leave:
    jmp .loword(leaveBattle)
@other:
    bit $01d6
    bpl @pair
    ldy #73
    jsl $0593a9
    jmp .loword(nextStage)
@pair:
    lda $0ea3
    cmp #38
    bne @leave
    lda $0e20
    and $0e40
    and #$40
    bne @leave
    ldy #263
    jmp .loword(showResult)
reward:
    stz $14c2
    lda #2
    jsl $0485a1
    bit $01d6
    bvc :+
    jmp .loword(leaveBattle)
:   bpl ordinaryRewards
; See advance_ship_training in src/engine/encounter.c.
shipVictory:
    lda $01e7
    and #2
    bne ordinaryRewards
    ldx #0
    jsr .loword(nextThreshold)
    jsr .loword(nextThreshold)
    ; Restore the previous level before applying both growth rows.
    dec $0b02
    dec $0b02
    ldy #0
    jsl $03841e
    lda $0b02
    sta $00
    stz $01
    stz $02
    jsl $1c8044
    ldy #101
    jsl $0593a9
    lda #5
    sta $ac
    lda #3
    jsl $0485a1
    rtl
ordinaryRewards:
    lda $14f3
    ora $14f4
    ora $14f5
    bne victoryLine
    lda $01e7
    and #2
    beq leaveBattle
    ldy #32
    bit $01d6
    bmi @amount
    ldy #48
    lda $0ea3
    cmp #82
    bne @amount
    ldy #200
@amount:
    sty $14f3
    ldy #168
    lda $15fa
    cmp #$82
    beq showResult
    lda $0b00
    ora #$40
    sta $0b00
    ldy #6
    sty $0b03
    bra nextStage
leaveBattle:
    jmp .loword(exitScene)
victoryLine:
    lda $0ea3
    cmp #56
    beq nextStage
    cmp #83
    beq nextStage
    cmp #84
    beq nextStage
    cmp #85
    beq nextStage
    ldy #$0b00
    sty $00
    stz $02
    ldy #0
    jsl $05b663
    jsr $a417
    ldy #166
    lda $01d6
    bmi :+
    ldy #95
    lda $10
    cmp #2
    bcc :+
    iny
:   jsl $0593a9
nextStage:
    inc $ac
    rtl
rewardMessage:
    jsl $059488
    jsr .loword(wonOrKai)
    bcs experienceMessage
    bit $01d6
    bmi leaveBattle
    ldy #264
showResult:
    jsl $0593a9
    inc $ac
    rtl
experienceMessage:
    ldy #319
    lda $0ea3
    cmp #83
    beq :+
    cmp #84
    beq :+
    ldy #97
:   jsl $0593a9
    ldy $14f3
    sty $00
    lda $14f5
    sta $02
    jsl $1c8044
    jsl $05b131
    inc $ac
    rtl

dropCards:
    jsl $059488
    jsr .loword(wonOrKai)
    bcs :+
    jmp .loword(exitScene)
:   lda $15fa
    cmp #$80
    bne @done
    lda $01b2
    cmp #24
    bcs @done
    ldx #0
@slot:
    lda $14f6,x
    cmp #$ff
    bne @give
    inx
    cpx #3
    bcc @slot
@done:
    rep #$20
    stz $14f9
    sep #$20
    inc $ac
    rtl
@give:
    pha
    lda #$ff
    sta $14f6,x
    ldy #100
    jsl $0593a9
    lda #$40
    sta $1641
    pla
    sta $1640
    jsl $1d8aa2
    lda #15
    jsr $9621
    rtl
closeMessage:
    jsl $059488
    jmp .loword(exitScene)
levelMessage:
    dec $ac
    lda $1402
    sta $00
    stz $01
    stz $02
    jsl $1c8044
    ldy #101
    jmp $93a9

; Add the full 24-bit award to each survivor except guest 74.
gainExperience:
    jsl $059488
    stz $1f
    ldy $14f9
    cpy #$120
    bcs exitScene
    lda $0b00,y
    and #$40
    beq @next
    lda $0b01,y
    cmp #74
    beq @next
    rep #$20
    lda $0b0f,y
    clc
    adc $14f3
    sta $0b0f,y
    sep #$20
    lda $0b11,y
    adc $14f5
    sta $0b11,y
    jsl $03841e
@next:
    tyx
    jsr $96e2
    sty $14f9
    lda $1f
    bpl @done
    lda #3
    jsl $0485a1
    lda $1420
    pha
    lda $0b01,x
    sta $1401
    sta $1420
    lda $0b02,x
    sta $1402
    jsl $1d8583
    pla
    sta $1420
    inc $ac
@done:
    rtl
exitScene:
    jsr .loword(wonOrKai)
    bcc resetScene
    lda $1441
    cmp #30
    beq specialEnding
    cmp #53
    beq specialEnding
    cmp #55
    beq specialEnding
    lda $0ea3
    cmp #20
    beq special
resetScene:
    jmp $97c9
specialEnding:
    lda #1
    sta $14c2
    stz $153c
    lda $15db
    ora #$40
    jsl $0485a1
    lda $1441
    ldy #314
    cmp #30
    beq :+
    ldy #248
    cmp #53
    beq :+
    ldy #257
:   sty $14e0
    jsl $0593a9
    jsr $9886
    stz $b0
    jsr $b045
    jsr $ca07
    lda #42
    jsr $c98f
    lda #22
    sta $ab
    lda #4
    sta $b6
    stz $ac
    rtl
special:
    lda #1
    jsr $ae95
    bne resetScene
    stz $153b
    jsl $05ae81
    lda #1
    sta $14c2
    jsr $9886
    stz $b0
    jsr $b045
    jsr $ca07
    lda #105
    jsr $c98f
    lda #4
    jsl $0485a1
    lda #27
    sta $ab
    stz $ac
    rtl
wonOrKai:
    lda $15fa
    cmp #$80
    sec
    beq :+
    lda $01e7
    lsr
    lsr
:   rts
.assert * = $0590b3, error, "result sequence length"

.segment "NEXT_THRESHOLD"
.org $05c91d
; The three selections are offsets in words into the party.
firstSelection:
    ldx #0
@scan:
    lda $0d92,x
    cmp #$ff
    beq @empty
    xba
    lda #0
    xba
    rep #$20
    asl
    sep #$20
    tay
    clc
    rts
@empty:
    inx
    cpx #3
    bcc @scan
    rts
.assert * = $05c93a, error, "selection size changed"
nextThreshold:
    jsl $0385d6
    lda $0b02,x
    jsl $0385c7
    iny
    iny
    iny
    lda [$00],y
    sta $0b0f,x
    iny
    rep #$20
    lda [$00],y
    sta $0b10,x
    sep #$20
    inc $0b02,x
    rts
.assert * = $05c95b, error, "Growth threshold size changed"

kiScene:
    jsl $05974a
    jsr $c4c0
    jsl $0598c8
    stz $14c2
    stz $0716
    lda #$7c
    jsr $c525
    lda #28
    sta a:$00ab
    lda $0b01
    sta $1401
    jsr $b045
    jsr $9886
    jsr $ca07
    stz $14cc
    stz $14cd
    stz $14ce
    rts
.assert * = $05c98f, error, "exercise scene size changed"

; Set up a new action. Action $1e retains its background state.
beginAction:
    sta $b7
    cmp #$1e
    beq @clear
    lda $b7
    cmp #$12
    beq @restart
    cmp #$15
    beq @restart
    cmp #$17
    bne @clear
@restart:
    stz $b0
@clear:
    stz $b8
    stz $b9
    stz $1433
    stz $1473
    stz $1435
    stz $1475
    stz $1436
    stz $1476
    stz $14ff
    stz $1546
    stz $14d7
    stz $153d
    stz $1558
    stz $1560
    stz $1568
    lda $b7
    cmp #$1e
    beq @guest
    stz $1507
    stz $1517
    lda #$32
    sta $210b
@guest:
    lda $1480
    bne @refresh
    lda $14e8
    cmp #2
    beq @finish
@refresh:
    jsl $05870b
@finish:
    jsr .loword(clearEffects)
    lda #24
    sta $14c8
    rts
clearEffects:
    stz $1502
    stz $1503
    stz $1504
    stz $1505
    rts
resetPair:
    lda #2
    sta $1427
    sta $1467
    rts
.assert * = $05ca10, error, "action reset size changed"
; $20 selects the actor. Hidden actors still mark their script done.
.scope ActorScript
update:
    sty $20
    lda $0020,y
    bpl @active
    jsr $d521
    ldy $20
    bra @after
@active:
    lda $1506
    ora #1
    sta $1506
    jsr .loword(dispatch)
    jsr $dec3
    ldy $20
    cpy #$1440
    bne @pose
    ldy #$1460
    sty $20
    jsr $dec3
    ldy #$1440
    sty $20
@pose:
    lda #0
    xba
    ldy $20
    lda $0031,y
    beq @after
    inc
    bne @store
    ora #$80
@store:
    sta $0031,y
    lsr
    and #3
    pha
    tax
    lda f:offsets,x
    sta $04
    jsr $da64
    pla
    lsr
    lda #$84
    bcc @frame
    dec
@frame:
    sta $0021,y
@after:
    cpy #$1440
    bne @return
    jsr $e102
    jsr $ff33
    lda $b8
    and #$c0
    cmp #$c0
    bne @finish
    lda $51
    and #$f9
    ora #2
    sta $51
@finish:
    jsr $f9b0
@return:
    rtl
offsets:
    .byte 0,$c0,$c0,0
advanceCommand:
    jsr $dd51
dispatch:
    ldy $20
    lda $0033,y
    ldy #$81f7
    cmp #1
    beq @script
    ldy #$821d
    cmp #2
    beq @script
    ldy #$8240
    cmp #3
    bne @action
    beq @script
@action:
    lda #0
    xba
    lda $b7
    asl
    tax
    jsr $b6b2
    cpy $20
    rep #$20
    bne @defender
    lda $1e8000,x
    bra @base
@defender:
    lda $1e80fa,x
@base:
    tay
    sep #$20
@script:
    sty $00
    lda #$1e
    sta $02
    ldy $20
    rep #$20
    lda $0035,y
    clc
    adc $00
    sta $00
    sep #$20
; Read four argument bytes ahead. Each command consumes its own length.
    ldy #0
    tya
    xba
    lda [$00],y
    rep #$20
    asl
    tax
    iny
    phy
    lda [$00],y
    sta $04
    iny
    iny
    lda [$00],y
    sta $06
    sep #$20
    ply
    jmp ($cafa,x)
.assert * = $05cafa, error, "actor script dispatch size changed"
.endscope

; The opcode table occupies $CAFA through $CC03.
.segment "LARGE_SPRITES"
.org $05cc04
.scope Charge
setFlags:
    lda $04
    sta $1506
    lda #1
    jmp $ca8d
checkKi:
    rep #$20
    lda $0b0c
    lsr
    cmp $0b05
    sep #$20
    beq @enough
    bcs @low
@enough:
    lda #1
    jmp $ca8d
@low:
    jmp $d4e7
tick:
    lda #$82
    sta $153b
    lda $47
    bit #$80
    bne @press
    lda $48
    bit #$80
    bne @press
    lda $47
    bit #$40
    bne @press
    lda $48
    bit #$40
    beq @time
@press:
    inc $14cc
    ldx #0
    lda $14cc
    cmp #9
    beq @aura
    inx
    cmp #21
    beq @aura
    inx
    cmp #35
    beq @aura
    inx
    cmp #49
    bne @time
@aura:
    txa
    clc
    adc #40
    sta $1540
    phy
    jsr $f85e
    jsr $e073
    lda #$80
    sta $1546
    stz $1548
    stz $1570
    ply
@time:
    rep #$20
    inc $14cd
    lda $14cd
    cmp #300
    sep #$20
    bcs @done
    rts
@done:
    lda #$80
    sta $153b
    lda #0
    jmp $dd51
.assert * = $05cc92, error, "Ki charge size changed"
.endscope


; The result selects the next game state after resetting round data.
; Trainer battles use the ordinary game-over state on a loss. The
; solo Ki exercise has its own return path.
.segment "RESULT_EXIT"
.org $0597c9
.a8
.i16
.scope ResultExit
    jsl $059768
    ldx #0
@hero:
    lda $0b00,x
    and #$c0
    sta $0b00,x
    jsr $96d7
    cpx #$120
    bcc @hero
    stz $14f3
    rep #$20
    stz $14f4
    sep #$20
    lda $01d6
    and #$60
    cmp #$60
    beq field
    lda $0ea3
    cmp #81
    beq returnToFight
    cmp #87
    beq field
    cmp #84
    bne @result
    ldy $0e03
    cpy #21
    bcc field
@result:
    jsr .loword(wonOrKai)
    bcs @victory
    lda #13
    jmp .loword(setState)
@victory:
    lda $ab
    cmp #22
    beq rematch
    lda $0ea3
    ldy #17
    cmp #110
    beq ending
    cmp #86
    beq ending
    iny
    cmp #111
    beq ending
    lda #3
    sta $25
field:
    lda #0
    jmp .loword(setState)
ending:
    tya
    jmp .loword(setState)
rematch:
    lda $1460
    ldy #57
    cmp #31
    beq :+
    ldy #84
    cmp #54
    beq :+
    ldy #110
:   tya
    sta $0ea3
    jsl $01f692
    jsl $01f719
returnToFight:
    lda #2
    jmp .loword(setState)
setState:
    and #$7f
    sta $24
    lda #$81
    sta $0716
    lda $24
    cmp #2
    beq @finish
    lda $14c1
    cmp #30
    beq @finish
    lda #$84
    jsl $0485a1
@finish:
    lda $14c1
    cmp #16
    bcs :+
    rtl
:   jmp $c41f
.assert * = $059886, error, "battle exit length"
.endscope

; Load the battle foreground and the four scrolling sky pages.
.scope Landscape
.a8
.i16
.org $059886
ShowLayers:
    ldx #0
    stx $17dd
    stx $17e1
    stx $14ff
    lda $01e7
    and #2
    bne @ground
    ldy #$14
    lda $01d6
    bmi @apply
@ground:
    ldy #$1c
    lda $01e7
    bmi @apply
    ldx #172
    ldy #$18
    lda $17d2
    and #1
    bne @apply
    ldy #$1c
    lda $01e7
    bmi @apply
    ldx #344
@apply:
    stx $17e5
    tya
    sta $b0
    rts

Load:
    stz $14ff
    lda #0
    xba
    lda $01e7
    ldx #10
    bit #2
    bne @tiles
    inx
    lda $01d6
    bmi @tiles
    lda $01e7
    bpl @outdoors
    ldx #13
    lda $01a0
    cmp #35
    bcs @tiles
    tax
    lda $1d9532,x
    tax
    bra @tiles
@outdoors:
    bit #1
    beq @earth
    ldx #6
    bit #4
    bne @tiles
    jsr .loword(NamekPage)
    bra @tiles
@earth:
    ldx #7
    bit #4
    beq @tiles
    ldx #9
@tiles:
    phx
    ldy #$f79e
    sty $83
    lda #$0e
    sta $85
    cpx #11
    beq @ground
    ldy #$c000
    sty $83
    lda #$11
    sta $85
    lda $01e7
    and #2
    beq @ground
    ldy #$d691
    sty $83
    lda #$11
    sta $85
@ground:
    ldy #$8000
    jsr $96ed
    ldy #$cc45
    sty $83
    lda #$11
    sta $85
    ldy #$a000
    jsr $96ed
    plx
    lda $1d9555,x
    sta $14fb
    sta $00
    stz $01
    rep #$20
    .a16
    asl $00
    asl $00
    asl $00
    lda $00
    asl $00
    clc
    adc $00
    sta $10
    tax
    lda $1d85f1,x
    sta $00
    lda $1d85f4,x
    sta $04
    sep #$20
    .a8
    lda $1d85f3,x
    sta $02
    lda $1d85f6,x
    sta $06
    rep #$20
    lda [$00]
    sta $0200
    sep #$20
    ldx #0
    txy
@colors:
    lda [$00],y
    sta $0280,x
    sta $1741,x
    lda [$04],y
    sta $02c0,x
    sta $1781,x
    iny
    inx
    cpx #64
    bcc @colors
    lda #$7f
    sta $02
    rep #$20
    .a16
    lda #$c000
    sta $00
    ldy #$2fff
    lda #0
@clear:
    sta [$00],y
    dey
    dey
    bpl @clear
    sep #$20
    .a8
    .repeat 5, page
        ldx #$c000+page*$800
        jsl LoadPage
    .endrepeat
    ldx #$e800
LoadPage:
    stx $86
    ldx $10
    rep #$20
    inc $10
    inc $10
    inc $10
    lda $1d85f7,x
    sta $83
    sep #$20
    lda $1d85f9,x
    sta $85
    lda #$7f
    sta $88
    jml $00c5ed

NamekPage:
    lda $0d51
    ldx #4
    cmp #2
    beq @done
    cmp #23
    beq @done
    cmp #26
    bcc @hills
    cmp #30
    bcc @done
    cmp #31
    bcc @hills
    cmp #41
    bcc @done
    cmp #87
    beq @done
@hills:
    ldx #2
    cmp #3
    bcc @shore
    cmp #17
    bcc @shore
    cmp #21
    beq @done
    cmp #22
    beq @done
    cmp #25
    beq @done
    cmp #30
    beq @done
@shore:
    ldx #0
@done:
    rts

Upload:
    ldy #$8000
    sty $00
    ldy #$4000
    sty $04
    jsl Transfer
    ldy #$c000
    sty $00
    ldy #$3000
    sty $04
    ldy #$6800
Transfer:
    sty $06
    lda #$7f
    sta $02
    lda #$80
    sta $2115
    jml $008732
.assert * = $059a74, error, "landscape loader size"
.endscope
