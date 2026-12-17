; $03:FD64. After Goku's solo duel at the ship, restore everyone
; except Goku. Flag 28 selects Jeice when set and Burter otherwise.
.segment "SHIP_REMATCH"
.org $03fd64
.a8
.i16
shipRematch:
    lda $1648
    bpl @done
    lda $01d8
    cmp #50
    bne @done
    lda $0171
    and #8
    bne @done
    lda $0ea3
    cmp #81
    bne @done
    lda $15fa
    bmi @select
@done:
    rtl
@select:
    lda $0171
    ora #8
    sta $0171
    lda $15f1
    beq @unchanged
    lda $0173
    and #16
    beq @burter
    lda #79
    bra @start
@burter:
    lda #80
    bra @start
@unchanged:
    lda $0173
    and #16
    beq @other
    lda #104
    bra @start
@other:
    lda #105
@start:
    sta $0ea3
    stz $15fa
    lda $0173
    ora #$30
    sta $0173
    stz $0c40
    rep #$20
.a16
    lda #1976
    sta $01aa
    sec
    sbc #128
    sta $01a6
    lda #856
    sta $01ac
    sec
    sbc #120
    sta $01a8
    sep #$20
.a8
    ldx #0
@findGoku:
    lda $0190,x
    beq @remove
    cmp #$ff
    beq @return
    inx
    bra @findGoku
@remove:
    lda $0191,x
    sta $0190,x
    inx
    cmp #$ff
    bne @remove
    stz $01bb
    ldx #0
@count:
    lda $0190,x
    inx
    cmp #$ff
    beq @load
    inc $01bb
    bra @count
@load:
    jsl $03e4f4
@return:
    rtl
.assert * = $03fe0e, error, "ship rematch size changed"

; $05:D28D. Preserve the identities used to undo Body Change.
.segment "BODY_CHANGE"
.org $05d28d
.a8
.i16
bodyChange:
    lda #2
    sta $15f1
    ldx $14c3
    stx $15f2
    ldx $14c5
    stx $15f4
    lda $1401
    sta $15f6
    lda $1441
    sta $15f7
    lda $141b
    sta $15f8
    lda $145b
    sta $15f9
    ldx #13
@exchange:
    lda $1400,x
    pha
    lda $1440,x
    sta $1400,x
    pla
    sta $1440,x
    dex
    bpl @exchange
    lda $141b
    sta $145b
    lda #49
    sta $1401
    lda #4
    sta $141b
    lda $1400
    ora #$80
    sta $1400
    lda $1440
    and #$7f
    sta $1440
    lda $1418
    ora #$70
    sta $1418
    ldy #10
    sty $1403
    stz $0c37
    stz $0c36
    stz $01ee
    lda #0
    jmp $dd51
.assert * = $05d306, error, "body change size changed"
