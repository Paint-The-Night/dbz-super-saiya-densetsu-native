; Rev 1 counterparts of the routines in src/engine/recovery.c.
.scope Recovery
phase = $073c
timer = $073d
hpGoal = $0740
kiGoal = $0742
recipient = $0748
stats = $0b00
hp = stats+3
ki = stats+5
maxHp = stats+10
maxKi = stats+12
path = stats+28
cursor = $0d62
levelSlots = $0d92
levelScene = $0d95
.a8
.i16

.segment "RESTORE_HP"
.org $01dc60
    lda phase
    jsr $bf44
    .word .loword(checkHp), .loword(tickHp), .loword(pause), .loword(finishRecovery)
checkHp:
    lda #$80
    sta $074a
    jsl checkRecipient
    bcs planHp
    jmp .loword(done)
planHp:
    rep #$20
    lda maxHp,x
    sta hpGoal
    sep #$20
    inc phase
    stz timer
    lda a:$0061
    bne battle
return:
    rtl
battle:
    lda $0d7c
    cmp #14
    beq return
    jsl clearQueue
    rep #$20
    lda hp,x
    cmp #6
    sep #$20
    bcs return
    lda path,x
    beq queue
    cmp #1
    beq queue
    cmp #7
    bne done
queue:
    rep #$20
    txa
    lsr
    sep #$20
    sta levelSlots
    lda #$ff
    sta levelSlots+1
    lda #$80
    sta levelScene
    rep #$20
    txa
    tay
    sep #$20
    jsl Growth::belowCap
    bcc done
    lda stats,y
    and #$22
    bne boosted
    lda path,y
    bne grow
    lda $0c36
    bpl grow
boosted:
    stz levelScene
    rtl
grow:
    jsl Growth::pathFromX
    lda stats+2,x
    jsl Growth::rowOffset
    rep #$20
    lda [$00],y
    sta $70
    iny
    iny
    sep #$20
    lda [$00],y
    sta $72
    iny
    rep #$20
    iny
    iny
    iny
    lda [$00],y
    sta maxHp,x
    sta hpGoal
    iny
    iny
    lda [$00],y
    clc
    adc maxKi,x
    sta maxKi,x
    sep #$20
    iny
    iny
    lda [$00],y
    sta stats+14,x
    jsl $01e484
done:
    rtl
tickHp:
    jsl $01f46f
    inc timer
    rep #$20
    ldx recipient
    lda hp,x
    clc
    adc #11
    sta hp,x
    cmp hpGoal
    bcc @done
    lda hpGoal
    sta hp,x
    inc phase
    stz timer
@done:
    sep #$20
    rtl
pause:
    lda #48
    jmp $f150
.assert * = $01dd59, error, "HP recovery size changed"

; The level-up branch leaves battle for the queued growth scene.
; Ordinary recovery restores the previous field or battle menu.
.macro removeUsedCard
    stz $0d00
    stz $0d04
    stz $073b
    stz phase
    stz timer
    stz $0d6a
    jsl $018bc1
    stz $0100,x
    stz $0101,x
    jsl $01c639
.endmacro
.macro resetMenu
    lda #3
    jsl $01bf08
    stz $0d63
    stz $0d68
    stz $0d60
    stz $110b
.endmacro
finishRecovery:
    lda levelScene
    bpl finishCard
    lda a:$61
    beq finishCard
    jsl $01c116
    stz cursor
    removeUsedCard
    resetMenu
    stz levelScene
    stz $0d7d
    lda #$84
    sta scene
    lda #30
    sta $15e8
    lda #$80
    sta $0d67
    ldx recipient
    lda maxKi,x
    sta ki,x
    lda $01d7
    bpl :+
    lda $0c40
    sta $07bb
    lda #1
    sta $0c40
    lda #$80
    sta $07bc
:   rtl
finishCard:
    jsl $01c116
    removeUsedCard
    lda a:$61
    bne @battle
    jsl $01894a
    rtl
@battle:
    resetMenu
    rtl

; Fixed amounts are capped at the fighter's maximum. Full restoration
; uses the same tick and pause handlers but may start a growth scene.
.macro fixedRecovery amount, mask, current, maximum, goal, update
    .local check, save, done
    lda phase
    jsr $bf44
    .addr check, update, pause, finishCard
