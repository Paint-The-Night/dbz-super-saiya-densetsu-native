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

; The attacker still holds the preceding pose when contact begins.
; Ignore the facing bit. Other poses alternate with the frame clock.
.segment "STRIKE_SOUND"
.org $0595c9
; A missing flight drawing leaves the current battle view active.
queueFlyer:
    sta $00
    jsr .loword(attacker)
    lda #0
    xba
    lda $0020,y
    and #$7f
    tax
    lda $1d8c67,x
    cmp #$ff
    beq noFlyer
    sta $121b
    lda $00
queueView:
    sta $121c
    lda #1
    sta $15e8
    lda #4
    sta $121e
    lda #$8c
    sta $24
noFlyer:
    rts
.assert * = $0595f6, error, "flight view size changed"

strikeSound:
    jsr .loword(attacker)
    lda $0021,y
    and #$7f
    cmp #6
    beq @strike
    cmp #7
    beq @strike
    cmp #15
    beq @strike
    cmp #12
    beq @heavy
    cmp #13
    beq @heavy
    cmp #16
    beq @heavy
    lda $4f
    lsr
    bcc @strike
@heavy:
    lda #29
    bra @play
@strike:
    lda #28
@play:
    jsl $0485b6
    rts
.assert * = $059626, error, "strike sound size changed"

; Unlike the ordinary actor renderer, this path wraps both coordinates
; within a byte. Rows $f0..$ff can straddle the top edge.
DrawWrapped:
    phx
    ldy #0
    lda [$00],y
    and #1
    asl
    sta $04
    ldx $55
    bra @first
@skip:
    iny
    iny
    iny
@first:
    iny
@part:
    cpx #512
    bcs @done
    lda [$00],y
    cmp #$80
    bne @row
@done:
    stx $55
    plx
    rtl
@row:
    bit $03
    bpl @addY
    sta $08
    lda #$f8
    sec
    sbc $08
@addY:
    clc
    adc $0a
    cmp #$f0
    bcs @visible
    cmp $0e
    bcs @skip
@visible:
    sta $0401,x
    iny
    lda [$00],y
    sta $0402,x
    iny
    lda [$00],y
    and #1
    sta $05
    lda [$00],y
    eor $03
    and #$fe
    ora $05
    ora $09
    sta $0403,x
    iny
    bit $03
    lda [$00],y
    bvc @offset
    lda #$f8
    sec
    sbc [$00],y
@offset:
    clc
    bmi @negative
    adc $0c
    bra @store
@negative:
    eor #$ff
    inc
    sta $05
    lda $0c
    sec
    sbc $05
@store:
    sta $0400,x
    iny
    phx
    phy
    rep #$20
    .a16
    txa
    lsr
    pha
    lsr
    lsr
    lsr
    and #$fffe
    tay
    pla
    and #$000e
    tax
    phx
    lda $04
    and #3
@shift:
    dex
    dex
    bmi @merge
    asl
    asl
    bra @shift
@merge:
    plx
    sta $06
    lda $0600,y
    and f:$0085a9,x
    ora $06
    sta $0600,y
    sep #$20
    .a8
    ply
    plx
    inx
    inx
    inx
    inx
    jmp .loword(@part)
.assert * = $0596d7, error, "wrapped sprite renderer size"

.segment "NEXT_SLOT"
.org $0596d7
nextSlotX:
    rep #$20
    .a16
    txa
    clc
    adc #32
    tax
    sep #$20
    .a8
    rts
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

; Decode the selected graphics into bank $7f and transfer to VRAM.
loadBattleGraphics:
    sty $86
    lda #$7f
    sta $88
    lda #$80
    sta $2115
    jsl $00c5ed
    jsl $00c707
    rts
.assert * = $059701, error, "graphics transfer length"

.segment "END_GROUP"
; A counter temporarily reverses the active pair. Restore the original
; acting side before counting remaining targets and paying Ki.
.org $059c57
finishExchange:
    lda #$80
    sta $1420
    sta $1460
    sta $1421
    sta $1461
    stz $1570
    stz action
    lda flags
    and #2
    beq :+
    lda flags
    eor #1
    sta flags
:
    lda flags
    and #1
    sta flags
.assert * = $059c81, error, "exchange cleanup size changed"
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

; A group command pays once, after the last defender. Look up the
; selected move in the roster even if targeting changed the attack.
savedPower = $01eb
surchargeDue = $01ee
boostFactor = $01ef
kaioken = $0c36
spiritCharge = $0c37
payKi:
    lda effects
    and #$0d
    beq @pay
    jmp .loword(writePair)
@pay:
    stz $08
    stz $09
    lda flags
    and #1
    bne @enemy
    jsr .loword(attacker)
    lda $0001,y
    jsr .loword(fighterType)
    cmp #0
    bne @hero
    ldx heroOffset
    lda heroes+18,x
    cmp #$3c
    beq writePair
    lda surchargeDue
    pha
    lda kaioken
    sta surchargeDue
    pla
    bpl @hero
    lda #10
    sta $08
@hero:
    ldx heroOffset
    lda heroes+18,x
    bra @subtract
@enemy:
    ldx enemyOffset
    lda enemies+18,x
@subtract:
    jsl $0387b7
    jsr .loword(attacker)
    rep #$20
    lda $00
    clc
    adc $08
    sta $00
    lda $0005,y
    sec
    sbc $00
    beq @empty
    bcs @store
@empty:
    sep #$20
    lda $0001,y
    jsr .loword(fighterType)
    cmp #0
    bne @zero
    lda $08
    beq @zero
    stz kaioken
    stz surchargeDue
    stz spiritCharge
    lda #$39
    sta $0001,y
    lda savedPower+2
    sta $0009,y
    rep #$20
    lda savedPower
    sta $0007,y
@zero:
    rep #$20
    .a16
    lda #0
@store:
    sta $0005,y
    sep #$20
    .a8

; The temporary guest has no hero record to update. Preserve each
; roster's original command while copying the other 31 bytes back.
.macro writeFighter offset, roster, active
    .local copy
    ldx offset
    lda roster+18,x
    pha
    ldy #0
copy:
    lda active,y
    sta roster,x
    inx
    iny
    cpy #32
    bcc copy
    pla
    ldx offset
    sta roster+18,x
.endmacro
writePair:
    lda $1401
    cmp #$53
    beq writeOpponent
    writeFighter heroOffset, heroes, $1400
writeOpponent:
    writeFighter enemyOffset, enemies, $1440
.assert * = $059d8d, error, "Ki payment size changed"

    lda $1401
    cmp #$53
    bne :+
    jmp $9fa8
:
.assert * = $059d97, error, "post-payment branch length"

.segment "CHARGE_ACTION"
.org $058887
chooseAction:
    lda f:$058205
    cmp #$ff
    beq @normal
    jsr $c98f
    bra @message
@normal:
    jsr $aed7
    lda a:action
    cmp #$5a
    beq @message
    cmp #$6b
    beq @message
    cmp #$70
    bcs @message
    jsr .loword(attacker)
    lda $0012,y
    beq @message
    clc
    adc #$1f
    cmp #$54
    bne @play
    bit spiritCharge
    bvs @play
    lda #$59
@play:
    jsr $c98f
@message:
    lda #2
    sta $b6
    ldy $14e0
    jsl $0593a9
    stz $ac
    lda $ab
    and #$7f
    inc
    sta $ab
.assert * = $0588d3, error, "charge selection size changed"
.scope Strike
delay = $0726
message = $14e4
amount = $14cf
hold = $14e8

; Some actions calculate the hit before starting the animation.
    lda effects
    and #$44
    cmp #$44
    beq early
    lda action
    cmp #$44
    beq early
    cmp #$4b
    beq early
    cmp #$52
    beq early
    cmp #$5f
    beq early
    cmp #$5a
    beq early
    bne deferred
early:
    jsr .loword(resolve)
    jsr $9886
    lda #$10
    sta $b0
    jsr $b045
    stz $1429
    stz $1469
    jsr $ca07
    ldy #$ffff
    sty delay
    jsr $b11d
    inc $ab
    rtl
deferred:
    lda action
    cmp #$6b
    bne checkHold
    jsr $ca07
    lda #$80
    sta $1421
    ldy #$ffff
    sty delay
    stz $071b
    stz $b0
checkHold:
    lda hold
    cmp #2
    bne :+
    lda #1
    sta $1467
    sta $1487
    lda action
    cmp #$20
    bcs :+
    lda #$18
    jsr $c98f
:   rtl
waitForAction:
    lda action
    cmp #$20
    bcc closeMessage
    ldy delay
    cpy #$ffff
    beq start
    cpy #1
    beq ready
    rtl
ready:
    ldy #$ffff
    sty delay
    bra start
closeMessage:
    jsl $059488
start:
    jsr .loword(resolve)
    jsr $9886
    jsr $b045
    lda action
    cmp #$20
    bcc basic
    cmp #$70
    bcs basic
    cmp #$6b
    bne :+
    stz $b0
:   jsr $ca07
    bra animate
basic:
    lda flags
    and #1
    sta $b6
animate:
    lda #2
    sta $1541
    lda #5
    jsr $e018
    inc $ab
    rtl

.assert * = $05899c, error, "attack animation selection"
resolve:
    jsl $05b5e3
    lda result
    sta score
    bne :+
    lda #1
    sta $14d3
:   jsl normalDamage
    jsr $a291
    jsl $05bdaf
    rts

; Show the result and prepare inserts for special messages.
showResult:
    ldy delay
    cpy #$ffff
    bne refresh
    lda $b6
    cmp #2
    bcs refresh
    ldy #1
    sty delay
refresh:
    ldy #$1400
    jsl $05ca10
    ldy #$1440
    jsl $05ca10
    jsl $05dfe3
    jsr $a435
    jsr $a3c8
    cpy #$ffff
    beq advanceResult
    jsl $0593a9
    bit $01d6
    bmi advanceResult
    lda message
    cmp #$53
    beq advanceResult
    cmp #$4d
    beq name
    cmp #$50
    bne damageNumber
    lda $14d5
    sta $1640
    lda $14d6
    beq advanceResult
    lda #4
    sta $b6
    bra advanceResult
name:
    jsr $b6b2
    lda $0001,y
    sta $1642
    bra advanceResult
damageNumber:
    jsr $a27e
advanceResult:
    stz $ac
    inc $ab
    rtl

; While Goku holds Raditz, split damage across two messages.
finish:
    ldy #$1400
    jsl $05ca10
    ldy #$1440
    jsl $05ca10
    jsl $05dfe3
    ldy delay
    cpy #$ffff
    bne :+
    ldy #60
    sty delay
:   jsl $059488
    lda hold
    cmp #2
    beq :+
    jmp .loword(next)
:   ldy message
    cpy #1
    bne applyShared
    ldy #$48
    jsl $0593a9
    lsr amount+2
    ror amount+1
    ror amount
    lda amount
    ora amount+1
    ora amount+2
    bne :+
    ldy #1
    sty amount
    stz amount+2
:   jsr $a27e
    rtl
applyShared:
    cpy #$48
    bne struggle
    lda #0
    jsr $ae95
    rep #$20
    .a16
    lda $0b03,y
    sec
    sbc amount
    bcs :+
    lda #0
:   sta $0b03,y
    sep #$20
    .a8
    bne next
    jsr $a4df
    lda #$8f
    sta $1489
    inc hold
    ldy #$49
    jmp $93a9
struggle:
    cpy #$4a
    bne :+
    ldy #$4b
    jmp $93a9
:   cpy #$4b
    bne release
    lda $1420
    beq :+
    lda #0
setPose:
    sta $1420
    jml $1d8583
:   lda #3
    sta $b6
    ldy #$4c
    jmp $93a9
release:
    cpy #$4c
    bne next
    lda $1420
    bne :+
    lda #1
    bra setPose
:   jmp $9c57
next:
    stz $ac
    inc $ab
    rtl

; Check each side before allowing a second strike.
    lda $1401
    jsr $b572
    cmp #0
    bne :+
    lda $0c36
    bpl :+
    lda #$81
    sta $153b
:   lda action
    cmp #$6b
    beq cleanup
    cmp #$2c
    bne checkPair
    jsr $b6b2
    jsl $05a9aa
    ldy #$29
    jsl $0593a9
    lda #$14
    sta $ab
    rtl
checkPair:
    lda $01d6
    bmi cleanup
    jsr $b6b2
    jsl $05abf5
    beq cleanup
    jsl $05abf2
    beq cleanup
cleanup = $058b3d
.assert * = $058b36, error, "strike result size changed"
.endscope

.segment "APE_POWER"
.org $05a612
applyGreatApe:
    cmp #$5a
    beq @change
    cmp #$3d
    bne $05a658
@change:
    lda $0020,y
    sta $0001,y
    rep #$20
    .a16
    lda $0007,y
    sta $17ea
    lda #10
    sta $17ed
    sep #$20
    .a8
    lda $0009,y
    sta $17ec
    phy
    jsl $1c806c
    ply
    rep #$20
    .a16
    lda $17ef
    sta $0007,y
    sep #$20
    .a8
    lda $17f1
    sta $0009,y
    jsr .loword(focusAttacker)
    ldx #8
    ldy #$26
    jmp $a907
.assert * = $05a658, error, "Great Ape power size changed"
    cmp #$41
    bne @substitute
    lda #1
    sta $00
    lda $2f
    and #3
    bne @apply
    inc $00
@apply:
    lda #4
    jsr $a90d
    ldx #4
    ldy #48
    jmp $a907
@substitute:
    cmp #$44
    bne @next
    ldx #0
    ldy #80
    jmp $a907
@next:
.assert * = $05a683, error, "disable effect"

.segment "CHARGE_EFFECT"
.org $05a87b
applyKaioken:
    cmp #$52
    bne applyCharge
    lda #3
    sta $b6
    lda #$3a
    sta $0001,y
    lda #$80
    sta kaioken
    ldx #0
    ldy #$ffff
    jmp $a907
applyCharge:
    cmp #$54
    beq @check
    cmp #$55
    beq @clear
    cmp #$59
    beq @build
    bne @other
@check:
    bit spiritCharge
    bvc @build
@clear:
    stz spiritCharge
    rts
@build:
    ldx #0
    ldy #$ffff
    lda #3
    sta $b6
    inc spiritCharge
    jmp $a907
@other:
.assert * = $05a8bd, error, "charge effect size changed"
    cmp #$32
    beq @effect
    cmp #$56
    beq @effect
    cmp #$51
    bne @special
    lda #$20
    sta $1527
@effect:
    lda #$80
    sta $1528
    rts
@special:
    cmp #$5b
    bne @done
    inc $14e8
    lda #2
    sta $b6
    ldx #0
    ldy #68
    jmp $a907
@done:
    rts

; The two bytes of Y hold messages for weak and strong hits.
hitMessage:
    clc
    lda score
    beq @select
    lda grade
    cmp #2
@select:
    rep #$20
.a16
    tya
    bcc @low
    .repeat 8
        lsr
    .endrepeat
@low:
    and #255
    tay
    sep #$20
.a8
finishEffect:
    stx $1527
    pla
    pla
    rts

; Repeating the same disabling effect extends its duration.
disableTarget:
    sta $01
    jsr .loword(effectTargetIndex)
    lda $152d,x
    and $01
    bne @extend
    jsr $b6c0
    lda $00
    ora #$80
    sta $0019,y
    bra @save
@extend:
    jsr $b6c0
    lda $0019,y
    ora #$80
    clc
    adc $00
    bcc @duration
    lda #255
@duration:
    sta $0019,y
@save:
    lda $01
    sta $152d,x
    rts

; Nine hero entries followed by five enemy entries.
effectTargetIndex:
    ldx #0
    ldy heroOffset
    lda flags
    and #1
    bne @offset
    ldx #9
    ldy enemyOffset
@offset:
    stx $10
    rep #$20
.a16
    tya
    .repeat 5
        lsr
    .endrepeat
    clc
    adc $10
    tax
    sep #$20
.a8
    rts

specialHitRoll:
    jsr $b740
    ldx #0
    bcs @roll
    ldx #4
@roll:
    stx $00
    lda #0
    xba
    lda random
    and #3
    ora $00
    tax
    lda f:hitRolls,x
    sta $152c
    rts
.assert * = $05a980, error, "effect helpers"
hitRolls = $05a980

.segment "BOOST_POWER"
.org $05ab60
; Start from the saved base if a boost has already been applied.
; The factor row saturates at zero for levels below eleven.
boostPower:
    lda boostFactor
    beq @rank
    rep #$20
    lda savedPower
    sta $0007,y
    sep #$20
    lda savedPower+2
    sta $0009,y
@rank:
    lda $0014,y
    dec
    sta $00
    stz $01
    lda #0
    xba
    lda $0002,y
    sec
    sbc #11
    bcs :+
    lda #0
:
    rep #$20
    asl
    asl
    asl
    ora $00
    tax
    sep #$20
    lda f:$1d8e7b,x
    sta boostFactor
    pha
    jsr .loword(formatFactor)
    pla
    sta dividend+3
    stz dividend+4
    jsr .loword(attacker)
    rep #$20
    lda $0007,y
    sta savedPower
    sta dividend
    sep #$20
    lda $0009,y
    sta savedPower+2
    sta dividend+2
    jsl multiply24by16
    jsr .loword(attacker)
    rep #$20
    lsr product+2
    ror product
    lda $0007,y
    clc
    adc product
    sta $0007,y
    sep #$20
    lda $0009,y
    adc product+2
    sta $0009,y
    rts
formatFactor:
    lda boostFactor
    sta $00
    stz $01
    stz $02
    jsl formatAmount
    rts
defenderHp:
    jsr .loword(defender)
    lda $0000,y
    and #$40
    beq @done
    lda $0003,y
    ora $0004,y
@done:
    rtl
.assert * = $05ac03, error, "power boost size changed"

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

; Select the attacker's bank 1 line. The group setup falls through
; with a default message that a technique can override.
attackMessage:
    stz $0e
    jsr .loword(attacker)
    lda $0016,y
    cmp #7
    beq @match
    cmp $001b,y
    bne @group
    cmp #6
    beq @six
@match:
    lda #$10
    bra @merge
@six:
    lda #8
@merge:
    ora $0e
    sta $0e
@group:
    lda $0000,y
    and #$10
    beq :+
    lda $0e
    ora #4
    sta $0e
:
    lda $0000,y
    and #$24
    cmp #$20
    bne :+
    lda $0e
    ora #2
    sta $0e
:
    lda $0000,y
    and #$24
    cmp #$24
    bne :+
    lda $0e
    ora #1
    sta $0e
:
    lda $0e
    beq @technique
    ldx #0
@search:
    cmp f:$1d8df4,x
    beq @found
    inx
    cpx #23
    bcc @search
@found:
    stx $0e
    asl $0e
    lda effects
    and #4
    bne @select
    lda $1f
    cmp #2
    bcs @select
    inc $0e
@select:
    ldx $0e
    lda f:$1d8e0b,x
    cmp #$ff
    beq @technique
    sta $14e0
    stz $14e1
@technique:
    jsr .loword(attacker)
    lda #0
    xba
    lda $0012,y
    beq @charge
    tax
    lda f:$1d8e3a,x
    sta $14e0
    stz $14e1
    cmp #14
    bne :+
    jsr .loword(boostPower)
    bra @charge
