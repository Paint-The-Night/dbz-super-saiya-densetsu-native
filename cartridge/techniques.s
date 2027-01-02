; Cartridge counterparts of cycle_technique, attack_variant and
; prepare_move. Y is the fighter's byte offset in either roster.
.a8
.i16
.scope Techniques
heroes = $0b00
enemies = $0e00
moveList = $1a
moveIndex = $0d83
family = $0d84
ki = $1e
costs = $03884b
patterns = $038fb5
patternIds = $03903d
nextSlot = $008af1

.segment "MOVE_LIST"
.org $0386f3
; Move zero uses the "cannot fight" text instead of an attack name.
drawName:
    cmp #0
    bne @index
    lda #68
@index:
    sta $03
    stz $04
    lda #2
    sta $02
    rep #$20
    asl $03
    ldy $03
    lda #$aea6
    sta $00
    lda [$00],y
    sta $00
    sep #$20
    jsl $01bc22
    rtl

; Hidden entries consume an index without advancing the tilemap row.
drawList:
    lda heroes+1,y
    jsl lookup
    stz $0c34
    ldy #2
    lda [moveList]
    dec
    dec
    sta $0d82
@next:
    lda [moveList],y
    cmp #$ff
    bne @visible
    iny
    bra @advance
@visible:
    inc $0c34
    phy
    ldx $20
    jsl drawName
    ply
    iny
    rep #$20
    lda $20
    clc
    adc #128
    sta $20
@advance:
    sep #$20
    dec $0d82
    bpl @next
    rtl
.assert * = $038752, error, "technique name list length"

.org $038752
lookup:
    sta $18
    stz $19
    lda #2
    sta moveList+2
    rep #$20
    .a16
    asl $18
    ldy $18
    lda #$b7d2
    sta moveList
    lda [moveList],y
    sta moveList
    sep #$20
    .a8
    rtl

; The menu skips hidden tiers, while the recorded index includes them.
selectRow:
    phy
    rep #$20
    stz $00
    stz $02
    stz $10
    sep #$20
    lda $0d62
    inc
    sta $11
    lda heroes+1,y
    jsl lookup
    ldy #2
@scan:
    lda [moveList],y
    cmp #$ff
    beq @next
    inc $10
    lda $10
    cmp $11
    beq @selected
@next:
    iny
    bra @scan
@selected:
    tya
    dec
    sta $07ac
    lda [moveList],y
    ply
    sta heroes+18,y
    pha
    rep #$20
    tya
    tax
    sep #$20
    lda $07ac
    sta heroes+31,x
    rep #$20
    txa
    tay
    sep #$20
    pla
    sta $10
    stz $11
    rep #$20
    stz $00
    stz $02
    stz $04
    sep #$20
cost:
    phx
    lda #0
    xba
    lda $10
    tax
    lda f:costs,x
    sta $00
    stz $01
    plx
    rtl

canUse:
    phy
    jsl lookup
    lda [moveList]
    sta $18
    stz $19
    lda [moveList]
    cmp #1
    beq @none
    ldy #2
@scan:
    lda [moveList],y
    sta $10
    jsl cost
    rep #$20
    lda ki
    beq @none
    cmp $00
    sep #$20
    bcs @end
    iny
    cpy $18
    bcc @scan
@none:
    sep #$20
    clc
@end:
    ply
    rtl

; A list starts with a count, then IDs, parameters and two-byte
; strengths. Read the low strength byte for the chosen tier.
parameter:
    phy
    ldy #0
    lda #0
    xba
    lda [moveList],y
    clc
    adc moveIndex
    inc
    tay
    lda [moveList],y
    sta $00
    ply
    rtl
strength:
    phy
    ldy #0
    lda moveIndex
    asl
    sta $00
    lda #0
    xba
    lda [moveList],y
    asl
    clc
    adc $00
    inc
    tay
    lda [moveList],y
    sta $00
    ply
    rtl
findFamily:
    stz moveIndex
    ldy #1
@scan:
    lda [moveList],y
    cmp $10
    beq @done
    iny
    inc moveIndex
    bra @scan
@done:
    rtl
.assert * = $03884b, error, "move lookup size changed"

.segment "MOVE_TIERS"
.org $038893
.macro chooseTier roster
    lda roster+20,y
    sta $00
    lda roster+18,y
    phy
    jsl tier
    ply
    sta roster+18,y
    rtl
