; Cartridge counterparts of action selection, accuracy and reactions
; in impact.c and combat.c.
; The active pair uses the same offsets in either direction. $14c2 bit
; zero selects the attacker, bit one marks a counter and bit three an
; extra strike. The caller reads the result from $10.
.a8
.i16
.scope Reactions
action = $b7
random = $2f
result = $10
flags = $14c2
score = $14cc
grade = $14cd
identities = $0d8200

; Group attacks keep their target order even if the previous hit was
; lethal. Enemy slots need a fighter and hero slots also need a card.
effects = $14c7
heroOffset = $14c3
enemyOffset = $14c5
heroes = $0b00
enemies = $0e00

.segment "NEXT_SLOT"
.org $0596e2
nextSlot:
    rep #$20
    .a16
    tya
    clc
    adc #32
    tay
    sep #$20
    .a8
    rts

.segment "END_GROUP"
.org $059c81
finishTarget:
    lda effects
    and #4
    beq @done
    ldx heroOffset
    ldy #heroes
    lda flags
    and #1
    bne @count
    ldx enemyOffset
    ldy #enemies
@count:
    stx $00
    stz $02
    jsl countRemaining
    lda result
    bne @done
    lda effects
    and #$fb
    sta effects
@done:

.segment "BEGIN_GROUP"
.org $05aa2a
beginGroup:
    ldy #heroes
    lda flags
    and #1
    bne @count
    ldy #enemies
@count:
    sty $00
    stz $02
    ldy #0
    jsl countTargets
    lda result
    sta $1f
    lda effects
    and #4
    bne @continue
    jsr .loword(attacker)
    lda $0000,y
    and #$10
    bne @check
    lda $0018,y
    and #8
    beq @done
@check:
    lda $1f
    cmp #2
    bcs @continue
    lda $0018,y
    and #$f7
    sta $0018,y
    bra @done
@continue:
    lda effects
    ora #4
    sta effects
    lda $0018,y
    ora #8
    sta $0018,y
    ldy #$97
    sty $14e0
@done:

.segment "COUNT_TARGETS"
.org $05b655
.macro saveList
    rep #$20
    .a16
    phy
    lda $00
    pha
    lda $02
    pha
    stz result
.endmacro
countRemaining:
    saveList
    jmp .loword(advanceTarget)
countTargets:
    saveList
scanSlot:
    lda [$00],y
    and #$40
    beq advanceTarget
    tya
    clc
    adc $00
    cmp #enemies
    bcs include
    tya
    clc
    adc #24
    tay
    lda [$00],y
    and #$80
    beq advanceTarget
include:
    inc result
advanceTarget:
    tya
    and #$ffe0
    clc
    adc #32
    tay
    clc
    adc $00
    cmp #enemies
    bcs @enemy
    cmp #heroes+9*32
    bra @check
@enemy:
    cmp #enemies+5*32
@check:
    bcc scanSlot
    pla
    sta $02
    pla
    sta $00
    ply
    sep #$20
    .a8
    rtl

.segment "NEXT_TARGET"
.org $05bd3b
nextTarget:
    stz result
    lda flags
    and #1
    bne @hero
    rep #$20
    .a16
    lda enemyOffset
    clc
    adc #enemies
    tay
    sep #$20
    .a8
    bra @next
@hero:
    rep #$20
    .a16
    lda heroOffset
    clc
    adc #heroes
    tay
    sep #$20
    .a8
    bra @next
@check:
    lda $0000,y
    and #$40
    beq @next
    lda flags
    and #1
    beq @found
    lda $0018,y
    bmi @found
@next:
    jsr .loword(nextSlot)
    cpy #heroes+9*32
    beq @end
    cpy #enemies+5*32
    bne @check
@end:
    stz effects
    rtl
@found:
    inc result
    lda flags
    and #1
    sta $03
    bne @updateHero
    rep #$20
    .a16
    tya
    sec
    sbc #enemies
    sta enemyOffset
    sep #$20
    .a8
    ldy heroOffset
    rtl
@updateHero:
    rep #$20
    .a16
    tya
    sec
    sbc #heroes
    sta heroOffset
    sep #$20
    .a8
    ldy enemyOffset
    rtl

