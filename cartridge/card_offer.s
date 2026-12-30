; Two columns of three cards per page, shared by shops and the rescue.
.segment "CARD_PAGE"
.org $01b317
.a8
.i16
cardNameOffsets:
.repeat 6, slot
    .word 2*(32*(4+2*(slot/2))+8+9*(slot .mod 2))
.endrepeat
firstCardOnPage:
    lda #0
    xba
    lda $0d63
    asl
    sta $10
    asl
    clc
    adc $10
    sta $1f
    rtl

.segment "CARD_CURSOR"
.org $03aa92
moveCardCursor:
    lda $48
    and #15
    beq @direction
    lda #1
    jsl $0485b6
@direction:
    lda $48
    lsr
    bcs @horizontal
    lsr
    bcc @vertical
@horizontal:
    lda $0d62
    eor #1
    sta $0d62
    and #1
    beq @done
    lda $0c3f
    inc
    cmp $7e2261
    bcc @done
    dec $0d62
@done:
    rtl
@vertical:
    lsr
    bcs @down
    lsr
    bcc @doneUp
    dec $0d62
    dec $0d62
    bpl @doneUp
    lda $0d63
    beq @top
    dec $0d63
    lda $0d62
    and #1
    ora #4
    sta $0d62
@doneUp:
    rtl
@top:
    lda $0d62
    and #1
    sta $0d62
    rtl
@down:
    inc $0d62
    inc $0d62
    lda $0d62
    cmp #6
    bcc @samePage
    jsl firstCardOnPage
    clc
    adc $0d62
    sta $10
    and #$fe
    cmp $7e2261
    bcs @stay
    inc $0d63
    lda $10
    cmp $7e2261
    bcc @keepColumn
    stz $0d62
    rtl
@keepColumn:
    lda $0d62
    and #1
    sta $0d62
    rtl
@samePage:
    lda $0c3f
    inc
    inc
@checkSlot:
    cmp $7e2261
    bcc @doneUp
    dec $0d62
    dec
    bra @checkSlot
@stay:
    dec $0d62
    dec $0d62
    rtl

cardCursorOffset:
    lda #0
    xba
    lda $0d62
    asl
    tax
    rep #$20
.a16
    lda cardNameOffsets,x
    dec
    dec
    tax
    sep #$20
.a8
    rtl

.segment "RESCUE_CARD"
.org $03bb87
offerRescueCard:
    lda $1669
    and #$7f
    jsr $8000
    .word .loword(@open), .loword(@input)
@open:
    stz $0d62
    lda #$3b
    sta $0d66
    jsl $01a4eb
    jsl $01b67a
    lda #$81
    sta $1669
    rtl
@input:
    lda $47
    bmi @offer
    lda $48
    and #15
    beq @blink
    jsl cardCursorOffset
    jsl moveCardCursor
    jsl firstCardOnPage
    clc
    adc $0d62
    sta $0c3f
    jsl $03a710
    stz a:$004f
@blink:
    jsl cardCursorOffset
    jsl $01d206
    rtl
@offer:
    lda #0
    xba
    lda $0c3f
    asl
    tay
    lda $0100,y
    cmp #5              ; HP and Ki cards
    bcc @accept
    cmp #8              ; full recovery
    beq @accept
    cmp #14             ; Shenron
    beq @accept
    cmp #15             ; Porunga
    beq @accept
    lda #2
    jsl $0485b6
    rtl
@accept:
    lda #3
    jsl $0485b6
    lda #0
    sta $0100,y
    sta $0101,y
    jsl $01c639
    stz $1669
    rtl

; Inventory operations shared by shops, dialogue and support items.
; See give_support_card and discard_support_card in engine/dialogue.c.
.scope Inventory
.segment "INVENTORY"
.org $01c639
.a8
.i16
compact:
    ldx #0
@scan:
    lda $0101,x
    bne @next
    jsr .loword(shift)
@next:
    inx
    inx
    cpx #48
    bcc @scan
    dec $01b2
    bpl @done
    stz $01b2
@done:
    rtl
shift:
    rep #$20
    lda $0102,x
    sta $0100,x
    stz $0102,x
    lda $7e2ba2,x
    sta $7e2ba0,x
    lda #0
    sta $7e2ba2,x
    sep #$20
    rts
give:
    lda #0
    xba
    lda $01b2
    asl
    tay
    lda $1640
    sta $0100,y
    tax
    cpx #26
    bne @normal
    lda $0ea3
    cmp #5
    bne @normal
    lda #$84
    bra @store
@normal:
    lda $01c584,x
@store:
    sta $0101,y
    inc $01b2
    rtl
discardByType:
    jsl $01c6ae
    bcs @done
    lda #0
    sta $0100,y
    sta $0101,y
    jsl compact
@done:
    rtl
.assert * = $01c6ae, error, "Inventory size changed"
.endscope