.endmacro
heroTier:
    chooseTier heroes
enemyTier:
    chooseTier enemies
tier:
    cmp #$35
    beq @charge
    cmp #$38
    bcc @ordinary
    cmp #$3f
    bcs @ordinary
    ora #$80
    sta family
    and #7
    jsr $8000
    .word .loword(energyPair), .loword(energyTrio), .loword(blast)
    .word .loword(energyBall), .loword(multiForm), .loword(spiritBall), .loword(destructoDisc)
@ordinary:
    rtl
@charge:
    lda $0c37
    and #$8f
    cmp #$85
    bcc @build
    lda #$36
    inc moveIndex
    rtl
@build:
    lda #$35
    rtl

.macro twoTiers weak, strong
    .local high
    lda $00
    cmp #6
    bcs high
    lda #weak
    rtl
high:
    lda #strong
    inc moveIndex
    rtl
.endmacro
.macro threeTiers weak, medium, strong
    .local upper, high, middle
    lda $00
    cmp #4
    bcs upper
    lda #weak
    rtl
upper:
    cmp #7
    bcs high
    lda #medium
    bra middle
high:
    lda #strong
    inc moveIndex
middle:
    inc moveIndex
    rtl
.endmacro
energyPair:
    twoTiers 2,3
energyTrio:
    threeTiers 2,3,10
blast:
    threeTiers 6,7,8
energyBall:
    twoTiers 14,15
multiForm:
    twoTiers 21,22
spiritBall:
    twoTiers 23,24
destructoDisc:
    twoTiers 19,55

; The manual command flag also applies when a hero redraws mid-round.
.macro resolveMove roster
    .local choose, selected, parameters
    .if roster = heroes
        lda $0d81
        bpl parameters
    .endif
    lda roster+22,y
    cmp #5
    bne parameters
    rep #$20
    lda roster+5,y
    sta ki
    sep #$20
    lda roster+1,y
    .if roster = enemies
        cmp #$39
        beq :+
        cmp #$3a
        bne choose
:
        lda #0
        bra selected
    .endif
choose:
    phy
    jsl override
    ply
    cmp #$ff
    beq parameters
selected:
    sta roster+18,y
    lda family
    sta $10
    phy
    jsl findFamily
    ply
parameters:
    jsl parameter
    sta roster+29,y
    jsl strength
    sta roster+30,y
    rtl
.endmacro
resolveEnemy:
    resolveMove enemies
resolveHero:
    resolveMove heroes
.assert * = $0389f2, error, "move tiers size changed"

; Fighter-specific choices for technique cards. A pending tier keeps
; its original family for parameter lookup, even after an override.
.segment "MOVE_TIERS"
.org $0389f2
random = $2f
specialUsed = $10c1
recoveryUsed = $10c2
thresholds = $10c3
charge = $0c37
override:
    jsl dispatch
    pha
    lda family
    bpl @replace
    and #$7f
    sta family
    pla
    rtl
@replace:
    pla
    sta family
    rtl
dispatch:
    xba
    lda #0
    xba
    asl
    tax
    jmp (.loword(strategies),x)
strategies:
    .addr keep, keep, energy, keep, weakWave  ; 0–4
    .addr copyMan, saibaman, tennenman, jinkoman, keep  ; 5–9
    .addr krillin, tien, keep, chiaotzu, nappa  ; 10–14
    .addr vegeta, weakWave, weakWave, twoRanks, lemon  ; 15–19
    .addr orlen, twoRanks, gureppu, peach, energy  ; 20–24
    .addr twoRanks, strock, keep, twoRanks, keep  ; 25–29
    .addr keep, energy, twoRanks, mandarin, energy  ; 30–34
    .addr energy, energy, keep, zera, purin  ; 35–39
    .addr keep, aasu, sofuto, keep, marigan  ; 40–44
    .addr jan, keep, panira, keep, ginyu  ; 45–49
    .addr miruga, rakuto, twoRanks, frieza, frieza  ; 50–54
    .addr frieza, finalFrieza, kaioken, spiritBomb, keep  ; 55–59
    .addr recover, keep, keep, keep, recover  ; 60–64
    .addr krillin, keep, keep, tien, keep  ; 65–69
    .addr chiaotzu, tien, keep, chiaotzu, lowResources  ; 70–74
    .addr lowResources, weakWave, weakWave, keep, weakWave  ; 75–79
    .addr lowResources, keep, fourChoices, keep, fourChoices  ; 80–84
    .addr keep, keep, keep, keep, keep  ; 85–89
    .addr keep, keep, keep, keep, keep  ; 90–94
    .addr keep, keep, fourChoices, ginyu, energy  ; 95–99
    .addr keep, keep, keep, energy, fourChoices  ; 100–104