:
    cmp #15
    bne :+
    jsr .loword(formatFactor)
    bra @charge
:
    cmp #16
    bne @charge
    lda spiritCharge
    and #$8f
    cmp #$85
    bne @charge
    lda #183
    sta $14e0
    bra @charge
@charge:
    jsr .loword(attacker)
    lda $0001,y
    jsr .loword(fighterType)
    cmp #0
    bne @done
    bit spiritCharge
    bpl @done
    bvs @done
    ldy #182
    sty $14e0
    lda #3
    sta a:$b6
@done:
    rtl
.assert * = $05ab60, error, "attack announcement size changed"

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

.scope FighterUpload
.a8
.i16
.org $05bdaf
; Technique flags can guarantee contact or raise the minimum grade.
minimumHit:
    jsr $b6b2
    lda #0
    xba
    lda $0012,y
    tax
    lda f:$1d8fab,x
    and #4
    beq @grade
    lda #1
    sta $14cc
@grade:
    lda $14cd
    bne @done
    lda f:$1d8fab,x
    and #$20
    bne @done
    lda #1
    sta $10
    sta $14cd
    rtl
@done:
    rtl

; The two low bits can protect either side or both. Carry indicates
; whether the 24-bit damage fits in the target's remaining HP.
damage:
    jsr $b6c0
    lda $1700
    and #3
    beq @subtract
    cmp #3
    beq @protected
    sty $00
    ldy #$1400
    cmp #1
    beq @check
    ldy #$1440
@check:
    cpy $00
    bne @restore
@protected:
    sec
    rts
@restore:
    ldy $00
@subtract:
    rep #$20
.a16
    lda $0003,y
    sec
    sbc $14cf
    sta $0003,y
    sep #$20
.a8
    lda #0
    sbc $14d1
    rts

; Single drawing or five standing enemies, each with a separate palette.
single:
    lda f:$7f0000
    pha
    lda #0
    xba
    lda f:$7f0001
    pha
    asl
    clc
    adc f:$7f0001
    tay
    ldx #0
    jsr .loword(loadSlot)
    pla
    sta $1421
    pla
    sta $1420
    sta $4202
    lda #3
    sta $4203
    .repeat 4
        nop
    .endrepeat
    ldy $4216
    sty $12
    ldy #$1400
    sty $10
    ldy #0
    sty $14
    jsl layout
    rtl

formation:
    ldx #4
@slot:
    ldy #3*23
    jsr .loword(loadSlot)
    dex
    bpl @slot
    rtl
loadSlot:
    phb
    phx
    lda f:$7f0000,x
    pha
    rep #$20
.a16
    txa
    asl
    tax
    lda f:formationBases,x
    sta $86
    sep #$20
.a8
    lda #$7f
    sta $88
    pla
    jsr .loword(sheet)
    jsr .loword(tiles)
    plx
    phx
    lda #$7f
    pha
    plb
    rep #$20
.a16
    txa
    asl
    asl
    tay
    ldx $12
    lda f:$1ecb06,x
    sta $2800,y
    sep #$20
.a8
    lda f:$1ecb08,x
    sta $2802,y
    plx
    plb
    rts
formationBases:
    .word $0000,$0800,$1000,$1800,$2000

; Each fighter selects a four-byte palette entry. Its last byte
; chooses a pair of long pointers for the tiles and their layout.
sheet:
    and #$7f
    pha
    lda #0
    xba
    pla
    rep #$20
.a16
    asl
    asl
    sta $12
    tax
    lda f:$1ecb09,x
    and #255
    asl
    sta $00
    asl
    clc
    adc $00
    tax
    sep #$20
.a8
    rts

upload:
    sty $10
    rep #$20
.a16
    ldx $14
    lda f:buffers,x
    sta $86
    sta $16
    sep #$20
.a8
    lda #$7f
    sta $88
    lda $0020,y
    jsr .loword(sheet)
    lda #0
    xba
    lda $0021,y
    and #$7f
    sta $0021,y
    asl
    clc
    adc $0021,y
    tay
    jsr .loword(tiles)
    jsl $008711
    jsl $008724
    rep #$20
.a16
    txy
    ldx $14
    lda f:destinations,x
    sta $0801,y
    lda $86
    sec
    sbc $16
    sta $0806,y
    lda f:buffers,x
    sta $0803,y
    tya
    sta $15e9,x
    sep #$20
.a8
    lda #$7f
    sta $0805,y
    lda #$80
    sta $0800,y

layout:
    ldy $10
    lda $0020,y
    jsr .loword(sheet)
    rep #$20
.a16
    lda f:$158063,x
    sta $04
    sep #$20
.a8
    lda f:$158065,x
    sta $06
    sta $02
    ldy $10
    lda #0
    xba
    lda $0021,y
    bpl @selected
    lda $0028,y
@selected:
    sta $0028,y
    asl
    tay
    rep #$20
.a16
    lda [$04],y
    sta $00
    ldx $14
    lda f:positions,x
    sta $2181
    sep #$20
.a8
    lda #$7f
    sta $2183
    lda #$30
    sta $10
    lda #0
    sta $2180
    ldy #0
; Expand both numbered and sequential runs to Y, tile, attributes, X.
command:
    lda [$00],y
    cmp #$80
    beq finish
    cmp #$81
    beq @mirror
    cmp #$82
    beq sequence
    cmp #$83
    beq @individual
    cmp #$84
    beq @normal
    bne @numbered
@individual:
    lda #$ff
    bra @set
@normal:
    lda #$30
    bra @set
@mirror:
    lda #$70
@set:
    sta $10
    iny
    bra command
@numbered:
    jsr .loword(copy)
    jsr .loword(copy)
    lda $10
    cmp #$ff
    bne @attribute
    lda [$00],y
    iny
@attribute:
    sta $2180
    jsr .loword(copy)
    bra command
finish:
    sta $2180
    ldy $14
    cpy #4
    bcc @done
    ldx #0
    cpy #4
    beq @upper
    ldx #$400
@upper:
    lda f:$7f6801,x
    cmp #$80
    beq @done
    lda f:$7f6802,x
    ora #$80
    sta f:$7f6802,x
    inx
    inx
    inx
    inx
    bra @upper
@done:
    rtl

sequence:
    iny
    lda [$00],y
    sta $11
    iny
@tile:
    jsr .loword(copy)
    lda $11
    sta $2180
    lda $10
    cmp #$ff
    bne @attribute
    lda [$00],y
    iny
@attribute:
    sta $2180
    jsr .loword(copy)
    dec $11
    bpl @tile
    jmp .loword(command)
copy:
    lda [$00],y
    sta $2180
    iny
    rts

destinations:
    .word $0000,$1000,$1800,$0800
buffers:
    .word $0000,$2000,$1000,$3000
positions:
    .word $6000,$6400,$6800,$6c00

; The first word distinguishes a compressed strip from a list of
; pointers to compressed strips. Each list stays within one bank.
tiles:
    lda f:$158062,x
    sta $02
    rep #$20
.a16
    lda f:$158060,x
    sta $00
    lda [$00],y
    sta $04
    sta $83
    sep #$20
.a8
    iny
    iny
    lda [$00],y
    sta $06
    sta $85
    ldy #0
@read:
    rep #$20
.a16
    lda [$04],y
    bmi @list
    sep #$20
.a8
    beq @end
    jsr $96f3
    rep #$20
.a16
    lda $89
    sta $86
    stz $16
    sep #$20
.a8
    rts
@list:
    sta $83
    sep #$20
.a8
    phy
    jsr $96f3
    rep #$20
.a16
    lda $86
    clc
    adc $89
    sta $86
    sep #$20
.a8
    ply
    iny
    iny
    bra @read
@end:
    rts
.assert * = $05c07b, error, "fighter upload length"
.endscope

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
    sta score
    ldy #59
    ldx $1527
    cpx #$20
    beq :+
    jsr $b6b2
    lda #0
    sta $0012,y
    ldy #5
:   jsl $0593a9
    lda #2
    sta $b6
    lda action
    cmp #$51
    bne :+
    ldy #$58
    jmp $8baa
:   jsr $b760
    jsl doubleDamage
    lda grade
    bne :+
    inc grade
:   lda action
    ldy #$57
    cmp #$36
    beq @play
    ldy #$5d
    cmp #$37
    beq @play
    jsr $9886
    jsr $b045
    jsr $ca07
    lda #$82
    jsr $95c9
    ldy #$12
@play:
    tya
    jsr $c98f
    stz $ac
    inc $ab
    rtl

.macro refreshCombatants
    ldy #$1400
    jsl $05ca10
    ldy #$1440
    jsl $05ca10
    jsl $05dfe3
.endmacro
.macro showReactionResult
    jsr $a435
    jsl $0593a9
    jsr $a27e
.endmacro
followResult:
    refreshCombatants
    showReactionResult
    stz $ac
    inc $ab
    rtl
followFinish:
    refreshCombatants
    jsl $059488
    inc $ab
    rtl

counterStart:
    lda $ac
    bne @wait
    jsl $05abf2
    bne :+
    jmp $9c57
:   jsl counter
    lda result
    bne :+
    jmp $9c57
:   sta score
    ldy #$57
    jsl $0593a9
    lda #2
    sta $b6
    jsr $b760
    jsl normalDamage
    lda grade
    bne :+
    inc grade
:   inc $ac
    lda $1420
    ora $1460
    bpl @wait
    lda #$8f
    sta $1429
    sta $1469
    rtl
@wait:
    lda $ac
    cmp #1
    bne @animate
    inc $ac
    jsr $ca07
    lda #$80
    sta $14fc
    rtl
@animate:
    lda $1429
    and #$7f
    bne :+
    jsr $aed7
    jsr $ddd1
    bcc @start
    lda #2
    sta $1541
    lda #5
    jsr $e018
@start:
    jsr $9886
    jsr $b045
    stz $1429
    stz $1469
    stz $ac
    inc $ab
:   rtl

counterResult:
    lda $ac
    bne @show
    jsl $059488
    lda flags
    and #1
    sta $b6
    inc $ac
    rtl
@show:
    refreshCombatants
    showReactionResult
    inc $ab
    rtl
counterFinish:
    refreshCombatants
    jsl $059488
    jmp $9c57

; Jeice and Burter use their story exit. Otherwise Vegeta can
; interrupt an escape before the fighter leaves the enemy roster.
retreatFinish:
    refreshCombatants
    lda $0ea3
    cmp #78
    bne @checkVegeta
    lda #$18
    sta $14c1
    jsr $b6c0
    bra @clear
@checkVegeta:
    lda #15
    jsr $ae95
    bne @leave
    lda $0b01,y
    jsr $b582
    beq @leave
    lda random
    bmi @leave
    jsl $05ae81
    lda effects
    and #$bf
    sta effects
    stz flags
    stz $1412
    lda #$f0
    sta $1458
    sta score
    jsl doubleDamage
    lda grade
    bne :+
    inc grade
:   jsr $9886
    jsr $b045
    jsr $ca07
    lda #$12
    jsr $c98f
    lda #$82
    jsr $95c9
    inc $ab
    rtl
@leave:
    jsr $b6b2
@clear:
    lda $0000,y
    and #$bf
    sta $0000,y
    jmp $9c57
interceptResult:
    lda $ac
    bne @show
    ldy #237
    jsl $0593a9
    lda #3
    sta $b6
    inc $ac
    rtl
@show:
    refreshCombatants
    jsl $059488
    showReactionResult
    stz $ac
    inc $ab
    rtl

specialStrike:
    ldy #63
    jsl $0593a9
    jsl $05b5e3
    lda result
    sta score
    jsl normalDamage
    lda grade
    bne :+
    inc grade
:   stz $ac
    inc $ab
    rtl
specialResult:
    lda $ac
    bne :+
    jsl $059488
    lda flags
    and #1
    sta $b6
    inc $ac
    rtl
:   inc $ab
    rtl
specialFinish:
    jsl $059488
    jmp $9c57
.assert * = $058dae, error, "reactions and retreat size changed"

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
    jsl chooseTarget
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
    jsl chooseTarget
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

.segment "CONTINUE_GROUP"
.org $058000
.scope BattleLoop
phase = $ab
subphase = $ac
resume = $15e8
debug = $1700
waitFrame = $008324
    sep #$20
    rep #$10
    lda $2140
    and #$3f
    sta $15db
    stz $2105
    stz $2131
    stz $ae
    stz $2101
    lda #1
    sta $af
    ldx #$613c
    stx $2107
    ldx #$7369
    stx $2109
    ldx #$5432
    stx $210b
    stz $62
    lda $01bc
    sta $17d2
    lda resume
    cmp #2
    beq :+
    jsr $9886
:   lda #1
    sta $b1
    lda #$11
    sta $b2
    stz $14fc
    stz $14fe
    ldy #0
    sty $00
    ldy #$4000
    sty $02
    ldy #$5000
    sty $2116
    jsl $008887
    ldx #0
    stx $55
    jsl $0086a0
    stz $1552
    stz $1558
    stz $1560
    stz $1568
    stz $1570
    jsr $c468
    lda resume
    beq :+
    jmp .loword(reload)
:   lda $01d6
    and #$60
    cmp #$60
    beq skipOrders
    lda $14c1
    beq commands
skipOrders:
    jsr .loword(saveField)
    jmp .loword(enter)
commands:
    lda debug
    and #$80
    sta debug
    bpl plan
    lda $43
    bit #$20
    beq :+
    inc debug
:   lda $43
    bit #$10
    beq plan
    lda debug
    ora #2
    sta debug
plan:
    jsl BattleCommands::autoOrders
    jsl $038f5f
    jsl $0390a6
    jsl $039105
    jsr .loword(saveField)
    jsl $1c802e
    jsl $0598c8
    lda #$80
    sta $1420
    sta $1460
    sta $1480
    sta $14a0
    ldy #$ffff
    sty $14dd
    stz $14df
    stz effects
    stz $b0
    stz subphase
    stz phase
    bra enter
reload:
    lda $1421
    ora #$80
    sta $1421
    .repeat 3, i
        lda $1461+i*$20
        ora #$80
        sta $1461+i*$20
    .endrepeat
    ldy #$1400
    jsr $c07b
    ldy #$1440
    jsr $c07b
    lda $121b
    bpl checkAction
    jsl waitFrame
    ldx #$1fff
    lda #0
:   sta f:$7f0000,x
    dex
    bpl :-
    lda #16
    sta $1541
    lda #6
    jsr $e018
    ldx $2000
    stx $0806
    jsl waitFrame
    stz $1503
    stz $1504
    stz $1505
    jsr $f9b0
    stz $1502
checkAction:
    lda resume
    beq :+
    lda action
    cmp #$15
    bcs :+
    cmp #$12
    bne enter
:   stz $b0
enter:
    jsr $9391
    lda #$1d
    sta $0d66
    ldx #$3f
:   stz $0d00,x
    dex
    bpl :-
    jsl $1d805c
    jsl waitFrame
    jsl $1d82b3
    jsl $1d8583
    jsl waitFrame
    jsl $1d859b
    jsl waitFrame
    jsl $1d83ec
    jsl $1d83a9
    jsl $1d8453
    jsl $1d84e8
    jsl waitFrame
    lda $14fc
    bne :+
    jsl $059a4a
    inc $14fe
:   stz $14fc
    rep #$20
    lda $02c0
    sta $0200
    sep #$20
    lda $b0
    sta $b3
    stz $212c
    stz $26
    lda #4
    sta $25
    jsl $1d8004
    lda #15
    sta $29
    jsr .loword(copyScroll)
    jsl $1c8004
    lda #1
    sta $0715
    jsl waitFrame
    rtl
saveField:
    ldy #0
:   lda $0140,y
    sta $17c6,y
    iny
    cpy #12
    bcc :-
    ldy $33
    sty $17d3
    ldy $35
    sty $17d5
    rts
    .byte $ff ; No forced action at $05:8887.

frame:
    jsl $1c8004
    ldx #0
    stx $33
    stx $35
    lda debug
    bpl update
    lda $48
    bit #$10
    beq :+
    lda debug
    eor #4
    sta debug
:   lda debug
    and #4
    beq :+
    ldx #$0200
    stx $55
    rtl
:   lda $4a
    bit #$10
    beq update
    lda #$80
    sta $15fa
    lda $0ea3
    cmp #38
    bne :+
    inc $15fa
:   lda #19
    sta phase
    stz subphase
update:
    jsl $0098d5
    jsl $01cbe0
    lda phase
    cmp #3
    bcs animate
    jmp .loword(scene)
animate:
    jsl $05c2b3
    ldx #0
    jsl $1d875f
    jsl $1d8843
    ldx #0
    jsl $059aff
    ldx #0
    jsl $05c1ee
    lda $14e8
    cmp #2
    beq third
secondFighter:
    lda $01d6
    bmi checkThird
    ldx #2
    jsl $059aff
    ldx #2
    jsl $05c1ee
checkThird:
    lda $14e8
    cmp #2
    beq fourth
third:
    ldx #4
    jsl $059aff
    ldx #4
    jsl $05c1ee
    lda $14e8
    cmp #2
    beq secondFighter
fourth:
    ldx #6
    jsl $059aff
    ldx #6
    jsl $05c1ee
    jsl $05c0ed
    ldy #0
    jsr $fd9f
    ldy #16
    jsr $fd9f
    ldx #8
    jsl $1d875f
    ldx #16
    jsl $1d875f
    jsl $05c2e2
scene:
    jsl $1d8abd
    lda phase
    sta $ad
    lda $24
    and #$80
    ora $0716
    bne scanline
    jsr $9a74
    jsl $1d82b3
    jsl $108004
    jsl $058336
scanline:
    lda $2137
    lda $213f
    lda $213d
    cmp #180
    bcc scanline
    lda $ad
    cmp #3
    lda #0
    bcc :+
    lda $b0
:   sta $b3
    ldx $b1
    stx $b4
    jsr .loword(copyScroll)
    rtl
copyScroll:
    ldx $17d7
    stx $37
    ldx $17d9
    stx $39
    ldx $17db
    stx $33
    ldx $17dd
    stx $35
    rts

; Phase dispatcher. Both the normal counter and Vegeta's
; interception return through the same finishing step.
dispatch:
    lda debug
    bpl :+
    lda $48
    bit #$20
    beq :+
    jmp $9768
:   lda #0
    xba
    lda phase
    asl
    tax
    jmp (.loword(phases),x)
phases:
    .addr roundStart,$844e,$872a,$894a,$89b8,$8a25,$8af1
    .addr followResult,followFinish,counterStart,counterResult,counterFinish
    .addr retreatFinish,interceptResult,counterFinish
    .addr specialStrike,specialResult,specialFinish,$8dae
    .addr $8dc4,$90b3,$90cc,$9115,$9201,$9281,$92a4,$92c9,$92fb,$9315
roundStart:
    lda $0ea3
    ldx #15
    cmp #21
    beq check
    ldx #53
    cmp #83
    beq check
    ldx #56
    cmp #86
    beq check
    ldx #104
    cmp #110
    bne clear
check:
    txa
    cmp $17c1
    beq clear
    jsl $059701
