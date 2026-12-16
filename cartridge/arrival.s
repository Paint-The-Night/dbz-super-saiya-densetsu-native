; King's planet training time determines when Goku returns to Earth.
.segment "GOKU_ARRIVAL"
.org $03ebc9
.a8
.i16
scheduleGoku:
    lda $01b6
    cmp #16
    bcs @late
    lda $0174
    ora #2
    sta $0174
    bra @start
@late:
    cmp #18
    bcs :+
    lda #0
    bra @mark
:   cmp #20
    bcs :+
    lda #1
    bra @mark
:   cmp #25
    bcs :+
    lda #2
    bra @mark
:   cmp #36
    bcs :+
    lda #3
    bra @mark
:   cmp #46
    bcs :+
    lda #4
    bra @mark
:   lda #5
@mark:
    jsl $039b7f
    lda $0170,x
    ora $11
    sta $0170,x
@start:
    lda #6
    sta $0171
    lda #$1e
    sta $0173
    lda #78
    jsl $03f7de
    rtl
.assert * = $03ec21, error, "arrival size changed"

; Check for a two-byte support card record. Carry is clear on a match.
.segment "FIND_CARD"
.org $01c6ae
findSupportCard:
    sta $00
    lda $01b2
    asl
    sta $02
    stz $03
    ldy #0
@next:
    lda $0100,y
    cmp $00
    beq @found
    iny
    iny
    cpy $02
    bcc @next
    rtl
@found:
    clc
    rtl
.assert * = $01c6cb, error, "inventory search size changed"

; A holds the growth path and Y the destination offset within the team.
.segment "LOAD_HERO"
.org $03e461
loadSavedHero:
    phy
    phx
    sty $02
    pha
    lda #0
    xba
    pla
    rep #$20
.a16
    .repeat 5
        asl
    .endrepeat
    sta $00
    lda #$0b00
    clc
    adc $02
    tay
    lda #$2800
    clc
    adc $00
    tax
    lda #31
    mvn #$7e,#$00
    sep #$20
.a8
    lda #0
    pha
    plb
    plx
    ply
    rtl
.assert * = $03e490, error, "hero transfer size changed"

.segment "PARTY_ORDER"
.org $03e4bf
clearActiveSlots:
    ldy #0
@next:
    lda #0
    sta $0b00,y
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl

savePartyOrder:
    ldx #0
    ldy #0
@next:
    lda $0b00,y
    cmp #$c0
    bcc @skip
    lda $0b1c,y
    sta $0190,x
    inx
@skip:
    jsl $008af1
    cpy #9*32
    bcc @next
    lda #$ff
    sta $0190,x
    rtl

restorePartyOrder:
    stz $10
    ldx #0
    ldy #0
@next:
    lda $0190,x
    cmp #$ff
    beq @end
    jsl loadSavedHero
    inc $10
    inx
    jsl $008af1
    cpy #9*32
    bcc @next
@end:
    rtl
.assert * = $03e514, error, "party order size changed"

.segment "CLEAR_TEAMS"
.org $03effd
clearFieldTeam:
    ldy #9*32-2
    rep #$20
.a16
    lda #0
@next:
    sta $0b00,y
    dey
    dey
    bpl @next
    sep #$20
.a8
    rtl
clearEnemyTeam:
    ldy #5*32-2
    rep #$20
.a16
    lda #0
@next:
    sta $0e00,y
    dey
    dey
    bpl @next
    sep #$20
.a8
    rtl
.assert * = $03f021, error, "team clear size changed"

.segment "NAMEK_ARRIVAL"
.org $03ec63
landOnNamek:
    ldy #0
@findGoku:
    lda $0190,y
    beq @remove
    cmp #$ff
    beq @prepare
    iny
    bra @findGoku
@remove:
    lda $0191,y
    sta $0190,y
    cmp #$ff
    beq @prepare
    iny
    bra @remove
@prepare:
    stz $01d7
    lda #$80
    sta $01bc
    lda #1
    sta $0d59
    jsl clearFieldTeam
    jsl restorePartyOrder
    lda $10
    sta $01bb
    lda #23
    jsl findSupportCard
    bcs @members
    lda #1
    sta $0170
@members:
    ldy #0
@slot:
    lda $0b00,y
    cmp #$c0
    bcc @next
    lda $0b1c,y
    phy
    jsl $039b7f
    lda $0170,x
    ora $11
    sta $0170,x
    ply
@next:
    jsl $008af1
    cpy #5*32
    bcc @slot
    lda #$80
    sta $1648
    lda #18
    sta $01d8
    lda #1
    sta $164b
    sta $01e2
    sta $0d59
    sta $01d2
    lda #11
    sta $01d3
    rtl
.assert * = $03ece8, error, "Namek arrival size changed"

.segment "CAPSULE_ARRIVAL"
.org $03ee2a
.a8
.i16
boardCapsule:
    stz $0c3e
    stz $01e2
    stz $01d2
    lda #13
    sta $01d3
    jsl clearFieldTeam
    lda #$c0
    sta f:$7e2800
    ldy #0
    tya
    jsl $03e461
    inc $01bb
    lda $0180
    beq @firstVisit
    lda $0170
    ora #2
    sta $0170
    bra @greeting
@firstVisit:
    lda #13
    sec
    sbc $0b02
    sta $164d
    stz $164c
    jsl $03c64a
@greeting:
    lda #80
    jsl $03f7de
    rtl
.assert * = $03ee73, error, "capsule arrival size changed"