keep:
    lda #$ff
    rtl
energy:
    lda #$39
ranked:
    jsl tier
tryMove:
    jsl affordable
    bcs :+
    lda #$ff
:
    rtl
weakWave:
    lda #2
    bra tryMove
copyMan:
    lda #$40
    bra tryMove

; The self-destruct threshold compares only the low HP byte.
saibaman:
    lda #20
selfDestruct:
    sta $12
    lda enemies+3,y
    cmp $12
    bcs :+
    lda #13
    bra tryMove
:
    lda #$ff
    rtl
tennenman:
    lda #50
    bra selfDestruct
jinkoman:
    lda a:random
    lsr
    bcc :+
    lda #$10
    bra tryMove
:
    lda #$3b
    bra ranked
krillin:
    lda $0ea0
    cmp #4
    bcc decline
    lda #$12
    bra tryMove
tien:
    lda #10
    jsl fractionHp
    bcc decline
    lda #$14
    jmp .loword(tryMove)
decline:
    lda #$ff
    rtl

; Carry indicates current HP <= maximum HP / A.
fractionHp:
    sta $10
    rep #$20
    lda heroes+10,y
    sta $4204
    sep #$20
    lda $10
    sta $4206
    .repeat 8
        nop
    .endrepeat
    rep #$20
    lda $4214
    cmp heroes+3,y
    sep #$20
    rtl
chiaotzu:
    lda #10
    jsl fractionHp
    bcs decline
    lda #$1b
    jmp .loword(tryMove)
nappa:
    lda a:random
    lsr
    bcc :+
    jmp .loword(energy)
:
    lda #$1c
    jmp .loword(tryMove)
vegeta:
    lda #0
    xba
    lda $01bb
    rep #$20
    .repeat 5
        asl
    .endrepeat
    sta $63
    sep #$20
    ldy #0
@scan:
    lda heroes,y
    cmp #$c0
    bcc @next
    and #2
    beq @next
    lda #$13
    jmp .loword(tryMove)
@next:
    jsl nextSlot
    cpy $63
    bcc @scan
    rep #$20
    .a16
    lda ki
    cmp #50
    sep #$20
    .a8
    bcs :+
    lda #$1e
    jmp .loword(tryMove)
:
    lda #$ff
    rtl

; Recovery also uses this five-entry table for slots six to nine.
; The first four bytes of twoRanks double as their masks.
slotMask:
    rep #$20
    tya
    .repeat 5
        lsr
    .endrepeat
    tax
    sep #$20
    lda f:masks,x
    sta $10
    rtl
masks:
    .byte $80,$40,$20,$10,$08
twoRanks:
    lda #$38
    jmp .loword(ranked)
lemon:
    lda #$3b
    jmp .loword(ranked)
.macro prefer id
    lda #id
    jmp .loword(tryMove)
.endmacro
orlen:
    prefer $1c
gureppu:
    prefer $1f
peach:
    prefer 3
strock:
    prefer $1a
noSpecial:
    lda #$ff
    rtl

.macro either odd, even
    lda a:random
    lsr
    bcc :+
    lda #odd
    bra :++
:
    lda #even
:
    jmp .loword(tryMove)
.endmacro
mandarin:
    either $3f,$1f
zera:
    either $23,$24
purin:
    either $1a,$25
aasu:
    either 2,$1c
sofuto:
    prefer 10
marigan:
    prefer 3
jan:
    prefer $2a

.macro checkHalf
    rep #$20
    lda enemies+10,y
    lsr
    cmp enemies+3,y
    sep #$20
.endmacro
panira:
    jsl slotMask
    lda specialUsed
    and $10
    bne noSpecial
    lda specialUsed
    ora $10
    sta specialUsed
raisePower:
    checkHalf
    bcc noSpecial
    prefer $2c