clear:
    stz $153b
    stz $153c
    stz $15fa
    stz effects
    stz $14e4
    stz $0143
    jsr $871d
    jsr $9370
    jsr $ac03
    lda #0
    jsr $ae95
    bne done
    lda $0c36
    bne :+
    stz $01ef
:   lda $0b12,y
    cmp #$33
    bne done
    rep #$20
    lda $0b07,y
    sta $01eb
    sep #$20
    lda $0b09,y
    sta $01ed
    stz $0c36
    lda #57
    sta $0b01,y
done:
    lda $0c36
    sta $01ee
    jsr $b19d
.assert * = $058403, error, "battle setup and dispatch"
.endscope
.org $058403
roundReactions:
    jsr .loword(checkGohan)
    jsr .loword(checkVegeta)
    ldy #$e8
    lda vegetaChoice
    cmp #$80
    beq @announce
    cmp #$83
    bne @resume
    iny
@announce:
    jsl $0593a9
    lda shieldType
    sta $1642
    lda #$80
    sta $1643
    jsr $9886
    lda #$14
    sta $ab
    rep #$20
    lda $08
    clc
    adc #heroes
    tax
    sep #$20
    jsr .loword(statusFlash)
    sta $153b
@resume:
    jsl $1d8b46
    lda #5
    sta $b6
    lda #$ff
    sta $ac
    inc $ab
    rtl
.assert * = $05844e, error, "round reaction size changed"

; After each hit keep only group mode, then look for another target.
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
    lda vegetaState
    cmp #$81
    bne @special
    inc vegetaState
    stz $03
    ldy #0
@scan:
    lda heroes+1,y
    jsr .loword(fighterType)
    cmp #vegetaType
    bne @next
    jmp .loword(beginShot)
@next:
    jsr .loword(nextSlot)
    cpy #9*32
    bcc @scan
@special:
.assert * = $05849f, error, "first strike size changed"
.scope BorrowedHero
    lda $14ee
    beq ordinary
    ldx $14ef
    ldy #$80
    sty $14c5
swap:
    lda $0b00,x
    pha
    lda $0e00,y
    sta $0b00,x
    pla
    sta $0e00,y
    inx
    iny
    cpy #$a0
    bcc swap
    stz $03
    ldy $14c3
    lda effects
    ora #$54
    sta effects
    lda $1418
    ora #8
    sta $1418
    jmp $8560
ordinary:
    jsl $05b20e
    lda $04
    ora $14d8
    bne beginShot
.assert * = $0584e5, error, "temporary opponent"
.endscope

.segment "TAIL_START"
.org $05850f
    lda $0c35
    and #8
    beq @ordinary
    lda $0c35
    and #$f7
    sta $0c35
    lda #9
    jsr $ae95
    bne @ordinary
    sty heroOffset
    ldx #0
@copy:
    lda $0b00,y
    sta $1400,x
    iny
    inx
    cpx #32
    bcc @copy
    lda #20
    jsl $1d8a85
    jsl $1d8ab3
    lda #3
    ldy #$148
@announce:                     ; Raditz's guest action also enters here.
    sty $14e0
    sta $b6
    stz flags
    jsl $0593a9
    ldy #0
    jsl $05ae16
    jmp $86de
@ordinary:
    jmp $9768
.assert * = $058560, error, "Tail opening size changed"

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
    lda $01d6
    bpl @ordinary
    ldy #$a4
    lda flags
    lsr
    bcc :+
    iny
:   sty $14e0
    jmp $86de
@ordinary:
    lda flags
    lsr
    bcc @disabled
    lda $14e8
    cmp #2
    bne @disabled
    lda #0
    jsr $ae95
    bne @disabled
    jsl $05ae81
    ldy #$45
    jsl $0593a9
    jmp $86de
@disabled:
    jsr $b6b2
    lda $0019,y
    bpl @retreat
    dec
    bpl :+
    sta $0019,y
:   ldy #$55
    jsl $0593a9
    jmp $86de
@retreat:
    lda flags
    lsr
    bcc @continue
    lda $14c7
    and #$10
    bne @continue
    lda $1441
    and #$7f
    jsl $05bc5b
    lda result
    beq @continue
    lda #15
    jsr $ae95
    bne :+
    jsl $05ae81
:   lda $14c7
    ora #1
    sta $14c7
    ldy #94
    jsl $0593a9
    jmp $86de
@continue:
.assert * = $05860a, error, "first target checks size changed"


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

; training_action and special_action run before landscape selection.
; Gravity uses the opponent's HP on both turns. Pairs $70/$71 and
; $72/$73 cover the top band, then each lower band advances by four.
.segment "BASIC_ACTION"
.org $05aed7
chooseAnimation:
    lda $01d6
    bpl @ordinary
    lda #2
    sta $b6
    jsr .loword(gravityTenths)
    ldy #0
    lda $17ea
    cmp #7
    bcs @family
    ldy #4
    cmp #4
    bcs @family
    ldy #8
@family:
    sty $00
    lda flags
    and #1
    sta $01
    lda random
    and #2
    ora #$70
    ora $00
    ora $01
    jmp $c98f
@ordinary:
    lda $1401
    cmp #$53
    bne @message
    lda #$6b
    bra replaceAction
@message:
    ldy $14e4
    cpy #$0148
    bne @forms
    lda #$5a
    bra replaceAction
@forms:
    stz $00
    lda flags
    lsr
    lda $1401
    bcc @attacker
    lda $1441
@attacker:
    jsr .loword(schoolBonusAllowed)
    bne @target
    inc $00
@target:
    lda flags
    lsr
    lda $1401
    bcs @defender
    lda $1441
@defender:
    jsr .loword(schoolBonusAllowed)
    bne @check
    lda $00
    ora #2
    sta $00
@check:
    lda $00
    beq selectAction
    clc
    adc #$6c
    bra replaceAction
.assert * = $05af59, error, "animation selection size changed"

; Resolve the ordinary attack first, then apply the kick or power
; override. Both choices read the current roll without advancing it.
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
    bra replaceAction
@power:
    jsr .loword(powerAttack)
    lda result
    beq playAction
    lda $17d2
    and #1
    eor #1
    clc
    adc #19
replaceAction:
    sta action
playAction:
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

; Compute floor(10 * current HP / maximum HP) using the shared
; 24-by-16 product and 40-bit division routines.
gravityTenths:
    lda #10
    sta $17ea
    ldy #0
    sty $17eb
    ldy enemies+3
    sty $17ed
    jsl multiply24by16
    ldy $17ef
    sty $17ea
    ldy $17f1
    sty $17ec
    lda $17f3
    sta $17ee
    ldy enemies+10
    sty $17ef
    stz $17f1
    stz $17f2
    stz $17f3
    jsl divide40
    rts
.assert * = $05b045, error, "gravity ratio size changed"

; $05:B045. Each active fighter has a 32-byte actor after its stats.
; Start both in pose 5. The upper gravity band uses pose 23 at centre.
; Great Apes start below the screen until their own script brings them in.
prepareActors:
    jsr .loword(placeHero)
    jsr .loword(placeEnemy)
    lda #$85
    sta $1421
    sta $1461
    lda #$97
    ldx $1424
    cpx #128
    beq @pose
    lda $1401
    cmp #83
    beq @guest
    cmp #107
    bne @hero
@guest:
    lda #$80
@pose:
    sta $1421
@hero:
    lda $1420
    jsr .loword(schoolBonusAllowed)
    bne :+
    stz $1421
    ldx #256
    bra :++
:   ldx #112
:   stx $1426
    lda $1460
    jsr .loword(schoolBonusAllowed)
    bne :+
    stz $1461
    ldx #256
    bra :++
:   ldx #112
:   stx $1466
    stz $142e
    stz $142f
    stz $1435
    stz $1436
    stz $146e
    stz $146f
    stz $1475
    stz $1476
    ldy #$1400
    jsr .loword(battlePalette)
    ldy #$1440
    jsr .loword(battlePalette)
    rts

placeHero:
    lda $1401
    sta $1420
    lda action
    cmp #$44
    bne :+
    lda $14d5
    sta $1420
:   ldx #$0002
    stx $1422
    txa
    sta $1432
    ldx #64
    lda $01d6
    bpl @position
    stz $1429
    jsr .loword(gravityTenths)
    ldx #128
    lda $17ea
    cmp #7
    bcs @position
    ldx #48
@position:
    stx $1424
    rts

placeEnemy:
    lda $1441
    sta $1460
    ldx #$0145
    stx $1462
    txa
    sta $1472
    ldx #192
    stx $1464
    rts

clearActor:
    ldx #31
    lda #0
:   sta $0020,y
    iny
    dex
    bpl :-
    rts

focusAttacker:
    lda flags
    and #1
    bra setFocus
focusDefender:
    lda flags
    and #1
    eor #1
setFocus:
    clc
    adc #3
    sta $b6
    rts

; $05:B131. Two weight/card pairs per formation. Reuse the low
; nibble without advancing the random stream, as in victory_cards.
victoryCards:
    lda #0
    xba
    lda $0ea3
    rep #$20
    .a16
    asl
    asl
    clc
    adc #$934e
    sta $00
    sep #$20
    .a8
    lda #$1d
    sta $02
    lda #$ff
    sta $14f6
    sta $14f7
    sta $14f8
    lda random
    and #15
    sta result
    ldx #0
    txy
@pair:
    lda [$00],y
    cmp result
    bcc @subtract
    beq @subtract
    lda #15
    sta result
    iny
    lda [$00],y
    sta $14f6,x
    inx
    bra @next
@subtract:
    lda result
    sec
    sbc [$00],y
    sta result
    iny
@next:
    iny
    cpy #4
    bcc @pair
    lda $0ea3
    cmp #54
    bne @defense
    lda $14f6
    cmp #$ff
    bne @done
    lda #2
    sta $14f6
    rtl
@defense:
    cmp #104
    bne @done
    lda #11
    sta $14f8
@done:
    rtl
.assert * = $05b19d, error, "actor setup and rewards size changed"

; Load the sheet and sixteen colours. The two main fighters also
; keep a clean copy for restoring the palette after a flash.
.segment "BATTLE_PALETTE"
.org $05c07b
battlePalette:
    sty $10
    lda #0
    xba
    lda $0020,y
    and #$7f
    rep #$20
    .a16
    asl
    asl
    tax
    lda f:$1ecb06,x
    sta $00
    sep #$20
    .a8
    cpx #9*4
    bne @sheet
    lda action
    cmp #$5c
    beq @alternate
    lda $0021,y
    and #$7f
    cmp #30
    bne @sheet
@alternate:
    ldy #$ce4e
    sty $00
@sheet:
    lda f:$1ecb08,x
    sta $02
    lda f:$1ecb09,x
    ldy $10
    sta $0034,y
    lda #0
    xba
    lda $0022,y
    and #$0e
    asl
    asl
    asl
    asl
    tax
    ldy #0
    rep #$20
    .a16
@color:
    lda [$00],y
    sta $0300,x
    cpx #32
    bcc @next
    cpx #96
    bcs @next
    sta $16e1,x
@next:
    inx
    inx
    iny
    iny
    cpy #32
    bcc @color
    sep #$20
    .a8
    inc $0715
    rts
.assert * = $05c0ed, error, "fighter palette size changed"

; The two controls are independent. $80 restores the original
; palette once, then disables the effect for that fighter.
battleFlashes:
    lda $153b
    beq @enemy
    cmp #$80
    bne :+
    lda #0
    sta $153b
:   ldx #$120
    jsr .loword(flashFighter)
@enemy:
    lda $153c
    beq @done
    cmp #$80
    bne :+
    lda #0
    sta $153c
:   ldx #$140
    jsr .loword(flashFighter)
@done:
    rtl

flashFighter:
    and #$7f
    sta $00
    beq @restore
    lda $4f
    and #4
    bne @bright
@restore:
    ldy #0
:   lda $15e1,x
    sta $0200,x
    inx
    iny
    cpy #32
    bcc :-
    inc $0715
@held:
    rts
@bright:
    lda $4f
    and #3
    bne @held
    stz $01
    rep #$20
    .a16
    asl $00
    asl $00
    txy
    ldx $00
    lda #15
    sta $02
    rep #$20
@color:
    lda $0200,y
    beq @outline
    lda f:$05c1b8,x
    bra @add
@outline:
    lda f:$05c1ba,x
@add:
    sta $04
    and #$001f
    sta $06
    lda $0200,y
    and #$001f
    clc
    adc $06
    cmp #$0020
    bcc :+
    lda #$001f
:   sta $10
    lda $04
    and #$03e0
    sta $06
    lda $0200,y
    and #$03e0
    clc
    adc $06
    cmp #$0400
    bcc :+
    lda #$03e0
:   ora $10
    sta $10
    lda $04
    and #$7c00
    sta $06
    lda $0200,y
    and #$7c00
    clc
    adc $06
    cmp #$8000
    bcc :+
    lda #$7c00
:   ora $10
    sta $0200,y
    iny
    iny
    dec $02
    bpl @color
    sep #$20
    .a8
    inc $0715
    rts
.assert * = $05c1bc, error, "battle flash size changed"

; The active Goku effect takes priority over the two status bits.
.segment "ACTOR_FADE"
.org $05c1c8
chooseFlash:
    lda $20,x
    jsr .loword(fighterType)
    cmp #0
    bne statusFlash
    lda $01ee
    bpl statusFlash
    lda #$81
    rts
statusFlash:
    lda $00,x
    and #$24
    cmp #$20
    bne :+
    lda #$82
    rts
:   cmp #$24
    bne :+
    lda #$83
    rts
:   lda #$80
    rts

; The two special sheets skip the entrance fade. An outgoing fade
; still runs, as does an explicit call to fadeActor.
checkActorFade:
    rep #$20
    .a16
    lda f:$059b89,x
    tay
    sep #$20
    .a8
    lda $1474
    cmp #19
    beq @skip
    cmp #20
    bne fadeTimer
@skip:
    lda $0029,y
    bmi fadeTimer
    lda #0
    sta $0029,y
    rtl
fadeActor:
    rep #$20
    .a16
    lda f:$059b89,x
    tay
    sep #$20
    .a8
fadeTimer:
    lda $0029,y
    and #$7f
    beq @done
    lda $0029,y
    dec
    sta $0029,y
    lda $0021,y
    bmi @done
    lda $0029,y
    and #$7f
    beq :+
    lda $0021,y
    ora #$80
    sta $0021,y
:   lda $0029,y
    bpl :+
    and #$7f
    ora #16
:   asl
    pha
    lda #0
    xba
    pla
    phx
    tax
    rep #$20
    .a16
    lda f:$05c273,x
    sta $10
    plx
    lda $15e9,x
    tay
    lda $0803,y
    sta $00
    lda $0805,y
    sta $02
    lda $0806,y
    tay
    dey
    dey
@mask:
    lda [$00],y
    and $10
    sta [$00],y
    dey
    dey
    bpl @mask
    sep #$20
    .a8
@done:
    rtl
.assert * = $05c273, error, "actor fade size changed"

.segment "BATTLE_SHADOWS"
.org $05c2b3
timedEffect:
    lda #0
    xba
    lda $1552
    beq @done
    cmp #$80
    bne :+
    lda $1553
    lsr
    and #1
:   asl
    tax
    lda #32
    sta $03
    ldy $1554
    sty $0c
    ldy $1556
    sty $0a
    jsl drawBattleEffect
    dec $1553
    bne @done
    stz $1552
@done:
    rtl

battleShadows:
    lda action
    cmp #$12
    beq @done
    lda $1506
    lsr
    bcc @both
    lsr
    bcs @both
    lda action
    cmp #$70
    bcs @both
    cmp #$1f
    bne :+
    lda $14c1
    cmp #19
    beq @both
    cmp #23
    beq @both
    bne @done
:   cmp #$1a
    beq @both
    cmp #$1b
    beq @both
    cmp #$15
    bcs @done
@both:
    ldx $17e5
    ldy #456
    lda $b0
    and #4
    beq :+
    ldx $17e1
    ldy #112
:   stx a:$0035
    sty $17ea
    ldy #$1400
    jsl fighterShadow
    ldy #$1440
    jsl fighterShadow
    stz a:$0035
    stz a:$0036
@done:
    rtl

; Select a shadow from the fighter's identity, then shrink it one
; size per eight pixels above the ground. Index 7 is an empty layout.
fighterShadow:
    lda $0029,y
    bne :+
    lda #0
    xba
    lda $0020,y
    bpl @active
:   rtl
@active:
    rep #$20
    .a16
    asl
    clc
    adc #$fd79
    sta $00
    lda $0024,y
    sta $0c
    lda $0026,y
    sta $0e
    lda $17ea
    sta $0a
    sep #$20
    .a8
    lda #1
    sta $02
    lda $0034,y
    beq :+
    cmp #5
    bne @size
:   rep #$20
    .a16
    dec $0c
    dec $0c
    sep #$20
    .a8
@size:
    ldx #10
    lda $0020,y
    and #$7f
    cmp #53
    beq @anchor
    jsl baseFighter
    cmp #13
    beq @anchor
    cmp #15
    beq @anchor
    cmp #52
    beq @anchor
    cmp #3
    bcc @wide
    cmp #11
    bcc @anchor
    cmp #37
    bcc @wide
    cmp #40
    bcc @anchor
@wide:
    ldx #12
@anchor:
    ldy #1
    lda [$00],y
    clc
    adc $0a
    sta $0a
    lda $0b
    adc #0
    sta $0b
    rep #$20
    .a16
    lda $0e
    clc
    adc a:$0035
    sta $0e
    lda $17ea
    sec
    sbc $0e
    bcs @height
    cmp #$fffc
    bcs @check
    bcc effectDone
@height:
    cmp #8
    bcc @check
    dex
    dex
    cmp #16
    bcc @check
    dex
    dex
    cmp #24
    bcc @check
    dex
    dex
    cmp #32
    bcc @check
    ldx #14
@check:
    cpx #6
    bcs drawBattleEffect
    ldx #14
drawBattleEffect:
    rep #$20
    lda f:$1081ed,x
    sta $00
    sep #$20
    .a8
    lda #$10
    sta $02
    lda #32
    sta $03
    lda flags
    and #1
    sta $09
    lda #168
    sta $0e
    jsl $0085b9
effectDone:
    sep #$20
    rtl

; Scripted exits 16 through 30 override the normal field return.
scriptedExit:
    lda #0
    xba
    lda $14c1
    sec
    sbc #16
    tax
    lda f:$05c450,x
    sta $24
    cmp #7
    bne :+
    inc $1220
:   stz $14e8
    cpx #14
    bne @sound
    lda $14e9
    sta $14e8
    bra @done
@sound:
    lda #$84
    jsl $0485a1
@done:
    stz $14c1
    rtl
.assert * = $05c450, error, "battle shadow and exit size changed"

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

; Rank, defense and rating determine the next actor. On an exact tie
; sample the first stream. A spent hero still enables the enemy phase.
.segment "INITIATIVE"
.org $05b20e
drawRandom = $0082a3
.macro scoreCandidate roster, count
    .local scan, record, advance
    ldx #0
    .if roster = heroes
        stx $00
        stx $02
        stx $04
    .endif
