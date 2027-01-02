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
quarterHit:
; A quarter of the target's HP must be at least one.
    cmp #$4e
    bne @substitute
    jsr $b6c0
    rep #$20
.a16
    lda $0003,y
    lsr
    lsr
    sep #$20
.a8
    bne @done
    lda #1
    sta $14cd
@done:
    rts
@substitute:
    cmp #$44
    bne @other
@roll:
    jsl $0082a3
    lda $2f
    and #7
    cmp #5
    bcs @roll
    .repeat 5
        asl
    .endrepeat
    xba
    lda #0
    xba
    tay
    lda $0e00,y
    and #$40
    beq @roll
    lda $0e17,y
    clc
    adc #20
    bcc @save
    lda #255
@save:
    sta $0e17,y
    lda $0e01,y
    sta $14d5
    sta $1420
    stz $14d6
    cpy $14c5
    bne @load
    inc $14d6
@load:
    jsl $1d8583
    stz $153b
    rts
@other:
.assert * = $05a394, error, "substitution check"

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

.scope TechniqueEffects
; $4e transfers a quarter of the target's current HP. The original
; addition does not clamp the attacker to maximum HP.
drainHP:
    cmp #$4e
    bne boost
    lda $14cc
    beq @message
    lda $14cd
    cmp #2
    bcc @message
    jsr $b6c0
    rep #$20
.a16
    lda $0003,y
    lsr
    lsr
    sta $14cf
    lda $0003,y
    sec
    sbc $14cf
    sta $0003,y
    sep #$20
.a8
    jsr $b6b2
    rep #$20
.a16
    lda $0003,y
    clc
    adc $14cf
    sta $0003,y
    sep #$20
.a8
    stz $14d1
@message:
    ldx #0
    ldy #$5404
    jmp $a8e9

; The enemy can raise power once per slot. Fighter 47 gains a
; quarter instead of half. Cap the sum at the 24-bit maximum.
boost:
    cmp #$4b
    bne markParty
    lda #0
    xba
    lda $14c5
    .repeat 4
        lsr
    .endrepeat
    tax
    lda f:$05a988,x
    and $1529
    bne @cue
    lda f:$05a988,x
    ora $1529
    sta $1529
    jsr $b6b2
    rep #$20
.a16
    lda $0007,y
    sta $00
    sep #$20
.a8
    lda $0009,y
    sta $02
    lsr $02
    ror $01
    ror $00
    lda $0001,y
    cmp #47
    bne @add
    lsr $02
    ror $01
    ror $00
@add:
    rep #$20
.a16
    lda $0007,y
    clc
    adc $00
    sta $0007,y
    sep #$20
.a8
    lda $0009,y
    adc $02
    sta $0009,y
    bcc @cue
    lda #255
    sta $0007,y
    sta $0008,y
    sta $0009,y
@cue:
    lda #4
    sta a:$00b6
@message:
    ldx #0
    ldy #$ffff
    jmp $a907

markParty:
    cmp #$40
    bne weaken
    ldy #0
@hero:
    lda $0b18,y
    ora #$70
    sta $0b18,y
    jsr $96e2
    cpy #9*32
    bcc @hero
    ldy #0
@foe:
    lda $0e18,y
    ora #$70
    sta $0e18,y
    jsr $96e2
    cpy #5*32
    bcc @foe
    jsr $b6c0
    lda $0018,y
    ora #$70
    sta $0018,y
    rts

weaken:
    cmp #$2b
    bne drainKi
    lda #0
    xba
    lda $14c3
    .repeat 4
        lsr
    .endrepeat
    tax
    rep #$20
.a16
    lda f:$05a988,x
    and $152a
    bne @done
    lda f:$05a988,x
    ora $152a
    sta $152a
    sep #$20
.a8
    jsr $b6c0
    lda $0017,y
    lsr
    sta $00
    lsr
    clc
    adc $00
    sta $0017,y
@done:
    sep #$20
    rts

; Writing the divisor starts division before the new dividend is
; written. The matching C routine uses the previous defense product.
drainKi:
    cmp #$4c
    bne disable
    lda $14cc
    beq @end
    ldx #0
    lda $14cd
    cmp #2
    bcc @end
    beq @choose
    ldx #8
@choose:
    stx $00
    lda #0
    xba
    lda $2f
    and #7
    ora $00
    tax
    lda f:$05a99a,x
    sta $4206
    jsr $b6c0
    rep #$20
.a16
    lda $000c,y
    sta $4204
    .repeat 8
        nop
    .endrepeat
    lda $4214
    sta $00
    lda $0005,y
    sec
    sbc $00
    bcs @store
    lda $0005,y
    sta $00
    lda #0
@store:
    sta $0005,y
    sep #$20
.a8
    lda $00
    bne @display
    lda #1
    sta $14cd
    rts
@display:
    stz $02
    jsl $1c8044
    ldy #83
    pla
    pla
@end:
    rts

disable:
    cmp #$50
    bne @next
    lda $14cc
    bne @hit
    stz $14cd
    bra @result
@hit:
    lda $2f
    and #1
    inc
    sta $00
    lda #8
    jsr $a90d
    lda #2
    sta $14cd
@result:
    ldx #2
    ldy #$210c
    jmp $a8e9
@next:
.assert * = $05a87b, error, "technique effect length"
.endscope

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
    jsr $b760
    ldy #0
    cmp #0
    bne @save
    lda $14c7
    ora #$80
    sta $14c7
    ldy #93
@save:
    sty $14e0
.assert * = $05aa2a, error, "message 93"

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

; A temporary opponent occupies the fifth enemy slot. Swap the
; full 32-byte fighter records back before checking the outcome.
temporaryOpponent:
    lda $14ee
    beq @choose
    ldx $14ef
    ldy #128
@swap:
    lda $0e00,y
    pha
    lda $0b00,x
    sta $0e00,y
    pla
    sta $0b00,x
    inx
    iny
    cpy #160
    bcc @swap
    dec $14ee
    bne @scan
    jmp .loword(@finish)
@choose:
    lda $14c2
    and #1
    bne @finish
    lda $14c7
    and #4
    bne @finish
    jsr $b6b2
    lda $0001,y
    jsr $b572
    cmp #15
    bne @finish
    lda $0012,y
    cmp #28
    bne @finish
    lda $4f
    and #3
    beq @finish
    lda $2f
    and #8
    ora #1
    sta $14ee
    ldx #0
    cmp #1
    bne @scan
    lda #0
    xba
    lda $31
    and #$60
    tax
@scan:
    lda $0b00,x
    and #$c0
    cmp #$c0
    bne @next
    lda $0b18,x
    bpl @next
    lda $0b01,x
    jsr $b572
    cmp #15
    beq @next
    stx $14ef
    bra @finish
@next:
    jsr $96d7
    cpx #288
    bcc @scan
    stz $14ee
@finish:
    lda #$70
    sta $00
@done:
.assert * = $059ec1, error, "temporary opponent size changed"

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
