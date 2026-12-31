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
.org $03a6e1
; The same six-slot grid shows the bag for sales and stock for purchases.
; Keep the working list separate until the player accepts a trade.
.scope Merchant
phase = $07b0
slot = $0d62
page = $0d63
index = $0c3f
card = $0d7c
price = $07b2
count = $01b2
balance = $01b4
inventory = $0100
listing = $7e2220
size = $7e2261
prices = $01cb8b
dispatch:
    lda phase
    jsr $8000
    .addr openGrid, sellPrompt, sell, preview, moreSales
    .addr openGrid, buyPrompt, buy, previewStock, morePurchases, finish
openGrid:
    jsl firstCardOnPage
    clc
    adc slot
    sta index
    lda #$a0
    sta $0d00
    inc phase
drawGrid:
    lda #$3b
    sta $0d66
    jsl $01a4eb
    jsl $01b67a
    rtl
sellPrompt:
    jsl openMessage
    ldy #69
    jsl $03a3eb
    rtl
openMessage:
    lda #$a0
    sta $0d00
    jsl refresh
    jsl $01d5de
    inc phase
    rtl
sell:
    jsl $0188eb
    lda #$a0
    sta $0d00
    jsl showPrice
    lda $47
    bmi checkProtection
    lda $48
    bpl :+
    jmp .loword(restart)
:   jsl navigate
    rtl
checkProtection:
    lda #0
    xba
    lda index
    asl
    tax
    lda listing+1,x
    and #4
    beq creditSale
    stz $0d04
    ldx #$0350
    stx $10
    lda #$2e
    jsl $01a74e
    jsl $01b67a
    inc $0725
    jsl refresh
    jsl $01d5de
    ldy #85
    jsl $0089ac
    stz phase
    rtl
creditSale:
    lda #0
    xba
    lda card
    tax
    lda prices,x
    sta price
    rep #$20
.a16
    clc
    adc balance
    cmp #1000
    bcc :+
    lda #999
:   sta balance
    sep #$20
.a8
    dec count
    lda #0
    xba
    lda index
    asl
    tay
    lda #0
    sta inventory+1,y
    stz $0d04
    ; Clear both the name and the row of kana marks above it.
    xba
    lda slot
    asl
    tax
    rep #$20
.a16
    lda cardNameOffsets,x
    tax
    sep #$20
.a8
    phx
    jsl $01c630
    plx
    rep #$20
.a16
    txa
    sec
    sbc #64
    tax
    sep #$20
.a8
    jsl $01c630
    ldx #$0350
    stx $10
    lda #$2e
    jsl $01a74e
    jsl $01b67a
    ; Selling the final entry moves back one slot, even across pages.
    lda index
    inc
    cmp size
    bcc askAgain
    dec slot
    bpl askAgain
    dec page
    bpl previousPage
    stz page
    jmp .loword(restart)
previousPage:
    lda #5
    sta slot
askAgain:
    jsl refresh
    jsl $01d5de
    inc $0725
    ldy #70
    jsl $03a3eb
    inc phase
    rtl
restart:
    stz slot
    stz page
    stz $0d86
    stz $07af
    stz phase
    jsl $01b61e
    jsl refresh
    jsl $01d5de
    inc $0725
    ldy #27
    jsl $0089ac
    stz $0d04
    rtl
preview:
    lda #$a0
    sta $0d00
    lda #$80
    sta $0d86
    ldy #$0e80
    sty $0d7a
    lda #$91
    sta $0d75
    lda #$92
    sta $0d04
    ldy #$5068
    sty $0d06
    lda #0
    xba
    lda index
    asl
    tax
    lda listing,x
    sta $0d05
    lda #2
    sta phase
    rtl
moreSales:
    lda #$a0
    sta $0d00
    ldx #$0628
    jsl $01d54f
    lda $47
    bpl cancelSale
    ; Compact the inventory and copy it back to the selection buffer.
    jsl $01c639
    inc count
    rep #$20
.a16
    lda #63
    ldx #inventory
    ldy #$2220
    mvn #$00,#$7e
    sep #$20
.a8
    lda #0
    pha
    plb
    lda count
    sta size
    lda $0734
    bne farewell
    stz phase
    rtl
cancelSale:
    lda $48
    bpl :+
farewell:
    jsl $01c639
    inc count
    ldy #76
    stz $0d86
    stz $07af
    stz phase
    jsl $0089ac
:   rtl
buyPrompt:
    jsl openMessage
    jsl firstCardOnPage
    clc
    adc slot
    sta index
    ldy #80
    jsl $03a3eb
    rtl
buy:
    jsl $0188eb
    lda #$a0
    sta $0d00
    jsl showPrice
    lda $47
    bmi checkSpace
    lda $48
    bpl :+
    jmp .loword(restart)
:   jsl navigate
    rtl
checkSpace:
    lda count
    cmp #24
    bcc quote
    jsl refresh
    jsl $01d5de
    inc $0725
    ldy #83
    jmp .loword(reject)
quote:
    lda #0
    xba
    lda card
    tax
    lda prices,x
    sta price
    sta $00
    stz $01
    stz $03
    stz $04
    jsl $06e9f7
    jsl $06ea7d
    lda $0d6e
    sta $1610
    lda $0d6d
    sta $1611
    lda $0d6c
    sta $1612
    lda #$ff
    sta $1613
    lda price
    sta $10
    stz $11
    rep #$20