ginyu:
    checkHalf
    bcc noChange
    prefer $2e
noChange:
    lda #$ff
    rtl
miruga:
    checkHalf
    bcc noChange
    prefer $2f
rakuto:
    lda specialUsed
    and $10
    beq :+
    lda #$ff
    rtl
:
    lda specialUsed
    ora $10
    sta specialUsed
    jmp .loword(raisePower)
frieza:
    lda #$ff
    rtl
finalFrieza:
    ldy #0
@scan:
    lda heroes,y
    cmp #$c0
    bcc @next
    and #2
    beq :+
    prefer $32
:
    lda heroes+28,y
    bne @next
    lda heroes+27,y
    cmp #6
    bne @next
    lda specialUsed
    bmi @next
    lda #$80
    sta specialUsed
    prefer $2c
@next:
    jsl nextSlot
    cpy #9*32
    bcc @scan
@draw:
    jsl $0082a3
    lda #0
    xba
    lda a:random
    and #7
    cmp #5
    bcs @draw
    tax
    lda f:choices,x
    cmp #$39
    bne :+
    jmp .loword(ranked)
:
    jmp .loword(tryMove)
choices:
    .byte $39,$30,$23,$31,$32

; Compare all five enemy power values against Goku's 24-bit power.
.macro compareHeroPower
    rep #$20
    lda heroes+7,y
    sec
    sbc enemies+7,x
    sep #$20
    lda heroes+9,y
    sbc enemies+9,x
.endmacro
kaioken:
    ldx #0
@scan:
    compareHeroPower
    bcs @next
    lda #$80
    sta $0c36
    lda #$3a
    sta heroes+1,y
    prefer $33
@next:
    jsl $008afc
    cpx #5*32
    bcc @scan
    lda #$ff
    rtl

; The ongoing charge adds ten Ki to the cost, then compares bytes.
spiritBomb:
    lda charge
    bpl @start
    lda a:random
    lsr
    bcc @release
    lda charge
    and #$8f
    cmp #$85
    bcc @hold
    lda charge
    ora #$40
    sta charge
    lda #$36
@continue:
    jsl affordable
    pha
    lda $00
    clc
    adc #10
    sta $00
    lda ki
    cmp $00
    pla
    bcs :+
    stz charge
    lda #$ff
:
    rtl
@release:
    lda charge
    ora #$40
    sta charge
@hold:
    lda #$35
    bra @continue
@start:
    ldx #0
@scan:
    compareHeroPower
    bcs @next
    lda #$80
    sta charge
    lda #$35
    jsl affordable
    bcs :+
    stz charge
    lda #$ff
:
    rtl
@next:
    jsl $008afc
    cpx #5*32
    bcc @scan
    lda #$ff
    rtl
recover:
    jsl slotMask
    ldy #0
@scan:
    lda heroes,y
    and #2
    beq :+
    prefer $13
:
    jsl nextSlot
    cpy #9*32
    bcc @scan
    rep #$20
    .a16
    lda ki
    cmp #60
    sep #$20
    .a8
    bcs @done
    lda recoveryUsed
    and $10
    bne @done
    lda recoveryUsed
    ora $10
    sta recoveryUsed
    prefer $1d
@done:
    lda #$ff
    rtl

; Each threshold is spent as soon as the test runs. Only Ki uses
; a full word. HP uses the low byte of both current and maximum.
lowResources:
    lda thresholds
    bmi @halfKi
    lda thresholds
    ora #$80
    sta thresholds
    rep #$20
    lda heroes+12,y
    lsr
    lsr
    lsr
    cmp ki
    sep #$20
    bcs @restore
@halfKi:
    lda thresholds
    and #$40
    bne @eighthHp
    lda thresholds
    ora #$40
    sta thresholds
    rep #$20
    lda heroes+12,y
    lsr
    cmp ki
    sep #$20
    bcs @restore
@eighthHp:
    lda thresholds
    and #$20
    bne @halfHp
    lda thresholds
    ora #$20
    sta thresholds
    lda heroes+10,y
    lsr
    lsr
    lsr
    cmp heroes+3,y
    bcs @restore
@halfHp:
    lda thresholds
    and #$10
    bne @done
    lda thresholds
    ora #$10
    sta thresholds
    lda heroes+10,y
    lsr
    cmp heroes+3,y
    bcc @done