; Group strikes skip the reaction phase, including on the last target.
.segment "REACTION_GATE"
.org $058b36
reactionGate:
    lda effects
    and #4
    beq @single
    jmp $9c57
@single:
    jsl followUp
    lda result
    bne @attack
    lda #9
    sta $ab
    rtl
@attack:

; Commands without a fixed opponent start from slot zero. Resolve
; explicit and AI choices before searching forward for a live target.
.segment "PICK_TARGET"
.org $05adc7
pickEnemy:
    stz $11
    stz $12
    lda $1400
    and #$10
    bne @scan
    lda $1418
    and #$0f
    cmp #8
    bcs @scan
    sta $11
    cmp #7
    beq @ai
    lda $1401
    cmp #$53
    beq @scan
    lda $0d81
    beq @scan
@ai:
    lda $1401
    jsl $05b2b9
@scan:
    rep #$20
    .a16
    lda $11
    .repeat 5
        asl
    .endrepeat
    tay
    sep #$20
    .a8
    lda enemies,y
    and #$40
    bne @found
    inc $11
    lda $11
    cmp #5
    bcc @scan
    stz $11
    bra @scan
@found:
loadEnemyTarget:
    stz $1452
loadEnemy:
    sty enemyOffset
    ldx #0
@copy:
    lda enemies,y
    sta $1440,x
    iny
    inx
    cpx #32
    bcc @copy
    rtl

enemyTurn:
    lda #1
    sta flags
    jsl loadEnemy
    ldy heroOffset
    lda effects
    and #4
    bne loadHero
pickHero:
    stz $11
    stz $12
    lda $1440
    and #$10
    bne @scan
    lda $1458
    and #$0f
    cmp #8
    bcs @scan
    sta $11
    lda $1441
    jsl $05b2b9
@scan:
    rep #$20
    .a16
    lda $11
    .repeat 5
        asl
    .endrepeat
    tay
    sep #$20
    .a8
    lda heroes,y
    and #$40
    beq @next
    lda heroes+24,y
    bmi loadHero
@next:
    inc $11
    lda $11
    cmp #9
    bcc @scan
    stz $11
    bra @scan
loadHero:
    stz $1412
loadHeroRecord:
    sty heroOffset
    ldx #0
@copy:
    lda heroes,y
    sta $1400,x
    iny
    inx
    cpx #32
    bcc @copy
    rtl

; Expand the set of group commands after planning, as in targets_party.
.segment "GROUP_MOVES"
.org $05b19d
markGroups:
    ldy #0
@hero:
    lda heroes,y
    and #$c0
    cmp #$c0
    bne @nextHero
    lda heroes+24,y
    bpl @nextHero
    lda heroes+18,y
    jsr .loword(groupMove)
    bne @nextHero
    lda heroes+24,y
    ora #8
    sta heroes+24,y
@nextHero:
    jsr .loword(nextSlot)
    cpy #9*32
    bcc @hero
    ldy #0
@enemy:
    lda enemies,y
    and #$40
    beq @nextEnemy
    lda enemies+24,y
    bpl @nextEnemy
    lda enemies+18,y
    jsr .loword(groupMove)
    beq @group
    cmp #$1a
    bne @nextEnemy
    lda enemies+1,y
    cmp #$27
    bne @nextEnemy
@group:
    lda enemies+24,y
    ora #8
    sta enemies+24,y
@nextEnemy:
    jsr .loword(nextSlot)
    cpy #5*32
    bcc @enemy
    rts
groupMove:
    cmp #$12
    beq @done
    cmp #$1c
    beq @done
    cmp #$22
    beq @done
    cmp #$23
    beq @done
    cmp #$27
    beq @done
@done:
    rts

; After each hit keep only group mode, then look for another target.
.segment "CONTINUE_GROUP"
.org $05844e
continueGroup:
    stz $14e4
    stz $1506
    lda effects
    and #4
    sta effects
    beq @newAction
    lda $14ee
    bne @special
    jsl nextTarget
    lda result
    beq @newAction
    lda effects
    ora #$10
    sta effects
    lda flags
    sta $03
    jmp .loword(beginShot)
@newAction:
@special = $05849f

