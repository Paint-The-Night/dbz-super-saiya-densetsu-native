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

; Restore any prior exchange before checking the new target.
.segment "CHANGE_CHECK"
.org $05a2be
.a8
.i16
checkBodyChange:
    cmp #$4d
    bne @next
    lda $15f1
    beq @group
    ldx $15f2
    lda $0b1b,x
    pha
    lda $145b
    sta $0b1b,x
    pla
    sta $145b
    ldy #0
    lda #13
    sta $10
@swap:
    lda $0b00,x
    pha
    lda $1440,y
    sta $0b00,x
    pla
    sta $1440,y
    inx
    iny
    dec $10
    bpl @swap
    stz $15f1
@group:
    lda $0ea3
    cmp #81
    bne @bag
    lda #3
    sta $14cc
    sta $14cd
    lda #1
    sta $15f1
@done:
    rts
@bag:
    lda #24
    jsl $1d8a85
    beq @frog
    lda $14cc
    beq @done
    lda $14cd
    cmp #2
    bcc @done
    lda #1
    sta $15f1
    rts
@frog:
    jsl $1d8ab3
    lda #$80
    sta $15f1
    stz $14cc
    rts
@next:
.assert * = $05a332, error, "change check size changed"

.segment "CHANGE_MESSAGE"
.org $05a683
bodyChangeMessage:
    cmp #$4d
    bne @next
    lda $15f1
    bpl @normal
    jsl removeFighter
    jsl $1d8583
    lda #4
    sta $b6
    ldx #1
    ldy #$014b
    jmp $a907
@normal:
    lda $14cc
    beq @show
    lda $14cd
    cmp #2
    bcc @show
    lda #2
    sta $b6
@show:
    ldx #1
    ldy #$3a04
    jmp $a8e9
@next:
.assert * = $05a6ba, error, "change message size changed"

.segment "REMOVE_FIGHTER"
.org $05a9aa
removeFighter:
    lda #$83
    cpy #$1400
    bne @enemy
    sta $153b
    bra @clear
@enemy:
    sta $153c
    jsl $1d8c33
@clear:
    lda $0000,y
    and #$bf
    sta $0000,y
    lda #0
    sta $0003,y
    sta $0004,y
    phy
    lda #30
    jsr $c98f
    ply
    cpy #$1440
    bne @ally
    lda $14ee
    bne @done
    dec $0ea0
@done:
    rtl
@ally:
    lda $0001,y
    jsr $b572
    jsr .loword(defeatMask)
    lda $14d2
    ora $00
    sta $14d2
    rtl
defeatMask:
    ldx #1
    stx $00
    dex
@search:
    cmp f:defeatOrder,x
    beq @done
    asl $00
    inx
    cpx #7
    bcc @search
    stz $00
@done:
    rts
defeatOrder:
    .byte 9,1,15,10,11,12,13
.assert * = $05aa12, error, "remove fighter size changed"

.segment "CHANGE_KNOCKOUT"
.org $059d97
changeKnockout:
    lda $15f1
    cmp #2
    beq @ally
    jmp $9e2d
@ally:
    ldy $14c3
    cpy $15f2
    bne @enemy
    lda $0b03,y
    ora $0b04,y
    bne @enemy
    ldx $15f2
    ldy $15f4
    lda $0e1b,y
    sta $0b1b,x
    lda #12
    sta $10
@copy:
    lda $0e01,y
    sta $0b01,x
    inx
    iny
    dec $10
    bpl @copy
    ldx $15f2
    lda #0
    sta $0b03,x
    sta $0b04,x
    ldy $15f4
    lda $15f7
    sta $0e01,y
    lda $15f9
    sta $0e1b,y
    lda $0ea3
    cmp #81
    beq @enemy
    stz $15f1
@enemy:
    ldy $14c5
    cpy $15f4
    bne @done
    lda $0e03,y
    ora $0e04,y
    bne @done
    jsl restoreBodies
    ldy $15f4
    lda #0
    sta $0e00,y
    ldy $15f2
    lda $0b00,y
    ora #$c0
    sta $0b00,y
    rep #$20
.a16
    lda #6
    sta $0b03,y
    sep #$20
.a8
    lda $0b01,y
    pha
    jsr $b6b2
    pla
    sta $0001,y
@done:
.assert * = $059e2d, error, "change knockout size changed"

.segment "FORCE_CHANGE"
.org $059ec1
forceChange:
    lda $0ea3
    cmp #81
    bne @done
    jsr $b6c0
    cpy #$1440
    bne @done
    rep #$20
.a16
    lda $0003,y
    cmp #1
    sep #$20
.a8
    bne @done
    lda $15f1
    cmp #2
    beq @done
    lda #$81
    sta $15fa
    lda #9
    sta $0e14
    lda #5
    sta $0e16
    lda #$2e
    sta $0e12
    lda $0e18
    and #$8f
    sta $0e18
    lda $0b18
    ora #$70
    sta $0b18
@done:
.assert * = $059f07, error, "force change size changed"

.segment "RESTORE_BODIES"
.org $1d8bfc
restoreBodies:
    lda $15f1
    cmp #2
    bne @done
    ldx $15f2
    ldy $15f4
    lda $0b1b,x
    pha
    lda $0e1b,y
    sta $0b1b,x
    pla
    sta $0e1b,y
    lda #13
    sta $10
@swap:
    lda $0b00,x
    pha
    lda $0e00,y
    sta $0b00,x
    pla
    sta $0e00,y
    inx
    iny
    dec $10
    bpl @swap
    stz $15f1
@done:
    rtl
.assert * = $1d8c33, error, "restore bodies size changed"