scan:
    bit roster,x
    bvc advance
    lda roster+24,x
    .if roster = heroes
        bpl advance
        inc $05
        cmp #$f0
    .else
        and #$70
        cmp #$70
    .endif
    bcs advance
    lda roster+20,x
    cmp $00
    bcc advance
    bne record
    lda roster+21,x
    cmp $01
    bcc advance
    bne record
    lda roster+14,x
    cmp $02
    bcc advance
    bne record
    jsl drawRandom
    bit random
    bvc advance
record:
    lda roster+20,x
    sta $00
    lda roster+21,x
    sta $01
    lda roster+14,x
    sta $02
    txy
    .if roster = enemies
        inc $03
    .endif
    inc $04
advance:
    jsr .loword(nextSlotX)
    cpx #count*32
    bcc scan
.endmacro
initiative:
    scoreCandidate heroes,9
    lda $05
    beq endInitiative
    scoreCandidate enemies,5
endInitiative:
    rtl
.assert * = $05b2b9, error, "initiative size changed"

; Each fighter has two target rules packed into one byte.
.segment "TARGET_RULES"
.org $05b2b9
targetProfiles = $0d8370
targetIndex = $11
chooseTarget:
    pha
    lda #0
    xba
    pla
    tax
    lda f:targetProfiles,x
    pha
    jsl drawRandom
    pla
    bit random
    bvc :+
    .repeat 4
        lsr
    .endrepeat
:
    and #15
    sta result
    ldy #heroes
    lda flags
    lsr
    bcs :+
    ldy #enemies
:
    stz $00
    stz $01
    stz $02
    lda #0
    xba
    lda result
    asl
    tax
    stz targetIndex
    jmp (.loword(targetRules),x)
targetRules:
    .addr randomTarget,randomTarget,frontTarget,randomTarget
    .addr highHp,strongest,randomTarget,lowHp
    .addr weakest,leader,alternateGohan,stronger

; Ginyu wants a hero stronger than himself for the body exchange.
; A failed search rewrites the attack using the assigned card.
stronger:
    ldx #$1400
    lda flags
    lsr
    bcc @fallback
    lda $1452
    cmp #$2e
    bne randomTarget
    lda $1454
    cmp #9
    beq @done
    dec targetIndex
    ldx $1447
    stx $08
    lda $1449
    sta $0a
    stz $0b
    jsl compareTargets
    lda targetIndex
    cmp #$ff
    bne @done
    ldx #$1440
@fallback:
    ldy #0
    lda $16,x
    cmp #5
    bne @apply
    lda $14,x
    ldy #2
    cmp #4
    bcc @apply
    iny
    cmp #7
    bcc @apply
    ldy #10
@apply:
    tya
    sta $12,x
    ldy #heroes
    lda flags
    lsr
    bcs :+
    ldy #enemies
:
    bra randomTarget
@done:
    rtl

; An ordinal in the eligible subset must be converted back into an
; absolute slot. Only heroes need a committed card.
randomTarget:
    jsl countTargets
    jsl drawRandom
    lda random
    sta $4204
    stz $4205
    lda result
    sta $4206
    .repeat 8
        nop
    .endrepeat
    lda $4216
    sta result
targetOrdinal:
    stz $13
@scan:
    lda [$00],y
    and #$40
    beq @next
    rep #$20
    .a16
    tya
    clc
    adc $00
    cmp #enemies
    sep #$20
    .a8
    bcs @eligible
    rep #$20
    .a16
    tya
    clc
    adc #24
    tay
    sep #$20
    .a8
    lda [$00],y
    bpl @next
@eligible:
    lda result
    cmp $13
    beq @done
    inc $13
@next:
    inc targetIndex
    rep #$20
    .a16
    tya
    and #$ffe0
    clc
    adc #32
    tay
    sep #$20
    .a8
    bra @scan
@done:
    rtl
frontLimits = $05b3ed
frontTarget:
    jsl countTargets
    jsl drawRandom
    lda #0
    xba
    lda result
    asl
    asl
    asl
    tax
    stz result
    lda random
    and #31
@scan:
    cmp f:frontLimits-8,x
    bcc @found
    inc result
    inx
    bra @scan
@found:
    jmp .loword(targetOrdinal)
.assert * = frontLimits, error, "target rules size changed"

.segment "COMPARE_TARGETS"
.org $05b415
; Both comparisons use the same eligibility and traversal rules.
; X keeps the slot offset while Y steps through its fields.
.macro scanTarget advance
    .local eligible
    tyx
    lda [$00],y
    and #$40
    beq advance
    rep #$20
    .a16
    tya
    clc
    adc $00
    cmp #enemies
    sep #$20
    .a8
    bcs eligible
    rep #$20
    .a16
    tya
    clc
    adc #24
    tay
    sep #$20
    .a8
    lda [$00],y
    bpl advance
eligible:
.endmacro
.macro advanceScan scan
    .local enemyEnd, check
    inc result
    rep #$20
    .a16
    txa
    clc
    adc #32
    tay
    clc
    adc $00
    cmp #enemies
    bcs enemyEnd
    cmp #heroes+9*32
    bra check
enemyEnd:
    cmp #enemies+5*32
check:
    sep #$20
    .a8
    bcc scan
    rtl
.endmacro

; The comparison word starts at level, immediately before HP.
; Only the low HP byte participates, with level as the tiebreaker.
lowHp:
    lda #$ff
    sta $08
    sta $09
    sta $0b
    bra compareHp
highHp:
    stz $08
    stz $09
    stz $0b
compareHp:
    stz result
hpScan:
    scanTarget hpNext
    rep #$20
    .a16
    txa
    ora #2
    tay
    lda [$00],y
    sec
    sbc $08
    sep #$20
    .a8
    beq hpNext
    lda $0b
    beq @higher
    bcs hpNext
    bra @save
@higher:
    bcc hpNext
@save:
    rep #$20
    lda [$00],y
    sta $08
    sep #$20
    lda result
    sta targetIndex
hpNext:
    advanceScan hpScan

weakest:
    lda #$ff
    sta $08
    sta $09
    sta $0a
    sta $0b
    bra compareTargets
strongest:
    stz $08
    stz $09
    stz $0a
    stz $0b
compareTargets:
    stz result
powerScan:
    scanTarget powerNext
    rep #$20
    .a16
    txa
    ora #7
    tay
    lda [$00],y
    sec
    sbc $08
    sta $0e
    sep #$20
    .a8
    iny
    iny
    lda [$00],y
    sbc $0a
    bne @different
    lda $0e
    bne @different
    lda $0f
    beq powerNext
@different:
    lda $0b
    beq @higher
    bcs powerNext
    bra @save
@higher:
    bcc powerNext
@save:
    lda [$00],y
    sta $0a
    dey
    lda [$00],y
    sta $09
    dey
    lda [$00],y
    sta $08
    lda result
    sta targetIndex
powerNext:
    advanceScan powerScan

alternateGohan:
    lda #9
    bra findLeader
leader:
    lda #0
findLeader:
    cpy #heroes
    bne @random
    sta $00
    ldy #0
@scan:
    lda heroes,y
    and #$40
    beq @next
    lda heroes+24,y
    bpl @next
    lda heroes+1,y
    jsr .loword(fighterType)
    cmp $00
    bne @next
    cmp #9
    bne @found
    lda heroes+1,y
    jsr .loword(schoolBonusAllowed)
    bne @fallback
    beq @found
@next:
    inc targetIndex
    jsr .loword(nextSlot)
    cpy #9*32
    bcc @scan
@fallback:
    ldy #heroes
    stz $00
@random:
    jmp .loword(randomTarget)
@found:
    rtl
isSchoolSix:
    lda $001b,y
    cmp #6
    rts
baseFighter:
    jsr .loword(fighterType)
    rtl
.assert * = $05b572, error, "target comparisons size changed"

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

apeForm:
    phx
    ldx #16
    cmp #9
    beq useForm
    ldx #17
    cmp #15
    beq useForm
    ldx #77
    cmp #66
    bra checkForm
normalForm:
    phx
    ldx #9
    cmp #16
    beq useForm
    ldx #15
    cmp #17
    beq useForm
    ldx #66
    cmp #77
checkForm:
    beq useForm
    tax
useForm:
    txa
    plx
    rts
restoreParty:
    phy
    ldy #0
@hero:
    lda $0b01,y
    jsr .loword(normalForm)
    sta $0b01,y
    lda $0b00,y
    and #$fd
    sta $0b00,y
    jsr .loword(nextSlot)
    cpy #9*32
    bcc @hero
    ply
    rtl
.assert * = $05b5e3, error, "Great Ape form size changed"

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

; Repeated attacks against the same side and slot erode the card
; threshold. The first attack on a new target starts at one.
recordTarget:
    ldy heroOffset
    lda flags
    and #1
    bne @compare
    ldy enemyOffset
@compare:
    cmp $14dc
    bne @new
    cpy $14dd
    bne @new
    inc $14df
    lda #0
    rts
@new:
    sta $14dc
    sty $14dd
    lda #1
    sta $14df
    rts
.assert * = $05b789, error, "target history size changed"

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

; $05:8657 stores this count as the strength bonus. The identity
; flag that prevents a school bonus also caps this count at one.
techniqueBonus:
    stz result
    jsr .loword(attacker)
    lda $0012,y
    cmp #3
    beq @apply
    cmp #7
    beq @apply
    cmp #15
    beq @apply
    cmp #$37
    bne @done
@apply:
    lda effects
    ora #2
    sta effects
    inc result
    jsr .loword(defender)
    lda $0001,y
    jsr .loword(schoolBonusAllowed)
    beq @done
    lda $14e8
    cmp #2
    bne @draw
    lda #4
    sta result
    rtl
@draw:
    lda random
    and #15
    cmp #3
    bcc @done
    inc result
    cmp #9
    bcc @done
    inc result
    cmp #13
    bcc @done
    inc result
@done:
    rtl
.assert * = $05b7fc, error, "technique bonus size changed"

; calculate_damage in combat.c uses a 40-bit numerator and divisor.
; The two entries differ by one right shift of the resistance.
numerator = $05
negative = $0a
factor = $0e
dividend = $17ea
product = $17ef

.macro multiplyPower
    rep #$20
    .a16
    lda $17
    sta dividend
    lda factor
    sta dividend+3
    sep #$20
    .a8
    lda $19
    sta dividend+2
    jsl multiply24by16
.endmacro

doubleDamage:
    ldy #3
    bra damage
normalDamage:
    ldy #2
damage:
    phy
    stz negative
    jsr .loword(comparePower)
    bcs @card
    dec negative
@card:
    jsr .loword(attacker)
    lda flags
    and #2
    bne @counter
    lda $0014,y
    bra @rank
@counter:
    lda $0015,y
@rank:
    jsl cardStars
    clc
    adc #4
    sta $4202
    jsl attackStrength
    sta $4203
    .repeat 4
        nop
    .endrepeat
    rep #$20
    .a16
    lda $4216
    sta factor
    sep #$20
    .a8
    jsr .loword(attacker)
    jsl attackPower
    multiplyPower

    ; Add the signed power difference left by comparePower.
    lda negative
    bne @subtract
    rep #$20
    .a16
    lda product
    clc
    adc $07
    sta numerator
    lda product+2
    adc $09
    sta numerator+2
    sep #$20
    .a8
    lda product+4
    adc #0
    sta numerator+4
    bra @resistance
@subtract:
    rep #$20
    .a16
    lda $07
    eor #$ffff
    sta $07
    lda $09
    eor #$ffff
    sta $09
    lda product
    clc
    sbc $07
    sta numerator
    lda product+2
    sbc $09
    sta numerator+2
    sep #$20
    .a8
    lda product+4
    sbc #0
    sta numerator+4
    bcs @resistance
    inc negative
@resistance:
    jsl defenseThreshold
    clc
    adc #4
    sta $4202
    jsl defenseStrength
    sta $4203
    .repeat 4
        nop
    .endrepeat
    ldy $4216
    sty $4204
    lda #10
    sta $4206
    .repeat 8
        nop
    .endrepeat
    ldy $4214
    sty factor
    jsr .loword(defender)
    jsl attackPower
    multiplyPower
    ply
@scale:
    rep #$20
    .a16
    lsr product+3
    ror product+1
    sep #$20
    .a8
    ror product
    dey
    bpl @scale
    rep #$20
    .a16
    lda numerator
    sta dividend
    lda numerator+2
    sta dividend+2
    sep #$20
    .a8
    lda numerator+4
    sta dividend+4
    jsl divide40

    lda negative
    bne @underflow
    lda dividend
    ora dividend+1
    ora dividend+2
    ora dividend+3
    ora dividend+4
    beq @underflow
    stz product
    jsr .loword(defender)
    rep #$20
    .a16
    lda $000a,y
    lsr
    lsr
    sta $00
    lda $000a,y
    sec
    sbc $00
    sta $02
    ; Grade four starts at max HP minus one quarter.
    ldx #4
    lda dividend
    sec
    sbc $02
    lda dividend+2
    sbc #0
    lda dividend+4
    sbc #0
    sep #$20
    .a8
    bcs @save
    dex
    ; Grade three starts at one eighth of max HP.
    rep #$20
    .a16
    lsr $00
    lda dividend
    sec
    sbc $00
    lda dividend+2
    sbc #0
    lda dividend+4
    sbc #0
    sep #$20
    .a8
    bcs @save
    dex
    bra @save
@underflow:
    ldx #0
    rep #$20
    .a16
    lda dividend
    sec
    sbc #20
    lda dividend+2
    sbc #0
    sep #$20
    .a8
    lda dividend+4
    sbc #0
    bcs @save
    inx
@save:
    stx result
    stx grade
    rep #$20
    .a16
    lda dividend+3
    beq @store
    lda #$ffff
    sta dividend
    sta dividend+2
@store:
    lda dividend
    sta $14cf
    sep #$20
    .a8
    lda dividend+2
    sta $14d1
    lda $0ea3
    and #$fe
    cmp #$38
    bne @adjust
    jsr .loword(defender)
    lda $0001,y
    jsr .loword(fighterType)
    cmp #15
    beq @skip
@adjust:
.assert * = $05b9d3, error, "damage size changed"
@skip = $05b9f8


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

; Reactions use the strength of the basic move. Other attacks use
; the chosen technique. Each bonus point adds two before doubling.
attackStrength:
    jsr .loword(attacker)
    lda flags
    bit #8
    bne @basic
    bit #2
    beq @chosen
@basic:
    jsl basicMove
    rep #$20
    .a16
    asl
    tay
    sep #$20
    .a8
    iny
    lda [$1a],y
    bra @bonus
@chosen:
    lda $001e,y
@bonus:
    clc
    adc $14d3
    adc $14d3
    pha
    jsr .loword(attacker)
    cpy #$1400
    bne @done
    lda $0001,y
    jsr .loword(fighterType)
    cmp #9
    bne @done
    lda $14ea
    and #$40
    beq @done
    pla
    asl
    pha
@done:
    pla
    rtl
.assert * = $05bbaf, error, "attack strength size changed"

basicMove:
    lda $0001,y
    jsl $038752
    lda #0
    xba
    lda [$1a]
    rtl
.assert * = $05bbbc, error, "basic move size changed"

; The defense penalty rounds each fraction down independently.
defenseStrength:
    bit effects
    bvc rawDefense
    jsl rawDefense
    pha
    jsr .loword(attacker)
    lda $0012,y
    cmp #$21
    bne @status
    pla
    lsr
    pha
@status:
    jsr $a93d
    lda $152d,x
    and #$0c
    beq @done
    pla
    lsr
    sta $17ff
    lsr
    clc
    adc $17ff
    pha
@done:
    pla
    rtl
rawDefense:
    jsr .loword(defender)
    lda $0017,y
    rtl
.assert * = $05bbf1, error, "defense strength size changed"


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
.scope Retreat
    xba
    lda #0
    xba
    tax
    lda f:$0d83d9,x
    bit random
    bvc selected
    lsr
    lsr
    lsr
    lsr
selected:
    and #15
    sta $0a
    ldy #$0e00
    stz $00
    stz $01
    stz $02
    lda #0
    xba
    lda $0a
    asl
    tax
    stz result
    jmp (.loword(checks),x)
checks:
    .addr stay, thirdRound, fourth, tenth, emptyKi, power, power, lostAlly, stay
thirdRound:
    lda $0c40
    cmp #3
    bcc :+
    inc result
:   rtl
fourth:
    lda #4
    bra compareHp
tenth:
    lda #10
compareHp:
    sta $4203
    rep #$20
    lda $000a,y
    sta $4202
    sep #$20
    .repeat 8
      nop
    .endrepeat
    rep #$20
    lda $0003,y
    sec
    sbc $4214
    sep #$20
    bcs :+
    jmp .loword(quarterChance)
:   rtl
emptyKi:
    lda $0005,y
    ora $0006,y
    bne :+
    inc result
:   rtl
power:
    ldx #0
scan:
    lda $0b00,x
    and #$40
    beq next
    lda $0a
    cmp #6
    beq comparePower
    lda $0b01,x
    jsr $b572
    cmp #15
    bne next
comparePower:
    lda $0b07,x
    sec
    sbc $0007,y
    lda $0b08,x
    sbc $0008,y
    lda $0b09,y
    sbc $0009,y
    bcc weaker
    lda $0a
    cmp #6
    beq quarterChance
    bra halfChance
next:
    jsr $96d7
    cpx #$0120
    bcc scan
weaker:
    rtl
lostAlly:
    ldy #$0e00
    jsl $05b663
    lda $0ea0
    cmp result
    bne halfChance
    stz result
    rtl
stay:
    rtl
quarterChance:
    lda random
    and #3
    bra decide
halfChance:
    stz result
    lda random
    and #1
decide:
    bne :+
    inc result
:   rtl
.assert * = $05bd3b, error, "retreat rules size changed"
.endscope

; Split a 24-bit amount into packed decimal pairs. The millions
; count accumulates in one byte, even when it exceeds nine.
; Gohan's reaction is evaluated once per round but consumed on his
; own turn. The high bits persist until the battle is reset.
gohanState = $14ea
gohanType = 9
fearMessage = $ee
powerMessage = $ef

; New encounter. Preserve starting enemy identities for experience,
; including holes in the five-slot formation.
.segment "RESET_BATTLE"
.org $059701
resetBattle:
    stz $15e8
    stz $14c1
    stz $14f3
    rep #$20
    .a16
    stz $14f4
    sep #$20
    .a8
    stz $14e8
    stz $01ee
    stz gohanState
    stz $14ed
    stz $14ee
    stz $1529
    stz $152a
    stz $14d2
    stz $15f1
    ldy #0
    tyx
@slot:
    lda enemies,y
    and #$40
    php
    lda #$ff
    plp
    beq @save
    lda enemies+1,y
@save:
    sta $17c1,x
    jsr .loword(nextSlot)
    inx
    cpx #5
    bcc @slot
    stz $153b
    stz $153c
    stz $1546
    stz $1551
    stz $14fd
    stz $1507
    stz $1517
    lda #$80
    sta $1480
    stz $1700
    rtl
.assert * = $059768, error, "battle reset size changed"

; A timer with only its active bit left expires at the round boundary.
.macro clearExpired roster, count
    .local scan, next
    ldy #0
scan:
    lda roster+25,y
    cmp #$80
    bne next
    lda #0
    sta roster+25,y
next:
    jsr .loword(nextSlot)
    cpy #count*32
    bcc scan
