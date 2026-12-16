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