check:
    lda #mask
    sta $074a
    jsl checkRecipient
    bcc done
    rep #$20
    lda current,x
    clc
    adc #amount
    cmp maximum,x
    bcc save
    lda maximum,x
save:
    sta goal
    sep #$20
    inc phase
    stz timer
done:
    rtl
.endmacro
restoreFifty:
    fixedRecovery 50, $80, hp, maxHp, hpGoal, tickHp
restoreTwentyFive:
    fixedRecovery 25, $80, hp, maxHp, hpGoal, tickHp
restoreAllKi:
    lda phase
    jsr $bf44
    .addr checkKi, tickKi, pause, finishCard
checkKi:
    lda #$40
    sta $074a
    jsl checkRecipient
    bcc kiDone
.assert * = $01de95, error, "recovery dispatch length"

.segment "RESTORE_KI"
.org $01de95
planKi:
    rep #$20
    lda maxKi,x
    sta kiGoal
    sep #$20
    inc phase
    stz timer
kiDone:
    rtl
tickKi:
    jsl $01f46f
    inc timer
    rep #$20
    ldx recipient
    lda ki,x
    clc
    adc #4
    sta ki,x
    cmp kiGoal
    bcc @done
    lda kiGoal
    sta ki,x
    inc phase
@done:
    sep #$20
    rtl
.assert * = $01decd, error, "Ki recovery size changed"

restoreTenKi:
    fixedRecovery 10, $40, ki, maxKi, kiGoal, tickKi
.assert * = $01df03, error, "Ki recovery dispatch length"

.segment "RESTORE_BOTH"
.org $01e01b
    lda phase
    jsr $bf44
    .word .loword(checkBoth), .loword(tickBoth), .loword(pause), .loword(finishRecovery)
checkBoth:
    lda $073b
    bpl planBoth
    lda #$c0
    sta $074a
    jsl checkRecipient
    bcc bothDone
planBoth:
    ldx recipient
    jsl planHp
    jsl planKi
    lda #1
    sta phase
    sta $0d60
bothDone:
    rtl
tickBoth:
    jsl tickHp
    jsl tickKi
    lda phase
    cmp #3
    bcc @continue
    lda #2
    bra @save
@continue:
    lda #1
@save:
    sta phase
    rtl
.assert * = $01e066, error, "combined recovery size changed"

.segment "SHENRON"
.org $01e1d3
    lda phase
    jsr $bf44
    .word .loword(startParty), .loword(tickBoth), .loword(waitPortrait)
    .word .loword(nextMember), .loword(refresh), .loword(finishRecovery)
startParty:
    jsl planBoth
    lda a:$0061
    beq @done
    lda levelScene
    bmi @done
    stz $20
    stz $21
    jsl clearQueue
    lda #0
    jsl checkPath
    lda #1
    jsl checkPath
    lda #7
    jsl checkPath
    lda levelSlots
    cmp #$ff
    beq @done
    lda #$80
    sta levelScene
@done:
    rtl
checkPath:
    jsl $03f021
    bcs @done
    rep #$20
    lda hp,y
    cmp #6
    sep #$20
    bcs @done
    phx
    ldx $20
    inc $20
    rep #$20
    tya
    lsr
    sep #$20
    sta levelSlots,x
    plx
    jsl Growth::belowCap
    bcc @done
    lda stats,y
    and #$22
    bne @boosted
    lda path,y
    bne @apply
    lda $0c36
    bpl @apply
@boosted:
    stz levelScene
    rtl
@apply:
    ; Y identifies the queued fighter. X still identifies the recipient.
    phy
    jsl grow
    ply
@done:
    rtl
clearQueue:
    lda #$ff
    sta levelSlots
    sta levelSlots+1
    sta levelSlots+2
    rtl
waitPortrait:
    lda #24
    jmp $f150
nextMember:
    inc cursor
    lda cursor
    cmp $01bb
    bcc @next
    dec cursor
    jsl $01f128
    lda #5
    sta phase
    rtl
@next:
    inc phase
    jsl $01f128
    jsl $018d38
    rtl
