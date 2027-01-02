; See draw_player_card and refill_hand in src/engine/battle.c.
.segment "HAND"
.org $01c236
dealHand:
    ldy #0
@next:
    jsl drawCard
    lda $12
    sta $0145,y
    rep #$20
    lda $10
    sta $0143,y
    sep #$20
    .repeat 6
        iny
    .endrepeat
    cpy #30
    bcc @next
    rtl

.macro drawRank random, seed, result
    jsl random
    lda #0
    xba
    lda seed
    and #31
    tax
    lda f:ranks,x
    sta result
.endmacro

drawCard:
    phx
    drawRank firstRandom, seed1, $10
    drawRank secondRandom, seed2, $11
@suit:
    jsl firstRandom
    lda $51
    ; Preserve the carry from the random increment.
    sbc seed1
    and #7
    cmp #7
    beq @suit
    sta $12
    plx
    rtl
ranks:
.assert * = $01c28e, error, "hand routine size changed"

; $01:C2AE. Five six-byte records followed by an empty sentinel.
; See play_card, refill_hand and weaken_hand in engine/battle.c.
.segment "HAND_SLIDE"
.org $01c2ae
.scope HandSlide
flags = $0140
position = $0141
attack = $0143
defense = $0144
suit = $0145
slot = $0c39
phase = $0c3b
destination = $0c3c
refill = $0c3e
cardSize = 6
handSize = 5*cardSize

compact:
    lda #$80
    sta flags+handSize
    ldy #0
@scan:
    lda flags,y
    bpl @next
    lda refill
    bmi @deal
    rep #$20
    .repeat 3, word
        lda flags+cardSize+2*word,y
        sta flags+2*word,y
    .endrepeat
    sep #$20
    lda #$80
    sta flags+cardSize,y
@next:
    rep #$20
    tya
    clc
    adc #cardSize
    tay
    sep #$20
    cpy #handSize
    bcc @scan
    rtl
@deal:
    jsl drawCard
    lda $12
    sta suit,y
    rep #$20
    lda $10
    sta attack,y
    sep #$20
    lda #$20
    sta flags,y
    rep #$20
    lda #$05f8
    sta position,y
    sep #$20
    bra @next

animate:
    lda phase
    jsr $bf44
    .addr waitForHand,chooseDestination,slide,checkPosition,nextCard
waitForHand:
    stz slot
    lda #8
    jsl delay
    bne :+
    jsl compact
:   rtl
delay:
    sta $00
    inc a:$59
    lda a:$59
    cmp $00
    bcc :+
    inc phase
    lda #0
    sta a:$59
:   rtl
chooseDestination:
    lda #0
    xba
    lda slot
    asl
    tax
    rep #$20
    lda f:positions,x
    sta destination
    sep #$20
    inc phase
    rtl
positions:
    .repeat 5, i
        .word $05d4+8*i
    .endrepeat
slide:
    jsr .loword(cardOffset)
    lda flags,x
    and #$df
    sta flags,x
    ldy position,x
    cpy destination
    beq nextCard
    ; Move one tile left and clear the column left behind.
    rep #$20
    lda position,x
    clc
    adc #6
    pha
    dec position,x
    dec position,x
    sep #$20
    jsl $01c18a
    rep #$20
    pla
    sta $10
    sep #$20
    lda #25
    sta $0f
    lda #57
    sta $00
    jsl $009cde
    jsl $01b67a
    inc phase
    rtl
cardOffset:
    lda #0
    xba
    lda slot
    asl
    sta $00
    asl
    clc
    adc $00
    tax
    rts
checkPosition:
    inc phase
    jsr .loword(cardOffset)
    ldy position,x
    sty $00
    ldy destination
    cpy $00
    bcs :+
    lda #1
    sta phase
:   rtl
nextCard:
    inc slot
    jsr .loword(cardOffset)
    lda flags,x
    bpl @more
    stz $0d68
    stz phase
    lda refill
    bpl @done
    stz refill
    lda $01d6
    bpl :+
    lda #25
    bra @menu
:   and #$40
    beq :+
    lda #29
    bra @menu
:   lda $0c42
    beq @normal
    and #$60
    cmp #$60
    beq @normal
    lda #23
    bra @menu
@normal:
    lda #17
@menu:
    sta $0d5f
@done:
    rtl
@more:
    lda #1
    sta phase
    rtl

; Return an assigned card to its original place, shifting later
; cards to the right. X indexes the fighter's command record.
restore:
    lda #0
    xba
    lda $0b1a,x
    tay
    lda flags,y
    bmi @insert
    sty $00
    ldy #handSize-cardSize
@shift:
    rep #$20
    .repeat 3, word
        lda flags+2*word,y
        sta flags+cardSize+2*word,y
    .endrepeat
    tya
    sec
    sbc #cardSize
    tay
    bmi @first
    sep #$20
    cpy $00
    bcs @shift
@first:
    sep #$20
    ldy $00
@insert:
    sty $00
    jsl slotNumber
    lda #0
    sta flags,y
    .repeat 3, byte
        lda $0b14+byte,x
        sta attack+byte,y
    .endrepeat
    rep #$20
    lda $00
    asl
    tax
    lda f:positions,x
    sta position,y
    sep #$20
    rtl
slotNumber:
    phy
    ldy $00
    sty $4204
    lda #cardSize
    sta $4206
    .repeat 8
        nop
    .endrepeat
    ldy $4214
    sty $00
    ply
    rtl
weaken:
    ldx #0
@card:
    .repeat 2, rank
        dec attack+rank,x
        bne :+
        lda #1
        sta attack+rank,x
:
    .endrepeat
    rep #$20
    txa
    clc
    adc #cardSize
    tax
    sep #$20
    cpx #handSize
    bcc @card
    rtl
.endscope

.scope InventoryList
; The menu has three pages. Stop at the page limit, inventory count
; or first unused slot, whichever comes first.
draw:
    lda #0
    sta $0f
    xba
    lda $0d63
    tax
    tay
    lda f:limits,x
    sta $0e
    lda f:starts,x
    asl
    tax
    lda $01b2
    cmp $0e
    bcc :+
    lda $0e
:   asl
    sta $0e
    ldy #$0108
    sty a:$5d
@row:
    lda $0101,x
    beq @done
    lda $0100,x
    sta $03
    ldy a:$5d
    sty $00
    phx
    jsl writeName
    plx
    rep #$20
    lda a:$5d
    clc
    adc #128
    sta a:$5d
    sep #$20
    inx
    inx
    cpx $0e
    bcc @row
@done:
    rtl
starts:
    .byte 0,8,16
limits:
    .byte 8,16,24
bottomRows:
    .word $0208,$0188,$0108
writeName:
    ldx $00
    stz $04
    lda #2
    sta $02
    rep #$20
    asl $03
    ldy $03
    lda #$b0d9
    sta $00
    lda [$00],y
    sta $00
    sep #$20
    jsl $01bc22
    rtl
.endscope
.assert * = $01c535, error, "hand animation and inventory length"

; Battle power support cards. The corresponding gameplay code lives in
; begin_power_card and tick_power_card in src/engine/encounter.c.
.scope PowerCard
phase = $073c
target = $0744
fighter = $0748
power = $0b07
card = $0d7c

.segment "POWER_CARD"
.org $01df03
.a8
.i16
    lda phase
    jsr $bf44
    .word .loword(begin), .loword(count), $dd54, $ddcf, .loword(refused)
begin:
    ldy fighter
    lda #0
    xba
    lda $0d62
    asl
    asl
    asl
    tax
    lda $0b00,y
    and #$20
    bne reject
    stz $00
    lda card
    cmp #5
    beq mark
    lda #4
    sta $00
mark:
    lda $0b00,y
    ora $00
    ora #$20
    sta $0b00,y
    lda power+2,y
    sta $02
    stz $03
    rep #$20
    lda power,y
    sta $00
    sep #$20
    lda card
    cmp #5
    bne halve
    rep #$20
    lsr $02
    ror $00
halve:
    rep #$20
    lsr $02
    ror $00
    lda power,y
    clc
    adc $00
    sta target
    sep #$20
    lda power+2,y
    adc $02
    sta target+2
    cmp #$98
    bcc startCount
    lda #$98
    sta target+2
    rep #$20
    lda #$967f
    sta target
    sep #$20
startCount:
    inc phase
    rtl
reject:
    lda #4
    sta phase
    lda $073b
    ora #$40
    sta $073b
    lda #$1c
    jsl $01be70
    rtl
count:
    ldy fighter
    jsl update
    bcc wait
    inc phase
wait:
    rtl
refused:
    lda $47
    bne dismiss
    lda $48
    beq waitForInput
dismiss:
    jsl $01bead
    stz $073b
    lda #3
    sta $0d68
    stz phase
    lda #$80
    sta $0d69
    stz $0d6a
waitForInput:
    rtl
.assert * = $01dfcc, error, "power card handler size changed"

.segment "POWER_COUNT"
.org $01e547
update:
    jsl $01f46f
    lda target+2
    sta $02
    rep #$20
    lda target
    sta $00
    sep #$20
    jsl stepIndex
    rep #$20
    txa
    asl
    tax
    lda f:steps,x
    sta $00
    lda power,y
    clc
    adc $00
    sta power,y
    sep #$20
    lda power+2,y
    adc #0
    sta power+2,y
    cmp target+2
    bcc done
    beq lowWord
    bra clamp
lowWord:
    rep #$20
    lda power,y
    cmp target
    bcc done
clamp:
    rep #$20
    lda target
    sta power,y
    sep #$20
    lda target+2
    sta power+2,y
    sec
done:
    sep #$20
    rtl
.assert * = $01e5a2, error, "power counter size changed"

.segment "POWER_STEP"
.org $01e735
.macro powerThreshold limit
    cmp #limit
    bcs found
    dex
.endmacro
stepIndex:
    ldx #8
    lda $02
    powerThreshold $4c
    powerThreshold $0f
    powerThreshold $08
    powerThreshold $02
    lda $02
    bne found
    lda $01
    powerThreshold $c3
    powerThreshold $27
    powerThreshold $14
    powerThreshold $04
found:
    rtl
steps:
.assert * = $01e769, error, "power increment table moved"
.endscope

; Shared target order, generated by enemy_at_column in combat.c.
.segment "ENEMY_COLUMN"
.org $019cfc
.a8
.i16
.scope CommitTarget
    ldx $0c22
    lda $0b1c,x
    bne confirm
    lda $0c37
    bpl confirm
    jmp $9dcc
confirm:
    lda $47
    bpl cancel
    jsl mark
    inc $0c3a
    lda #0
    xba
    lda $0c39
    sta $0b1a,x
    tay
    lda #$80
    sta $0140,y
    lda $0145,y
    sta $0b16,x
    rep #$20
    lda $0143,y
    sta $0b14,x
    sep #$20
    inc $0d68
    lda #0
    xba
    lda $074b
    asl
    tay
    rep #$20
    txa
    sta $0c24,y
    sep #$20
    inc $074b
    lda #2
    jsl $01bf08
    rtl
cancel:
    ldx $0c22
    lda $0b00,x
    and #8
    beq hand
    lda $0b1c,x
    bne moves
    lda $0c36
    and #$40
    beq moves
    stz $0c36
    stz $01ee
moves:
    jsl $01bf20
    jsl $019c6b
    jsl $01bee2
    ldx #0
    stx $0d7d
    rep #$20
    .a16
    lda #0
    sta $7e328c
    sta $7e32d4
    sep #$20
    .a8
    rtl
hand:
    jsl $01bead
    inc $0d60
    lda #1
    sta $0d68
    lda $1129
    sta $0d62
    rtl
mark:
    ldx $0c22
    lda #0
    xba
    lda #$80
    sta $0b18,x
    jsl enemyColumn
    lda $0b18,x
    ora $00
    sta $0b18,x
    rtl
.endscope
.assert * = $019dbc, error, "target commit length"

.a8
.i16
enemyColumn:
    phx
    lda #0
    xba
    lda $0d62
    tax
    lda f:$019df9,x
    sta $00
    plx
    rtl

; Return to the previous group or commit a target.
.scope TargetChoice
    lda $47
    bpl back
    jsl $019da4
    jmp $a074
back:
    ldx $0d7d
    phx
    jsl $01bead
    plx
    stx $0d7d
    jsl $01bf20
    lda #33
    jsl $01be70
    ldx #0
    stx $0d7d
    lda #7
    sta $0d68
    rtl
.endscope
.assert * = $019df9, error, "enemy column table moved"

