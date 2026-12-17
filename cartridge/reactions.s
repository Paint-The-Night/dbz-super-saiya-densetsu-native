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
