; Bank 03. Battle opening, automatic orders and character growth.
; See combat.c, encounter.c, progression.c and party.c for the C rules.
.segment "BATTLE_COMMANDS"
.org $038000
.a8
.i16
.scope BattleCommands
; Dispatch through the address list immediately following the caller.
dispatch:
    sep #$30
    asl
    tay
    iny
    pla
    sta $2a
    pla
    sta $2b
    lda #3
    sta $2c
    lda [$2a],y
    sta $2d
    iny
    lda [$2a],y
    sta $2e
    rep #$10
    jmp ($002d)

allyAverage:
    jsl sumAllies
    jsl $01c129
    rep #$20
    lda $00
    sta $63
    lda $02
    sta $65
    sep #$20
    stz $66
    rtl
enemyAverage:
    jsl sumEnemies
    jsl $01c129
    rep #$20
    lda $00
    sta $67
    lda $02
    sta $69
    sep #$20
    stz $6a
    rtl
sumAllies:
    ldy #0
    sty $00
    sty $02
    sty $04
@next:
    lda $0b00,y
    and #$c0
    cmp #$c0
    bne @skip
    inc $05
    rep #$20
    lda $0b07,y
    clc
    adc $00
    sta $00
    lda $0b09,y
    adc $02
    sta $02
@skip:
    rep #$20
    tya
    clc
    adc #32
    tay
    sep #$20
    cpy #9*32
    bcc @next
    lda $05
    sta $03
    rtl
sumEnemies:
    ldy #0
    sty $00
    sty $02
    sty $04
@next:
    lda $0e00,y
    and #$40
    beq @skip
    rep #$20
    lda $0e07,y
    clc
    adc $00
    sta $00
    lda $0e09,y
    adc $02
    sta $02
@skip:
    rep #$20
    tya
    clc
    adc #32
    tay
    sep #$20
    cpy #5*32
    bcc @next
    lda $0ea0
    sta $03
    rtl

escape:
    lda $0ea2
    and #$40
    beq @roll
    rtl
@roll:
    jsl allyAverage
    jsl enemyAverage
    rep #$20
    lda $65
    sec
    sbc $69
    lda $63
    sbc $67
    bcs @twice
    lda #25
    bra @draw
@twice:
    jsl doubleEnemy
    jsl comparePower
    bcs @fourTimes
    lda #40
    bra @draw
@fourTimes:
    jsl doubleEnemy
    asl $10
    rol $12
    jsl comparePower
    bcs @strong
    lda #50
    bra @draw
@strong:
    lda #77
@draw:
    sep #$20
    sta $00
    jsl $0082c7
    cmp $00
    bcc @done
    lda $0c41
    ora #$80
    sta $0c41
@done:
    rtl
doubleEnemy:
    lda $69
    sta $12
    lda $67
    sta $10
    asl $10
    rol $12
    rtl
comparePower:
    lda $65
    sec
    sbc $12
    lda $63
    sbc $10
    rtl

; Manual mode resolves previously selected technique cards.
autoOrders:
    lda $0d81
    bmi @mode
    lda #11
    jsl findPath
    bcs @mode
    inc $074b
@mode:
    lda $0d81
    bmi @automatic
    ldy #0
@manual:
    lda $0b18,y
    bpl @skip
    lda $0b16,y
    cmp #5
    bne @skip
    jsl $038893
@skip:
    jsl $008af1
    cpy #9*32
    bcc @manual
    rtl
@automatic:
    lda #0
    jsl findPath
    bcs @assign
    lda $0c37
    bpl @assign
    lda $0b18,y
    ora #$80
    sta $0b18,y
@assign:
    ldx #0
    lda $01bb
    cmp #1
    beq @choose
    jsl strongestHero
@choose:
    jsl techniqueCard
    bcc @basic
    jsl canUseTechnique
    bcs @technique
    lda #0
    sta $0b12,x
    phy
    jsl hasBasicCard
    ply
    bcs @basic
    bcc @discard