; Grandpa Gohan adds a missed action to the selected enemy.
.segment "GRANDPA_CARD"
.org $01dfcc
.scope GrandpaCard
    lda $073c
    jsr $bf44
    .word .loword(prompt), .loword(choose), $ddcf
prompt:
    lda #$18
    jsl $01be70
    jsl openCardPrompt
    rtl
choose:
    lda $47
    bpl cancel
    jsl enemyColumn
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tay
    sep #$20
    lda $0e19,y
    and #$7f
    inc
    ora #$80
    sta $0e19,y
    lda $0c35
    ora #$80
    sta $0c35
    inc $073c
    rtl
cancel:
    lda $48
    bpl done
    jsl $01bead
    stz $073b
    stz $073c
done:
    rtl
.endscope
.assert * = $01e01b, error, "Grandpa card handler size changed"

.segment "TAIL_CARD"
.org $01eb48
    lda $073c
    jsr $bf44
    .word .loword(sharedPrompt), .loword(confirmTail), $ddcf
confirmTail:
    lda $47
    bpl @back
    lda $0c35
    ora #8
    sta $0c35
    inc $073c
    rtl
@back:
    lda $48
    bpl @done
    jsl $01bead
    stz $073b
    stz $073c
@done:
    rtl
.assert * = $01eb73, error, "Tail prompt size changed"

.segment "CARD_PROMPT"
.org $01eb73
    lda $073c
    jsr $bf44
    .word .loword(startBubbles), .loword(acknowledgeBubbles), $ddcf
startBubbles:
    lda #$80
    sta $01be
sharedPrompt:
    lda #15
    jsl $01be70
openCardPrompt:
    lda $073b
    ora #$40
    sta $073b
    inc $073c
    rtl
acknowledgeBubbles:
    lda $47
    bpl @wait
    inc $073c
    stz $0d6a
@wait:
    rtl
.assert * = $01eba1, error, "Bubbles card size changed"

; Reset only Grandpa on a fresh round. The remaining restrictions
; depend on the encounter or on story flags.
.segment "BATTLE_INTRO"
.org $8fb6
    lda $0c35
    and #$7f
    sta $0c35

.segment "LOCK_COPIES"
.org $01f486
lockCopies:
    sta $10
    ldx #0
@scan:
    lda $0100,x
    cmp $10
    bne @next
    lda $0101,x
    ora #1
    sta $0101,x
@next:
    inx
    inx
    cpx #48
    bcc @scan
    rtl

; Launch adds the group-target bit before the player commits a card.
; The other flag prevents selecting the same fighter twice this round.
.segment "LAUNCH_CARD"
.org $01e066
.scope LaunchCard
    lda $073c
    jsr $bf44
    .word .loword(apply), $dd54, $ddcf, .loword(refused)
apply:
    ldy $0748
    lda $0b00,y
    and #$10
    bne reject
    lda $0b00,y
    ora #$10
    sta $0b00,y
    lda $0b18,y
    ora #8
    sta $0b18,y
    inc $073c
    rep #$20
    lda #$2916
    sta f:$7e3132
    sep #$20
    jsl $01b67a
    rtl
reject:
    lda #3
    sta $073c
    jsl $01df90
    rtl
refused:
    lda $47
    bmi dismiss
    lda $48
    bpl waitKey
dismiss:
    jmp $dfb4
waitKey:
    rtl
.endscope
.assert * = $01e0b7, error, "Launch handler size changed"

; Counterparts of tick_hand_change in engine/battle.c.
.scope HandItems
phase = $073c
timer = $073e
hold = $073f
target = $0748
cursor = $0d62
attack = $0143
defense = $0144
suit = $0145
.segment "HAND_ITEMS"
.org $01e0b7
.a8
.i16
    lda phase
    jsr $bf44
    .word .loword(maxAttack), .loword(reveal), $ddcf
reveal:
    lda #96
delay:
    sta $00
    inc hold
    lda hold
    cmp $00
    bcc @wait
    inc phase
    lda #0
    sta hold
@wait:
    rtl

.macro upgrade flag, duration, attribute, value
.local done
    lda #flag
    sta $074a
    jsl $01f165
    bcc done
    lda #duration
    jsl $01f150
    lda timer
    bne done
    ldy target
    lda #value
    sta attribute,y
done:
    rtl
.endmacro
maxAttack:
    upgrade $20, 128, attack, 8
    lda phase
    jsr $bf44
    .word .loword(maxDefense), .loword(reveal), $ddcf
maxDefense:
    upgrade $10, 96, defense, 8
    lda phase
    jsr $bf44
    .word .loword(technique), .loword(reveal), $ddcf
technique:
    upgrade $08, 96, suit, 5

    lda phase
    jsr $bf44
    .word .loword(hide), .loword(pause), .loword(show), .loword(pause), $ddcf
pause:
    lda #32
    jmp $f150
hide:
    lda #16
    jsl $01f150
    bne @wait
    stz phase
    inc cursor
    lda cursor
    cmp #6
    bcs @redraw
    ldy target
    lda $0140,y
    ora #$40
    sta $0140,y
    rep #$20
    tya
    tax
    sep #$20
    jsl $01c18a
    jsl $01b67a
@wait:
    rtl
@redraw:
    stz cursor
    jsl $01c236
    inc phase
    rtl
show:
    lda #16
    jsl $01f150
    bne @wait
    lda #2
    sta phase
    inc cursor
    lda cursor
    cmp #6
    bcs @finish
    ldy target
    lda $0140,y
    and #$bf
    sta $0140,y
    rep #$20
    tya
    tax
    sep #$20
    jsl $01c18a
    jsl $01b67a
@wait:
    rtl
@finish:
    inc phase
    rtl
.assert * = $01e1d3, error, "Hand upgrades size changed"

.segment "TURTLE"
.org $01ec51
    lda phase
    jsr $bf44
    .word .loword(swap), .loword(next), $ddcf
swap:
    lda #96
    jsl $01f150
    lda timer
    bne @wait
    ldy target
    lda defense,y
    sta $00
    lda attack,y
    sta defense,y
    lda $00
    sta attack,y
@wait:
    rtl
next:
    lda #32
    jsl delay
    lda hold
    bne @wait
    stz phase
    inc cursor
    lda cursor
    cmp #5
    bcc @wait
    stz cursor
    lda #2
    sta phase
@wait:
    rtl
.assert * = $01ec9d, error, "Turtle size changed"

.segment "GOKU_CARD"
.org $01eced
    lda phase
    jsr $bf44
    .word .loword(wild), .loword(reveal), $ddcf
wild:
    ldx target
    lda #8
    cmp attack,x
    bne @apply
    cmp defense,x
    bne @apply
    lda suit,x
    cmp #7
    bne @apply
    jmp $f1ad
@apply:
    lda #96
    jsl $01f150
    lda timer
    bne @wait
    ldy target
    lda #7
    sta suit,y
    lda #8
    sta attack,y
    sta defense,y
@wait:
    rtl
.assert * = $01ed2e, error, "Goku card size changed"
.endscope

; Iterate in screen order, skipping missing enemies. The offset table
; is packed from enemy_at_column alongside the one-byte slot table.
.segment "ENEMY_PICK"
.org $01b088
.a8
.i16
.scope BattleDialogs
confirm:
    lda #5
    sta $00
    jsl $009c67
options:
    ldx #$04b2
    stx $10
    lda #3
    sta $00
    stz $0f
    jsl $009cde
    rtl
name:
    ldx #$04a0
    lda #34
    sta $03
    jsl $01bc0b
    ldy $0748
    lda $0b1c,y
    sta $03
    jsl $01bc0b
    lda #35
    sta $03
    jsl $01bc0b
    ldx #$052c
    lda #33
    sta $03
    jsl $01bc0b
    lda #$80
    sta $0d6a
    rtl
moves:
    jsl $01aec0
    stz $112d
    stz $0d62
    ldx #$0320
    stx $20
    jsl $01aa05
    ldy $0c20
    rtl
cost:
    lda $0d69
    bmi lowKi
    lda #20
    sta $03
    ldx #$06e0
    jsl $01bc0b
    lda #45
    sta $0d66
    sta $0d60
    ldy $0c20
    jsl $03876c
    ldx #$06f2
    jsl $01a9b4
    rtl
lowKi:
    stz $0d69
    ldx #$06e0
notice:
    lda #27
    sta $03
    jsl $01bc0b
    rtl
target:
    lda #40
    sta $0d66
    jsl pickEnemy
    ldy #$00f2
    sty $10
    jsl $01f83d
    rtl
.endscope
.assert * = $01b130, error, "technique picker length"

.a8
.i16
pickEnemy:
    lda #0
    xba
    lda $0d62
    asl
    tax
    rep #$20
    lda $019cf2,x
    tax
    sep #$20
    lda $0e00,x
    and #$40
    bne @found
    inc $0d62
    lda $0d62
    cmp #5
    bcc pickEnemy
    stz $0d62
    bra pickEnemy
@found:
    rtl
.assert * = $01b158, error, "Enemy picker size changed"

; Use Ginyu's move names while the selected hero is in his body.
selectedTechnique:
    ldy $0c20
    jsl $01b179
    lda $0b12,y
    ldx #$0220
    jsl $0386f3
    lda #40
    sta $0d66
    stz $0d62
    ldy $0c20
    jsl $01b191
    rtl
.assert * = $01b179, error, "selected technique length"


.segment "SUPPORT_DISPATCH"
.org $01dbdc
.scope SupportDispatch
    lda $073b
    bpl @idle
    lda #0
    xba
    lda $0d7c
    tax
    lda $01c584,x
    and #8
    beq @hand
    jsl $01f128
    bra @input
@hand:
    lda $01c584,x
    and #16
    beq @input
    jsl $01f13b
@input:
    lda $073b
    and #$40
    beq @dispatch
    lda $0d67
    beq @dispatch
    jsl $01b7c4
@dispatch:
    lda #0
    xba
    lda $0d7c
    asl
    tax
    jmp (.loword(handlers),x)
@idle:
    rtl
handlers:
    ; Same order as SupportType. Story-only cards beyond 32 have no entry.
    .word $dc60, $de10, $de46, $de7c, $decd, $df03, $df03, $dfcc
    .word $e01b, $e066, $e0b7, $e0f9, $e124, $e14f, $e1d3, $e2a5
    .word $e615, $e615, $ea64, $ea9e, $eb48, $eb73, $eba1, $ebe4
    .word $ec4c, $ec51, $ec9d, $ecaa, $eced, $ed2e, $edf4, $edf9
    .word $edf9
.endscope
.assert * = $01dc60, error, "Support dispatch size changed"

.segment "PICCOLO_CARD"
.org $01ed2e
.scope PiccoloCard
phase = $073c
cursor = $0d62
    lda phase
    jsr $bf44
    .word .loword(open), .loword(select), $dd54, .loword(apply), .loword(finish)
open:
    jsl $01a3db
    jsl $01b61e
    jsl $01bf20
    jsl $01bf20
    lda #$1f
    jsl $01be70
    ldy #0
    sty $0d7d
    jmp .loword(openCardPrompt)
select:
    lda $47
    bpl @back
    lda $073b
    and #$bf
    sta $073b
    inc phase
    rtl
@back:
    lda $48
    bpl @preview
    stz cursor
    rep #$20
    lda #$0c0b
    sta $7e4810
    lda #$180d
    sta $7e4812
    lda #$ff0e
    sta $7e4820
    stz $0d7d
    sep #$20
    lda $1122
    ora #$80
    sta $1122
    lda #2
    sta $0d68
    stz phase
    stz $073b
    stz $0d67
    jsl $01b61e
    rtl
@preview:
    jsl pickEnemy
    ldy #$f2
    sty $10
    jsl $01f83d
    rtl
slotOffset:
    lda cursor
    .repeat 5
        asl
    .endrepeat
    sta $00
    stz $01
    rtl
apply:
    jsl pickEnemy
    rep #$20
    lda #$0101
    sta $0e14,x
    sep #$20
    sta $0e16,x
    jsl $01f0e6
    jmp $dd54
finish:
    jsl $01ddcf
    lda #$13
    jsl $01be70
    lda $0c41
    bpl @done
    lda #$37
    sta $7e4800
@done:
    rtl
.endscope
.assert * = $01edf4, error, "Piccolo card size changed"

.scope Yajirobe
.a8
.i16
flags = $0c35
target = $0c73
count = $01b2
card = $14d8
.segment "YAJIROBE_CARD"
.org $01ea64
    lda $073c
    jsr $bf44
    .word $dfd8, .loword(choose), $ddcf
choose:
    lda $47
    bpl @back
    lda flags
    ora #$40
    sta flags
    lda #0
    xba
    lda $0d62
    asl
    tax
    lda $019cf2,x
    sta target
    inc $073c
    rtl