; Flip the high bit of each 512-pixel background coordinate before
; loading the next pair. This preserves the previous shot's pan.
nearScroll = $17df
farScroll = $17e3
.segment "BEGIN_SHOT"
.org $058560
beginShot:
    lda $01d6
    bmi @load
    lda nearScroll+1
    eor #1
    sta nearScroll+1
    lda farScroll+1
    eor #1
    sta farScroll+1
@load:
    lda $14fd
    sta $14fc
    lda #$80
    sta $14fd
    jsl loadPair

.segment "LOAD_PAIR"
.org $05ad9d
loadPair:
    lda $14ed
    cmp #$82
    beq @selected
    jsl $1d8b7c
    cpy #$ffff
    bne @selected
    ldy #0
    bra @hero
@selected:
    lda $03
    bne enemyTurn
    stz flags
    jsl loadHeroRecord
@hero:
    ldy enemyOffset
    lda effects
    and #4
    bne loadEnemyTarget

; The animation command can switch the vertical page or pan both
; layers to follow the defender. The command consumes one argument.
.segment "KICK_CAMERA"
.org $05d8db
kickCamera:
    lda $04
    bne @pan
    lda farScroll+3
    eor #1
    sta farScroll+3
    bra @done
@pan:
    lda $14ff
    and #$0c
    bne @done
    rep #$20
    .a16
    lda nearScroll
    clc
    adc #96
    sta nearScroll
    lda farScroll
    clc
    adc #96
    sta farScroll
    sep #$20
    .a8
@done:
    lda #1
    jmp $ca8d

; Resolve the ordinary attack first, then apply the kick or power
; override. Both choices read the current roll without advancing it.
.segment "BASIC_ACTION"
.org $05af59
selectAction:
    jsr .loword(baseAction)
    lda $14c7
    and #$44
    cmp #4
    bne @power
    lda $17d2
    and #1
    eor #1
    clc
    adc #14
    bra @replace
@power:
    jsr .loword(powerAttack)
    lda result
    beq @play
    lda $17d2
    and #1
    eor #1
    clc
    adc #19
@replace:
    sta action
@play:
    lda action
    jmp $c98f

; Each row of the action table holds two air and two ground choices.
; King Kai's planet selects from the last row without checking level.
baseAction:
    lda #0
    xba
    lda random
    and #3
    clc
    adc #32
    tax
    lda $01e7
    and #2
    bne @lookup
    jsr .loword(attacker)
    lda $0002,y
    dec
    cmp #48
    bcc @divide
    lda #47
@divide:
    sta $4204
    stz $4205
    lda #6
    sta $4206
    .repeat 8
        nop
    .endrepeat
    lda #0
    xba
    lda $4214
    asl
    asl
    asl
    ora $0014,y
    tax
    lda f:$1d9568,x
    asl
    asl
    tax
    lda $01e7
    and #4
    bne @lookup
    lda $17d2
    and #1
    bne @variant
    inx
    inx
@variant:
    lda random
    bpl @lookup
    inx
@lookup:
    lda f:$1d95a9,x
    sta action
    cmp #13
    beq @sea
    cmp #5
    beq @interior
    cmp #8
    bne @done
@interior:
    lda $01e7
    bpl @done
    inx
    bra @lookup
@sea:
    lda $01e7
    and #4
    beq @done
    lda #11
    sta action
@done:
    rts
.assert * = $05b00a, error, "basic action size changed"

; Unlike comparePower, this routine puts the attacker's effective
; power in $07 and the target's in $17. Y counts winning rolls.
.segment "POWER_ATTACK"
.org $05ba04
powerAttack:
    stz result
    jsr .loword(attacker)
    jsl defensePower
    jsr .loword(defender)
    jsl attackPower
    ldy #0
    rep #$20
    .a16
    lda $07
    sta $0a
    asl $17
    sep #$20
    .a8
    lda $09
    sta $0c
    rol $19
    bcs @roll
    rep #$20
    .a16
    lda $07
    sec
    sbc $17
    sep #$20
    .a8
    lda $09
    sbc $19
    bcc @roll

    ; The shift wraps in 24 bits. Carry from the addition still
    ; rejects the attack before Y increases.
    asl $17
    rep #$20
    .a16
    rol $18
    lda $17
    clc
    adc $0a
    sta $17
    sep #$20
    .a8
    lda $19
    adc $0c
    sta $19
    bcs @roll
    ldy #1
    rep #$20
    .a16
    lda $07
    sec
    sbc $17
    sep #$20
    .a8
    lda $09
    sbc $19
    bcc @roll
    asl $17
    rol $18
    rol $19
    bcs @roll
    ldy #2
    rep #$20
    .a16
    lda $07
    sec
    sbc $17
    sep #$20
    .a8
    lda $09
    sbc $19
    bcc @roll
    ldy #3