@technique:
    phy
    rep #$20
    txa
    tay
    sep #$20
    jsl $038e7b
    rep #$20
    tya
    tax
    sep #$20
    ply
    lda $0b12,x
    bne @discard
@basic:
    jsl schoolCard
    bcs @discard
    jsl bestCard
@discard:
    lda #$80
    sta $0140,y
    jsl $01c2ae
    inc $0c3a
    inc $074b
    lda $074b
    cmp $01bb
    bcs @finish
    lda $0c3a
    cmp #5
    bcc @automatic
@finish:
    lda #$80
    sta $0c3e
    jsl guestCard

; Dende and the guest return their cards to the first open hand slots.
    ldy #0
@support:
    lda $0b00,y
    cmp #$c0
    bcc @advance
    lda $0b1c,y
    cmp #11
    bcc @advance
    lda $0b18,y
    bpl @advance
    lda #0
    sta $0b18,y
    ldx #0
    stx $00
@slot:
    lda $0140,x
    bpl @used
    lda #0
    sta $0140,x
    lda $0b16,y
    sta $0145,x
    rep #$20
    lda $0b14,y
    sta $0143,x
    lda $00
    asl
    phx
    tax
    lda $01c35a,x
    plx
    sta $0141,x
    sep #$20
    bra @advance
@used:
    inc $00
    jsl $008b0e
    cpx #5*6
    bcc @slot
@advance:
    jsl $008af1
    cpy #9*32
    bcc @support
    rtl
guestCard:
    lda #7
    jsl findPath
    bcs @done
    lda $0b01,y
    cmp #74
    bne @done
    lda $0b18,y
    bmi @done
    jsl $01c257
    rep #$20
    lda $10
    sta $0b14,y
    sep #$20
    lda $12
    sta $0b16,y
    lda #$80
    sta $0b18,y
@done:
    rtl
canUseTechnique:
    rep #$20
    lda $0b05,x
    sta $1e
    sep #$20
    lda $0b01,x
    jsl $0387d6
    rtl
findPath:
    sta $10
    ldy #0
@next:
    lda $0b00,y
    bpl @found
    lda $0b1c,y
    cmp $10
    beq @found
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl
@found:
    clc
    rtl

strongestHero:
    ldx #0
    phy
@first:
    lda $0b00,x
    and #$40
    beq @skip
    lda $0b18,x
    bpl @scan
@skip:
    jsl $008afc
    bra @first
@scan:
    rep #$20
    txa
    clc
    adc #32
    tay
    sep #$20
@next:
    lda $0b00,y
    and #$40
    beq @advance
    lda $0b18,y
    bmi @advance
    rep #$20
    lda $0b07,x
    sec
    sbc $0b07,y
    sep #$20
    lda $0b09,x
    sbc $0b09,y
    bpl @advance
    rep #$20
    tya
    tax
@advance:
    jsl $008af1
    sep #$20
    cpy #9*32
    bcc @next
    ply
    rtl

techniqueCard:
    ldy #0
    stz $65
@next:
    lda $0140,y
    bmi @skip
    lda $0145,y
    cmp #5
    bne @skip
    jsl rankAttack
@skip:
    jsl $008b07
    cpy #5*6
    bcc @next
    lda $65
    beq @none
    ldy $63
    jmp .loword(commitCard)
@none:
    clc
    rtl
rankAttack:
    lda $0143,y
    cmp $65
    bcc @done
    sta $65
    sty $63
@done:
    rtl
commitCard:
    rep #$20
    lda $0143,y
    sta $0b14,x
    sep #$20
    lda $0145,y
    sta $0b16,x
    cmp #5
    beq @ready
    lda #0
    sta $0b12,x
@ready:
    lda $0b18,x
    ora #$80
    sta $0b18,x
    sec
    rtl