@back:
    lda $48
    bpl @done
    jsl $01bead
    stz $073b
    stz $073c
@done:
    rtl
.assert * = $01ea9e, error, "Yajirobe item size changed"

.segment "ROUND_BAG"
.org $1d8a85
; The original stages pending cards at the end of the bag.
find:
    sta $11
    lda count
    beq @missing
    sta $10
    ldx #0
@next:
    lda $1d0100,x
    cmp $11
    beq @found
    inx
    inx
    dec $10
    bne @next
@missing:
    lda #$ff
@found:
    rtl
append:
    pha
    lda #0
    xba
    lda count
    asl
    tax
    pla
    sta $0100,x
    inc count
    rtl
remove:
    lda #0
    sta $1d0101,x
    jml $01c639
.assert * = $1d8abd, error, "Round bag size changed"

.segment "YAJIROBE_TURN"
.org $1d8b46
deal:
    lda flags
    and #8
    beq @clear
    lda #20
    jsl append
@clear:
    stz card
    lda flags
    and #$40
    beq @done
    lda #18
    jsl append
    lda flags
    and #$bf
    sta flags
    lda #$53
    jsl $0594a1
    ldy $00
    sty card
    lda $02
    sta card+2
@done:
    rtl
interrupt:
    lda card
    beq @done
    lda $04
    beq @copy
    ldx #$0b14
    lda $03
    beq @compare
    ldx #$0e14
@compare:
    stx $00
    lda #$1d
    sta $02
    lda card
    cmp [$00],y
    bcc @done
@copy:
    ldx #31
@byte:
    lda $1d8bdc,x
    sta $1400,x
    dex
    bpl @byte
    ldy card
    sty $1414
    lda card+2
    sta $1416
    lda target
    .repeat 5
        lsr
    .endrepeat
    ora $1418
    sta $1418
    lda #0
    xba
    lda count
    dec
    asl
    tax
    jsl remove
    stz card
    ldy #$ffff
    stz $14c2
    stz $03
@done:
    rtl
.assert * = $1d8bdc, error, "Yajirobe interrupt size changed"
.endscope

; Shared menu and fighter offsets used by the Vegeta item.
.scope VegetaCard
.a8
.i16
.segment "CLEAR_MENU"
.org $008996
clearMenu:
    rep #$20
    ldx #$03fe
    lda #$ffff
@next:
    sta $7e4800,x
    dex
    dex
    bpl @next
    stz $0d7d
    sep #$20
    rtl
.assert * = $0089ac, error, "Menu clear size changed"

.segment "FIELD_ENTRY"
.org $008af1
nextHero:
    rep #$20
    tya
    clc
    adc #32
    tay
    sep #$20
    rtl
nextFighter:
    rep #$20
    txa
    clc
    adc #32
    tax
    sep #$20
    rtl
nextCardY:
    .repeat 6
        iny
    .endrepeat
    rtl
nextCardX:
    .repeat 6
        inx
    .endrepeat
    rtl
.assert * = $008b15, error, "Record steps size changed"

.segment "BAG_OFFSET"
.org $018bc1
bagOffset:
    lda #0
    xba
    lda $0d63
    asl
    asl
    asl
    clc
    adc $0c3f
    asl
    tax
    rtl
.assert * = $018bd1, error, "Item offset size changed"

.segment "VEGETA_CARD"
.org $01ea9e
    lda $0c35
    ora #4
    sta $0c35
    jsl clearMenu
    ldy #0
@scan:
    lda $0b00,y
    bpl @join
    jsl nextHero
    cpy #$0100
    bcc @scan
; Rev 1 assumes slot nine is free if all eight preceding slots are occupied.
@join:
    inc $0c40
    rep #$20
    lda #250
    sta $0b03,y
    sta $0b0a,y
    lda #58
    sta $0b05,y
    sta $0b0c,y
    lda #24000
    sta $0b07,y
    lda #$2122
    sta $7e4800
    lda #0
    sta $0b0f,y
    sta $0d7d
    sep #$20
    sta $0b09,y
    sta $0b11,y
    lda #30
    sta $0b17,y
    lda #5
    sta $0b0e,y
    lda #$c0
    sta $0b00,y
    lda #$4a
    sta $0b01,y
    lda #7
    sta $0b1c,y
    lda #17
    sta $0b02,y
    lda #3
    sta $0b1b,y
    lda #12
    sta $121b
    lda #2
    sta $121c
    sta $121e
    lda #$8c
    sta a:$0024
    jsl bagOffset
    stz $0100,x
    stz $0101,x
    jsl $01c639
    stz $073b
    stz $073c
    stz $0d62
    stz $0d63
    stz $110b
    lda #$80
    sta $0d9b
    rtl
.assert * = $01eb48, error, "Vegeta item size changed"
.endscope

; Field activation and battle readings for both Scouter models.
; See equip_scouter, begin_scan and tick_scan in encounter.c.
.scope Scouter
.a8
.i16
model = $01af
uses = $01ae
phase = $073c
reading = $0740
enemyBP = $0e07
slot = $0d62
modelA = 16
modelB = 17

; See fighter_row, recovery_target_tiles and battle_roster_tiles.
.segment "EQUIP_SCOUTER"
.org $01aa18
.a8
.i16
.scope FighterWindows
line = $20
recoveryList:
    lda #23
    sta $03
    ldy #$00d6
    sty $00
    jsl $01bc09
    ldy #0
    ldx #$0108
    stx line
@row:
    jsl vitals
    rep #$20
    lda line
    clc
    adc #128
    sta line
    tya
    clc
    adc #32
    tay
    .repeat 5
        lsr
    .endrepeat
    sep #$20
    cmp $01bb
    bcc @row
    rtl

; $01:AA4E. Write the name by growth path. Both values use a single
; zero tile when empty and suppress leading zeroes otherwise.
.macro valueAt column, field, last
    rep #$20
    .a16
    lda line
    clc
    adc #column*2
    tax
    stz $03
    lda field,y
    beq :+
    sta $00
    sep #$20
    .a8
    phy
    stz $1f
    jsl $06e9db
    jsl $06ea7d
    jsl $01921c
    ply
    .if last
        rtl
    .else
        bra ki
    .endif
:
.endmacro
vitals:
    ldx line
    phy
    lda $0b1c,y
    sta $03
    jsl $01bc0b
    ply
    valueAt 7,$0b03,0
    jsl zero
ki:
    valueAt 12,$0b05,1
zero:
    rep #$20
    .a16
    lda #$2480
    sta $7e3000,x
    inx
    inx
    sep #$20
    .a8
    rtl
recoveryInfo:
    lda a:$0061
    bne :+
    jsl $01b6ac
:   jsl headings
    jsl $01f128
    ldy $0748
    sty $22
    jsl $018d58
    rtl

.macro labelAt dest, id
    ldx #dest
    lda #id
    sta $03
    jsl $01bc0b
.endmacro
headings:
    labelAt $00ea,24
    labelAt $01aa,25
    lda #43
    sta $00
    jsl $009c67
    ldy #$00b4
    sty $10
    jmp $a74c
cardInfo:
    ldy #$30c8
    sty $0d02
    ldy #$05c8
    sty $10
    lda #1
    sta $0d60
    jsl $01a74c
    ldy #$06c8
    sty $10
    sty $22
    jmp $8b4f
hand:
    ldy #$0112
    sty $0141
    jsl $01c163
    rtl
balance:
    lda #22
    ldy #$04de
    sty $00
    sta $03
    jsl $01bc09
    ldy $01b4
    sty $00
    stz $03
    stz $04
    stz $05
    ldx #$04ea
    jsl $01a9b4
    lda #11
    sta $0d66
    rtl
discard:
    ldx #$05e4
    lda #32
    jmp $a641
warning:
    lda #$80
    sta $0d6a
    ldy #14
    lda $1100,y
    and #$7f
    bne cannotDrop
    jsl $018bc1
    lda $0101,x
    and #1
    bne cannotUse
.assert * = $01ab69, error, "card action windows length"
    lda $0d7c
    cmp #modelA
    beq equip
    cmp #modelB
    beq equip
    bra normal
equip:
    sta model
    lda #$80
    sta uses
normal:
.assert * = $01ab7e, error, "Scouter activation size changed"
    ldx #$01a0
    stx $00
    lda $0d7c
    sta $03
    jsl $01c517
    rep #$20
    .a16
    lda #$2430
    sta $7e3000,x
    sep #$20
    .a8
    labelAt $022e,26
    rtl
cannotDrop:
    lda #51
    bra explain
cannotUse:
    lda #50
explain:
    sta $00
    jsl $009c67
    rtl
noEffect:
    lda #$80
    sta $0d6a
    lda #0
    xba
    lda $0d7c
    asl
    tay
    lda $0101,y
    and #16
    beq :+
    lda #65
    bra :++
:   lda #52
:   sta $00
    jsl $009c67
    rtl
message:
    inc $0d60
    ldy #1
    jsl $0089ac
    rtl
blank:
    rtl
story:
    lda $1648
    bpl :+
    jsl $03daa4
    rtl
:   inc $0d60
    ldy #0
    jsl $0089ac
    rtl

.macro iconAt offset, routine
    rep #$20
    .a16
    lda line
    clc
    adc #offset
    tax
    sep #$20
    .a8
    jsl routine
.endmacro
.macro gokuIcons
    lda $0b1c,y
    bne :+
    iconAt 8,$01c089
    inx
    inx
    jsl $01c095
:
.endmacro
.macro advanceRow
    rep #$20
    .a16
    tya
    clc
    adc #32
    tay
    lda line
    clc
    adc #128
    sta line
    sep #$20
    .a8
.endmacro

; The summary always shows the first three records, even if some
; are empty. The manual command panel below can reach all nine.
summary:
    labelAt $00d6,23
    labelAt $00ea,28
    ldx #$0108
    stx line
    ldy #0
@row:
    lda $0b00,y
    beq @next
    jsl vitals
    rep #$20
    .a16
    lda line
    clc
    adc #34
    tax
    stz $03
    lda $0b07,y
    sta $00
    stz $03
    stz $05
    sep #$20
    .a8
    lda $0b09,y
    sta $02
    phy
    jsl $06e969
    jsl $06ea27
    ldy #6
    stz $1f
    jsl $0191fb
    ply
    gokuIcons
    iconAt 12,$01c06c
    iconAt 48,$01c07b
@next:
    advanceRow
    cpy #3*32
    bcs :+
    jmp .loword(@row)
:   lda $01d6
    and #$40
    beq @checkGroup
    lda #78
    bra @select
@checkGroup:
    lda $0c42
    beq @ordinary
    and #$60
    cmp #$60
    beq @ordinary
    lda $0c41
    bpl @practice
    lda #58
    bra @select
@practice:
    lda #56
    sta $0d60
    bra @select
@ordinary:
    lda $0c41
    bpl :+
    lda #55
    bra @select
:   lda #34
@select:
    sta $0d66
    lda $0c3a
    bne :+
    ldy #$05d4
    sty $0141
:   jsl $01c163
    rtl
pageStarts:
    .repeat 4, pageIndex
        .word pageIndex*3*32
    .endrepeat
.assert * = $01ace5, error, "battle summary length"
.segment "BATTLE_LABELS"
.org $01ace5
.scope BattleLabels
options:
    lda #$35
print:
    sta $00
    jsl $009c67
    rtl
fightMode:
    lda #$36
    bra print
submenu:
    lda #$37
    bra print
.endscope
initiative:
    inc $0d60
    lda $0b01
    sta $1640
    lda #$80
    sta $1641
opening:
    lda $0c41
    and #$40
    bne @locked
    lda $0c41
    and #$20
    bne @ordinary
    jsl $0380ba
    lda $0c41
    bpl @ordinary
@locked:
    lda $0c41
    ora #$80
    sta $0c41
    ldy #14
    bra @announce
@ordinary:
    ldy #13
@announce:
    jsl $0089ac
    rtl

; Manual command selection. The saved choice refers to a row within
; the current page. Slot offsets are measured in 32-byte records.
page = $0d63
list:
    lda $0d68
    bne :+
    lda #$27
    sta a:$0000
    lda $1126
    sta $0d62
    jsl $01b90f
:   lda page
    jsl arrows
    lda #0
    xba
    lda page
    asl
    tax
    rep #$20
    lda f:pageStarts,x
    tay
    inx
    inx
    lda f:pageStarts,x
    sta $22
    sep #$20
    ldx #$0108
    stx line
@row:
    lda $0b00,y
    beq @next
    jsl icons
    jsl vitals