.endmacro
finishRound:
    clearExpired heroes,9
    clearExpired enemies,5
    ldy #0
@restore:
    lda $17c6,y
    sta $0140,y
    iny
    cpy #12
    bcc @restore
    ldy $17d3
    sty $33
    ldy $17d5
    sty $35
    stz $15e8
    ldy #$8000
    sty $0738
    lda #7
    sta $073a
    stz $071b
    jsl $0091bd
    lda #$82
    sta $24
    rtl
.assert * = $0597c9, error, "round boundary size changed"

.segment "GOHAN_CHECK"
.org $05ac26
checkGohan:
    lda gohanState
    and #$c0
    sta gohanState
    beq @find
@done:
    rts
@find:
    lda #gohanType
    jsr .loword(findHero)
    bne @done
    lda heroes+24,y
    bpl @done
    tyx
    lda heroes+2,x
    cmp #11
    bcc @power
    lda gohanState
    ora #$10
    sta gohanState
@power:
    rep #$20
    .a16
    lda heroes+7,x
    sta $17ea
    sep #$20
    .a8
    lda heroes+9,x
    sta $17ec
    lda #10
    sta $17ed
    stz $17ee
    jsl multiply24by16
    ldy #0
    lda $17f2
    ora $17f3
    bne @allies
@enemy:
    lda enemies,y
    and #$40
    beq @next
    rep #$20
    .a16
    lda enemies+7,y
    sec
    sbc $17ef
    sep #$20
    .a8
    lda enemies+9,y
    sbc $17f1
    bcs @outmatched
@next:
    jsr .loword(nextSlot)
    cpy #5*32
    bcc @enemy
    bra @allies
@outmatched:
    lda gohanState
    ora #1
    sta gohanState
@allies:
    ldy #0
    rep #$20
    .a16
@ally:
    lda heroes,y
    and #$40
    beq @advance
    lda heroes+3,y
    cmp #20
    bcs @advance
    asl
    sta $00
    asl
    asl
    bcs @advance
    adc $00
    bcs @advance
    cmp heroes+10,y
    bcc @danger
@advance:
    tya
    clc
    adc #32
    tay
    cpy #9*32
    bcc @ally
    sep #$20
    .a8
    rts
@danger:
    sep #$20
    lda gohanState
    ora #2
    sta gohanState
    rts
.assert * = $05acde, error, "Gohan check size changed"

; Only the guest in form $50 rolls this choice. Refusal can happen
; repeatedly. Only the other choices set the encounter latch.
vegetaChoice = $14eb
shieldType = $14ec
vegetaState = $14ed
vegetaType = 15
checkVegeta:
    stz vegetaChoice
    lda #vegetaType
    jsr .loword(findHero)
    bne @done
    lda heroes+1,y
    cmp #$50
    bne @done
    lda heroes+24,y
    bpl @done
    sty $08
    lda #0
    xba
    lda $4f
    and #7
    tax
    lda f:vegetaOptions,x
    sta vegetaChoice
    cmp #$80
    beq @refuse
    lda vegetaState
    bmi @done
    lda #$80
    sta vegetaState
    lda $4f
    and #3
    beq @done
    inc vegetaState
    rts
@refuse:
    ldy #heroes
    sty $00
    stz $02
    ldy #0
    jsl countTargets
    lda result
    cmp #2
    bcc @shield
    ldx $08
    lda #0
    sta heroes+24,x
@done:
    rts
@shield:
    lda #0
    xba
    lda random
    and #$60
    tay
    ldx $08
@scan:
    cpy $08
    beq @next
    lda heroes,y
    and #$40
    beq @next
    lda heroes+28,y
    cmp #11
    bcs @next
    lda heroes+1,y
    sta shieldType
    lda #$f0
    sta heroes+24,y
    rep #$20
    lda heroes+20,x
    sta heroes+20,y
    sep #$20
    lda heroes+22,x
    sta heroes+22,y
    lda heroes+26,x
    sta heroes+26,y
    lda #0
    sta heroes+24,x
    bra @announce
@next:
    jsr .loword(nextSlot)
    cpy #9*32
    bcc @scan
    ldy #0
    bra @scan
@announce:
    lda #$83
    sta vegetaChoice
    rts
.assert * = $05ad90, error, "Vegeta check size changed"

.segment "VEGETA_OPTIONS"
.org $05ad90
; No reference identified for the five bytes preceding the choices.
    .byte $0f
    .word $ffff,$ffff
vegetaOptions:
    .byte $80,$81,$82,$80,$81,$82,$80,$81

.segment "VEGETA_MESSAGE"
.org $0586c0
vegetaMessage:
    lda vegetaState
    cmp #$82
    bne @done
    inc vegetaState
    ldy $14e0
    bne @queue
    ldy #$ea
    sty $14e0
    bra @done
@queue:
    ldy #$ea
    jsl $0593a9
@done:
.assert * = $0586de, error, "Vegeta message size changed"
; Prepare the pair for the introduction.
    ldy #$1400
    jsr $b110
    ldy #$1440
    jsr $b110
    lda #15
    sta $1429
    sta $1469
    jsr $b045
    ldx #$1400
    jsr $c1c8
    sta $153b
    ldx #$1440
    jsr $c1c8
    sta $153c
    stz $ac
    inc $ab
    lda $1480
    cmp #$69
    php
    lda #$80
    plp
    beq :+
    sta $1480
:   sta $14a0
    rtl
.assert * = $05871d, error, "pair setup"

.segment "FIND_FIGHTER"
.org $05ae95
.macro findIdentity roster, count
    .local scan, advance, done
    sta $00
    ldy #0
scan:
    lda roster,y
    and #$40
    beq advance
    lda roster+1,y
    jsr .loword(fighterType)
    cmp $00
    beq done
advance:
    jsr .loword(nextSlot)
    cpy #count*32
    bcc scan
    lda #$ff
done:
    rts
.endmacro
findHero:
    findIdentity heroes,9
findEnemy:
    findIdentity enemies,5
.assert * = $05aed7, error, "fighter search size changed"

.segment "GOHAN_TURN"
.org $05860a
gohanTurn:
    lda flags
    and #1
    bne @attack
    lda $1401
    jsr .loword(fighterType)
    cmp #gohanType
    bne @attack
    lda gohanState
    cmp #$40
    bcs @attack
    and #3
    beq @attack
    lda gohanState
    and #$10
    bne @power
    lda gohanState
    ora #$80
    sta gohanState
    jsr .loword(clearEffects)
    ldy #fearMessage
    jsl $0593a9
    jmp $86de
@power:
    lda gohanState
    ora #$40
    sta gohanState
    ldy #powerMessage
    jsl $0593a9
@attack:
    jsl techniqueBonus
    lda result
    sta $14d3
    stz $14d4
.assert * = $05865d, error, "Gohan turn size changed"
; A paired attack needs both Burter and Jeice. Keep the same
; target when replacing the move and reload the selected strength.
.scope PairMove
    jsr $b6b2
    lda $0012,y
    beq targets
    cmp #$29
    bne technique
    lda #43
    jsr $aeb6
    bne replace
    lda #46
    jsr $aeb6
    beq technique
replace:
    ldy $14c5
    lda $0e18,y
    pha
    jsl $038ec8
    lda $0e18,y
    and #8
    sta $00
    pla
    ora $00
    sta $0e18,y
    lda $0e12,y
    cmp #$29
    bne :+
    lda #0
    sta $0e12,y
:   jsl $03911b
    rep #$20
    lda $0e12,y
    sta $1452
    lda $0e1d,y
    sta $145d
    sep #$20
    lda $1452
    beq targets
technique:
    lda effects
    ora #$40
    sta effects
targets:
    jsl $05aa12
.assert * = $0586c0, error, "pair technique fallback"
.endscope

.segment "CLEAR_EFFECTS"
.org $05871d
clearEffects:
    stz $1507
    stz $1517
    stz $1560
    stz $1568
    rts
.scope PrepareShot
    lda $ac
    inc $ac
    cmp #0
    bne second
    ldy $14e4
    cpy #$42
    bne :+
    lda #$fe
    sta $1420
:   jsl $1d8583
    lda $1420
    cmp #$fe
    bne :+
    lda #9
    sta $1420
:   rtl
second:
    cmp #1
    bne :+
    jml $1d859b
:   cmp #2
    beq :+
    jmp $8887
:   jsl $1d83ec
    jsl $1d83a9
    jsl $1d8453
    jsl $1d84e8
    jsr $9886
.assert * = $058772, error, "pair graphics"
.endscope

.segment "GOHAN_RESUME"
.org $058dae
    jsl $059488
    ldy $14e4
    cpy #powerMessage
    bne finishTurn
    lda #2
    sta $ab
    jmp $8887
finishTurn:
    jmp $9c57

; Return to the field after rewards. See return_to_field and
; remove_fallen_heroes for the corresponding party changes.
.segment "DECIMAL"
.org $06e835
.a8
.i16
.scope FieldReturn
finish:
    sep #$20
    stz $0c40
    stz $0c36
    stz $0c37
    stz $0c42
    stz $0c35
    stz $10c1
    stz $10c2
    stz $0726
    stz $0727
    stz $0ea1
    stz $01ee
    jsl checkGuest
    jsl refreshRatings
    ldx #0
@hero:
    lda $0b00,x
    and #$c7
    sta $0b00,x
    lda #0
    sta $0b19,x
    sta $0b12,x
    sta $0b13,x
    lda $0b01,x
    cmp #58
    bne @next
    lda #57
    sta $0b01,x
@next:
    jsl $008afc
    cpx #9*32
    bcc @hero

; Keep unspent cards and refill only the empty slots.
refill:
    ldy #0
@card:
    lda $0140,y
    and #$df
    sta $0140,y
    bpl @next
    lda #0
    sta $0140,y
    jsl $01c257
    lda $12
    sta $0145,y
    rep #$20
    lda $10
    sta $0143,y
    sep #$20
@next:
    jsl $008b07
    cpy #5*6
    bcc @card
    ldx #0
@enemy:
    lda #0
    sta $0e19,x
    sta $0e12,x
    sta $0e13,x
    jsl $008afc
    cpx #5*32
    bcc @enemy
    ldx #0
@guest:
    lda $0b01,x
    cmp #74
    bne @skip
    lda #0
    sta $0b00,x
    bra @fallen
@skip:
    jsl $008afc
    cpx #9*32
    bcc @guest
@fallen:
    jsl removeFallen
    rtl

refreshRatings:
    ldy #0
@next:
    lda $0b00,y
    and #$40
    beq @advance
    lda $0b01,y
    sta $4202
    lda #14
    sta $4203
    xba
    xba
    nop
    ldx $4216
    lda $02b21d,x
    sta $0b17,y
    lda $02b214,x
    sta $0b1b,y
    lda $0b01,y
    cmp #84
    beq @cargo
    phy
    jsl $008a28
    jsl $008b07
    .repeat 4
        iny
    .endrepeat
    lda [$00],y
    sta $0b0e,x
    ply
@advance:
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl
@cargo:
    lda #1
    sta $0b0e,y
    bra @advance

checkGuest:
    lda $0d9b
    and #$40
    beq @done
    stz $0d9b
    lda $01a0
    cmp #9
    bne @done
    lda $0170
    and #8
    beq @done
    lda $01bb
    cmp #8
    bcc @done
    ldy #8*32
    jsl $03bb46
@done:
    rtl
.assert * = $06e969, error, "field return length"
.endscope
.org $06e969
.macro extractPlace place, dest, high
    .local again, done
again:
    lda $00
    sec
    sbc #<place
    sta $07
    lda $01
    sbc #>place
    .if place >= 10000
        sta $08
        lda $02
        sbc #^place
        bcc done
        sta $02
        lda $07
        sta $00
        lda $08
        sta $01
    .else
        bcc done
        sta $01
        lda $07
        sta $00
    .endif
    .if high
        lda dest
        clc
        adc #$10
        sta dest
    .else
        inc dest
    .endif
    bne again
done:
.endmacro

packAmount:
    sep #$20
    stz $03
    stz $04
    stz $05
    stz $06
    extractPlace 1000000, $06, 0
    extractPlace 100000, $05, 1
    extractPlace 10000, $05, 0
    extractPlace 1000, $04, 1
    extractPlace 100, $04, 0
@tens:
    lda $00
    sec
    sbc #10
    bcc @units
    sta $00
    lda $03
    clc
    adc #$10
    sta $03
    bne @tens
@units:
    lda $03
    ora $00
    sta $03
    rtl

.assert * = $06ea27, error, "decimal conversion size changed"
amountGlyphs:
    .repeat 4, pair
        stz $0d73-2*pair
        stz $0d72-2*pair
        lda $06-pair
        and #$f0
        .repeat 4
            asl
            rol $0d73-2*pair
        .endrepeat
        lda $0d73-2*pair
        ora #$80
        sta $0d73-2*pair
        lda $06-pair
        and #$0f
        ora #$80
        sta $0d72-2*pair
    .endrepeat
    rtl
.assert * = $06ead4, error, "amount glyph size changed"

.segment "BATTLE_MATH"
.org $1c8000
; Scroll layers three and four for the battle camera.
scrollBattle:
    sep #$20
    rep #$10
    ldx #4
    ldy #8
@layer:
    lda $17d7,y
    sta $210d,x
    lda $17d8,y
    sta $210d,x
    lda $17d9,y
    sta $210e,x
    lda $17da,y
    sta $210e,x
    .repeat 4
        iny
    .endrepeat
    inx
    inx
    cpx #8
    bcc @layer
    rtl
resetScroll:
    ldx #15
@clear:
    stz $17d7,x
    dex
    bpl @clear
    stz a:$33
    stz a:$34
    stz a:$35
    stz a:$36
    rtl

; Reverse the decimal digits into the first text insert, skipping
; leading zeroes but retaining a single zero for an empty amount.
formatAmount:
    jsl packAmount
    jsl amountGlyphs
    ldx #7
@skip:
    lda $0d6c,x
    cmp #$80
    bne @first
    dex
    bne @skip
@first:
    ldy #0
@digit:
    lda $0d6c,x
    sta $1610,y
    iny
    dex
    bpl @digit
    lda #$ff
    sta $1610,y
    rtl

; Multiply the three power bytes by the two factor bytes. The SNES
; hardware returns each partial product after eight cycles.
.macro multiplyBytes powerByte, factorByte
    lda dividend+powerByte
    sta $4202
    lda dividend+3+factorByte
    sta $4203
    .repeat 4
        nop
    .endrepeat
    rep #$20
    .a16
    lda $4216
.endmacro

.assert * = $1c806c, error, "battle display size changed"
multiply24by16:
    stz product+4
    multiplyBytes 0,0
    sta product
    sep #$20
    .a8
    multiplyBytes 1,1
    sta product+2
    sep #$20
    .a8
    multiplyBytes 2,1
    clc
    adc product+3
    sta product+3
    sep #$20
    .a8
    .repeat 2, i
        multiplyBytes 1-i,i
        clc
        adc product+1
        sta product+1
        lda product+3
        adc #0
        sta product+3
        sep #$20
        .a8
    .endrepeat
    multiplyBytes 2,0
    clc
    adc product+2
    sta product+2
    sep #$20
    .a8
    lda product+4
    adc #0
    sta product+4
    rtl

; Shift the dividend into the remainder one bit at a time. A successful
; subtraction sets the new quotient bit. A zero divisor sets every bit.
remainder = $17f4
trial = $17fa
.assert * = $1c8136, error, "power product size changed"
divide40:
    rep #$20
    .a16
    stz remainder
    stz remainder+2
    stz remainder+4
    sep #$20
    .a8
    ldy #40
@bit:
    asl dividend
    rep #$20
    .a16
    rol dividend+1
    rol dividend+3
    rol remainder
    rol remainder+2
    rol remainder+4
    lda remainder
    sec
    sbc product
    sta trial
    lda remainder+2
    sbc product+2
    sta trial+2
    sep #$20
    .a8
    lda remainder+4
    sbc product+4
    bcc @next
    sta remainder+4
    rep #$20
    .a16
    lda trial
    sta remainder
    lda trial+2
    sta remainder+2
    sep #$20
    .a8
    inc dividend
@next:
    dey
    bne @bit
    rtl
.assert * = $1c8191, error, "damage division size changed"

; Each command starts at zero spent. At seven it can still defend
; but drops out of the initiative scan. $00 defaults to seven.
.segment "ACTION_COST"
.org $059f07
actionRates = $0d8269
actionCosts = $05a03e
finishAction:
    jsr .loword(attacker)
    lda $0019,y
    bmi @apply
    lda effects
    and #$0d
    bne @apply
    cpy #$1400
    bne @profile
    lda $1401
    jsr .loword(fighterType)
    cmp #vegetaType
    bne @gohan
    lda vegetaChoice
    cmp #$81
    beq @apply
    lda #$40
    sta $00
    bra @apply
@gohan:
    cmp #gohanType
    bne @profile
    lda gohanState
    bit #$10
    beq @profile
    and #3
    beq @profile
    lda #$30
    sta $00
    bra @apply
@profile:
    jsr .loword(attacker)
    lda #0
    xba
    lda $0001,y
    lsr
    tax
    lda f:actionRates,x
    bcs @odd
    lsr
    lsr
    lsr
    lsr
@odd:
    and #15
    asl
    asl
    sta $00
    lda random
    and #3
    ora $00
    tax
    lda f:actionCosts,x
    sta $00
@apply:
    lda flags
    and #1
    bne @enemy
    ldy heroOffset
    lda heroes+24,y
    jsl spendAction
    sta heroes+24,y
    and #$70
    cmp #$70
    bne @heroDraw
    jmp .loword(@done)
@heroDraw:
    jsr .loword(repeatHero)
    jmp .loword(@done)
@enemy:
    ldy enemyOffset
    lda enemies+24,y
    jsl spendAction
    sta enemies+24,y
    and #$70
    cmp #$70
    beq @done
    jsr .loword(repeatEnemy)
@done:
.assert * = $059fa8, error, "action cost size changed"

.segment "SPEND_ACTION"
.org $05a02a
spendAction:
    sta $01
    and #$70
    clc
    adc $00
    bpl @store
    lda #$70
@store:
    sta $00
    lda $01
    and #$8f
    ora $00
    rtl
.assert * = $05a03e, error, "command update size changed"

.segment "REPEAT_ACTION"
.org $05a056
.macro repeatAction roster, cycle, plan
    .local group, target, resolve
    lda roster+1,y
    jsl $0594a1
    lda $00
    sta roster+20,y
    lda $01
    sta roster+21,y
    lda $02
    sta roster+22,y
    pha
    stz $00
    cmp #7
    beq group
    cmp roster+27,y
    bne target
group:
    lda #8
    sta $00
target:
    lda roster+24,y
    and #$f0
    ora $00
    ora #7
    sta roster+24,y
    lda roster,y
    and #$ef
    sta roster,y
    lda #0
    sta roster+18,y
    pla
    cmp #5
    bne resolve
    rep #$20
    lda roster+5,y
    sta $1e
    sep #$20
    lda roster+1,y
    jsl $0387d6
    bcc resolve
    lda roster+24,y
    pha
    jsl cycle
    lda roster+24,y
    and #8
    sta $00
    pla
    ora $00
    sta roster+24,y
