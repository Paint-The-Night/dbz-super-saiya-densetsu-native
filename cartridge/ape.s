; Bank $05, large battle sprites. The first operand selects a 12-byte
; record. The high bit on a wait asks to release the sprite when ready.
.segment "LARGE_SPRITES"
.org $05cc92
.scope LargeSprite
state = $1507
style = $1508
pose = $1509
palette = $150a
left = $150b
top = $150d
facing = $150f
defender = $1510
variant = $1511
elapsed = $1512

raiseFour:
    jsr .loword(selectSlot)
    lda top,x
    sec
    sbc #4
    sta top,x
    bra back
reset:
    jsr .loword(selectSlot)
    ldy #$ffb0
    lda facing,x
    bne :+
    ldy #80
:   rep #$20
    tya
    sta left,x
    sep #$20
    lda #1
    jmp $ca8d
setVariant:
    jsr .loword(selectSlot)
    lda $05
    sta variant,x
    lda #2
    jmp $ca8d

; A high byte of $81 requests an entry from outside the viewport.
; Scale the speed in sixteenths, keeping the fractional part for
; the distance test. The position uses only the whole pixel step.
.macro startMove reverse
    jsr .loword(selectSlot)
    lda left+1,x
    cmp #$81
    bne :++
    ldy #$ff40
    lda facing,x
    .if reverse
        beq :+
    .else
        bne :+
    .endif
    ldy #192
:   rep #$20
    tya
    sta left,x
    sep #$20
    stz elapsed,x
:   phx
    lda #0
    xba
    lda $05
    rep #$20
    asl
    asl
    asl
    asl
    tax
    sep #$20
    jsr $dff3
    plx
    lda facing,x
.endmacro
back:
    startMove 1
    eor #$40
    bra move
forward:
    startMove 0
move:
    beq @subtract
    rep #$20
    lda left,x
    clc
    adc $14ca
    sta left,x
    sep #$20
    bra @measure
@subtract:
    rep #$20
    lda left,x
    sec
    sbc $14ca
    sta left,x
    sep #$20
@measure:
    lda elapsed,x
    inc
    sta elapsed,x
    sta $02
    rep #$20
    lda $14c9
    sta $00
    sep #$20
    jsl $0086fc
    lda $02
    bne @done
    lda $01
    cmp $06
    bcs @done
    rts
@done:
    stz elapsed,x
    lda #3
    jmp $dd51

hold:
    jsr .loword(selectSlot)
    jsr .loword(sway)
    lda $05
    sta $04
    jsr $d566
    bcs :+
    rts
:   lda #2
    jmp $dd51
place:
    jsr .loword(selectSlot)
    lda $05
    sta top,x
    rep #$20
    lda $06
    sta left,x
    sep #$20
    lda state,x
    bne :+
    lda #5
    sta state,x
:   lda #4
    jmp $ca8d

; Preserve the active effect while another background is loaded.
saveEffect:
    ldy $1540
    sty $1542
    lda $1546
    sta $1544
    lda $1502
    sta $1545
    bra next
restoreEffect:
    ldy $1542
    sty $1540
    lda $1544
    sta $1546
    lda $1545
    sta $1502
next:
    lda #0
    jmp $ca8d
setPose:
    jsr .loword(selectSlot)
    lda $05
    sta pose,x
    lda #2
    jmp $ca8d

riseToZero:
    lda #0
    sta $05
    inc
    sta $06
    bra rise
riseToHeight:
    lda #2
    sta $06
rise:
    jsr .loword(selectSlot)
    dec top,x
    dec top,x
    lda top,x
    and #$fe
    cmp $05
    beq :+
    rts
:   lda $06
    jmp $ca8d
exit:
    jsr .loword(selectSlot)
    lda $05
    bne :+
    lda #148
    sta $05
    jsr .loword(sway)
:   rep #$20
    inc top,x
    sep #$20
    lda top,x
    cmp $05
    bcs :+
    rts
:   lda $05
    cmp #1
    beq @hide
    cmp #148
    bne @done
@hide:
    stz state,x
    rep #$20
    txa
    lsr
    tax
    sep #$20
    stz $1560,x
@done:
    lda #2
    jmp $ca8d
sway:
    rep #$20
    lda $4f
    .a16
    and #2
    asl
    dec
    dec
    clc
    adc left,x
    sta left,x
    sep #$20
    rts

waitReady:
    jsr .loword(selectSlot)
    txy
    lda state,y
    cmp #5
    bcs :+
    rts
:   lda $04
    bpl @done
    lda #0
    sta state,y
    xba
    lda palette,y
    tax
    lda $b0
    and f:clearBit-1,x ; palette numbers start at one
    sta $b0
@done:
    lda #1
    jmp $ca8d
clearBit:
    .byte $fe,$fd,$fb,$f7

load:
    jsr .loword(selectSlot)
    lda #1
    sta state,x
    stz $00
    ldy $20
    lda $0001,y
    jsr $b572
    cmp #9
    bne :+
    inc $00
    inc $00
:   lda $00
    ora $06
    sta style,x
    lsr
    bcc :+
    phx
    rep #$20
    txa
    lsr
    tax
    sep #$20
    stz $1560,x
    plx
:   lda #0
    sta pose,x
    lda $05
    sta palette,x
    rep #$20
    .a16
    lda #0
    sta left,x
    sta top,x
    sep #$20
    .a8
    lda #0
    cpy #$1440
    beq :+
    lda #$40
:   sta facing,x
    lda a:$00b7
    cmp #$3a
    bne :+
    lda facing,x
    eor #$40
    sta facing,x
:   jsr $b6b2
    lda #0
    cpy $20
    beq :+
    inc
:   sta defender,x
    lda #3
    jmp $dd51
selectSlot:
    lda #0
    xba
    lda $04
    and #$7f
    tax
    rts
.endscope
.assert * = $05cf08, error, "large sprite commands size changed"
