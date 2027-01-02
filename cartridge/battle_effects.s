; Effect graphics, backdrop expansion and VRAM transfers in battle.
.segment "ACTION_NEXT"
.scope BattleEffects
.a8
.i16
.org $05e018
LoadSheet:
    sta $1540
    jsr .loword(DecodeSheet)
    jsr $b6b2
    lda $1541
    cmp #$10
    beq @firstSprite
    cmp #$11
    beq @secondSprite
    inc a
    asl a
    asl a
    asl a
    asl a
    xba
    lda #0
    rep #$20
    .a16
    bra @destination
@firstSprite:
    rep #$20
    lda #0
    cpy #$1400
    bra @spritePage
@secondSprite:
    rep #$20
    lda #0
    cpy #$1440
@spritePage:
    beq @destination
    lda #$1000
@destination:
    sta $0801
    lda $89
    cmp #$0800
    bcc @length
    lda #$0800
@length:
    sta $0806
    lda #0
    sta $0803
    sep #$20
    .a8
    lda #$7f
    sta $0805
    inc a
    sta $0800
    stz $0808
    lda #0
    xba
    ldx #0
    lda $1541
    dec a
    cmp #4
    bcs @remember
    tax
@remember:
    lda $1540
    sta $1502,x
    rts

DecodeSheet:
    xba
    lda #0
    xba
    tax
    lda $1d92b2,x
    rep #$20
    .a16
    sta $00
    asl a
    clc
    adc $00
    tax
    stx $00
    lda $05e0b1,x
    sta $83
    sep #$20
    .a8
    lda $05e0b3,x
    sta $85
DecodeStream:
    ldy #0
    jmp $96ed
.assert * = $05e0b1, error, "sheet loader size changed"

.org $05f82b
LoadBackdrop:
    pha
    phx
    jsr .loword(ClearMap)
    plx
    rep #$20
    .a16
    lda $05f886,x
    sta $83
    sep #$20
    .a8
    lda $05f888,x
    sta $85
    jsr .loword(DecodeStream)
    pla
    beq @upload
    jsr .loword(MirrorMap)
@upload:
    jsr .loword(QueueMap)
    jsr .loword(SelectLayer)
    lda #$60
    sta $2108
    ldy #$7068
    sty $2109
    stz $14ff
ResetScroll:
    ldy #0
    lda $1541
    cmp #2
    beq @bg2
    cmp #3
    beq @bg3
    sty $17e3
    sty $17e5
    bra @done
@bg3:
    sty $17df
    sty $17e1
    bra @done
@bg2:
    sty $17db
    sty $17dd
@done:
    stz $1546
    rts
.assert * = $05f886, error, "backdrop loader size changed"

.org $05f8a1
SpecialAction:
    lda $b7
    cmp #$54
    beq @done
    cmp #$55
    beq @done
    cmp #$3d
    beq @done
    lda #0
@done:
    rts

; Expand a half-row into a 32-column tilemap. The second half
; walks backwards through the same indices with horizontal flip.
ExpandRow:
    phx
    ldx #0
    stx $04
    lda #$7f
    sta $06
    lda [$00]
    asl a
    sta $08
    lda #64
    sec
    sbc $08
    sta $09
    rep #$20
    inc $00
    sep #$20
@column:
    tya
    and #63
    cmp $08
    bcc @empty
    cmp $09
    bcc @tile
@empty:
    lda #0
    sta [$04],y
    sta [$04],y
    iny
    iny
    bra @next
@tile:
    lda [$00]
    sta [$04],y
    iny
    lda $03
    sta [$04],y
    iny
    tya
    and #31
    beq @flip
    tya
    bit #32
    rep #$20
    bne @back
    inc $00
    sep #$20
    bra @next
@back:
    dec $00
    sep #$20
@flip:
    lda $03
    ora #$40
    sta $03
@next:
    tya
    and #63
    bne @column
    plx
    rts

QueueLargeMap:
    jsr .loword(QueueMap)
    rep #$20
    .a16
    lda #$0d80
    sta $0806
    sep #$20
    .a8
    rts
QueueMap:
    ldy #$6000
    sty $0801
    ldy #0
    sty $0803
    ldy #22*64
    sty $0806
    lda #$7f
    sta $0805
    inc a
    sta $0800
    stz $0808
    rts
SelectLayer:
    lda $1541
    cmp #2
    beq @done
    ldy #$6800
    cmp #3
    beq @set
    ldy #$7000
@set:
    sty $0801
@done:
    rts

MirrorMap:
    ldx #0
    ldy #62
@row:
    rep #$20
    .a16
    lda #15
    sta $04
@swap:
    lda $7f0000,x
    stx $00
    pha
    tyx
    lda $7f0000,x
    ldx $00
    eor #$4000
    sta $7f0000,x
    pla
    tyx
    eor #$4000
    sta $7f0000,x
    ldx $00
    inx
    inx
    dey
    dey
    dec $04
    bpl @swap
    tya
    clc
    adc #96
    tay
    jsr $96d7
    sep #$20
    .a8
    cpx #22*64
    bcc @row
    rts
ClearMap:
    ldx #0
    rep #$20
    .a16
    txa
@pair:
    sta $7f0000,x
    sta $7f0800,x
    inx
    inx
    cpx #$0800
    bcc @pair
    sep #$20
    .a8
    rts
.assert * = $05f9b0, error, "map helpers size changed"
.endscope