resolve:
    jsl plan
    rts
.endmacro
repeatHero:
    repeatAction heroes, $038e7b, $0390c8
repeatEnemy:
    repeatAction enemies, $038ec8, $03911b
.assert * = $05a136, error, "repeat action size changed"

.endscope

; $05:93A9 prepares the battle text window and its three insertions.
.segment "BATTLE_MESSAGE"
; The two five-byte Ki tables immediately before this routine
; are emitted by build.c from the portable exercise rules.
.org $059370
loadGuest:
    lda $01d6
    bpl @absent
    lda $01e7
    and #2
    beq @absent
    ldx #15
@copy:
    lda $1d9522,x
    sta $1480,x
    dex
    bpl @copy
    ldy #$1460
    jsr $c07b
@absent:
    rts

    rtl
.assert * = $059391, error, "guest setup size changed"
.a8
.i16
.scope BattleMessage
init:
    ldy #$d79e
    sty $0738
    lda #7
    sta $073a
    ldy #$d001
    sty $14e2
    ldy #$ffff
    sty $14e6
    rts
show:
    sty $14e4
    rep #$20
.a16
    lda #5
    sta $10
    ldx #$05ce
@row:
    lda #17
    sta $12
@tile:
    lda #1
    sta $7e3000,x
    inx
    inx
    dec $12
    bpl @tile
    txa
    clc
    adc #28
    tax
    dec $10
    bpl @row
    sep #$20
.a8
; A borrowed body keeps its occupant's name only for the affected slot.
names:
    lda $15f1
    cmp #2
    bne @ally
    ldy $14c3
    cpy $15f2
    bne @ally
    lda $15f6
    bra @saveAlly
@ally:
    lda $1401
@saveAlly:
    sta $1640
    lda $15f1
    cmp #2
    bne @ordinary
    ldy $14c5
    cpy $15f4
    bne @ordinary
    lda $15f7
    bra @saveEnemy
@ordinary:
    lda $14ee
    bne @enemy
    lda $145c
    cmp #5
    beq @saveEnemy
@enemy:
    lda $1441
@saveEnemy:
    sta $1642
    lda $14c2
    and #1
    beq @move
    lda $1640
    pha
    lda $1642
    sta $1640
    pla
    sta $1642
@move:
    jsr $b6b2
    lda $0012,y
    sta $1644
    lda #$80
    sta $1641
    sta $1643
    lda #$20
    sta $1645
    ldy $14e4
    cpy #$011e
    bne @print
; Line 286 takes up to two names from the defeat mask.
    lda $14d2
    sta $10
    ldx #0
@first:
    lsr $10
    bcs @found
    inx
    bra @first
@found:
    lda $05aa0b,x
    sta $1640
    jsr .loword(consume)
    inx
@second:
    lsr $10
    bcs @pair
    beq @single
    inx
    bra @second
@pair:
    lda $05aa0b,x
    sta $1642
    jsr .loword(consume)
    bra @print
@single:
    lda #$52
    sta $1642
@print:
    ldy #60
    sty $0726
    ldy #0
    jml $0089ac
wait:
    lda $071b
    beq @done
    pla
    pla
    pla
@done:
    rtl
consume:
    phx
    jsr $a9f4
    lda $00
    eor #$ff
    and $14d2
    sta $14d2
    plx
    rts
.assert * = $0594a1, error, "battle message size changed"
.endscope

; $05:94A1. See draw_enemy_card in src/engine/battle.c. The first
; stream picks attack and also drives the special suit rules.
.org $0594a1
.scope DealOpponentCard
deal:
    phx
    pha
    pha
    lda #0
    xba
    pla
    asl
    tax
    rep #$20
.a16
    lda $0d829e,x
    sta $03
    sep #$20
.a8
    pla
    sta $4202
    lda #14
    sta $4203
    nop
    nop
    nop
    nop
    ldx $4216
    lda $02b214,x
    sta $05
    stz $00
    stz $01
    stz $02
    lda $03
    and #$f0
    bne @attack
    lda $03
    and #15
    sta $02
    lda $04
    and #$f0
    asl
    sta $00
    lda $04
    and #15
    asl
    asl
    asl
    asl
    asl
    sta $01
@attack:
    jsl $0082a3
    lda #0
    xba
    lda $2f
    and #31
    ora $00
    tax
    lda $1d8cd0,x
    sta $00
    jsl $0082b5
    lda #0
    xba
    lda $31
    and #31
    ora $01
    tax
    lda $1d8cd0,x
    sta $01
@suit:
    jsl $0082b5
    lda #0
    xba
    lda $31
    and #15
    tax
    lda $1d8d70,x
    sta $03
    lda $02
    beq @random
    cmp #3
    bcs @school
    cmp #1
    bne @five
    lda $2f
    bmi @random
@five:
    lda $2f
    and #3
    cmp $02
    bcs @random
    lda #5
    bra @save
@school:
    lda $02
    cmp #3
    bne @favor
    lda $03
    cmp $05
    beq @suit
@random:
    lda $03
    bra @save
@favor:
    lda $2f
    bmi @own
    lda $02
    cmp #5
    bne @random
    lda #2
    sta $02
    bra @five
@own:
    lda $05
@save:
    sta $02
    plx
    rtl
.assert * = $05956a, error, "opponent card size changed"
; Step through fighters and poses using the two input bytes.
; This routine fixes the drawing origin at (192,112).
previewPose:
    stz $0800
    lda $47
    bit #$80
    beq @previous
    inc $1420
    lda #$80
    sta $1421
@previous:
    lda $48
    bit #$80
    beq @nextPose
    dec $1420
    lda #$80
    sta $1421
@nextPose:
    lda $47
    bit #$40
    beq @previousPose
    lda $1421
    inc
    ora #$80
    sta $1421
@previousPose:
    lda $48
    bit #$40
    beq @draw
    lda $1421
    dec
    cmp #$ff
    beq @draw
    ora #$80
    sta $1421
@draw:
    ldx #2
    stx $1422
    ldx #192
    stx $1424
    ldx #112
    stx $1426
    ldy #$1400
    jsr $c07b
    ldx #0
    jmp $9aff
.assert * = $0595c9, error, "pose preview size"
.endscope

; $1D:8C33. Award the experience of the original formation member
; even if Body Change has replaced its current type.
.segment "DEFEAT_EXPERIENCE"
.org $1d8c33
.a8
.i16
creditDefeat:
    rep #$20
.a16
    lda $14c5
    lsr
    lsr
    lsr
    lsr
    lsr
    tax
    lda $1d17c1,x
    and #$00ff
    asl
    sta $00
    asl
    asl
    asl
    sec
    sbc $00
    tax
    lda $02b21f,x
    clc
    adc $14f3
    sta $14f3
    sep #$20
.a8
    lda $02b221,x
    adc $14f5
    sta $14f5
    rtl
.assert * = $1d8c67, error, "experience size changed"

; The final Frieza battle tests the acting fighter before replacing
; the selected attack with the Super Saiyan sequence.
.segment "AWAKEN_CHECK"
.org $058772
.a8
.i16
.scope Awakening
check:
    lda $0ea3
    cmp #86
    beq @actor
    cmp #110
    bne @ordinary
@actor:
    jsr $b6b2
    lda $0001,y
    jsr $b572
    cmp #0
    bne @ordinary
    lda $001b,y
    cmp #6
    beq @ordinary
    lda $0002,y
    cmp #47
    bcc @ordinary
    lda $14d2
    beq @ordinary
    lda #104
    jsr $c98f
    stz $1429
    jsr $ca07
    stz $0c37
    stz $0c36
    stz $01ee
    lda #26
    sta $ab
    stz $ac
    rtl
@ordinary:
.assert * = $0587b8, error, "awakening check size changed"
; A lone survivor in group 78 uses the story exit. Otherwise
; dispatch the message already chosen before the pair was loaded.
.scope SpecialMessage
    lda $0ea3
    cmp #78
    bne ordinary
    lda $0ea0
    cmp #1
    bne ordinary
    stz $14c2
    ldy #$f0
    sty $14e4
    lda #4
    sta $b6
    lda #$19
    jsr $c98f
    jsr $ca07
    ldy #$ac
    sty $17e5
    lda #$18
    sta $b0
    lda #$0c
    jmp .loword(queue)
ordinary:
    ldy $14e4
    cpy #$ee
    beq gohan
    cpy #$ef
    bne retreat
gohan:
    lda #3
    sta $b6
    lda #$12
    bra queue
retreat:
    cpy #94
    bne disabled
    lda #4
    sta $b6
    ldy #0
    sty $17df
    stz $b0
    lda #$16
    jsr $c98f
    jsr $ca07
    lda #$0c
    bra queue
disabled:
    cpy #$55
    bne struggle
    lda $14c7
    ora #8
    sta $14c7
    jsr $b11d
    jsr $ca07
    lda #$15
    jsr $c98f
    lda #$14
    bra queue
struggle:
    cpy #$45
    bne grab
    lda $14c7
    ora #8
    sta $14c7
    jsr $b11d
    jsr $ca07
    lda #$17
    jsr $c98f
    lda #$17
    sta $ab
    stz $ac
    rtl
grab:
    cpy #$42
    bne vegeta
    lda #$5c
    jsr $c98f
    jsr $ca07
    stz $b0
    ldy #$1400
    jsr $c07b
    lda #$18
    bra queue
vegeta:
    cpy #$ea
    bne normal
    lda #3
    sta $b6
    lda #$15
queue:
    sta $ab
    stz $ac
    ldy $14e4
    jsl $0593a9
normal:
    rtl

.assert * = $058887, error, "special message dispatch"
.endscope

.segment "AWAKEN_TURN"
.org $0592a4
sceneTurn:
    ldy #$1400
    jsl $05ca10
    ldy #$1440
    jsl $05ca10
    jsl $05dfe3
    jsr $c6c7
    jsr $c782
    jsr $c893
    jsr $c8a0
    jsl $059768
    jmp $985f
.assert * = $0592c9, error, "script frame size changed"
turn:
    ldy #$1400
    jsl $05ca10
    ldy #$1440
    jsl $05ca10
    jsl $05dfe3
    lda #0
    jsr .loword(apply)
    lda #0
    jsr $ae95
    lda $0b18,y
    ora #$70
    sta $0b18,y
    stz $153b
    lda #5
    sta $b6
    stz $ac
    lda #1
    sta $ab
    rtl
.assert * = $0592fb, error, "awakening turn size changed"
; Finish both actor scripts before using their result.
finishTarget:
    ldy #$1400
    jsl $05ca10
    ldy #$1440
    jsl $05ca10
    jsl $05dfe3
    lda #1
    jsr $ae95
    jmp $91f1
finishExercise:
    ldy #$1400
    jsl $05ca10
    ldy #$1440
    jsl $05ca10
    jsl $05dfe3
    ldy $14e4
    cpy #197
    beq @leave
    dec $01e4
    jsr .loword(kiTier)
    lda $059366,x
    clc
    adc $0b0c
    sta $0b0c
    lda $0b0d
    adc #0
    sta $0b0d
@leave:
    jmp $97c9
kiTier:
    lda $14cc
    ldx #0
    cmp #9
    bcc @done
    inx
    cmp #21
    bcc @done
    inx
    cmp #35
    bcc @done
    inx
    cmp #49
    bcc @done
    inx
@done:
    rts
.assert * = $059366, error, "Ki result size changed"


.segment "AWAKEN_APPLY"
.org $05c45f
apply:
    cmp #0
    bne @done
    jsl transform
@done:
    rts
.assert * = $05c468, error, "awakening dispatch size changed"


.scope Scripted
start:
    lda $01d6
    and #$60
    cmp #$60
    bne @story
    jmp $c95b
@story:
    lda $15e8
    cmp #16
    bcc @done
    sta $14c1
    stz $15e8
    cmp #26
    beq @done
    cmp #27
    beq @done
    jsl $05974a
    jsr .loword(dispatch)
@done:
    rts
dispatch:
    jsr .loword(resetDisplay)
    lda #0
    xba
    lda $14c1
    sec
    sbc #16
    asl
    tax
    jmp (.loword(scenes),x)
scenes:
    .word .loword(tien), .loword(opening), .loword(dende), .loword(zarbon)
    .word .loword(goku), .loword(counter), .loword(vegeta), .loword(nappa)
    .word .loword(cancel), .loword(nail), .loword(cancel), .loword(cancel)
    .word .loword(piccolo), .loword(piccoloAgain), .loword(selected)
resetDisplay:
    stz $ac
    stz $2106
    stz $2123
    stz $2124
    stz $2125
    lda #$ff
    sta $2126
    sta $2128
    lda #15
    sta $29
    ldy #0
    sty $33
    sty $35
    rts
cancel:
    jsl $05985f
    stz $0716
    lda $24
    ora #$80
    sta $24
    ply
    ply
    rtl
tien:
    lda #1
    sta $17d2
    jsl $0598c8
    stz $14c2
    stz $0716
    lda #$63
    jsr .loword(pair)
    lda #11
    sta $1401
    inc
    sta $1441
    jsr $b045
    jsr $9886
    jsr $ca07
    rts
opening:
    lda #1
    sta $14c2
    sta $14fc
    lda #$60
    bra pair
; Each scene starts with the same two records before any substitutions.
pair:
    jsr $c98f
    stz $b0
    lda #2
    sta $14e8
    lda #3
    sta $14cc
    sta $14cd
    lda #25
    sta $ab
    ldy #$1400
    jsr $b110
    ldy #$1440
    jsr $b110
    lda #$c0
    sta $1400
    sta $1440
    lda #35
    sta $1401
    lda #27
    sta $1441
    sta $145c
    jsr $b045
    jsr $ca07
    rts
dende:
    lda #1
    sta $14c2
    sta $14fc
    lda #$64
    jsr .loword(pair)
    lda #9
    sta $1401
    jsr $b045
    jsr $ca07
    lda #97
    sta $1480
    ldy #$010a
    sty $1482
    ldy #64
    sty $1484
    ldy #104
    sty $1486
    stz $1489
    ldy #$1460
    jsr $c07b
    rts
zarbon:
    stz $17d2
    jsl $0598c8
    stz $0716
    lda #$1f
    jsr .loword(pair)
    lda #15
    sta $1401
    lda #30
    sta $1441
    sta $145c
    jsr $b045
    jsr $9886
    stz $14e8
    lda #1
    sta $14c2
    ldy #0
    jsl $0593a9
    rts
goku:
    stz $14c2
    lda #1
    sta $14fc
    lda #$62
    jsr .loword(pair)
    stz $1401
    jsr $b045
    jsr $ca07
    rts
counter:
    lda #1
    sta $14c2
    sta $14fc
    lda #$61
    jmp .loword(pair)
vegeta:
    stz $17d2
    jsl $0598c8
    stz $0716
    lda #$1b
    jsr .loword(pair)
    lda #9
    sta $1401
    lda #15
    sta $1441
    sta $145c
    jsr $b045
    jsr $9886
    stz $14c2
    rts
nappa:
    stz $17d2
    jsl $0598c8
    stz $0716
    lda #$1f
    jsr .loword(pair)
    ldy #0
@next:
    lda $0b00,y
    cmp #$c0
    bcs @found
    jsr $96e2
    bra @next
@found:
    lda $0b01,y
    sta $1401
    lda #14
    sta $1441
    sta $145c
    jsr $b045
    jsr $9886
    stz $14e8
    lda #1
    sta $14c2
    ldy #0
    jsl $0593a9
    rts
nail:
    stz $17d2
    jsl $0598c8
    stz $0716
    lda #$1a
    jsr .loword(pair)
    lda #34
    sta $1401
    lda #53
    sta $1441
    sta $145c
    jsr $b045
    jsr $9886
    jsr $ca07
    stz $14c2
    rts
piccolo:
    stz $0716
    lda #$67
piccoloPair:
    jsr .loword(pair)
    lda #1
    sta $1401
    sta $14fc
    stz $14c2
    jsr $b045
    jsr $ca07
    rts
piccoloAgain:
    stz $0716
    lda #$6a
    bra piccoloPair
selected:
    stz $14c2
    lda $14e8
    sta $14e9
    lda #1
    sta $14fc
    lda #$6c
    jsr .loword(pair)
    jsr $c91d
    lda $0b01,y
    sta $1401
    jsr $b045
    jsr $ca07
    rts
.assert * = $05c6c7, error, "scene setup size changed"

; Invoked by the frame handler with a return address on the stack.
; PLY discards that address when a new action takes over the frame.
zarbonStep:
    lda $14c1
    cmp #19
    beq @run
    rts
@run:
    lda #0
    xba
    lda $ac
    asl
    tax
    jmp (.loword(zarbonSteps),x)
zarbonSteps:
    .word .loword(firstHit), .loword(reply), .loword(pause), .loword(switchSides)
    .word .loword(retaliate), .loword(waitAgain), .loword(turnBack), .loword(finish), .loword(done)
firstHit:
    lda #2
    sta $b6
    ply
    jsl $059488
    lda #4
    jsr .loword(action)
    stz $14cc
    inc $ac
    rtl
reply:
    lda #3
    sta $b6
    ldy #4
    jsl $0593a9
    inc $ac
    ply
    rtl
pause:
    ply
    jsl $059488
    lda #$1f
    jsr .loword(action)
    inc $ac
    rtl
switchSides:
    lda #2
    sta $b6
    stz $14c2
    ldy #0
    jsl $0593a9
    inc $ac
    ply
    rtl
retaliate:
    ply
    jsl $059488
    lda #8
    jsr .loword(action)
    lda #4
    sta $14cc
    sta $14cd
    inc $ac
    rtl
waitAgain:
    lda #$1f
    jsr .loword(action)
    stz $b0
    inc $ac
    ply
    rtl
turnBack:
    lda #$65
    jsr .loword(action)
    lda #1
    sta $14c2
    inc $ac
    ply
    rtl
finish:
    lda #$80
    sta $14fc
    lda #1
    sta $17d2
    lda #$66
    jsr .loword(action)
    jsr $ca07
    stz $b0
    lda #1
    sta $14c2
    inc $ac
    ply
    rtl
done:
    rts
action:
    jsr $c98f
    jsr $b045
    jmp $9886

nappaStep:
    lda $14c1
    cmp #23
    beq @run
    rts
@run:
    lda #0
    xba
    lda $ac
    asl
    tax
    jmp (.loword(nappaSteps),x)
nappaSteps:
    .word .loword(hit1), .loword(response), .loword(recover), .loword(hero2)
    .word .loword(hit2), .loword(response), .loword(recover), .loword(hero3)
    .word .loword(hit3), .loword(response), .loword(recover), .loword(hero4)
    .word .loword(hit4), .loword(response), .loword(last)
hero2:
    lda #2
    bra find
hero3:
    lda #3
    bra find
hero4:
    lda #4
find:
    sta $00
    stz $10
    ldy #0
@scan:
    lda $0b00,y
    cmp #$c0
    bcs @active
@advance:
    jsr $96e2
    cpy #$0120
    bcc @scan
    rts
@active:
    inc $10
    lda $10
    cmp $00
    bne @advance
    lda $0b01,y
    sta $1401
    lda #0
    sta $1429
    jsr $b045
    jsr $9886
    stz $b0
    jsl $1d8583
    lda #$80
    sta $14fc
    lda #2
    sta $b6
    ldy #0
    jsl $0593a9
    inc $ac
    ply
    rtl