; Take the highest matching attack, unless it is weak and another
; card has attack five or better.
schoolCard:
    stz $65
    ldy #0
@next:
    lda $0140,y
    bmi @skip
    lda $0145,y
    cmp $0b1b,x
    bne @skip
    jsl rankAttack
@skip:
    jsl $008b07
    cpy #5*6
    bcc @next
    lda $65
    bne @matched
    clc
    rtl
@matched:
    cmp #5
    bcc @weak
    ldy $63
    lda $0b1b,x
    cmp $0145,y
    bne @commit
    lda $0b18,x
    ora #8
    sta $0b18,x
@commit:
    jmp .loword(commitCard)
@weak:
    ldy #0
@other:
    lda $0140,y
    bmi @skipOther
    lda $0143,y
    cmp #5
    bcs @check
@skipOther:
    jsl $008b07
    cpy #5*6
    bcc @other
    ldy $63
@check:
    lda $0b1b,x
    cmp $0145,y
    bne @use
    lda $0b18,x
    ora #8
    sta $0b18,x
@use:
    jmp .loword(commitCard)

bestCard:
    stz $65
    ldy #0
@attack:
    lda $0140,y
    bmi @next
    jsl rankAttack
@next:
    jsl $008b07
    cpy #5*6
    bcc @attack
    lda $65
    cmp #4
    bcc @weak
    ldy $63
    jmp .loword(commitCard)
@weak:
    stz $66
    ldy #0
@defense:
    lda $0140,y
    bmi @skip
    lda $0144,y
    cmp $66
    bcc @skip
    sta $66
    sty $67
@skip:
    jsl $008b07
    cpy #5*6
    bcc @defense
    lda $66
    cmp #4
    bcc @fallback
    ldy $67
    bra @use
@fallback:
    ldy $63
@use:
    jmp .loword(commitCard)
hasBasicCard:
    ldy #4*6
@next:
    lda $0140,y
    bmi @skip
    lda $0145,y
    cmp #5
    bne @found
@skip:
    rep #$20
    tya
    sec
    sbc #6
    tay
    sep #$20
    bpl @next
    clc
    rtl
@found:
    sec
    rtl
.assert * = $03841e, error, "command assignment length"
.endscope

.scope Growth
; Compare the next row's threshold with total experience as a signed
; 24-bit difference. Each gain refills both HP and Ki.
awardLevels:
    jsl belowCap
    bcc @done
    stz $1f
    lda $0b1c,y
    cmp #8
    beq @done
    cmp #9
    beq @done
    cmp #10
    beq @done
    cmp #12
    beq @done
    lda $0b00,y
    and #$40
    bne @check
@done:
    rtl
@check:
    phy
    jsl nextRow
    iny
    iny
    iny
    rep #$20
    lda [$00],y
    sec
    sbc $0b0f,x
    sta $10
    sep #$20
    iny
    iny
    lda [$00],y
    sbc $0b11,x
    bmi @gain
    bne @finish
    rep #$20
    lda $10
    bne @finish
@gain:
    sep #$20
    lda $0b02,x
    inc
    sta $72
    lda #0
    xba
    phx
    lda $0b1c,x
    tax
    lda $03850e,x
    plx
    cmp $72
    bcc @finish
    lda $72
    sta $0b02,x
    ply
    phy
    jsl $008a07
    ply
    lda #$80
    sta $1f
    rep #$20
    lda $0b0a,x
    sta $0b03,x
    lda $0b0c,x
    sta $0b05,x
    sep #$20
    bra @check
@finish:
    sep #$20
    ply
    rtl

nextRow:
    jsl pathFromY
    rep #$20
    tya
    tax
    sep #$20
    lda $0b1c,y
    cmp #7
    bne @lookup
    lda $0b02,y
    cmp #17
    bcs @lookup
    lda #17
    sta $0b02,y
@lookup:
    lda $0b02,y
    sta $4202
    lda #11
    sta $4203
    xba
    xba
    nop
    ldy $4216
    rtl