@next:
    advanceRow
    cpy $22
    bcc @row
    rtl
down:
    ldx #$0248
    ldy #$2913
    sty $10
    rep #$20
    lda $10
    sta $7e3000,x
    sep #$20
    rtl
arrows:
    lda page
    beq @first
    cmp #1
    beq @middle
@up:
    jsl $01a6ed
    rtl
@middle:
    lda $01bb
    cmp #7
    bcc @up
    jsl down
    jsl $01a6ed
    rtl
@first:
    lda $01bb
    cmp #4
    bcc :+
    jsl down
:   rtl
icons:
    ldx line
    dex
    dex
    jsl $01c0a1
    gokuIcons
    rtl
panel:
    labelAt $0116,24
    labelAt $0122,25
    labelAt $01a2,29
    labelAt $0222,28
    ldy #$009a
    sty $10
    jsl $01a74c
    lda $1126
    sta $0d62
    jsl $019a53
    ldy $0c20
    ldx #$021a
    jsl $01c06c
    inx
    inx
    jsl $01c07b
    inx
    inx
    jsl $01c0b2
    ldx #$019a
    jsl $01c0ce
    lda #38
    sta $0d66
    inc $0d60
    rtl
.assert * = $01ae52, error, "manual fighter list length"
.endscope

.segment "SCOUTER"
.org $01e615
    lda phase
    jsr $bf44
    .word $eb84, .loword(confirm), .loword(begin), $dd54, .loword(count)
    .word $dd54, .loword(nextEnemy), .loword(finish), $dd54
    .word .loword(overload), .loword(flash), .loword(breakDevice)
confirm:
    lda $47
    bpl @wait
    inc phase
@wait:
    rtl
begin:
    lda a:$0061
    beq field
    stz reading
    stz reading+1
    stz reading+2
    inc phase
    lda $073b
    and #$bf
    sta $073b
    stz $0d6a
    stz slot
    lda $0ea0
    lsr
    bcs @odd
    inc slot
@odd:
    jsl $01b61e
    jsl screen
    ldy #2
    jsl $0089ac
    stz $0d00
    jsl $01f455
    jmp $de06
field:
    inc uses
    jmp $ddcf
screen:
    lda $0d66
    pha
    lda #$20
    sta $0d66
    jsl $01b72b
    pla
    sta $0d66
    rtl
count:
    jsl $01f128
    ldy $0748
    jsl $01e88f
    lda enemyBP+2,y
    sta $02
    rep #$20
    .a16
    lda enemyBP,y
    sta $00
    sep #$20
    .a8
    jsl $01e735
    lda $4f
    and #7
    bne @advance
    lda #$25
    jsl $0485b6
@advance:
    rep #$20
    .a16
    txa
    asl
    tax
    lda $01e769,x
    sta $00
    lda reading
    clc
    adc $00
    sta reading
    lda reading+2
    adc #0
    sta reading+2
    sep #$20
    .a8
    cmp enemyBP+2,y
    beq @low
    bcc @draw
@clamp:
    sep #$20
    inc phase
    lda enemyBP+2,y
    sta reading+2
    rep #$20
    .a16
    lda enemyBP,y
    sta reading
    sep #$20
    .a8
    stz a:$0051
    bra @draw
@low:
    rep #$20
    .a16
    lda enemyBP,y
    cmp reading
    bcc @clamp
    sep #$20
    .a8
@draw:
    jsl checkLimit
    jsl digits
    jsl $01f2ff
    rtl
digits:
    jsl $01fc00
    rep #$20
    .a16
    lda $00
    sec
    sbc #$c6
    tax
    sep #$20
    .a8
    cpy #$60
    bcc @done
    rep #$20
    .a16
    tax
    clc
    adc #2
    tax
    sep #$20
    .a8
@done:
    rtl
.assert * = $01e735, error, "Scouter scan size changed"

.segment "SCOUTER_RESULTS"
.org $01e77b
nextEnemy:
    stz reading
    stz reading+1
    stz reading+2
    stz $22
    jsl $01f128
    ldy $0748
    jsl digits
    rep #$20
    .a16
    sec
    sbc #$140
    tax
    sep #$20
    .a8
    stx $20
@clearRow:
    ldx $20
    ldy #6
    sty $0e
    ldy #0
    sty $10
    jsl $01bc71
    rep #$20
    .a16
    lda $20
    clc
    adc #64
    sta $20
    sep #$20
    .a8
    inc $22
    lda $22
    cmp #12
    bcc @clearRow
@next:
    inc slot
    lda slot
    cmp #5
    bcs @finished
    jsl $01f128
    ldy $0748
    lda $0e00,y
    beq @next
    lda #4
    bra @set
@finished:
    jsr .loword(resetScroll)
    lda #7
@set:
    sta phase
    rtl
resetScroll:
    lda a:$0062
    and #$f7
    sta a:$0062
    lda #0
    sta $2111
    sta $2111
    sta $2112
    sta $2112
    lda #$e0
    sta $2132
    stz $2130
    rts
finish:
    jsl $01b61e
    jsl $008996
    lda $0c42
    and #$40
    beq @ordinary
    lda #40
    bra @message
@ordinary:
    lda #19
@message:
    jsl $01be70
    lda $0c41
    bpl @reset
    lda #$37
    sta $7e4800
@reset:
    stz phase
    stz $073b
    lda uses
    and #7
    bne @done
    inc uses
    jmp $ddcf
@done:
    rtl
overload:
    lda #$a6
    jsl $0485b6
    lda #$1e
    jsl $0485b6
    jsl $01b61e
    jsl screen
    ldy #4
    jsl $0089ac
    lda #4
    sta $212c
    jsr .loword(resetScroll)
    inc phase
    ldy #$7fff
    sty $0200
    inc $0715
    rtl
flash:
    lda #96
    jsl delay
    rtl
breakDevice:
    ldy #$4786
    sty $0200
    inc $0715
    lda #$17
    sta $212c
    stz phase
    stz uses
    stz model
    lda #$9e
    jsl $0485b6
    rtl
.assert * = $01e88f, error, "Scouter result size changed"

.segment "ITEM_PREVIEW"
.org $01edf4
.scope ItemPreview
.a8
.i16
phase = $073c
timer = $073e
offset = $0748
cursor = $0d62
    jsl $01eb73
    rtl
    rtl
dispatch:
    lda $073b
    bpl @done
    lda #0
    xba
    lda $0d7c
    asl
    tax
    jmp (.loword(callbacks),x)
@done:
    rtl
callbacks:
    .addr hp,hp,hp,ki,ki,power,power,skip7,both,skip9
    .addr attack,defense,technique,skip13,partyHeal,allRanks
    .addr skip16,skip16,skip16,skip19,skip19,skip19,skip19,skip19
    .addr turtle,turtle,skip26,skip26,wild,enemy,skip30,skip31,skip31

.macro refreshHero
    ldy offset
    sty $22
    jsl $018d58
    lda $073d
    cmp #1
    beq :+
    stz $0d75
:
    rtl
.endmacro
hp:
    ldy offset
    jsl statRow
    jsl drawHp
    refreshHero
drawHp:
    ldy offset
    rep #$20
    lda $0b03,y
    sta $00
    sep #$20
drawStat:
    ldx $20
    stz $1f
    stz $03
    stz $04
    jsl $06e9db
    jsl $06ea7d
    jsl $01921c
    jsl $01b675
    rtl
statRow:
    lda #0
    xba
    lda cursor
    tax
    rep #$20
    .a16
    lda #$96
@next:
    clc
    adc #$80
    dex
    bpl @next
    sta $20
    sep #$20
    .a8
    rtl
ki:
    jsl statRow
    rep #$20
    .a16
    lda $20
    clc
    adc #10
    sta $20
    ldy offset
    lda $0b05,y
    sta $00
    sep #$20
    .a8
    jsl drawStat
    refreshHero
power:
    lda $1114
    sta cursor
    jsl heroOffset
    ldy offset
    lda $0b09,y
    sta $02
    rep #$20
    ldx #$32c
    stx $20
    lda $0b07,y
    sta $00
    stz $03
    sep #$20
    ldx $20
    stz $1f
    jsl $06e969
    jsl $06ea27
    jsl $0191fb
    jsl $01b675
    rtl
skip7:
    rtl
both:
    jsl hp
    jsl ki
    rtl
skip9:
    rtl

; Each face occupies four tile columns (eight bytes).
.macro multiplyCursor stride
    lda cursor
    sta $4202
    lda #stride
    sta $4203
    xba
    xba
    nop
    ldy $4216
.endmacro
.macro positionFace base
    multiplyCursor 8
    rep #$20
    .a16
    tya
    clc
    adc #base
    sta $10
    sep #$20
    .a8
.endmacro
attack:
    jsl attackTiles
paint:
    lda #8
    sta $0f
    lda timer
    and #1
    bne @done
    lda timer
    and #4
    bne @flash
    lda $01
    sta $00
    jsl $009cde
@upload:
    jsl $01b675
@done:
    rtl
@flash:
    lda $02
    sta $00
    jsl $009cd8
    bra @upload

.macro previewRank field, first, base, flashTile
    ldy offset
    lda timer
    cmp #48
    bcs :+
    lda field,y
    clc
    adc #first
    bra :++
:
    lda #first+8
:
    sta $01
    positionFace base
    lda #flashTile
    sta $02
    rtl
.endmacro
attackTiles:
    previewRank $0143,15,$112,$3e
defense:
    jsl defenseTiles
    jmp .loword(paint)
defenseTiles:
    previewRank $0144,23,$216,$3f
technique:
    ldy offset
    lda timer
    cmp #48
    bcs @new
    lda $0145,y
    cmp #7
    bne @normal
    lda #$43
    bra @set
@normal:
    clc
    adc #$20
    bra @set
@new:
    lda #$25
@set:
    sta $01
paintSuit:
    positionFace $194
    lda timer
    and #1
    bne @done
    lda timer
    and #4
    bne @flash
    lda $01
    bra @write
@flash:
    lda #$40
@write:
    sta $00
    jsl $009cd8
    jsl $01b675
@done:
    rtl
skip13:
    rtl
partyHeal:
    lda $0d74
    bmi @wait
    jsl both
    rtl
@wait:
    lda a:$61
    beq @done
    jsl both
    stz $0800
    stz $0d74
@done:
    rtl
allRanks:
    lda phase
    cmp #1
    beq @show
    cmp #2
    beq @show
    rtl
@show:
    jsl attack
    jsl defense
    jmp .loword(technique)
skip16:
    rtl
skip19:
    rtl
turtle:
    jsl attackTiles
    ldy offset
    lda timer
    cmp #48
    bcc :+
    lda $0144,y
    clc
    adc #15
    sta $01
:
    jsl paint
    jsl defenseTiles
    ldy offset
    lda timer
    cmp #64
    bcc :+
    lda $0143,y
    clc
    adc #23
    sta $01
:
    jsl paint
    rtl
skip26:
    rtl
wild:
    jsl attackTiles
    jsl paint
    jsl defenseTiles
    jsl paint
    ldy offset
    lda timer
    cmp #48
    bcs @wild
    lda $0145,y
    cmp #7
    beq @wild
    clc
    adc #$20
    bra @set
@wild:
    lda #$43
@set:
    sta $01
    jmp .loword(paintSuit)
enemy:
    lda phase
    cmp #2
    bne enemyDone
    jsl $01b130
    rep #$20
    txa
    tay
    sep #$20
    lda timer
    and #1
    bne enemyDone
    lda timer
    and #4
    beq @weak
    lda $0e14,y
    clc
    adc #15
    sta $1a
    lda $0e15,y
    clc
    adc #23
    sta $1b
    lda $0e16,y
    clc
    adc #$20
    sta $1c
    bra @show
@weak:
    lda #16
    sta $1a
    lda #24
    sta $1b
    lda #$21
    sta $1c
@show:
    ldx #$f2
    stx $10
    lda $1a
    jsl enemyRank
    ldx #$1f6
    stx $10
    lda $1b
    jsl enemyRank
    ldx #$174
    stx $10
    lda $1c
    sta $00
    jsl $009cd8
    bra enemyUpload
enemyRank:
    sta $00
    lda #8
    sta $0f
    jsl $009cde
enemyUpload:
    jsl $01b675
enemyDone:
    rtl
skip30:
    rtl
skip31:
    rtl
heroOffset:
    lda #0
    xba
    lda cursor
    rep #$20
    .repeat 5
        asl
    .endrepeat
    sta offset
    sep #$20
    rtl
cardOffset:
    multiplyCursor 6
    sty offset
    rtl