.a16
    lda balance
    sec
    sbc $10
    tay
    sep #$20
.a8
    bcc shortOfFunds
    sty balance
    ; Append the type and its attributes as one entry.
    lda #0
    xba
    lda count
    asl
    tay
    lda index
    asl
    tax
    rep #$20
.a16
    lda listing,x
    sta inventory,y
    sep #$20
.a8
    inc count
    jsl refresh
    jsl $01d5de
    inc $0725
    ldy #81
    jsl $03a3eb
    inc phase
    rtl
shortOfFunds:
    jsl refresh
    jsl $01d5de
    inc $0725
    ldy #82
reject:
    jsl $03a3eb
    lda #10
    sta phase
    rtl
previewStock:
    jsl preview
    lda #7
    sta phase
    rtl
morePurchases:
    lda #$a0
    sta $0d00
    ldx #$0628
    jsl $01d54f
    lda $47
    bpl cancelPurchase
    lda $0734
    bne leave
    lda #5
    sta phase
    rtl
cancelPurchase:
    lda $48
    bpl :+
leave:
    ldy #76
    stz $0d86
    stz $07af
    stz phase
    jsl $0089ac
:   rtl
finish:
    ldx #$0350
    stx $10
    lda #$2e
    jsl $01a74e
    jsl $01b67a
    lda #$a0
    sta $0d00
    jmp .loword(restart)
refresh:
    lda #8
    sta $0d66
    jsl $01b72b
    jsl $01d33a
    inc $0725
    rtl
navigate:
    lda $48
    and #15
    beq :+
    jsl cardCursorOffset
    jsl moveCardCursor
    jsl firstCardOnPage
    clc
    adc slot
    sta index
    inc phase
    jsl showPrice
    jsl drawGrid
    stz a:$004f
:   jsl cardCursorOffset
    jsl $01d206
    rtl
showPrice:
    lda #0
    xba
    lda index
    asl
    tax
    lda listing,x
    sta card
    ldy #$03d0
    sty $10
    sty $22
    lda #$2d
    sta $00
    jsl $009cd8
    lda card
    cmp #15
    bne regular
    lda #0
    xba
    lda index
    asl
    tax
    lda $7e2ba1,x
    jsl $01caf5
    rtl
regular:
    jsl $01cacb
    jsl $01b67a
    rtl
.endscope
.assert * = $03aa92, error, "merchant length"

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

; Event 21 changes every occupied walker of kind 40 into kind 39.
; The two high bits retain occupancy and the walker's display state.
; See apply_story_actor in the portable engine.
.scope Walkers
records = $1180
kind = $10
standUp:
    ldy #0
@next:
    lda records,y
    bpl @skip
    and #$3f
    cmp #40
    bne @skip
    lda records,y
    and #$c0
    ora #39
    sta records,y
@skip:
    jsl $008b07
    iny
    cpy #$70
    bcc @next
    rtl

dismissPair:
    lda #39
dismissKind:
    sta kind
    ldy #0
@next:
    lda records,y
    bpl @skip
    and #$3f
    cmp kind
    bne @skip
    lda #0
    sta records,y
@skip:
    jsl $008b07
    iny
    cpy #$70
    bcc @next
    rtl

findKind:
    sta kind
    ldy #0
@next:
    lda records,y
    bpl @skip
    and #$3f
    cmp kind
    bne @skip
    rtl
@skip:
    jsl $008b07
    iny
    cpy #$70
    bcc @next
    rtl

dismissSelected:
    lda $164f
    jmp .loword(dismissKind)
.assert * = $03bc75, error, "Walker routines changed size"
.endscope

; Inventory operations shared by shops, dialogue and support items.
; See give_support_card and discard_support_card in engine/dialogue.c.
.scope Inventory
.segment "INVENTORY"
.org $01c5ac
.a8
.i16
; X indexes the selected two-byte card record. Temporarily move the
; menu cursor to the three usage rows, then restore the list selection.
markCardUses:
    lda $0d66
    pha
    lda #12
    sta $0d66
    lda $0d62
    pha
    lda $0101,x
    and #$80
    beq @field
    stz $0d62
    phx
    jsl $01ba01
    plx
@field:
    lda $0101,x
    and #$40
    beq @other
    lda #1
    sta $0d62
    phx
    jsl $01ba01
    plx
@other:
    lda $0101,x
    and #$20
    beq @restore
    lda #2
    sta $0d62
    jsl $01ba01
@restore:
    pla
    sta $0d62
    pla
    sta $0d66
    rtl

; The page supplies the first slot. Clear the record before compacting
; and erase both the name and the accent marks on the row above it.
clearSelectedCard:
    lda #0
    xba
    lda $0d63
    tax
    lda $01c50b,x
    clc
    adc $0c3f
    asl
    tax
    stz $0100,x
    stz $0101,x
    lda #0
    xba
    lda $0c3f
    asl
    tax
    rep #$20
    lda $01bf61,x
    clc
    adc #$0108
    tax
    sep #$20
    phx
    jsl clearCardRow
    plx
    rep #$20
    txa
    sec
    sbc #64
    tax
    sep #$20
clearCardRow:
    lda #17
    sta $03
    jsl $01bc0b
    rtl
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