pathFromY:
    lda #2
    sta $02
    lda #0
    xba
    lda $0b1c,y
    rep #$20
    asl
    clc
    adc #$c13b
    sta $00
    lda [$00]
    sta $00
    sep #$20
    rtl
belowCap:
    phx
    phy
    lda #0
    xba
    lda $0b1c,y
    tax
    lda $03850e,x
    beq @no
    sta $00
    cmp $0b02,y
    beq @no
    bcc @no
    sec
    ply
    plx
    rtl
@no:
    clc
    ply
    plx
    rtl
.assert * = $03850e, error, "experience growth length"

; Level caps at $03:850E are packed from standard_growth.
.segment "SCRIPT_GROWTH"
.org $03851b
trainHero:
    phy
    phx
    rep #$20
    txa
    tay
    sep #$20
    jsl belowCap
    bcs @goal
    jmp .loword(@done)
@goal:
    lda $0b02,x
    clc
    adc $10
    sta $10
    jsl belowCap
    inc $00
    lda $10
    inc
    cmp $00
    bcc @start
    lda $00
    dec
@start:
    sta $10
    jsl pathFromX
    lda $0b02,x
    inc
    sta $0b02,x
@level:
    lda $0b02,x
    dec
    jsl rowOffset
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
    jsl $008b07
    rep #$20
    lda [$00],y
    clc
    adc $0b0c,x
    sta $0b0c,x
    sta $0b05,x
    sep #$20
    lda $0b02,x
    cmp $10
    bcs @refill
    inc
    sta $0b02,x
    bra @level
@refill:
    rep #$20
    txa
    tay
    sep #$20
    jsl $008a28
    iny
    iny
    iny
    rep #$20
    lda [$00],y
    sta $0b0f,x
    iny
    iny
    sep #$20
    lda [$00],y
    sta $0b11,x
    iny
    rep #$20
    lda [$00],y
    sta $0b0a,x
    sta $0b03,x
    .repeat 4
        iny
    .endrepeat
    sep #$20
    lda [$00],y
    sta $0b0e,x
@done:
    plx
    ply
    rtl
rowOffset:
    sta $4202
    lda #11
    sta $4203
    xba
    xba
    nop
    ldy $4216
    rtl
pathFromX:
    lda #2
    sta $02
    lda #0
    xba
    lda $0b1c,x
    rep #$20
    asl
    clc
    adc #$c13b
    sta $00
    lda [$00]
    sta $00
    sep #$20
    rtl

; Form rows contain absolute power and Ki. Leave experience unchanged.
enterForm:
    jsl findActivePath
    lda #0
    xba
    lda $00
    tax
    lda $03867b,x
    sta $0b01,y
    rep #$20
    sty $22
    tya
    tax
    sep #$20
    jsl pathFromX
    lda #0
    xba
    lda $0b1c,x
    cmp #2
    bne @afterCap
    lda #48
    bra @set
@afterCap:
    tax
    lda $03850e,x
    inc
@set:
    sta $0b02,y
    dec
    jsl rowOffset
    ldx $22
    rep #$20
    lda [$00],y
    sta $0b07,x
    iny
    iny
    sep #$20
    lda [$00],y
    sta $0b09,x
    .repeat 4
        iny
    .endrepeat
    rep #$20
    lda [$00],y
    sta $0b0a,x
    sta $0b03,x
    iny
    iny
    lda [$00],y
    sta $0b0c,x
    sta $0b05,x
    iny
    iny
    sep #$20
    lda [$00],y
    sta $0b0e,x
    rep #$20
    txa
    tay
    sep #$20
    lda $0b01,x
    sta $4202
    lda #14
    sta $4203
    xba
    xba
    nop
    ldx $4216
    lda $02b21d,x
    sta $0b17,y
    rtl
.assert * = $03867b, error, "form growth length"
.endscope