.assert * = $01f150, error, "support preview size changed"
.endscope

.segment "SUPPORT_DELAY"
.org $01f150
delay:
    sta $00
    inc $073e
    lda $073e
    cmp $00
    bcc @done
    inc phase
    lda #0
    sta $073e
@done:
    rtl
.assert * = $01f165, error, "Support delay size changed"

.segment "SCOUTER_LIMIT"
.org $01f410
checkLimit:
    lda model
    cmp #modelA
    beq @low
    lda #.bankbyte(300000)
    sta $02
    rep #$20
    .a16
    lda #.loword(300000)
    bra @check
@low:
    stz $02
    rep #$20
    lda #22000
@check:
    sta $00
    lda $00
    sec
    sbc reading
    sep #$20
    .a8
    lda $02
    sbc reading+2
    bcs @done
    lda #$2b
    jsl $0485b6
    lda #8
    sta phase
    lda $02
    sta reading+2
    rep #$20
    .a16
    lda $00
    dec
    sta reading
@done:
    sep #$20
    .a8
    rtl
.assert * = $01f455, error, "Scouter limit size changed"

.segment "SCOUTER_USAGE"
.org $02d314
    lda uses
    bpl done
    inc uses
    lda uses
    and #7
    sta $00
    lda model
    cmp #modelA
    bne secondModel
    lda $00
    cmp #4
    bcs expire
    bra done
secondModel:
    lda $00
    cmp #7
    bcc done
expire:
    stz uses
done:
    rtl
.endscope
.assert * = $02d33c, error, "Scouter lifetime size changed"

; Scouter overlay. Battle_screen.c builds the matching tile cells.
.scope ScanOverlay
.a8
.i16
origin = $20
tilemap = $7e3000
.segment "SCAN_SCROLL"
.org $01e88f
    lda #0
    xba
    lda $0e01,y
    asl
    tax
    rep #$20
    .a16
    cpy #$60
    bcc @sprite
    lda $01e9be,x
    bra @write
@sprite:
    lda $01e918,x
@write:
    sta $10
    sep #$20
    .a8
    sta $7e6c00
    lda #0
    sta $7e6c01
    lda $11
    sta $7e6c02
    lda #0
    sta $7e6c03
    rep #$20
    .a16
    lda #0
    sta $7e6c04
    sta $7e6c06
    sep #$20
    .a8
    lda #$43
    sta $4330
    lda #$11
    sta $4331
    cpy #$60
    bcc @front
    ldx #.loword(backRows)
    bra @table
@front:
    ldx #.loword(frontRows)
@table:
    stx $4332
    lda #1
    sta $4334
    ldx #$6c00
    stx $4335
    lda #$7e
    sta $4337
    lda a:$0062
    ora #8
    sta a:$0062
    rtl
.macro scrollRows rows
    .byte 96
    .word $6c00
    .byte rows
    .word $6c00
    .byte 1
    .word $6c04
    .byte 0
.endmacro
frontRows: scrollRows 72
backRows: scrollRows 56
.assert * = $01e918, error, "Scouter scroll size changed"

.segment "SCAN_OVERLAY"
.org $01f2ff
    stx origin
    lda $01ae
    bmi @active
    rtl
@active:
    jsl $01b67a
    jsl number
    lda #0
    xba
    lda a:$0051
    and #12
    lsr
    lsr
    pha
    jsl meter
    pla
    jsr $bf44
    .word .loword(wide), .loword(narrow), .loword(hold), .loword(hold)
wide:
    lda #58
    ldx origin
    stx $10
    jsl stamp
    lda #60
arrow:
    sta $00
    rep #$20
    .a16
    lda origin
    sec
    sbc #120
    sta $10
    sep #$20
    .a8
    bra paint
stamp:
    sta $00
paint:
    stz $0f
    ldx origin
    phx
    jsl $009cd8
    plx
    stx origin
    rtl
hold:
    rtl
narrow:
    lda #59
    ldx origin
    stx $10
    jsl stamp
    lda #61
    jmp .loword(arrow)
meter:
    sta $00
    sta $10
    asl
    clc
    adc $00
    tax
    rep #$20
    .a16
    lda $01f3b1,x
    sta $00
    sep #$20
    .a8
    lda $01f3b3,x
    sta $02
    rep #$20
    .a16
    lda origin
    clc
    adc #6*64
    tax
    sep #$20
    .a8
    ldy #0
@cell:
    lda $0000,y
    sta tilemap,x
    inx
    lda $10
    cmp #2
    bcc @visible
    cpy #2
    bcc @visible
    lda #$30
    bra @attributes
@visible:
    lda #$31
@attributes:
    sta tilemap,x
    inx
    iny
    cpy #3
    bcc @cell
    rtl
.assert * = $01f3b1, error, "Scouter overlay size changed"

.segment "SCAN_DIGITS"
.org $01f3bd
number:
    rep #$20
    .a16
    lda origin
    sec
    sbc #5*64
    tax
    lda #$3133
    sta tilemap,x
    lda #$3134
    sta tilemap+2,x
    lda $0740
    sta $00
    stz $03
    stz $05
    sep #$20
    .a8
    lda $0742
    sta $02
    jsl $06e994
    jsl $06ea52
    rep #$20
    .a16
    lda origin
    sec
    sbc #4*64
    tax
    sep #$20
    .a8
    ldy #5
@digit:
    lda $0d6c,y
    sec
    sbc #$4b
    sta tilemap,x
    inx
    lda #$31
    sta tilemap,x
    inx
    dey
    bpl @digit
    rtl
.assert * = $01f410, error, "Scouter digits size changed"

.segment "SCAN_COLOR"
.org $01f455
    lda #1
    sta $2130
    lda #$a2
    sta $2131
    lda #$80+29
    sta $2132
    lda #$40+14
    sta $2132
    lda #$20+18
    sta $2132
    rtl
.assert * = $01f46f, error, "Scouter tint size changed"

.segment "TARGET_CENTER"
.org $01fc00
    lda $0e0f,y
    clc
    adc #4
    lsr
    lsr
    and #$fe
    sta $00
    stz $01
    lda #0
    xba
    lda $0e10,y
    and #$f8
    rep #$20
    .a16
    asl
    asl
    asl
    clc
    adc $00
    sta $00
    sep #$20
    .a8
    rtl
.assert * = $01fc23, error, "target center size changed"
.endscope

; $01:AF27 draws the same roster as enemy_status_tiles. The formation
; stores the center enemy first, so rows and cards use separate tables.
.scope EnemyStatus
.a8
.i16
destination = $20
fighter = $22
hp = $0e03
maximum = $0e0a
.segment "ENEMY_STATUS"
.org $01af26
    rtl ; page 41 only draws a frame
    ldx #$d8
    lda #23
    sta $03
    jsl $01bc0b
    ldx #$ec
    lda #28
    sta $03
    jsl $01bc0b
    ldy #0
    sty fighter
    ldx #$208
    stx destination
    stx $18
row:
    ldy fighter
    ldx destination
    lda $0e00,y
    beq advanceEnemy
    jsl $01bc46
    rep #$20
    .a16
    lda destination
    clc
    adc #16
    sta destination
    sep #$20
    .a8
    lda $01ae
    bpl gauge
    jsl $01bfd9
    rep #$20
    .a16
    lda destination
    clc
    adc #10
    sta destination
    sep #$20
    .a8
    jsl $01c00d
    rep #$20
    .a16
    lda destination
    clc
    adc #8
    sta destination
    sep #$20
    .a8
    jsl $01c052
    lda $01af
    cmp #16
    bne second
    lda $0c40
    beq reveal
    bra advanceEnemy
second:
    cmp #17
    bne advanceEnemy
reveal:
    ldy fighter
    jsl showCard
advanceEnemy:
    jsl nextRow
    cmp #5
    bcc row
    inc $0d60
    rtl
nextRow:
    jsl $01af09
    pha
    rep #$20
    .a16
    lda $01afc2,x
    sta $18
    sta destination
    sep #$20
    .a8
    pla
    rtl
.assert * = $01afc2, error, "enemy status size changed"

.segment "ENEMY_GAUGE"
.org $01afcc
gauge:
    jsl healthBar
    rep #$20
    .a16
    lda destination
    clc
    adc #18
    tax
    sta destination
    sep #$20
    .a8
    jsl $01c052
    jmp .loword(advanceEnemy)
healthBar:
    ldy fighter
    rep #$20
    .a16
    lda maximum,y
    sta $01
    lda #32
    sta $03
    sep #$20
    .a8
    stz $00
    phy
    jsl $01c129
    ply
    rep #$20
    .a16
    lda $00
    sta $03
    lda hp,y
    sta $01
    sep #$20
    .a8
    stz $00
    lda $02
    bne measure
    rep #$20
    .a16
    lda $00
    cmp $03
    bcc minimum
    sep #$20
    .a8
measure:
    phy
    jsl $01c129
    ply
    rep #$20
    .a16
    lda hp,y
    cmp maximum,y
    bcs paint
    lda $00
    cmp #32
    bcc paint
    lda #31
    sta $00
    bra paint
minimum:
    lda #1
    sta $00
paint:
    sep #$20
    .a8
    ldx destination
    .repeat 4
        jsl segment
    .endrepeat
    rtl
segment:
    lda $00
    cmp #8
    bcc partial
    lda $00
    sec
    sbc #8
    bpl full
    lda #0
full:
    sta $00
    lda #$54
tile:
    sta $10
    lda #$21
    sta $11
    rep #$20
    .a16
    lda $10
    sta $7e3000,x
    inx
    inx
    sep #$20
    .a8
    rtl
partial:
    lda $00
    and #7
    sta $02
    stz $00
    stz $01
    lda #$5c
    sec
    sbc $02
    bra tile
.assert * = $01b088, error, "enemy gauge size changed"

.segment "REVEAL_CARD"
.org $01f83d
drawCard:
    ldy $10
    sty $12
    ldy $0e14,x
    sty $14
    lda $0e16,x
    sta $16
    jsl $01c1d0
    rtl
showCard:
    rep #$20
    .a16
    tya
    .repeat 4
        lsr
    .endrepeat
    tax
    lda $01f867,x
    sta $10
    tya
    tax
    sep #$20
    .a8
    jsl drawCard
    rtl
.assert * = $01f867, error, "enemy card size changed"
.endscope

.segment "NEXT_FIGHTER"
.org $01af09
nextFighter:
    rep #$20
    .a16
    lda $22
    clc
    adc #32
    sta $22
    sep #$20
    .a8
    .repeat 4
        lsr
    .endrepeat
    tax
    lsr
    rtl

.segment "CARD_TILES"
.org $01c129
; Divide $00..02 by $03..04 in place. $05..07 holds the remainder.
divide24:
    rep #$20
    stz $05
    stz $07
    sep #$20
    ldy #24
@bit:
    asl $00
    rol $01
    rol $02
    rol $05
    rol $06
    rol $07
    sec
    lda $05
    sbc $03
    sta $08
    lda $06
    sbc $04
    sta $09
    lda $07
    sbc #0
    bcc @restore
    sta $07
    lda $09
    sta $06
    lda $08
    sta $05
    inc $00
@restore:
    dey
    bne @bit
    rtl

.scope HandTiles
draw:
    ldx #0
@card:
    sep #$20
    jsl drawSlot
    rep #$20
    .a16
    lda $0141,x
    pha
    .repeat 6
        inx
    .endrepeat
    pla
    cpx #25
    bcs @done
    clc
    adc #8
    sta $0141,x
    bra @card
@done:
    sep #$20
    .a8
    rtl
drawSlot:
    ldy $0141,x
    sty $10
    sty $12
    ldy $0143,x
    sty $14
    lda $0145,x
    sta $16
    lda $0140,x
    bpl @checkHidden
    lda a:$0061
    beq @normal
    lda #$19
    sta $0f
    lda #$38
    bra @back
@normal:
    stz $0f
    lda #$28
@back:
    sta $00
    phx
    jsl $009cde
    plx
    rtl
@checkHidden:
    and #$40
    beq @checkBlank
    lda #$29
    sta $00
    phx
    jsl $009cd8
    plx
@return:
    rtl
@checkBlank:
    lda $0140,x
    and #$20
    bne @return

; Both the hand and the Scouter use this face, attack, suit and defense.
.assert * = $01c1d0, error, "card face moved"
face:
    lda #$27
    sta $00
    lda #8
    sta $0f
    jsr .loword(stamp)
    lda $14
    clc
    adc #$0f
    sta $00
    rep #$20
    lda $12
    sta $10
    sep #$20
    lda #8
    sta $0f
    jsr .loword(stamp)
    lda $16
    cmp #7
    bne @suit
    lda #$43
    bra @symbol
