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
override = $0389f2

.segment "MOVE_LIST"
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

.segment "MOVE_CYCLE"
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
