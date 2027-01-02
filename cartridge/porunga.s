; Rev 1 battle wishes. The portable effects live in engine/encounter.c.
.scope Porunga
phase = $073c
completed = $073d
hpGoal = $0740
kiGoal = $0742
recipient = $0748
cursor = $0d62
stats = $0b00
power = stats+7
maxHp = stats+10
maxKi = stats+12
enemyHp = $0e03
.a8
.i16
.segment "PORUNGA"
.org $01e2a5
    lda phase
    jsr $bf44
    .word .loword(start), .loword(hand), .loword(nextCard), $dd54
    .word .loword(finish), .loword(open), .loword(choose), .loword(target)
    .word .loword(grow), .loword(halve), .loword(drain)
start:
    lda a:$0061
    beq @hand
    lda #$23
    jsl $01be70
    lda #5
    bra @set
@hand:
    lda #1
@set:
    sta phase
    rtl
hand:
    lda #96
    jsl $01f150
    lda $073e
    bne @done
    ldy recipient
    lda #8
    sta $0143,y
    sta $0144,y
    lda #5
    sta $0145,y
@done:
    rtl
nextCard:
    inc cursor
    lda cursor
    cmp #5
    bcs @last
    lda #1
    sta phase
    rtl
@last:
    inc phase
    jsl $018bc1
    ldy #$8032
    sty $00
; Low byte is the cost, high byte marks the wish spent on this copy.
spend:
    lda $7e2ba1,x
    sec
    sbc $00
    sta $7e2ba1,x
    lda $7e2ba0,x
    ora $01
    sta $7e2ba0,x
    rtl
finish:
    stz phase
    lda a:$0061
    bne @check
    jsl discard
    jsl $01894a
    rtl
@check:
    jsl $018bc1
    lda $7e2ba1,x
    bne @again
    jsl discard
    jmp $ddfd
@again:
    jsl $01bead
    lda #5
    sta phase
    rtl
discard:
    jsl $018bc1
    stz $0100,x
    stz $0101,x
    jsl $01c639
    stz $073b
    rtl
open:
    lda #$80
    sta $0d69
    lda #$33
    sta $0d66
    lda $1133
    sta cursor
    lda #64
    jsl $01f150
    bne @done
    sta $0d69
@done:
    rtl
choose:
    lda #$80
    sta $073b
    lda #$33
    sta $0d66
    ldy #$30c8
    sty $0d02
    lda $0d67
    beq @done
    jsl $01f248
    lda $47
    bpl @back
    lda cursor
    bne @other
    lda #1
    sta phase
    lda #5
@show:
    jsl $01be70
    rtl
@back:
    lda $48
    bpl @done
    jsl $01bead
    stz phase
    stz $073b
@done:
    rtl
@other:
    cmp #1
    beq @level
    lda #9
    sta phase
    stz $1128
    lda #$18
    bra @show
@level:
    lda $073b
    ora #$40
    sta $073b
    lda #7
    sta phase
    lda #6
    bra @show
target:
    lda #$14
    sta $0d66
    jsl $01f128
    ldy recipient
    sty $0c20
    lda $48
    and #$0c
    beq @confirm
    jsl $018d38
@confirm:
    lda $47
    bmi @check
    jmp .loword(cancel)
@check:
    ldy recipient
    jsl Growth::belowCap
    bcc @reject
    lda stats,y
    and #$22
    bne @reject
    lda stats+28,y
    bne @advance
    lda $0c36
    bpl @advance
@reject:
    lda #$26
    jsl $0485b6
    rtl
@advance:
    ldy recipient
    lda stats+2,y
    inc
    cmp #99
    bcc @store
    lda #99
@store:
    sta stats+2,y
    jsl $008a28
    rep #$20
    lda [$00],y
    sta $70
    clc
    adc power,x
    sta $0744
    iny
    iny
    sep #$20
    lda [$00],y
    sta $72
    adc power+2,x
    sta $0746
    iny
    rep #$20
    lda [$00],y
    sta stats+15,x
    iny
    iny
    sep #$20
    lda [$00],y
    sta stats+17,x
    iny
    rep #$20
    lda [$00],y
    sta hpGoal
    iny
    iny
    lda [$00],y
    clc
    adc maxKi,x
    sta kiGoal
    iny
    iny
    sep #$20
    lda [$00],y
    sta stats+14,x
    inc phase
    lda $073b
    and #$bf
    sta $073b
; Shared with Shenron. Update the persistent and live 24-bit BP values.
addPower:
    phx
    lda #0
    xba
    lda stats+28,x
    sta $00
    asl
    clc
    adc $00
    tax
    rep #$20
    lda $7e4c00,x
    clc
    adc $70
    sta $7e4c00,x
    sep #$20
    lda $7e4c02,x
    adc $72
    sta $7e4c02,x
    plx
    rep #$20
    lda power,x
    clc
    adc $70
    sta power,x
    sep #$20
    lda power+2,x
    adc $72
    sta power+2,x
    rtl
cancel:
    lda $48
    bpl @done
    lda #1
    sta $4f
    jsl $01bead
    lda #6
    sta phase
@done:
    rtl
grow:
    jsl $01f128
    ldy recipient
    stz completed
    rep #$20
    lda maxHp,y
    clc
    adc #11
    cmp hpGoal
    bcc @hp
    lda completed
    ora #$80
    sta completed
    lda hpGoal
@hp:
    sta maxHp,y
    lda maxKi,y
    clc
    adc #4
    cmp kiGoal
    bcc @ki
    lda completed
    ora #$40
    sta completed
    lda kiGoal
@ki:
    sta maxKi,y
    sep #$20
    jsl $01e547
    bcc @draw
    lda completed
    and #$c0
    cmp #$c0
    bne @draw
    stz completed
    lda #4
    sta phase
    jsl $018bc1
    ldy #$4032
    sty $00
    jsl spend
@draw:
    sep #$20
    jsl $018d38
    jsl $01b67a
    rtl
.assert * = $01e547, error, "Porunga size changed"

.segment "WISH_HP"
.org $01e5a2
halve:
    lda #32
    jsl $01f150
    bne @done
    jsl $01f128
    ldy recipient
    rep #$20
    lda enemyHp,y
    lsr
    bne @goal
    lda #1
@goal:
    sta hpGoal
    sep #$20
@done:
    rtl
drain:
    jsl $01f128
    ldy recipient
    lda $0e00,y
    beq @next
    rep #$20
    lda enemyHp,y
    sec
    sbc #8              ; Preserve Rev 1 unsigned wrap for low HP.
    cmp hpGoal
    bcs @store
@next:
    sep #$20
    inc cursor
    lda cursor
    cmp #5
    bcc @more
    jsl $018bc1
    rep #$20
    lda #$2032
    sta $00
    sep #$20
    jsl spend
    lda #4
    bra @advance
@more:
    lda #9
@advance:
    sta phase
    rep #$20
    lda hpGoal
@store:
    sta enemyHp,y
    sep #$20
    jsl $01ae52
    jsl $01b67a
    rtl
.assert * = $01e615, error, "Enemy wish size changed"
.endscope