@suit:
    clc
    adc #$20
@symbol:
    sta $00
    stz $0f
    rep #$20
    .a16
    lda $12
    clc
    adc #$82
    sta $10
    sep #$20
    .a8
    phx
    jsl $009cd8
    plx
    lda $15
    clc
    adc #$17
    sta $00
    rep #$20
    .a16
    lda $12
    clc
    adc #$104
    sta $10
    sep #$20
    .a8
    lda #8
    sta $0f
    jsr .loword(stamp)
    rtl
stamp:
    phx
    jsl $009cde
    plx
    rts
.assert * = $01c236, error, "hand tile size changed"
.endscope

.segment "TARGET_LIST"
.org $01ae52
.scope TargetList
    ldx #$04b0
    lda #$19
    sta $03
    jsl $01bc0b
    stz $0d60
    rep #$20
    .a16
    lda #$05e0
    sta $20
    sta $18
    stz $22
    sep #$20
    .a8
row:
    ldy $22
    ldx $20
    lda $0e00,y
    beq skip
    jsl $01bc46
    rep #$20
    .a16
    lda $20
    clc
    adc #16
    sta $20
    ldx $20
    lda #$2401
    sta $7e3000,x
    sta $7e3002,x
    sta $7e3004,x
    sep #$20
    .a8
    lda $01ae
    bpl gauge
    jsl $01bfd9
    bra skip
gauge:
    jsl EnemyStatus::healthBar
skip:
    jsl nextTarget
    cmp #5
    bcc row
    lda $073b
    bmi done
    ldy $0c22
    lda $0b1c,y
    bne selected
    lda $0c37
    bmi assigned
selected:
    lda #0
    xba
    lda $0c39
    tax
place:
    rep #$20
    .a16
    lda #$05d4
    sta $0141,x
    sep #$20
    .a8
    jsl HandTiles::drawSlot
    lda $1128
    and #$7f
    sta $0d62
done:
    rtl
assigned:
    ldy $0c22
    ldx #42
    rep #$20
    lda $0b14,y
    sta $0143,x
    sep #$20
    lda $0b16,y
    sta $0145,x
    bra place
nextTarget:
    jsl nextFighter
    pha
    rep #$20
    lda $01af1c,x
    sta $18
    sta $20
    sep #$20
    pla
    rtl
.assert * = $01af09, error, "target list size changed"
.endscope

.segment "INSPECT"
.org $0197a1
.scope Inspect
    lda $0ea4
    bmi held
    lda $47
    bmi confirm
    and #$40
    beq done
    lda $0e00
    and #$40
    beq show
    lda $0e01
    ; Frieza records in the center block inspection.
    .repeat 4, form
        cmp #53+form
        beq denied
    .endrepeat
    cmp #78
    beq denied
    cmp #99
    beq denied
    cmp #100
    beq denied
    cmp #104
    beq denied
show:
    lda #2
    jsl $0485b6
    lda #$1a
    jsl $01be70
    stz $0d60
    lda #$80
    sta $0ea4
done:
    rtl
denied:
    lda #38
    jsl $0485b6
    rtl
held:
    lda $43
    and #$40
    bne keep
    jsl $01bead
    stz $0ea4
keep:
    rtl
confirm:
.assert * = $019802, error, "enemy inspection size changed"
.endscope

; $01:96AD. Both the field and the battle menus write the same speed.
.segment "MESSAGE_CHOICE"
.org $0196ad
.scope MessageChoice
    lda $47
    bpl close
    lda $0d62
    sta $01d0
    lda a:$0061
    bne close
    jmp $894a
close:
    stz $0d6a
    jsl $01bead
    stz $0d60
    stz $0d68
    rtl
.endscope

.segment "BATTLE_CHOICES"
.org $019802
.scope BattleChoices
    lda $0c41
    bpl normal
    jmp .loword(locked)
normal:
    lda $0d62
    jsr $bf44
    .addr fight, cards, flee, settings
fight:
    lda #$14
    bra pushPage
cards:
    lda $0ea3
    cmp #$51
    beq denied
    lda $01b2
    bne inventory
    lda #$2c
    bra pushPage
inventory:
    lda #2
    bra pushPage
denied:
    lda #38
    jsl $0485b6
    rtl
flee:
    lda #$16
    bra pushPage
settings:
    lda #$15
pushPage:
    jsl $01be70
    stz $0d60
    rtl
locked:
    lda $0d62
    jsr $bf44
    .addr fight, cards, settings
fightMode:
    lda $47
    bpl cancel
    lda $0d62
    bne automatic
    lda #$17
    jsl $01be70
    rtl
automatic:
    lda #$80
    sta $0d81
    jsl $01bead
    stz $0d62
    jmp $9e54
submenu:
    lda $47
    bpl cancel
    lda #0
    xba
    lda $0d62
    tax
    lda f:scripts,x
    jsl $01be70
    rtl
cancel:
    jsl $01bead
    rtl
scripts:
    .byte 8,9,10
.assert * = $01988c, error, "battle choice size changed"

; Collect the training fee once before checking whether escape is locked.
escape:
    lda $01d6
    and #$40
    beq @check
    stz $01d6
    lda $10c6
    sta $10
    stz $11
    rep #$20
    lda $01b4
    sec
    sbc $10
    sta $01b4
    sep #$20
@check:
    lda $0c41
    bpl @leave
    jsl $01bead
    jsl $01c492
    jsl checkHand
    rtl
@leave:
    stz $24
    lda #$84
    jsl $0485a1
    lda #3
    sta $25
    lda #$a1
    sta $0716
    stz $0d60
    lda #$86
    sta $0d8c
    lda #$81
    sta $15fa
    jsl $01fe7e
    rtl

; All five cards must have one attack star and one defense star.
checkHand:
    ldy #0
@card:
    lda $0143,y
    cmp #1
    bne @unlock
    lda $0144,y
    cmp #1
    bne @unlock
    rep #$20
    tya
    clc
    adc #6
    tay
    sep #$20
    cpy #30
    bcc @card
    lda $0c42
    beq @standard
    and #$60
    cmp #$60
    beq @standard
    lda #58
    bra @store
@standard:
    lda #55
@store:
    sta f:$7e4800
    rtl
@unlock:
    lda $0c41
    and #$7f
    sta $0c41
    rtl
.assert * = $01991e, error, "escape and hand check size changed"
.endscope

; Manual commands. See CommandMenu in engine/combat.c.
.scope Manual
step = $0d68
state = $0d60
page = $0d63
cursor = $0d62
stack = $0d7d
order = $0c24
assigned = $074b
spent = $0c3a
actor = $0c22
record = $0c20
charge = $0c37
boost = $0c36
card = $0c39
push = $01be70
pop = $01bead
    lda step
    jsr $bf44
    .word .loword(fighter),.loword(hand),$9cfc,$9dfe,$9e12,$9eac,$9faf
    .word $9fbc,$a095,$a0a2,$a0d1,$a11f,$a146,$a18e
fighter:
    lda $48
    and #15
    beq :+
    lda $47
    and #$3f
    sta $47
    lda $48
    and #$3f
    sta $48
:   stz $0d04
    jsl $0188eb
    lda $0c42
    bpl @cards
    and #32
    bne @cards
    jsl $01a247
    stz step
    rtl
@cards:
    lda spent
    cmp #5
    bcs @begin
    lda assigned
    cmp $01bb
    bne @buttons
@begin:
    jmp $9e1f
@buttons:
    lda $47
    bpl cancel
    jsl selectSlot
    lda $0b1c,y
    bne @guest
    lda charge
    bpl @boost
    and #$3f
    bne @bomb
@boost:
    lda boost
    bpl @guest
    and #$40
    bne @guest
@bomb:
    lda #33
    jsl push
    lda #7
    sta step
    rtl
@guest:
    cmp #11
    bne @normal
    phy
    lda #39
    jsl push
    ply
    lda #10
    sta step
    stz state
    lda $0b02,y
    cmp #3
    bcc :+
    lda $0c38
    bmi :+
    lda #9
    bra :++
:   lda #10
:   sta $072c
    stz $072d
    lda #1
    sta $4f
    rtl
@normal:
    lda #25
    jsl push
    inc step
    inc state
    rtl
cancel:
    lda $48
    bpl move
    stz page
    stz state
    lda $0c42
    and #32
    bne @close
    lda assigned
    beq @close
    jsl undo
    lda $1123
    ora #$80
    sta $1123
    rtl
@close:
    jsl pop
    rtl
move:
    and #12
    beq checkRow
previousGroup:
    rep #$20
    .a16
    lda stack
    and #$f0
    sec
    sbc #16
    sta stack
    sep #$20
    .a8
    stz $0d67
noChange:
    rtl
checkRow:
    jsl selectSlot
    lda $0b18,y
    bpl :+
    lda #4
    sta $48
    jsl $01b7c4
    bra previousGroup
:   lda assigned
    beq noChange
    lda $47
    and #64
    beq @done
    lda #27
    jsl push
    lda #4
    sta step
    stz state
@done:
    rtl

; Load the portrait and both current and maximum values for this row.
panel:
    jsl selectSlot
    sty $22
    stz $0d00
    lda $0b00,y
    beq @done
    sty actor
    lda $0b01,y
    sta $0d01
    lda #$c1
    sta $0d00
    dec
    sta $0d75
    stz $0d7a
    lda #16
    sta $0d7b
    lda #120
    sta $0d03
    lda #32
    sta $0d02
    ldx #$0196
    stx $20
    jsl $01bf8b
    ldx #$0128
    stx $20
    jsl $01bfa9
    jsl $019229
    stx $20
    jsl $01bfeb
    ldx #$01a8
    stx $20
    jsl $01bffb
    jsl $019229
    stx $20
    jsl $01c01f
    ldx #$0228
    stx $20
    jsl $01c02f
@done:
    rtl
selectSlot:
    lda #0
    xba
    lda page
    beq @offset
    cmp #1
    beq :+
    lda #6
    bra @offset
:   lda #3
@offset:
    clc
    adc cursor
    sta $4202
    lda #32
    sta $4203
    xba
    xba
    nop
    ldy $4216
    sty record
    rtl

; Walk the assignment history backwards. A held Spirit Bomb has
; no new hand card to return. Other actions restore the card cursor.
undo:
    lda #0
    xba
    lda assigned
    dec
    asl
    tay
    ldx order,y
    stx actor
    lda $0b1c,x
    bne @reopen
    lda charge
    bpl @reopen
    and #$3f
    bne @checkCharge
@reopen:
    phx
    lda #25
    jsl push
    plx
    rep #$20
    .a16
    lda stack
    and #$f0
    clc
    adc #16
    sta stack
    sep #$20
    .a8
@checkCharge:
    lda $0b1c,x
    bne @move
    lda charge
    bpl @move
    and #$3f
    bne @held
    lda #29
    jsl restoreGroup
    lda $112d
    ora #$80
    sta $112d
    lda #5
    sta step
    rtl
@held:
    lda #33
    jsl reopen
    jsl restoreFighter
    lda #7
    sta step
    rtl
@move:
    lda $0b00,x
    and #16
    bne @target
    lda $0b18,x
    and #8
    beq @target
    jsl $01bee2
    stz stack
    jsl restoreCard
    lda #1
    sta step
    rtl
@target:
    lda $0b00,x
    and #8
    beq :+
    lda #32
    bra restoreGroup
:   lda #24
restoreGroup:
    jsl reopen
restoreCard:
    ldx actor
    lda $0b1a,x
    sta card
    sta $4204
    stz $4205
    lda #6
    sta $4206
    stz $4207
    jsl $01c414
    lda $4214
    sta $1129
    dec spent
restoreFighter:
    ldx actor
    rep #$20
    txa
    .repeat 5
        lsr
    .endrepeat
    sep #$20
    phx
    tax
    lda #0
    cpx #3
    bcc :+
    inc
    cpx #6
    bcc :+
    inc
:   sta page
    lda f:rows,x
    ora #$80
    sta $1126
    plx
    lda $1128
    ora #$80
    sta $1128
    lda $0b00,x
    and #16
    beq :+
    lda $0b18,x
    and #$78
    sta $0b18,x
    bra :++
:   lda $0b18,x
    and #$70
    sta $0b18,x
:   lda #2
    sta step
    dec assigned
    rtl
reopen:
    jsl push
    jsl previousGroup
    jsl previousGroup
    rtl
rows:
    .repeat 3
        .byte 0,1,2
    .endrepeat