hit1:
    lda #2
    sta $14c7
    ldx #0
    bra strike
hit2:
    ldx #1
    bra strike
hit3:
    ldx #2
    bra strike
hit4:
    ldx #3
strike:
    lda #2
    sta $b6
    phx
    jsr $9886
    plx
    ply
    ldy $0726
    cpy #1
    beq @ready
    jsl $059488
@ready:
    ldy #$ffff
    sty $0726
    lda f:attacks,x
    jsr .loword(action)
    lda $b7
    cmp #$20
    bcc @score
    jsr $ca07
@score:
    jsr .loword(setDamage)
    inc $ac
    rtl
attacks:
    .byte $22,$05,$0a,$3b
response:
    lda #$8f
    sta $1429
    lda #3
    sta $b6
    ldy #2
    jsl $0593a9
    inc $ac
    ply
    rtl
recover:
    ply
    jsl $059488
    lda #$1f
    jsr .loword(action)
    jsr $ca07
    stz $b0
    inc $ac
    rtl
last:
    ply
    jsl $059488
    phy
    rts
setDamage:
    lda #3
    sta $14d3
    inc
    sta $14cc
    sta $14cd
    ldy #$ffff
    sty $14cf
    rts

piccoloStep:
    lda $14c1
    cmp #28
    beq @run
    rts
@run:
    lda #1
    jmp .loword(apply)

; A queued recovery can grant a level to up to three party members.
levelStep:
    lda $14c1
    cmp #30
    beq @run
    rts
@run:
    lda #0
    xba
    lda $ac
    asl
    tax
    jmp (.loword(levelSteps),x)
levelSteps:
    .word .loword(award), .loword(next), .loword(endLevels), .loword(repeat)
award:
    ply
    inc $ac
    jsr $c91d
    lda #$ff
    sta $0d92,x
    lda #47
    sta $00
    lda $0b01,y
    jsr $b572
    cmp #9
    bne @check
    inc $00
@check:
    lda $0b02,y
    cmp $00
    bcs @cap
    tyx
    jsr $c93a
    lda $0b02,x
    sta $00
    stz $01
    stz $02
    jsl $1c8044
    ldy #101
    jmp $93a9
@cap:
    rtl
next:
    ply
    jsl $059488
    inc $ac
    jsr $c91d
    bcs emptySelection
    lda $0b01,y
    sta $1401
    lda #$1f
playLevel:
    jsr .loword(action)
    jsr $ca07
    stz $b0
    inc $ac
emptySelection:
    rtl
endLevels:
    rts
repeat:
    ply
    lda #$ff
    sta $ac
    lda #$6c
    bra playLevel
.assert * = $05c91d, error, "scripted sequence size changed"

.endscope

.segment "AWAKEN_STATS"
.org $038683
transform:
    lda #0
    jsl $03f021
    bcs @done
    lda $0b02,y
    cmp #47
    bcc @done
    lda $0ea3
    cmp #86
    bne @done
    lda $01bb
    cmp $0d9a
    bcc @change
    ldy #0
    stz $00
@count:
    lda $0b00,y
    cmp #$c0
    bcc @next
    inc $00
@next:
    jsl $008af1
    cpy #$0120
    bcc @count
    lda $00
    cmp $0d9a
    bcs @done
@change:
    lda #0
    jsl Growth::enterForm
    lda #6
    sta $0b1b,y
    lda $0b09,y
    sta $7e4c02
    rep #$20
.a16
    lda $0b07,y
    sta $7e4c00
    sep #$20
.a8
    lda $0b00,y
    and #$d9
    sta $0b00,y
    stz $0c36
    stz $0c37
@done:
    rtl
.assert * = $0386eb, error, "awakening stats size changed"
.endscope

; $05:D531. Change pose only when needed, then hold the script
; cursor until the frame counter reaches the command duration.
.segment "POSE_TIMER"
.org $05d531
.a8
.i16
.scope PoseTimer
hold:
    ldy $20
    lda $05
    cmp #37
    bne @compare
    lda $001b,y
    cmp #6
    php
    lda #37
    plp
    bne @compare
    lda #39
@compare:
    cmp $0021,y
    beq @tick
    ora #$80
    sta $0021,y
@tick:
    jsr .loword(elapsed)
    bcs @advance
    rts
@advance:
    lda #2
    jmp $dd51
wait:
    jsr .loword(elapsed)
    bcs @advance
    rts
@advance:
    lda #1
    jmp $dd51
elapsed:
    ldy $20
    lda $002b,y
    inc
    sta $002b,y
    cmp $04
    rts
.assert * = $05d572, error, "pose timer size changed"

.scope Travel
; Convert the speed operand from sixteenths to 1/256 pixel units.
.macro travelSpeed shifts
    lda #0
    xba
    lda $04
    rep #$20
    .repeat shifts
    asl
    .endrepeat
    tax
    sep #$20
.endmacro
.macro verticalStep routine
    ldx #256
    jsr $dff3
    jsr routine
.endmacro
.macro distanceMoved
    lda $002b,y
    inc
    sta $002b,y
    sta $02
    rep #$20
    lda $14c9
    sta $00
    sep #$20
    jsl $0086fc
    lda $02
.endmacro
riseRight:
    verticalStep $ddb7
    ldy $20
    travelSpeed 4
    jsr $dff3
    jsr $dd69
    distanceMoved
    bne @end
    lda $05
    cmp $01
    beq @end
    bcc @end
    rts
@end:
    lda #2
    jmp $dd51
fall:
    travelSpeed 4
    jsr $dff3
    jsr $dd9d
; Basic attacks can finish early when the fighter reaches the ground.
    lda $b7
    cmp #$20
    bcs @time
    rep #$20
    .a16
    lda $17e5
    cmp #296
    bcc @time
    lda $0026,y
    bmi @time
    lda #112
    cmp $0026,y
    bcs @check
    sta $0026,y
@check:
    sep #$20
    bcc @end
@time:
    sep #$20
    .a8
    jmp .loword(measure)
@end:
    lda #2
    jmp $dd51
liftGuest:
    jsr .loword(rise)
    rep #$20
    .a16
    ldy $20
    lda $0026,y
    clc
    adc #8
    sta $1486
    sep #$20
    .a8
    rts
rise:
    travelSpeed 4
    jsr $dff3
    jsr $ddb7
    jmp .loword(measure)
riseBackFast:
    travelSpeed 4
    jmp .loword(upBack)
fallBackFast:
    travelSpeed 4
    bra downBack
fallLeft:
    travelSpeed 3
    jsr $dff3
    jsr $dd9d
    ldy $20
    lda #$40
    jmp .loword(horizontal)
fallBackHalf:
    travelSpeed 3
    jsr $dff3
    jsr $dd9d
    bra backward
fallBack:
    verticalStep $dd9d
    bra backward
groundBack:
    lda $17d2
    lsr
    bcs riseBack
    ldx #256
downBack:
    jsr $dff3
    jsr $dd9d
    lda #112
    cmp $0026,y
    bcs backward
    sta $0026,y
    bra backward
reflectBack:
    ldy $20
    lda $1486
    sta $0026,y
    jsr .loword(riseBack)
    ldy $20
    rep #$20
    .a16
    lda $0024,y
    sta $1484
    lda $0026,y
    sta $1486
    lda #190
    sec
    sbc $0026,y
    sta $0026,y
    sep #$20
    .a8
    rts
riseLeft:
    verticalStep $ddb7
    ldy $20
    lda #$40
    bra horizontal
right:
    ldy $20
    lda #0
    bra horizontal
riseBack:
    ldx #256
upBack:
    jsr $dff3
    jsr $ddb7
backward:
    ldy $20
    lda $0032,y
    eor #$40
    bra horizontal
fallForward:
    verticalStep $dd9d
    bra forward
groundForward:
    lda $17d2
    lsr
    bcs riseForward
    verticalStep $dd9d
    lda #112
    cmp $0026,y
    bcs forward
    sta $0026,y
    bra forward
reflectForward:
    jsr .loword(riseForward)
    ldy $20
    rep #$20
    .a16
    lda $0024,y
    sta $1484
    lda #190
    sec
    sbc $0026,y
    sta $1486
    sep #$20
    .a8
    rts
riseRightFixed:
    verticalStep $ddb7
advanceRight:
    ldy $20
    lda #0
    bra horizontal
riseForward:
    verticalStep $ddb7
forward:
    ldy $20
    lda $0032,y
horizontal:
    pha
    travelSpeed 4
    jsr $dff3
    pla
    and #$40
    bne @left
    jsr $dd69
    bra measure
@left:
    jsr $dd83
measure:
    distanceMoved
    bne @end
    lda $01
    cmp $05
    bcs @end
    rts
@end:
    lda #2
    jmp $dd51
sway:
    jsr $d566
    bcs @end
    lsr
    bcc @rest
    lsr
    rep #$20
    .a16
    lda $0024,y
    bcc @right
    sbc #4
    clc
@right:
    adc #2
    sta $0024,y
    sep #$20
    .a8
@rest:
    rts
@end:
    lda #1
    jmp $dd51
tremble:
    jsr $d566
    bcs @end
    lsr
    lsr
    bcc @rest
    lsr
    rep #$20
    lda $0026,y
    bcc @up
    inc
    inc
@up:
    dec
    sta $0026,y
    sep #$20
@rest:
    rts
@end:
    lda #1
    jmp $dd51
.endscope
.assert * = $05d7ce, error, "actor travel size changed"

.endscope

.org $05d7ce
.scope ChangeAppearance
fighter:
    ldy $20
    lda $04
    sta $0020,y
    lda $0021,y
    ora #$80
    sta $0021,y
    jsr .loword(Reactions::battlePalette)
    lda #1
    jmp $ca8d
overlay:
    lda $04
    ora #$80
    sta $1481
    sta $14a1
    lda #1
    jmp $ca8d
pose:
    ldy $20
    lda $04
    ora #$80
    sta $0021,y
    lda #1
    jmp $ca8d
.assert * = $05d802, error, "appearance size changed"

.scope ScriptPose
fighterPose:
    ldy $20
    lda $0001,y
compare:
    cmp $04
    bne @done
    lda $05
    ora #$80
    sta $0021,y
@done:
    lda #2
    jmp $ca8d
sheetPose:
    ldy $20
    lda $0034,y
    bra compare
start:
    ldy $20
    lda $04
    ora #$80
    sta $002c,y
    lda #0
    sta $002d,y
    sta $0030,y
    lda $b7
    cmp #$2f
    beq @extra
    cmp #$43
    bne @done
@extra:
    lda #$83
    sta $148c
    stz $148d
    stz $1490
@done:
    lda #1
    jmp $dd51
wait:
    ldy $20
    lda $0030,y
    cmp #$ff
    beq @done
    rts
@done:
    lda #0
    jmp $dd51
; Both tables reserve index zero for a miss. Only the longer
; table has a separate entry for a hit with grade zero.
fiveWays:
    sty $06
    lda #0
    xba
    lda $14cc
    beq select
    lda $14cd
    bne @grade
    lda #4
    bra select
@grade:
    cmp #4
    bcc select
    lda #3
    bra select
fourWays:
    sty $06
    lda #0
    xba
    lda $14cc
    beq select
    lda $14cd
    bne @grade
    lda #1
@grade:
    cmp #4
    bcc select
    lda #3
select:
    rep #$20
    clc
    adc $06
    tay
    sep #$20
    lda [$00],y
    beq @fallback
    dec
    jmp $ca8d
@fallback:
    lda #1
    jsr .loword(restart)
    jmp $ca90
restart:
    ldy $20
    sta $0033,y
    lda #0
    sta $0035,y
    sta $0036,y
    sta $002b,y
    rts
hide:
    ldy $20
    lda $04
    beq @mark
    cmp #1
    beq @other
    ldy #$1460
    cmp #2
    beq @mark
    ldy #$1480
    bra @mark
@other:
    ldy #$1400
    cpy $20
    bne @mark
    ldy #$1440
@mark:
    lda #1
    sta $0027,y
    jmp $ca8d
.endscope
.assert * = $05d8db, error, "pose branch size changed"

.endscope

.segment "CHANGE_PORTRAIT"
.org $05d408
changePortrait:
    lda $04
    bne @right
    lda $1420
    pha
    lda $05
    cmp #$fe
    beq @left
    sta $1420
@left:
    jsl $1d8583
    pla
    sta $1420
    bra @done
@right:
    lda $1460
    pha
    lda $05
    cmp #$fe
    beq @draw
    sta $1460
@draw:
    jsl $1d859b
    pla
    sta $1460
@done:
    lda #2
    jmp $dd51
.assert * = $05d43d, error, "portrait change size changed"
.scope ScriptBranch
exchange:
    lda $14c7
    and #$10
    bra test
fallen:
    lda $14d2
test:
    bne relative
    lda #2
    jmp $dd51
loop:
    lda $b9
    cmp $04
    beq @match
    lda #3
    jmp $ca8d
@match:
    rep #$20
    lda $05
    sta $04
relative:
    rep #$20
    dey
    tya
    clc
    adc $00
    sta $00
    lda $04
    sec
    sbc $00
    sta $04
    sep #$20
    ldy $20
    rep #$20
    lda $04
    clc
    adc $0035,y
    sta $0035,y
    sep #$20
    lda #$ff
    jmp $ca8d
setParameter:
    lda $04
    sta $14d4
oneByte:
    lda #1
    jmp $ca8d
flags:
    lda $01e7
    bmi skip
    iny
    bit #4
    bne skip
    iny
    lda $17d2
    and #1
    beq skip
    iny
    bra skip
scene:
    lda $14c1
    bra compare
action:
    lda $04
    cmp #$ff
    bne @read
    lda $14e8
    cmp #2
    bne @read
    lda #40
    sta $04
@read:
    lda $b7
    bra compare
card:
    phy
    ldy $20
    lda $0014,y
    ply
    cmp #9
    bne oneByte
    bra skip
bonus:
    lda $14d3
compare:
    cmp $04
    bra check
attacker:
    phy
    jsr $b6b2
    tyx
    ply
    lda $04
    bmi @sheet
    cmp $01,x
    bra check
@sheet:
    and #$7f
    cmp $34,x
check:
    bne advanceCommand
offset:
    iny
skip:
    lda [$00],y
    dec
    jmp $ca8d
advanceCommand:
    lda #2
    jmp $ca8d
target:
    phy
    jsr $b6c0
    lda $0000,y
    ply
    and #$40
    bne skip
    lda #1
    jmp $ca8d
score:
    lda $14cc
    cmp $04
    bcc advanceCommand
    iny
    bra skip
identity:
    phy
    jsr $b6c0
    lda $04
    bne @read
    jsr $b6b2
@read:
    lda $0001,y
    ply
    jsr $b582
    bra check
; One completion bit per side. Both are required to exit the action.
complete:
    jsr $b6b2
    lda #$80
    cpy $20
    beq @save
    lda #$40
@save:
    ora $b8
    sta $b8
idle:
    rts
.endscope
.assert * = $05d531, error, "actor branch size changed"


; Action $35 remembers the last looping battle sound. $ff releases
; that voice even when the script has played other sounds since.
.segment "ACTION_SOUND"
.org $05da8d
.scope ActionEffects
flyer:
    lda #$82
    jsr $95c9
    lda #2
    sta $15e8
    lda #0
    jmp $dd51

; A top grade hit can switch to a second view of the impact.
impact:
    lda $14cd
    cmp #4
    bne ordinary
    lda $01e7
    bmi resume
    lda $b7
    cmp #1
    beq side
    cmp #3
    beq drop
    cmp #4
    beq side
    cmp #6
    beq side
    cmp #8
    beq drop
    cmp #10
    beq side
    cmp #12
    beq side
    cmp #13
    beq side
    cmp #15
    beq side
    cmp #20
    beq side
ordinary:
    lda #1
    jmp $ca8d
side:
    ldy #$85
    lda $01e7
    lsr
    bcs @set
    iny
@set:
    tya
    sta $121b
    lda #4
    bra queue
drop:
    ldy #$80
    lda $01e7
    bit #2
    bne @set
    ldy #$81
    lsr
    bcs @water
    ldy #$83
@water:
    lsr
    lsr
    bcc @set
    iny
@set:
    tya
    sta $121b
    lda $2f
    and #1
    clc
    adc #5
queue:
    jsr $95e4
    lda #2
    sta $15e8
resume:
    lda #2
    sta $1425
    sta $1465
    lda $04
    cmp #2
    bcs @skip
    inc
    inc
    jmp $d8a2
@skip:
    dec
    jmp $dd51

; Large spark at a fixed offset relative to the current pose.
largeSpark:
    lda #$82
    sta $1552
    ldy $20
    rep #$20
    .a16
    lda $0026,y
    sec
    sbc #32
    sta $1556
    lda $0032,y
    and #$40
    bne @left
    lda $0024,y
    clc
    adc #16
    bra @save
@left:
    lda $0024,y
    sec
    sbc #16
@save:
    sta $1554
    sep #$20
    .a8
    lda #16
    sta $1553
    lda #0
    jmp $ca8d
spark:
    lda $04
    jsr $df60
    lda #1
    jmp $ca8d
burst:
    lda #$80
    sta $1546
    stz $1547
    lda $01e7
    lsr
    lsr
    and #1
    clc
    adc #31
    jsr $9621
    lda #0
    jmp $ca8d
waitSecond:
    lda $1551
    bra wait
waitFirst:
    lda $1546
wait:
    bpl @ready
    rts
@ready:
    lda #0
    jmp $ca8d
load:
    jsr .loword(setSide)
    jsr $ddf4
    jsr .loword(terrain)
    sta $1540
    jsr $f85e
    jsr $e073
    lda #2
    jmp $ca8d
start:
    jsr .loword(setSide)
    jsr $ddf4
    jsr .loword(terrain)
    lda $04
    jsr $e018
    stz $14fe
    lda #2
    jmp $dd51
effect_transfer:
    lda $04
    pha
    lda $1540
    jsr $e01e
    pla
    sta $01
    stz $00
    rep #$20
    .a16
    lda $0801
    clc
    adc $00
    sta $0801
    lda #$0800
    sta $0806
    asl $00
    lda $00
    sta $0803
    sep #$20
    .a8
    lda #1
    jmp $dd51
setSide:
    lda $05
    and #$7f
    sta $1541
sideFlags:
    bit #16
    beq @done
    lsr
    lda $14c2
    bcc @slot
    eor #1
@slot:
    and #1
    ldx #0
    bit $05
    bpl @save
    ldx #8
@save:
    sta $155e,x
    lda #0
    sta $1559,x
    sta $155f,x
@done:
    rts
terrain:
    lda $04
    bne @checkWater
    lda $01e7
    bmi @done
    inc $04
    bra @done
@checkWater:
    cmp #2
    bne @done
    lda $01e7
    bit #4
    bne @done
    inc $04
    bra @done
@done:
    rts
play:
    lda #$80
    sta $1546
    stz $1548
    lda #0
    jmp $dd51
repeat:
    lda $04
    cmp #$96
    bne @match
    lda #$80
    sta $1551
    lda #$91
    sta $05
    jsr .loword(sideFlags)
    bra @done