@roll:
    sty $11
    lda random
    and #3
    cmp $11
    bcs @done
    inc result
@done:
    rts
.assert * = $05ba8b, error, "power attack size changed"

.segment "BATTLE_ID"
.org $05b572
fighterType:
    phx
    and #$7f
    xba
    lda #0
    xba
    tax
    lda f:identities,x
    and #$7f
    plx
    rts
schoolBonusAllowed:
    phx
    xba
    lda #0
    xba
    and #$7f
    tax
    lda f:identities,x
    and #$80
    plx
    eor #$80
    rts
.assert * = $05b594, error, "fighter lookup size changed"

.segment "HIT_SCORE"
.org $05b5e3
hitScore:
    stz result
    lda $14e8
    cmp #2
    beq @forced
    jsr .loword(defender)
    lda $0019,y
    bpl @ordinary
@forced:
    inc result
    rtl
@ordinary:
    lda flags
    and #4
    beq @compare
    inc result
    bra @accuracy
@compare:
    jsl attackThreshold
    sta $00
    jsr .loword(attacker)
    lda $0014,y
    jsl cardStars
    cmp $00
    bcc @power
    inc result
@power:
    jsr .loword(comparePower)
    bcc @accuracy
    inc result
@accuracy:
    jsl retryAccuracy
    lda result
    cmp #2
    bcs @done
    stz result
@done:
    rtl

; Subtract the defender's rating in eight bits before comparing with
; the roll. An accuracy parameter of 255 always adds two points.
retryAccuracy:
    lda random
    and #15
    sta $01
    jsr .loword(defender)
    lda $000e,y
    sta $00
    jsr .loword(attacker)
    jsl attackAccuracy
    cmp #255
    bne @margin
    inc result
    inc result
    bra @done
@margin:
    sec
    sbc $00
    cmp $01
    bcc @done
    inc result
@done:
    rtl
.assert * = $05b655, error, "accuracy size changed"

.segment "BATTLE_POWER"
.org $05b6b2
attacker:
    ldy #$1400
    lda flags
    and #1
    beq @done
    ldy #$1440
@done:
    rts
defender:
    ldy #$1400
    lda flags
    and #1
    bne @done
    ldy #$1440
@done:
    rts

defensePower:
    jsr .loword(effectivePower)
    rep #$20
    .a16
    lda $17fa
    sta $07
    sep #$20
    .a8
    lda $17fc
    sta $09
    rtl

attackPower:
    jsr .loword(effectivePower)
    rep #$20
    .a16
    lda $17fa
    sta $17
    sep #$20
    .a8
    lda $17fc
    sta $19
    rtl

; A matching school or the wild suit raises power by a quarter.
; Preserve the original truncation at 24 bits.
effectivePower:
    rep #$20
    .a16
    lda $0007,y
    sta $17fa
    sep #$20
    .a8
    lda $0009,y
    sta $17fc
    lda $0001,y
    jsr .loword(schoolBonusAllowed)
    beq @done
    lda $0016,y
    cmp #7
    beq @bonus
    cmp $001b,y
    bne @done
@bonus:
    .repeat 2
        lsr $17fc
        ror $17fb
        ror $17fa
    .endrepeat
    rep #$20
    .a16
    lda $0007,y
    clc
    adc $17fa
    sta $17fa
    sep #$20
    .a8
    lda $0009,y
    adc $17fc
    sta $17fc
@done:
    rts

; Carry set when the attacker is at least as strong as the defender.
comparePower:
    jsr .loword(defender)
    jsl defensePower
    jsr .loword(attacker)
    jsl attackPower
    rep #$20
    .a16
    lda $17
    sec
    sbc $07
    sta $07
    sep #$20
    .a8
    lda $19
    sbc $09
    sta $09
    rts