hand:
    jsl $0188eb
    lda #41
    sta $0d66
    ldy #$0596
    sty $00
    jsl $01bd84
    lda cursor
    sta $1129
    ldx actor
    lda $0b00,x
    and #$f7
    sta $0b00,x
    lda $47
    bpl @back
    inc step
    stz state
    lda #0
    xba
    lda $1129
    asl
    sta $00
    asl
    clc
    adc $00
    sta card
    tay
    lda $0145,y
    cmp #5
    bne @school
    jsl $03826f
    bcc @one
    bcs @technique
@school:
    cmp $0b1b,x
    beq groupAttack
    cmp #7
    beq groupAttack
    lda $0b00,x
    and #16
    bne groupAttack
    bra @one
@technique:
    lda #5
    sta step
    lda $0b00,x
    ora #8
    sta $0b00,x
    lda #29
    bra @open
@one:
    jsl firstTarget
    lda #24
@open:
    jsl push
    rtl
@back:
    lda $48
    bpl @done
    jsl pop
    stz step
    jsl eraseCursor
    lda #38
    sta $0d66
    lda $1126
    sta cursor
@done:
    rtl
eraseCursor:
    lda #0
    xba
    lda cursor
    asl
    tax
    rep #$20
    .a16
    lda f:positions,x
    tax
    lda #$3d40
    sta $7e3000,x
    sep #$20
    .a8
    rtl
positions:
    .repeat 5, i
        .word $0596+8*i
    .endrepeat
groupAttack:
    lda #38
    jsl push
    lda #9
    sta step
    rtl
firstTarget:
    phx
    phy
    ldx #0
@find:
    rep #$20
    lda f:$019cf2,x
    tay
    sep #$20
    lda $0e00,y
    and #$40
    bne @found
    inx
    inx
    bra @find
@found:
    txa
    lsr
    sta $1128
    plx
    ply
    rtl
.assert * = $019cf2, error, "manual command length"
.endscope


; Finish manual orders, resolve techniques and handle training menus.
; See confirm_command and the charge rules in engine/combat.c.
.segment "BATTLE_LOCKS"
.org $019dfe
.a8
.i16
.scope BattlePrompts
step = $0d68
choice = $0d62
state = $0d60
group = $0d7d
fighter = $0c20
actor = $0c22
boost = $0c36
charge = $0c37
orders = $074b
usedCards = $0c3a
training = $0c42
restriction = $0c41
push = $01be70
pop = $01bead
close = $01bf08
refresh = $0188eb
technique = $0b12
flags = $0b18
ki = $0b05
cardSlide:
    jsl $01c30e
    lda step
    bne :+
    lda #$80
    sta a:$004b
    lda #15
    sta a:$004c
:   rtl

; Once the hand is spent or all fighters have acted, cancelling
; restores the previous command. Otherwise it resumes selection.
confirmRound:
    jsl refresh
    lda $47
    bpl cancelRound
    lda choice
    bne cancelRound
start:
    jsl $008996
    lda boost
    and #$bf
    sta boost
    lda #19
    jsl push
    stz step
    lda training
    beq @prepare
    and #$60
    cmp #$60
    beq @prepare
    lda #56
    sta $7e4800
@prepare:
    lda #$80
    sta $0c3e
    stz $1126
    stz $0d63
    jsl $038243
    ldx #0
@moves:
    lda technique,x
    beq :+
    lda $0b1f,x
    sta technique,x
:   jsl $008afc
    cpx #9*32
    bcc @moves
    lda $1648
    bpl :+
    jsl $03dcb2
    rtl
:   lda #2
    sta $25
    lda #$84
    sta $24
    lda $01e7
    and #2
    beq :+
    inc $01b6
:   rtl
cancelRound:
    lda usedCards
    cmp #5
    bcs @undo
    lda orders
    cmp $01bb
    beq @undo
    jsl pop
    stz step
    rtl
@undo:
    jsl $019a11
    stz $0d63
    stz state
    jmp $9ae6

; Technique selection and the ten-Ki surcharge for a boosted Goku.
selectMove:
    jsl refresh
    ldy actor
    lda $0b1c,y
    bne :+
    lda charge
    bpl :+
    and #$3f
    bne :+
    stz charge
:   lda $47
    bmi cost
    jmp .loword(cancelMove)
cost:
    jsl $03876c
    ldy actor
    lda $0b1c,y
    bne :+
    lda boost
    bpl :+
    lda #10
    clc
    adc $00
    sta $00
:   rep #$20
    lda ki,y
    cmp $00
    bcs :+
    jmp .loword(lowKi)
:   sep #$20
    lda $0b00,y
    and #16
    bne all
    lda technique,y
    cmp #$12
    beq all
    cmp #$1c
    beq all
    cmp #$23
    beq all
    cmp #$27
    beq all
    cmp #$33
    beq kaioken
    cmp #$35
    bne target
    lda #$80
    sta charge
commit:
    lda #2
    sta step
    rep #$20
    tya
    tax
    sep #$20
    inc usedCards
    lda flags,x
    ora #$80
    sta flags,x
    jmp $9d17
all:
    lda flags,y
    ora #8
    sta flags,y
    bra commit
kaioken:
    lda boost
    and #64
    bne target
    lda #$c0
    sta boost
target:
    lda #2
    sta step
    jsl $019cd1
    jsl $01bf20
    lda #32
    jsl push
    ldy #0
    sty group
    jsl $01bee2
    jsl $01b61e
    jsl $01a3db
    rtl
cancelMove:
    lda $48
    bpl @navigate
    lda #0
    sta technique,y
    lda $0b00,y
    and #$f7
    sta $0b00,y
    jsl pop
    lda #1
    sta step
@done:
    rtl
@navigate:
    and #12
    beq @done
    lda actor
    sta fighter
    jsl $01b0ff
    jsl $01b67a
    rtl
lowKi:
    sep #$20
    lda #$80
    sta $0d69
    lda #30
    jsl push
    inc step
    stz state
    rtl
dismiss:
    inc state
    jsl pop
    lda #5
    sta step
    rtl

; Continue Kaioken, restore the original BP or release a Spirit Bomb.
continueMove:
    ldy fighter
    lda $47
    bpl @back
    stz step
    lda charge
    bmi bomb
    lda choice
    beq @maintain
    rep #$20
    lda $01eb
    sta $0b07,y
    sep #$20
    lda $01ed
    sta $0b09,y
    stz boost
    stz $01ee
    lda #$39
    sta $0b01,y
    bra @resume
@maintain:
    ldx ki,y
    cpx #10
    bcc @warn
    lda #$3a
    sta $0b01,y
    bra @resume
@insufficient:
    stz boost
    stz $01ee
    lda #$39
    sta $0b01,y
@warn:
    lda #8
    sta step
    lda #34
    jsl push
    rtl
@resume:
    jsl $01bf20
    jsl $0199a7
    jsl $01bee2
    jsl $01a3db
    jsl $01b61e
    ldx #0
    stx group
    rtl
@back:
    jsl pop
    stz step
    rtl
bomb:
    lda charge
    and #$bf
    sta charge
    lda choice
    bne @hold
    ldx ki,y
    cpx #30
    bcs @release
@insufficient:
    lda #13
    sta step
    lda #47
    jsl push
    rtl
@hold:
    ldx ki,y
    cpx #30
    bcc @insufficient
    lda #2
    sta step
    rep #$20
    tya
    tax
    sep #$20
    lda #$80
    sta flags,x
    lda #$35
    sta technique,x
@advance:
    lda group
    clc
    adc #16
    sta group
    jmp $9d34
@release:
    lda charge
    ora #64
    sta charge
    lda #$35
    sta technique,y
    lda #6
    sta $0b1f,y
    jmp .loword(target)
returnToCharge:
    stz $0d6a
    jsl pop
    lda #7
    sta step
    rtl
autoTarget:
    lda a:$0047
    bpl @cancel
    lda state
    beq @accept
    stz state
    rtl
@accept:
    ldx actor
    lda flags,x
    ora #$88
    sta flags,x
    inc usedCards
    lda #2
    sta step
    jsl $019d17
    stz $0d6a
    rtl
@cancel:
    stz $0d6a
    jmp $9d53

; Dende can heal once per round from level three.
dende:
    stz $0d04
    lda a:$0047
    bpl @close
    ldy fighter
    lda $0b02,y
    cmp #3
    bcc @close
    lda $0c38
    bmi @close
    inc step
    lda #6
    jsl push
:   jsl $01a48f
    lda $0d67
    bpl :-
    lda #$c9
    sta $0d00
    ldx #$06c8
    jsl $01c0ee
    lda #3
    jsl $01c0d8
    lda #21
    sta $0d5f
    lda #20
    sta $0d66
    rtl
@close:
    jsl pop
    stz step
    rtl
choosePatient:
    lda $47
    bpl :+
    inc step
    rtl
:   lda $48
    bpl :+
    dec step
    jsl pop
    jmp .loword(redraw)
:   and #12
    beq :+
    jsl $018d34
    lda $0d00
    ora #8
    sta $0d00
:   rtl
heal:
    jsl $01f128
    jsl $01e01b
    lda $073c
    cmp #2
    beq @finish
    jsl $01ef11
    lda $0d00
    ora #8
    sta $0d00
    rtl
@finish:
    stz $0d95
    stz $0d96
    stz $0d97
    stz $073c
    stz step
    lda #$80
    sta $0c38
    lda #2
    jsl close
redraw:
    jsl $01a48f
    lda $0d67
    bpl redraw
    lda #$c9
    sta $0d00
    stz $0d04
    rtl
cancelBomb:
    lda a:$0047
    bpl @resume
    lda choice
    bne @resume
    lda #2
    jsl close
    stz step
    stz charge
    rtl
@resume:
    jsl pop
    lda #7
    sta step
    rtl
slide:
    jsl $01c30e
    rtl

; The restricted menu removes the escape entry. Training routes
; through a separate confirmation before returning to the hand.
options:
    lda $0c3e
    bpl :+
    lda #22
    sta $0d5f
:   lda training
    bmi confirmTraining
    lda $0ea4
    bmi @blocked
    lda $47
    bmi @select
    jmp $97aa
@blocked:
    jmp $97f4
@select:
    lda restriction
    bpl :+
    jmp .loword(locked)
:   lda choice
    jsr $bf44
    .word .loword(fight),$9818,$981c,$9837,$983b
fight:
    lda training
    and #32
    bne @done
    lda #$c0
    sta training
    lda #23
    jsl $01983d
@done:
    rtl
confirmTraining:
    lda $47
    bpl @back
    lda #2
    jsl close
    lda restriction
    bpl :+
    lda #55
    bra :++
:   lda #34
:   sta $7e4800
    stz $0d6a
    inc orders
    rtl
@back:
    lda $48
    bpl :+
    jsl pop
    lda #$c0
    sta training
    ldy actor
    lda flags,y
    and #$7f
    sta flags,y
    stz $0d6a
:   rtl
locked:
    lda choice
    jsr $bf44
    .word .loword(fight),$9818,$981c,$983b
selectLeader:
    jsl $019abe
    lda $0b1c,y
    bne @cancel
    lda $47
    bpl @cancel
    rep #$20
    .a16
    ldx #$0444
    lda #0
:   sta $7e3000,x
    inx
    inx
    cpx #$0580
    bcc :-
    sep #$20
    .a8
    jsl $01b647
    lda #41
    phy
    jsl push
    ply
    lda training
    ora #32
    sta training
    lda flags,y
    and #$70
    ora #$80
    sta flags,y
    rtl
@cancel:
    lda $48
    bpl @navigate
    phy
    jsl pop
    ply
    lda training
    and #$6f
    sta training
    lda flags,y
    and #$70
    sta flags,y
    stz state
    rtl
@navigate:
    jmp $9a0d
dismissLeader:
    jsl pop
    rtl

; Practice rounds spend one card at a time.
practice:
    jsl refresh
    lda $0140
    bpl @input
    lda #$80
    sta $0c3e
    lda #22
    sta $0d5f
@done:
    rtl
@input:
    lda a:$0047
    bpl @done
    lda choice
    jsr $bf44
    .word .loword(@play),.loword(@quit),$983b
@play:
    lda #28
    sta $0d5f
    inc state
    rtl
@quit:
    stz choice
    lda #32
    sta restriction
    lda #46
    jmp $983d
reopenPractice:
    jsl pop
    lda #45
    jsl push
    stz $0c3e
    rtl
confirmQuit:
    lda a:$0047
    bpl @back
    lda choice
    bne @cancel
    stz $24
    lda #$84
    jsl $0485a1
    lda #$a1
    sta $0716
    stz state
    lda #$86
    sta $0d8c
    jsl $01fe7e
    lda #$81
    sta $15fa
    rtl
