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
    .word .loword(checkHp), .loword(tickHp), .loword(pause), $dd59
checkHp:
    lda #$80
    sta $074a
    jsl $01f165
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
    jsl $0384ee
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
    jsl $0385d6
    lda stats+2,x
    jsl $0385c7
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

.segment "RESTORE_KI"
.org $01de95
planKi:
    rep #$20
    lda maxKi,x
    sta kiGoal
    sep #$20
    inc phase
    stz timer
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

.segment "RESTORE_BOTH"
.org $01e01b
    lda phase
    jsr $bf44
    .word .loword(checkBoth), .loword(tickBoth), .loword(pause), $dd59
checkBoth:
    lda $073b
    bpl planBoth
    lda #$c0
    sta $074a
    jsl $01f165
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
    .word .loword(nextMember), .loword(refresh), $dd59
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
    jsl $0384ee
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
.endscope