@match:
    jsr $ddf4
    lda $1540
    cmp $04
    bne @done
    cmp #5
    bne @restart
    jsr $ddd1
    bcc @done
@restart:
    lda #$80
    sta $1546
    stz $1548
@done:
    lda #1
    jmp $dd51
clear:
    lda $b0
    and #$fd
    sta $b0
    stz $1546
    stz $1558
    stz $1560
    stz $1568
    lda #0
    jmp $ca8d
fragment:
    jsl $1d89df
    lda #0
    jmp $ca8d
layers:
    lda $1540
    cmp #32
    bne @save
    lda $04
    and #$fd
    sta $04
@save:
    lda $04
    sta $b0
    lda #1
    jmp $ca8d
display:
    lda #0
    xba
    lda $04
    tax
    lda $05
    sta $2106,x
    lda #2
    jmp $ca8d
reset:
    lda #16
    sta $b0
    lda $04
    sta $153d
    beq @done
    jsr $c9fa
    ldy #$ffff
    sty $0200
    inc $0715
@done:
    lda #1
    jmp $ca8d
.endscope
.assert * = $05dcde, error, "action effects size changed"

.scope ActionSound
looping = $15da
play:
    lda $04
    bpl start
    cmp #$ff
    bne send
    lda looping
    jsr .loword(repeats)
    bne finish
    ora #$80
    bra send
start:
    jsr .loword(repeats)
    bne send
    sta looping
send:
    jsr $9621
finish:
    lda #1
    jmp $ca8d
repeats:
    cmp #3
    beq done
    cmp #7
    beq done
    cmp #11
    beq done
    cmp #14
    beq done
    cmp #16
    beq done
    cmp #18
    beq done
    cmp #27
    beq done
    cmp #45
    beq done
    cmp #46
    beq done
    cmp #49
done:
    rts
.endscope
.assert * = $05dd29, error, "action sound size changed"

.segment "WAIT_MESSAGE"
.org $05d118
.scope ScriptMessage
level:
    lda #47
    sta $04
    ldy $20
    lda $0001,y
    jsr $b572
    cmp #9
    bne @cap
    inc $04
@cap:
    lda $0002,y
    cmp $04
    ldy #311
    bcc @show
    iny
@show:
    jsl $0593a9
    lda #0
    jmp $ca8d

show:
    ldy $04
    jsl $0593a9
    lda $b7
    cmp #$62
    beq @hold
    cmp #$67
    bne @gain
@hold:
    ldy #$ffff
    sty $0726
@gain:
    ldy $04
    cpy #189
    bne cost
    jsr $934b
    lda $059366,x
    sta $00
    stz $01
    bra number
; The two multiprecision helpers compute floor(maximum * percent / 100).
cost:
    ldy $04
    cpy #202
    bne next
    jsr $934b
    ldy $0b0c
    sty $17ed
    lda $05936b,x
    sta $17ea
    stz $17eb
    stz $17ec
    jsl $1c806c
    ldy $17ef
    sty $17ea
    ldy $17f1
    sty $17ec
    lda $17f3
    sta $17ee
    ldy #100
    sty $17ef
    stz $17f1
    stz $17f2
    stz $17f3
    jsl $1c8136
    lda $0b05
    sec
    sbc $17ea
    sta $0b05
    lda $0b06
    sbc $17eb
    sta $0b06
    lda $17ea
    sta $00
    lda $17eb
    sta $01
number:
    stz $02
    jsl $1c8044
next:
    lda #2
    jmp $ca8d
.endscope
.assert * = $05d1d6, error, "message handling size changed"
waitForMessage:

    lda $071b
    beq @ready
    rts
@ready:
    lda #0
    jmp $ca8d
.assert * = $05d1e1, error, "message wait size changed"

; $20 points to the current actor. Setting an absolute coordinate
; clears the corresponding subpixel component.
.segment "ACTOR_POSITION"
.org $05d90d
.scope ActorPosition
xPos = $24
yPos = $26
xFraction = $2e
yFraction = $2f
setY:
    rep #$20
    .a16
    ldy $20
    lda $04
    sta yPos,y
    sep #$20
    .a8
    lda #0
    sta yFraction,y
    bra next
setX:
    rep #$20
    .a16
    ldy $20
    lda $04
    sta xPos,y
    sep #$20
    .a8
    lda #0
    sta xFraction,y
next:
    lda #2
    jmp $ca8d
center:
    ldy $20
    lda #128
    sta xPos,y
    lda #0
    sta xPos+1,y
    sta xFraction,y
centerY:
    ldy $20
    lda #95
    sta yPos,y
    lda #0
    sta yPos+1,y
    sta yFraction,y
    jmp $ca8d
position:
    rep #$20
    .a16
    ldy $20
    lda $04
    sta xPos,y
    lda $06
    sta yPos,y
    lda #0
    sta xFraction,y
    sep #$20
    .a8
    lda #4
    jmp $ca8d
.endscope
.assert * = $05d970, error, "actor position size changed"

.scope ScriptCamera
xBySide:
    rep #$20
    ldy $20
    cpy #$1400
    bne @second
    lda $04
    bra @store
@second:
    lda $06
@store:
    sta $0024,y
    sta $0037,y
    sep #$20
    lda #4
    jmp $ca8d
yByScene:
    rep #$20
    lda $17d2
    lsr
    bcs @second
    lda $04
    bra @store
@second:
    lda $06
@store:
    ldy $20
    sta $0026,y
    sep #$20
    lda #4
    jmp $ca8d
pan:
    lda $01e7
    bpl @mode
    lda $b7
    cmp #$20
    bcs @mode
    cmp #$16
    beq @mode
    lda $04
    and #$f3
    sta $04
@mode:
    ldx $04
    stx $14ff
    stz $1501
    lda $04
    beq @stop
    and #15
    cmp #3
    bne @speed
    lda $14c2
    lsr
    lda #1
    bcs @direction
    lda #2
@direction:
    bit $04
    bpl @set
    eor #3
@set:
    sta $14ff
@speed:
    lda #2
    bra @next
@stop:
    lda #1
@next:
    jmp $ca8d
reset:
    stz $14ff
    ldy #0
    sty $17db
    sty $17dd
    sty $17df
    sty $17e1
    sty $17e3
    sty $17e5
    bra resume
wait:
    lda $14ff
    beq resume
    rts
resume:
    lda #0
    jmp $ca8d
range:
    lda $17e5
    cmp $04
    bcc @wait
    cmp $05
    bcc @reached
@wait:
    rts
@reached:
    lda $04
    sta $17e5
    lda #2
    jmp $ca8d
actorFlag:
    ldy $20
    lda $04
    sta $0029,y
    lda #1
    jmp $ca8d
signal:
    lda $04
    sta $b9
    lda #1
    jmp $ca8d
awaitSignal:
    lda $b9
    cmp $04
    beq @ready
    rts
@ready:
    lda #1
    jmp $ca8d
; Low nibble $f requests absolute flips. Other values are
; relative to the side of the screen the fighter starts on.
turn:
    ldy $20
    lda $04
    and #$0f
    cmp #$0f
    bne @relative
    lda $04
    and #$f0
    sta $04
    lda #0
    jsr .loword(applyFlip)
    bra @next
@relative:
    jsr .loword(relativeFlip)
@next:
    lda #1
    jmp $ca8d
relativeFlip:
    lda #0
    cpy #$1400
    beq applyFlip
    lda #$40
applyFlip:
    sta $05
    lda $0022,y
    and #$3f
    ora $05
    eor $04
    sta $0022,y
    rts
spin:
    ldy $20
    lda $04
    sta $0031,y
    bne @next
    jsr .loword(relativeFlip)
@next:
    lda #1
    jmp $ca8d
.endscope
.assert * = $05da8d, error, "actor camera size changed"


.segment "ACTION_NEXT"
.org $05dd29
.scope Focus
start:
    lda $04
    bne @mode
    lda $14c2
    and #1
    bra @store
@mode:
    cmp #$80
    beq @relative
    cmp #$81
    bne @store
@relative:
    and #1
    sta $b6
    lda $14c2
    and #1
    eor $b6
    clc
    adc #3
@store:
    sta $b6
    lda #1
    jmp $ca8d
.endscope
.assert * = $05dd51, error, "battle focus size changed"

; Advance past the opcode and its operands. Reset the elapsed time
; for the next hold without disturbing the actor's other counters.
    ldy $20
    inc a
    clc
    adc $35,y
    sta $35,y
    lda $36,y
    adc #0
    sta $36,y
    lda #0
    sta $2b,y
    rts
.assert * = $05dd69, error, "action advance size changed"

; Fractional bytes are separate from the signed pixel coordinates.
; Carry or borrow propagates across all three bytes of an axis.
.scope Displacement
.macro shiftAxis fraction, position, flag, operation
    ldy $20
    lda fraction,y
    flag
    operation $14c9
    sta fraction,y
    rep #$20
    lda position,y
    operation $14ca
    sta position,y
    sep #$20
    rts
.endmacro
right:
    shiftAxis $2e, $24, clc, adc
left:
    shiftAxis $2e, $24, sec, sbc
down:
    shiftAxis $2f, $26, clc, adc
up:
    shiftAxis $2f, $26, sec, sbc
bothStrong:
    rep #$20
    .a16
    lda $1407
    sec
    sbc #10000
    sep #$20
    .a8
    lda $1409
    sbc #0
    bcc @done
    rep #$20
    .a16
    lda $1447
    sec
    sbc #10000
    sep #$20
    .a8
    lda $1449
    sbc #0
@done:
    rts
.assert * = $05ddf4, error, "coordinate update size changed"

.scope Effects
resolve:
    lda $04
    cmp #$f0
    bcc @family
    and #15
    clc
    adc #7
    sta $04
    rts
@family:
    cmp #$e0
    bcc @direct
    and #15
    asl
    xba
    lda #0
    xba
    tax
    jmp .loword(lookup)
@direct:
    cmp #$91
    beq @gohan
    cmp #$92
    bne @ordinary
@gohan:
    ldy $20
    lda $0001,y
    cmp #16
    bne @done
    inc $04
@done:
    rts
@ordinary:
    rts

; The table pairs base identities with effect variants. A final
; $ff entry supplies the default for each family.
lookup:
    rep #$20
    lda $05de63,x
    sta $00
    sep #$20
    lda #5
    sta $02
    jsr $b6b2
    lda $0020,y
    jsr $b572
    sta $03
    ldy #0
@find:
    lda [$00],y
    iny
    cmp #$ff
    beq @found
    cmp $03
    beq @found
    iny
    bra @find
@found:
    lda [$00],y
    jsr .loword(variant)
    sta $04
    cmp #32
    bne @done
    lda #16
    sta $05
    jsr $dbf3
@done:
    rts
.assert * = $05de63, error, "effect family lookup size changed"

.org $05dea1
variant:
    bmi @special
    and #31
    xba
    lda #0
    xba
    tax
    lda $05deb2,x
    rts
@special:
    lda #32
    rts
.assert * = $05deb2, error, "effect variant size changed"
.endscope

.org $05dec3
.scope Combination
; Each side keeps its own command offset and hold timer.
; The guest uses the attack stream even when the enemy leads.
update:
    ldy $20
    lda #0
    xba
    lda $002c,y
    bmi @active
    rts
@active:
    asl
    tax
    jsr $b6b2
    cpy $20
    rep #$20
    beq @attack
    ldy $20
    cpy #$1460
    bne @guard
@attack:
    lda $1d908c,x
    bra @script
@guard:
    lda $1d9183,x
@script:
    sta $00
    sep #$20
    lda #$1d
    sta $02
    ldy $20
    lda #0
    xba
    lda $0030,y
    tay
    lda [$00],y
    cmp #0
    bne @pose
    ldy $20
    lda #$ff
    sta $0030,y
    lda #0
    sta $002c,y
    rts
@pose:
    cmp #3
    bne @hold
    iny
    lda [$00],y
    ldy $20
    ora #$80
    sta $0021,y
    lda #2
    jsr .loword(consume)
    jmp .loword(update)
@hold:
    cmp #1
    bne @spark
    iny
    lda [$00],y
    sta $04
    ldy $20
    lda $002d,y
    inc
    sta $002d,y
    cmp $04
    lda #2
    bcs consume
    rts
@spark:
    cmp #$22
    bne consume
    iny
    lda [$00],y
    sta $04
    jsr .loword(contact)
    lda #2
    jsr .loword(consume)
    jmp .loword(update)
consume:
    ldy $20
    clc
    adc $0030,y
    sta $0030,y
    lda #0
    sta $002d,y
    rts

; Each sheet selects ten (x,y) byte pairs. The target's side
; determines the sign of X. Y always wraps to eight bits.
contact:
    dec $04
    asl $04
    jsr $b6c0
    lda #0
    xba
    lda $0034,y
    tax
    lda $05dfc2,x
    asl
    asl
    sta $00
    asl
    asl
    clc
    adc $00
    clc
    adc $04
    tax
    lda $0026,y
    sec
    sbc $1d8fed,x
    sta $1556
    lda $1d8fec,x
    sta $00
    stz $01
    rep #$20
    .a16
    lda $0024,y
    cpy #$1400
    bne @right
    clc
    adc $00
    bra @clip
@right:
    sec
    sbc $00
@clip:
    cmp #256
    sep #$20
    .a8
    bcs @sound
    sta $1554
    lda #$80
    sta $1552
    lda #8
    sta $1553
    stz $1555
    stz $1557
@sound:
    jsr $95f6
    rts
.endscope
.assert * = $05dfc2, error, "paired strike size changed"

.org $05dfe3
; Discard the long return to the caller until both actors finish.
awaitPair:
    lda $b8
    and #$c0
    cmp #$c0
    beq @ready
    pla
    pla
    pla
    rtl
@ready:
    jsr $c9fa
    rtl
scaleSpeed:
    stx $00
    lda $14c8
    sta $02
    jsl $0086fc
    lda $02
    ldx #3
@scale:
    lsr
    ror $01
    ror $00
    dex
    bpl @scale
    sta $14cb
    rep #$20
    lda $00
    sta $14c9
    sep #$20
    rts
.endscope
.assert * = $05e018, error, "scaled speed size changed"


; After each action, check for a loss before counting surviving enemies.
.segment "BATTLE_OUTCOME"
.org $059fa8
.a8
.i16
.scope Outcome
    lda #5
    sta $b6
    stz $ac
    ldy #$0b00
    sty $00
    stz $02
    jsl checkLoss
    beq opponents
    lda #$81
    bra finish
opponents:
    ldy #$0e00
    sty $00
    stz $02
    ldy #0
    jsl $05b663
    lda $10
    bne timeLimit
    jsr .loword(trainingCards)
    lda #3
    sta $b6
    lda #$80
finish:
    sta $15fa
    lda #$13
    sta $ab
    rtl
timeLimit:
    bit $01d6
    bpl continue
    lda $01e7
    and #2
    beq continue
    lda $0e18
    and $0b18
    and #$f0
    cmp #$f0
    bne continue
    lda $0c40
    inc
    cmp $07b7
    bcc continue
    jsr .loword(trainingCards)
    lda #$82
    bra finish
continue:
    jsr $b19d
    lda #1
    sta $ab
    rtl
trainingCards:
    bit $01d6
    bpl :+
    lda $1401
    sta $1420
    lda $1441
    sta $1460
    stz $1421
    stz $1461
:   rts
.assert * = $05a02a, error, "battle outcome length"

.segment "LOSS_SELECTOR"
.org $05a136
checkLoss:
    ldx #20
    lda $0ea3
    cmp #38
    beq dispatch
    lda #0
    xba
    lda $01a0
    bit $01a1
    bpl outdoor
    lda $01bd
    tax
    lda $06f98d,x
outdoor:
    and #31
    tax
    lda $05a15f,x
    asl
    tax
dispatch:
    jmp (.loword(rules),x)
.assert * = $05a15f, error, "loss table offset"

.segment "LOSS_CHECKS"
.org $05a17f
rules:
    .addr noCommands, earth, bothEarth, gohan, gohanOrPiccolo, gokuOrGohan
    .addr bothSaiyans, pair, goku, piccolo, injuredPair, gohanWithoutGoku

gohanWithoutGoku:
    lda #9
    jsr .loword(down)
    beq @done
    lda #0
    jsr .loword(down)
    bne @done
    cpy #$120
    bne @alive
    lda #$ff
    rtl
@alive:
    lda #0
@done:
    rtl
noCommands:
    stz $00
    stz $01
    stz $02
    ldy #$0b00
    jsl $05b663
    lda $10
    beq @lost
    lda #0
    rtl
@lost:
    lda #$ff
    rtl
earth:
    lda $0ea3
    cmp #5
    bne @checkGoku
    lda $0e00
    and #$40
    beq @checkPiccolo
@checkGoku:
    lda #0
    jsr .loword(down)
    bne @done
@checkPiccolo:
    lda #1
    jsr .loword(down)
@done:
    rtl
bothEarth:
    lda #0
    jsr .loword(down)
    beq :+
    lda #1
    jsr .loword(down)
:   rtl
gohan:
    lda #9
    jsr .loword(down)
    rtl
gohanOrPiccolo:
    lda #9
    jsr .loword(down)
    bne :+
    lda #1
    jsr .loword(down)
:   rtl
gokuOrGohan:
    lda #0
    jsr .loword(down)
    bne :+
    lda #9
    jsr .loword(down)
:   rtl
bothSaiyans:
    lda #0
    jsr .loword(down)
    beq :+
    lda #9
    jsr .loword(down)
:   rtl
injuredPair:
    lda #9
    jsr .loword(down)
    bne done
pair:
    lda $0ea3
    cmp #38
    beq checkPair
    lda #0
done:
    rtl
checkPair:
    lda #35
    jsr $aeb6
    bne done
    lda #36
    jsr $aeb6
    rtl
goku:
    lda #0
    jsr .loword(down)
    rtl
piccolo:
    lda #1
    jsr .loword(down)
    rtl

; Match identity across costume changes. A missing hero only counts
; as fallen when there is nobody else alive.
down:
    sta $00
    stz $01
    ldy #0
@hero:
    lda $0b01,y
    jsr $b572
    cmp $00
    bne @other
    lda $0b00,y
    bpl @other
    and #$40
    eor #$40
    rts
@other:
    lda $0b00,y
    bpl @next
    and #$40
    beq @next
    inc $01
@next:
    jsr $96e2
    cpy #$120
    bcc @hero
    lda $01
    beq @lost
    lda #0
    rts
@lost:
    lda #$ff
    rts
.assert * = $05a27e, error, "loss checks length"
; $05:A27E converts the 24-bit damage value for display.
formatDamage:
    rep #$20
.a16
    lda $14cf
    sta $00
    sep #$20
.a8
    lda $14d1
    sta $02
    jsl $1c8044
    rts

checkSpecialHit:
    jsr $b6b2
    lda $b7
    cmp #$23
    beq @roll
    cmp #$3e
    bne @other
@roll:
    jsr $a961
    beq @write
    lda #2
@write:
    sta $14cc
    sta $14cd
    rts
@other:
    cmp #$39
    bne @next
    jsr $a961
    beq @set
    lda #2
@set:
    sta $14cc
    sta $14cd
    rts
@next:
.assert * = $05a2be, error, "special hit checks"
.endscope