refresh:
    lda #1
    sta phase
    jsl $01b6bf
    jsl planBoth
    lda #$80
    sta $0d74
    rtl
.assert * = $01e2a5, error, "Shenron size changed"
.segment "CARD_CHECKS"
.org $01f165
.a8
.i16
; The mask selects HP, Ki, attack, defense and school tests in order.
; Set carry if any requested change would affect the recipient.
checkRecipient:
    ldx recipient
checkMask:
    lda $074a
    asl
    bcc :+
    pha
    jsl needsHp
    pla
    bcs eligible
:   asl
    bcc :+
    pha
    jsl needsKi
    pla
    bcs eligible
    bcc noEffect
:   asl
    bcc :+
    pha
    jsl needsAttack
    pla
    bcs eligible
:   asl
    bcc :+
    pha
    jsl needsDefense
    pla
    bcs eligible
:   asl
    bcc noEffect
    jsl needsTechnique
    bcc noEffect
eligible:
    sec
    rtl
noEffect:
    sep #$20
    lda $0d7c
    cmp #14
    beq @party
@warn:
    stz $073b
    stz phase
    lda #10
    sta $0d68
    lda #17
    jsl $01be70
    clc
    rtl
@party:
    cpx #0
    beq @warn
    clc
    rtl
needsHp:
    rep #$20
    lda hp,x
    cmp maxHp,x
    bcc belowMax
    sep #$20
    clc
    rtl
belowMax:
    sep #$20
    sec
    rtl
needsKi:
    rep #$20
    lda ki,x
    cmp maxKi,x
    bcc belowMax
    sep #$20
    clc
    rtl
needsAttack:
    lda $0143,x
    cmp #8
    bne belowMax
    clc
    rtl
needsDefense:
    lda $0144,x
    cmp #8
    bne belowMax
    clc
    rtl
needsTechnique:
    lda $0145,x
    cmp #5
    bne belowMax
    clc
    rtl
checkParty:
    phx
    lda #0
    xba
    lda $01bb
    rep #$20
    dec
    .repeat 5
        asl
    .endrepeat
    tax
    sep #$20
    lda #$c0
    sta $074a
@next:
    sep #$20
    jsl checkMask
    bcs @done
    rep #$20
    txa
    sec
    sbc #32
    tax
    bcs @next
@done:
    sep #$20
    plx
    rtl
checkHand:
    phx
    ldx #24
    lda #$38
    sta $074a
@next:
    jsl checkMask
    bcs @done
    .repeat 6
        dex
    .endrepeat
    bpl @next
@done:
    plx
    rtl

; Porunga skips wishes already used on this particular card.
wishCursor:
    lda #2
    sta $0d64
    jsl wishPosition
    jsl moveWish
    lda $47
    and #12
    bne @bright
    lda a:$4f
    and #7
    bne @done
    jsl wishPosition
    lda a:$4f
    and #8
    beq :+
    lda #$27
    bra @write
@bright:
:   lda #$28
@write:
    sta $7e3000,x
    inx
    lda #$29
    sta $7e3000,x
    jsl $01b67a
@done:
    rtl
moveWish:
    lda #0
    xba
    lda $0d7c
    asl
    tay
    lda $48
    and #12
    beq @done
    rep #$20
    lda #$2401
    sta $7e3000,x
    sep #$20
    lda $48
    cmp #8
    bne @down
@up:
    dec cursor
    bpl :+
    lda #2
    sta cursor
:   jsl wishSpent
    bcs @up
@done:
    rtl
@down:
    inc cursor
    lda cursor
    cmp #3
    bcc :+
    stz cursor
:   jsl wishSpent
    bcs @down
    rtl
wishSpent:
    lda #0
    xba
    lda cursor
    tax
    lda $01f2fc,x
    sta $00
    jsl $018bc1
    lda $7e2ba0,x
    and $00
    beq :+
    sec
    rtl
:   clc
    rtl
wishPosition:
    lda #0
    xba
    lda cursor
    asl
    tax
    rep #$20
    lda f:wishRows,x
    tax
    sep #$20
    rtl
wishRows:
    .word $0106,$0206,$0286
.assert * = $01f2fc, error, "card check and wish cursor length"
.endscope