@restore:
    prefer $1d
@done:
    lda #$ff
    rtl
fourChoices:
    lda #0
    xba
    lda a:random
    and #3
    tax
    lda f:choices,x
    cmp #$39
    bne :+
    jmp .loword(ranked)
:
    jmp .loword(tryMove)
affordable:
    pha
    sta $10
    jsl cost
    rep #$20
    lda ki
    cmp $00
    sep #$20
    pla
    rtl
.assert * = $038e7b, error, "tactics size changed"

.segment "MOVE_TIERS"
.org $038e7b
; Permit seventeen attempts before falling back to a basic attack.
.macro cycle roster
    .local retry, done
    lda #16
    sta $0d50
    lda roster+19,y
retry:
    sta $10
    lda roster+1,y
    jsl pattern
    lda $10
    sta roster+19,y
    jsl moveId
    sta roster+18,y
    sta $10
    jsl cost
    rep #$20
    lda roster+5,y
    cmp $00
    bcs done
    sep #$20
    lda roster+19,y
    inc
    sta roster+19,y
    dec $0d50
    bpl retry
    stz moveIndex
done:
    sep #$20
    lda roster+19,y
    inc
    sta roster+19,y
    lda moveIndex
    sta roster+18,y
    rtl
.endmacro
heroCycle:
    cycle heroes
enemyCycle:
    cycle enemies

pattern:
    phy
    pha
    lda #0
    xba
    pla
    tax
    lda #3
    sta $02
    lda f:patternIds,x
    beq @save
    sta $03
    asl
    rep #$20
    .a16
    clc
    adc #.loword(patterns)
    sta $00
    lda [$00]
    sta $00
    sep #$20
    .a8
    lda $10
    cmp #6
    bcc @read
    stz $10
@read:
    stz $11
    ldy $10
    lda [$00],y
    cmp #$ff
    bne @save
    stz $10
    bra @read
@save:
    sta moveIndex
    ply
    rtl
moveId:
    phy
    lda #0
    xba
    lda moveIndex
    inc
    tay
    lda [moveList],y
    ply
    rtl

enemyCommands:
    ldy #0
@scan:
    lda enemies,y
    and #$40
    beq @next
    lda enemies+24,y
    ora #$80
    sta enemies+24,y
    lda enemies+22,y
    cmp #5
    bne @basic
    rep #$20
    lda enemies+5,y
    sta ki
    sep #$20
    lda enemies+1,y
    jsl canUse
    bcs @cycle
    lda #0
    sta enemies+18,y
    bra @next
@cycle:
    phy
    jsl enemyCycle
    ply
@next:
    jsl nextSlot
    cpy #5*32
    bcc @scan
    rtl
@basic:
    cmp enemies+27,y
    bne @single
    lda enemies+24,y
    ora #8
    sta enemies+24,y
@single:
    lda #0
    sta enemies+18,y
    bra @next
.assert * = $038fb5, error, "cycle size changed"

.segment "MOVE_ORDERS"
.org $0390a6
.macro orders roster, count, plan
    .local scan, next, ready
    ldy #0
scan:
    lda roster+24,y
    bpl next
    .if roster = heroes
        lda roster+22,y
        cmp #5
        beq ready
        lda #0
        sta roster+18,y
    .endif
ready:
    jsl plan
next:
    jsl nextSlot
    cpy #count*32
    bcc scan
    rtl
.endmacro

.macro planMove roster, choose, resolve
    .local group, done
    lda roster+1,y
    phy
    jsl lookup
    ply
    lda #0
    xba
    lda roster+18,y
    sta moveIndex
    jsl moveId
    sta roster+18,y
    jsl choose
    jsl resolve
    lda roster+18,y
    cmp #$12
    beq group
    cmp #$1c
    beq group
    cmp #$23
    beq group
    cmp #$27
    bne done
group:
    lda roster+24,y
    ora #8
    sta roster+24,y
done:
    rtl
.endmacro
heroOrders:
    orders heroes,9,planHero
planHero:
    planMove heroes,heroTier,resolveHero
enemyOrders:
    orders enemies,5,planEnemy
planEnemy:
    planMove enemies,enemyTier,resolveEnemy
.assert * = $039158, error, "move order size changed"
.endscope
drawTechniqueList = Techniques::drawList