@back:
    lda a:$0048
    bpl :+
@cancel:
    jsl pop
:   rtl
practiceHand:
    lda step
    jsr $bf44
    .word .loword(@card),.loword(@slide)
@card:
    jsl refresh
    lda #41
    sta $0d66
    ldy #$0596
    sty $00
    jsl $01bd84
    lda choice
    sta $1129
    lda a:$0047
    bpl @back
    lda choice
    sta $4202
    lda #6
    sta $4203
    xba
    xba
    nop
    ldy $4216
    .repeat 3, i
        lda $0143+i,y
        sta $0b14+i
    .endrepeat
    lda #$80
    sta $0140,y
    sta flags
    stz technique
    inc step
    stz $0c3b
    jsl $01c163
    rtl
@back:
    lda a:$0048
    bpl :+
    stz choice
    jsl $01a3db
    jsl $01b61e
    stz group
    stz group+1
    stz state
    stz $0d67
:   rtl
@slide:
    jsl $01c30e
    lda step
    bne :+
    lda #$84
    sta $24
    inc $01b6
    stz choice
:   rtl
restrictedOptions:
    jsl refresh
    lda $0c3e
    bpl @input
    lda #22
    sta $0d5f
@done:
    rtl
@input:
    lda a:$0047
    bpl @done
    lda choice
    jsr $bf44
    .word $9818,$9837,$983b
.endscope
.assert * = $01a3db, error, "battle prompts length"

; Party order for both the field and battle menus. The live and
; temporary arrays each hold nine 32-byte fighter records.
.segment "ORDER_INPUT"
.org $01939b
.scope PartyOrder
dispatch:
    lda $0d68
    jsr $bf44
    .addr beginOrder, input, confirm, leaveMenu
beginOrder:
    ldy $15f2
    sty $0ea6
    stz $0d62
    stz $0d6b
    stz $0d60
    inc $0d68
    ldx #0
@init:
    lda #$80
    sta $7e3801,x
    rep #$20
    txa
    clc
    adc #32
    tax
    sep #$20
    cpx #9*32
    bcc @init
    rep #$20
    lda #9*32-1
    ldy #$3800
    ldx #$0b00
    mvn #$00,#$7e
    sep #$20
    lda #0
    pha
    plb
    rtl
input:
    lda $47
    bpl undo
    jsr .loword(choose)
    lda $01bb
    cmp #1
    beq ask
    lda $0d6b
    inc
    cmp $01bb
    bcc wait
    jsr .loword(choose)
    lda $0d62
    sta $0c20
    bra ask
wait:
    rtl
undo:
    dec $0d6b
    lda $0d6b
    bpl restore
    stz $0d6b
    jmp $96bf
restore:
    jsr .loword(restoreMember)
    rtl
ask:
    inc $0d68
    lda #$0e
    jsl $01be70
    rtl
confirm:
    lda $47
    bpl cancel
    lda $0d62
    bne retry
    rep #$20
    .a16
    lda #9*32-1
    ldx #$3800
    ldy #$0b00
    mvn #$7e,#$00
    sep #$20
    .a8
    lda #0
    pha
    plb
    jsl clearUnused
    jsl $01c715
    lda #3
    sta $0d68
    inc $0d60
    rtl
; No restarts the selection. The high bits of each live record
; mark that fighter as available again.
retry:
    stz $1102
    jsl $01bead
    stz $0d68
    stz $0d6b
    lda #0
    xba
    lda $01bb
    rep #$20
    .repeat 5
        asl
    .endrepeat
    sta $10
    sep #$20
    ldy #0
@enable:
    lda $0b00,y
    ora #$c0
    sta $0b00,y
    jsl $008af1
    cpy $10
    bcc @enable
    rtl

; Back from confirmation removes both the automatic final fighter
; and the last manual choice. Restore the cursor to the final slot.
cancel:
    lda $01bb
    cmp #1
    beq @single
    jsl undo
@single:
    jsl undo
    lda #$ff
    sta $7e4830
    ldy #48
    sty $0d7d
    lda #1
    sta $0d68
    lda #2
    sta $0d66
    lda $0c20
    sta $0d62
    ldx #$0566
    stx $20
@row:
    lda a:$0061
    bne @battle
    ldy #$2400
    sty $10
    bra @clear
@battle:
    ldy #$2c03
    sty $10
@clear:
    lda #11
    sta $0e
    ldx $20
    jsl $01bc71
    rep #$20
    lda $20
    clc
    adc #64
    sta $20
    tax
    sep #$20
    cpx #$07a6
    bcc @row
    lda a:$0061
    bne @redrawBattle
    lda #15
    sta $00
    ldx #$0562
    stx $10
    stz $0f
    jsl $009cd8
    rtl
@redrawBattle:
    ldy #$2400
    sty $10
    lda #11
    sta $0e
    ldx #$0566
    jsl $01bc71
    ldy #$05d4
    sty $0141
    jsl $01c163
    lda $0d66
    pha
    lda #$24
    sta $0d66
    jsl $01a4eb
    jsl $01b9e6
    pla
    sta $0d66
    rtl
leaveMenu:
    ldy $0ea6
    sty $15f2
    lda a:$0061
    bne @battle
    jmp $894a
@battle:
    lda #2
    jsl $01bf08
    stz $0d68
    stz $0d69
    stz $0d6a
    rtl

choose:
    ldx #0
    txa
    xba
    lda $0d6b
    asl
    tax
    lda $0d62
    asl
    rep #$20
    .a16
    sta $08
    lda $01bf61,x
    clc
    adc #$012c
    sta $10
    lda $01bf61,x
    lsr
    lsr
    clc
    adc #$3800
    tay
    ldx $08
    lda $01bf61,x
    lsr
    lsr
    sta $08
    clc
    adc #$0b00
    tax
    lda #31
    sep #$20
    .a8
    mvn #$00,#$7e
    lda #0
    pha
    plb
    ldy $08
    lda $0b00,y
    and #$7f
    sta $0b00,y
    lda #$11
    sta $03
    rep #$20
    .a16
    lda $08
    asl
    asl
    clc
    adc #$0106
    sta $00
    sec
    sbc #$40
    sta $14
    sep #$20
    .a8
    jsl $01bc09
    lda #$10
    sta $03
    rep #$20
    lda $14
    sta $00
    sep #$20
    jsl $01bc09
    lda #0
    xba
    lda $08
    tay
    ldy $08
    lda $0b1c,y
    sta $03
    lda $0d6b
    rep #$20
    .a16
    asl
    tax
    lda $01bf61,x
    clc
    adc #$012c
    sta $00
    sep #$20
    .a8
    jsl $01bc09
    lda #4
    sta $48
    lda $0d6b
    inc
    cmp $01bb
    bcs finish
    jsl $01b7c4
finish:
    inc $0d6b
    rts
; Erase the last entry from the destination list, then match the
; staged growth path to its original row and put the name back.
restoreMember:
    lda #16
    sta $03
    lda #0
    xba
    lda $0d6b
    rep #$20
    asl
    tax
    lda $01bf61,x
    clc
    adc #$012c
    sta $00
    sec
    sbc #64
    sta $14
    sep #$20
    jsl $01bc09
    lda #16
    sta $03
    rep #$20
    lda $14
    sta $00
    sep #$20
    jsl $01bc09
    lda #0
    xba
    lda $0d6b
    asl
    rep #$20
    tax
    lda $01bf61,x
    lsr
    lsr
    tax
    sep #$20
    lda $7e381c,x
    sta $03
    ldx #0
@find:
    lda $0b1c,x
    cmp $03
    beq @found
    rep #$20
    txa
    clc
    adc #32
    tax
    sep #$20
    cpx #9*32
    bcc @find
    rts
@found:
    rep #$20
    lda $0b00,x
    ora #$00c0
    sta $0b00,x
    txa
    asl
    asl
    clc
    adc #$0108
    sta $00
    sep #$20
    jsl $01bc09
    rts

; Preserve Cargo if he follows the regular fighters.
clearUnused:
    ldy #0
    tya
    xba
    lda $01bb
    cmp #9
    bcs @done
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tay
    sep #$20
@slot:
    lda $0b00,y
    cmp #$c0
    bcc @clear
    lda $0b01,y
    cmp #84
    beq @next
@clear:
    lda #0
    sta $0b00,y
@next:
    jsl $008af1
    cpy #9*32
    bcc @slot
@done:
    rtl
.assert * = $0196ad, error, "party order size changed"
.endscope

.segment "FROG_CARD"
.org $01ec4c
    jsl $01eb73
    rtl

.segment "STORY_LAUNCH"
.org $01ecaa
.scope StoryLaunch
    lda $073c
    jsr $bf44
    .addr open,pause,confirm,$ddcf
open:
    lda #$24
    jsl $01be70
    inc $073c
    rtl
pause:
    lda #48
    jsl $01f150
    bne @done
    ldy #7
    jsl $0089ac
    lda #$80
    sta $071c
@done:
    rtl
confirm:
    lda #$34
    sta $0d66
    lda $071b
    bmi @done
    lda $47
    bmi @accepted
    lda $48
    bpl @done
@accepted:
    inc $073c
@done:
    rtl
.endscope

.segment "SCAN_SOUND"
.org $01f46f
    lda $4f
    and #7
    bne @done
    lda a:$61
    lsr
    bcc @low
    lda #$23
    bra @play
@low:
    lda #9
@play:
    jsl $0485b6
@done:
    rtl

; $00:89AC queues the script in Y for the dialogue interpreter.
.segment "CLEAR_MENU"
.org $0089ac
.a8
.i16
.scope HeroGrowth
queueMessage:
    sty $072c
    lda #$80
    sta $071b
    stz $072a
    rtl

; BP gains are 24-bit. Keep carry across the accumulator width change.
.macro addLevelPower
    rep #$20
    lda [$00],y
    clc
    adc $0b07,x
    sta $0b07,x
    iny
    iny
    sep #$20
    lda [$00],y
    adc $0b09,x
    sta $0b09,x
    iny
.endmacro
applyLevel:
    jsl lookupLevel
    addLevelPower
    rep #$20
    lda [$00],y
    sta $0b0f,x
    iny
    iny
    sep #$20
    lda [$00],y
    sta $0b11,x
    iny
limits:
    rep #$20
    lda [$00],y
    sta $0b0a,x
    iny
    iny
    lda [$00],y
    clc
    adc $0b0c,x
    sta $0b0c,x
    iny
    iny
    sep #$20
    lda [$00],y
    sta $0b0e,x
    phx
    jsl fixedStats
    plx
    rtl

; Recovery skips the three experience bytes.
applyStatsOnly:
    jsl lookupLevel
    addLevelPower
    iny
    iny
    iny
    bra limits
.delmacro addLevelPower

lookupLevel:
    lda #2
    sta $02
    lda #0
    xba
    lda $0b1c,y
    rep #$20
    .a16
    asl
    clc
    adc #$c13b
    sta $00
    lda [$00]
    sta $00
    tya
    tax
    sep #$20
    .a8
    lda $0b1c,y
    cmp #7
    bne @offset
    lda $0b02,y
    cmp #17
    bcs @offset
    lda #17
    sta $0b02,y
@offset:
    lda $0b02,y
    dec
    sta $4202
    lda #11
    sta $4203
    xba
    xba
    nop
    ldy $4216
done:
    rtl

; Nail, Tsumuri and Maima use the fixed roster instead of level gains.
fixedStats:
    rep #$20
    txa
    tay
    sep #$20
    lda #0
    xba
    lda $0b1c,y
    cmp #11
    beq done
    cmp #8
    bcc done
    clc
    adc #26
    sta $4202
    lda #14
    sta $4203
    xba
    xba
    nop
    ldx $4216
    rep #$20
    lda f:$02b216,x
    sta $0b0a,y
    sta $0b03,y
    lda f:$02b21b,x
    sta $0b0c,y
    sta $0b05,y
    lda f:$02b218,x
    sta $0b07,y
    sep #$20
    lda f:$02b21a,x
    sta $0b09,y
    lda f:$02b21e,x
    sta $0b0e,y
    lda f:$02b21d,x
    sta $0b17,y
    lda f:$02b215,x
    sta $0b02,y
    lda f:$02b214,x
    sta $0b1b,y
    lda #$c0
    sta $0b00,y
    rtl

setIdentity:
    lda #0
    xba
    lda $0b1c,y
    tax
    lda f:$008ae5,x
    sta $0b01,y
    rtl
.assert * = $008ae5, error, "hero growth length"
.endscope