.assert * = $05b760, error, "power comparison size changed"

.segment "CARD_STARS"
.org $05b789
attackThreshold:
    jsr .loword(defender)
    lda $0014,y
    bra threshold
defenseThreshold:
    jsr .loword(defender)
    lda $0015,y
threshold:
    jsl cardStars
    sec
    sbc $14df
    bcs @positive
    lda #0
@positive:
    inc
    rtl
cardStars:
    cmp #8
    bne @done
    lda #10
@done:
    rtl
.assert * = $05b7ac, error, "card rank size changed"

.segment "FOLLOW_UP"
.org $05ba8b
followUp:
    stz result
    lda $14e8
    cmp #2
    beq @done
    lda $14c7
    and #8
    bne @done
    lda flags
    and #2
    bne @done
    lda $1528
    bpl @ordinary
    lda score
    beq @eligible
    lda grade
    bne @eligible
@done:
    rtl
@ordinary:
    lda $1527
    bit #$20
    beq @checkAction
    lda score
    bne @done
    jmp .loword(retryAccuracy)
@checkAction:
    lda action
    cmp #$2a
    beq @done
    cmp #$5f
    beq @done
    cmp #$2c
    beq @done
    cmp #$3a
    beq @done
    cmp #$3d
    beq @done
    cmp #$5a
    beq @done
    cmp #$48
    beq @done
    cmp #$4b
    beq @done
    cmp #$4d
    beq @done
    cmp #$59
    beq @done
@eligible:
    jsr .loword(attacker)
    lda $0001,y
    jsr .loword(schoolBonusAllowed)
    beq @done
    lda action
    cmp #$51
    beq @again

    ; Ten plus level and initiative, less attack stars and enemy level.
    lda #10
    clc
    adc $0002,y
    clc
    adc $000e,y
    pha
    lda $0014,y
    jsl cardStars
    sta $00
    jsr .loword(defender)
    pla
    sec
    sbc $00
    sec
    sbc $0002,y
    bcc @done
    cmp #24
    bcc @chance
    lda #24
@chance:
    sta $00
    lda #15
    sta $01
    lda action
    cmp #$2f
    beq @roll
    cmp #$43
    beq @roll
    lda #31
    sta $01
@roll:
    lda random
    and $01
    cmp $00
    bcs @end
@again:
    inc result
    lda flags
    ora #8
    sta flags
    lda $14c7
    and #$bf
    sta $14c7
@end:
    rtl
.assert * = $05bb52, error, "follow-up size changed"

; A counter always uses the basic move's accuracy parameter.
attackAccuracy:
    jsr .loword(attacker)
    lda flags
    and #2
    beq @selected
    jsl basicMove
    tay
    iny
    lda [$1a],y
    rtl
@selected:
    lda $001d,y
    rtl
.assert * = $05bb69, error, "attack accuracy size changed"

.segment "BASIC_MOVE"
.org $05bbaf
basicMove:
    lda $0001,y
    jsl $038752
    lda #0
    xba
    lda [$1a]
    rtl
.assert * = $05bbbc, error, "basic move size changed"

.segment "COUNTER"
.org $05bbf1
counter:
    stz result
    lda flags
    and #2
    bne @done
    lda score
    beq @miss
    lda grade
    cmp #2
    bcs @done
@miss:
    lda $14c7
    and #8
    bne @done
    jsr .loword(defender)
    lda $0019,y
    bmi @done
    jsr .loword(attacker)
    lda $0012,y
    bne @done
    lda action
    cmp #$20
    bcs @done
    jsr .loword(defender)
    lda $0001,y
    jsr .loword(schoolBonusAllowed)
    beq @done
    lda $14e8
    cmp #2
    beq @done

    ; Roll one or two chances in four. Swap sides only on success.
    ldx #2
    jsr .loword(comparePower)
    bcs @roll
    dex
@roll:
    stx $00
    lda random
    and #3
    cmp $00
    bcs @done
    lda flags
    eor #3
    sta flags
    lda $14c7
    and #$bf
    sta $14c7
    inc result
@done:
    rtl
.assert * = $05bc5b, error, "counter size changed"
.endscope
