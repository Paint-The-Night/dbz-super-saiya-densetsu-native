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

.org $05e102
UpdateEffect:
    lda $1546
    bmi @active
    rts
@active:
    lda #0
    xba
    lda $1540
    rep #$20
    asl a
    tax
    sep #$20
    jmp ($e117,x)

; The interpreter enters through this table once per active frame.
; Each entry is a bank-local address. Two slots have no handler.
Handlers:
    .word $f3aa,$f410,$f480,$f480,$f54f,$f708,0,$f76b
    .word $f77a,$f782,$f7b3,$f7c2,$f782,$f7ca,$f820,$f782
    .repeat 12
        .word .loword(Projectile)
    .endrepeat
    .word $f70d,$f712,$f717,.loword(FlashBand)
    .word $f06a,$ef5a,$eed4,$ef26,$f06a,$efcc,$ece4,$eb36
    .word $f6ef,$f6f4,$f6f9,$f6fe,$f703,$ee01,$edb4,$ed4a
    .repeat $51-$30, id
        .if id = $41-$30 .or id = $42-$30
            .word .loword(AlternateLightning)
        .elseif id = $4b-$30
            .word .loword(CompressedMap)
        .else
            .word .loword(BeamMap)
        .endif
    .endrepeat
    .repeat $65-$51
        .word .loword(ApproachMap)
    .endrepeat
    .word $ea0e,$e9d4,$f06a,$ed46,$e9a2,$e97b,$f06a,$e921
    .word $e8dc,$f06a,$e87f,$f06a,$e845,$e7ff,$eb31,$f0ea
    .word $f0ee,$e6d6,$e6b1,$e659,$e655,$e61b,$e5aa,$ec61
    .word $e565,$e446,$f06a,$e38e,$e342,$e347
    .word .loword(BlastMap),.loword(BlastMap),.loword(CompressedBlast)
    .word .loword(BlastMap),.loword(BlastMap),.loword(CompressedBlast),.loword(CompressedBlast)
    .word .loword(LargeStationaryBeam),$e6d6,$ee99,$ee5e,$e31f,$e2f8,$e2bd
    .repeat 4
        .word .loword(Stop)
    .endrepeat
    .word $e260,0,.loword(AssignLayer),.loword(AssignLayer),$e260,.loword(StationaryBeam),$ed88
.assert * - Handlers = 2*$9c, error, "effect handler count"
Stop:
    stz $1546
    rts
AssignLayer:
    lda $1541
    sta $1511
    sta $1521
    stz $1546
    rts
.assert * = $05e260, error, "effect dispatch size changed"

; Three banks store lists of tilemap runs. Each list starts with
; a byte offset and continues until the end-of-row or end-of-map tag.
.org $05ea52
BlastMap:
    jsr .loword(ClearMap)
    lda #0
    xba
    lda $1540
    sec
    sbc #$83
    asl a
    tax
    lda #$10
    sta $02
    rep #$20
    lda $1093ed,x
    jmp .loword(DrawRuns)
    sep #$20
ApproachMap:
    jsr .loword(ClearMap)
    lda #0
    xba
    lda $1540
    sec
    sbc #$51
    asl a
    tax
    lda #$1e
    sta $02
    rep #$20
    lda $1ec0c6,x
    jmp .loword(DrawRuns)
    sep #$20
BeamMap:
    jsr .loword(ClearMap)
    lda #0
    xba
    lda $1540
    sec
    sbc #$30
    asl a
    tax
    lda #$17
    sta $02
    rep #$20
    lda $17969c,x
DrawRuns:
    .a16
    sta $00
    ldy #0
@row:
    lda [$00],y
    tax
    iny
    iny
@tile:
    lda [$00],y
    iny
    iny
    cmp #$ffff
    beq @done
    cmp #$fffe
    beq @row
    sta $7f0000,x
    inx
    inx
    bra @tile
@done:
    sep #$20
    .a8
    jsr .loword(QueueMap)
    jsr .loword(SelectLayer)
    jsr .loword(ResetScroll)
    rts

CompressedBlast:
    lda #0
    xba
    lda $1540
    sec
    sbc #$83
    asl a
    tax
    lda #$10
    sta $85
    rep #$20
    lda $1093ed,x
    sta $83
    sep #$20
    bra ExpandMap

; Preserve the phase across ResetScroll. The high bit keeps this
; effect running, including when the counter wraps from $ff to $80.
AlternateLightning:
    lda $1546
    pha
    and #7
    bne @advance
    lda $1540
    eor #3
    sta $1540
    jsr .loword(CompressedMap)
@advance:
    pla
    inc a
    bne @save
    lda #$80
@save:
    sta $1546
    rts
CompressedMap:
    lda #0
    xba
    lda $1540
    sec
    sbc #$30
    asl a
    tax
    lda #$17
    sta $85
    rep #$20
    lda $17969c,x
    sta $83
    sep #$20
ExpandMap:
    ldy #0
    jsr $96ed
    jsr .loword(QueueMap)
    jsr .loword(SelectLayer)
    jsr .loword(ResetScroll)
    rts
.assert * = $05eb31, error, "effect map size changed"

.org $05f119
FlashBand:
    jsr .loword(ClearMap)
    rep #$20
    .a16
    ldx #10*64
    lda #1
@fill:
    sta $7f0000,x
    inx
    inx
    cpx #14*64
    bcc @fill
    sep #$20
    .a8
    jsr .loword(QueueMap)
    jsr .loword(SelectLayer)
    jsr .loword(ResetScroll)
    rts
StationaryBeam:
    jsr .loword(ClearMap)
    lda #$17
    sta $02
    rep #$20
    .a16
    lda #$83ec
    jsr .loword(DrawRuns)
    sep #$20
    .a8
    lda $14c2
    lsr a
    bcs @done
    jsr .loword(MirrorMap)
@done:
    rts
LargeStationaryBeam:
    jsr .loword(ClearMap)
    lda #$17
    sta $02
    rep #$20
    .a16
    lda #$8464
    jmp .loword(DrawRuns)
    sep #$20
    .a8

; Set up a 64-column scrolling layer, then refill two columns of
; trail per update. $1a and $1b need an extra character upload.
Projectile:
    lda $1540
    and #15
    asl a
    sta $10
    stz $11
    lda $1546
    cmp #$80
    bne @second
    jmp .loword(StartFlight)
@second:
    cmp #$82
    beq @moving
    lda $17dc
    bne @track
    lda $1540
    cmp #$1a
    beq @upload
    cmp #$1b
    bne @ready
@upload:
    jsr .loword(DecodeSheet)
    jsr .loword(QueueMap)
    rep #$20
    .a16
    lda #$3400
    sta $0801
    lda #$0200
    sta $0806
    lda #$0800
    sta $0803
    sep #$20
    .a8
@ready:
    inc $1546
@track:
    jmp .loword(TrackFlight)
@moving:
    jsr $b6b2
    lda $17dc
    jsr .loword(FlightSide)
    beq @normal
    cmp #0
    bne @extend
    jmp .loword(TrackFlight)
@normal:
    cmp #$ff
    bne @extend
    jmp .loword(TrackFlight)
@extend:
    ldx $10
    lda #$17
    sta $14
    rep #$20
    .a16
    lda $178018,x
    sta $12
    cpx #14
    bne @height
    cpy #$1440
    beq @height
    lda $12
    clc
    adc #12
    sta $12
@height:
    lda [$12]
    asl a
    asl a
    asl a
    sta $15
    lda #$cac0
    jsr .loword(AdjustLane)
    lsr a
    sec
    sbc $15
    tay
    sep #$20
    .a8
    lda $17dc
    lsr a
    bcc @page
    rep #$20
    .a16
    tya
    and #$fbff
    tay
    sep #$20
    .a8
@page:
    sty $00
    jsr $b6b2
    jsr .loword(FlightSide)
    beq @columns
    lda $01
    eor #4
    sta $01
@columns:
    jsl $008711
    lda #0
    xba
    lda $17db
    lsr a
    lsr a
    lsr a
    and #$fe
    rep #$20
    .a16
    ora $00
    sta $0801,x
    inc a
    sta $0809,x
    lda [$12]
    sta $0806,x
    sta $080e,x
    sep #$20
    .a8
    jsr .loword(TrailOffset)
    sty $18
    jsr .loword(TrailOffset)
    sty $1a
    rep #$20
    .a16
    lda $12
    clc
    adc #4
    clc
    adc $18
    sta $0803,x
    lda $12
    clc
    adc #4
    clc
    adc $1a
    sta $080b,x
    sep #$20
    .a8
    lda #$17
    sta $0805,x
    sta $080d,x
    lda #$81
    sta $0800,x
    sta $0808,x
    stz $0810,x
TrackFlight:
    lda $b0
    and #$fd
    sta $b0
    jsr $b6b2
    lda $0021,y
    cmp #2
    bne @done
    jsr $f548
    rep #$20
    .a16
    lda #128
    sec
    sbc $0024,y
    sta $17db
    sep #$20
    .a8
@done:
    rts

StartFlight:
    jsr .loword(ClearMap)
    ldx $10
    lda #$17
    sta $14
    rep #$20
    .a16
    lda $178000,x
    sta $12
    lda [$12]
    jsr .loword(AdjustLane)
    ldy #2
@row:
    tax
    stx $10
@tile:
    lda [$12],y
    cmp #$ffff
    beq @placed
    sta $7f0000,x
    iny
    iny
    inx
    inx
    txa
    and #63
    bne @tile
    lda $10
    clc
    adc #64
    bra @row
@placed:
    sep #$20
    .a8
    jsr $b6b2
    lda #0
    sta $0021,y
    jsr .loword(FlightSide)
    beq @upload
    jsr .loword(MirrorMap)
@upload:
    jsr .loword(QueueMap)
    ldy #$6500
    sty $0809
    ldy #$0800
    sty $080b
    ldy #$0280
    sty $080e
    lda #$7f
    sta $080d
    lda #$80
    sta $0808
    stz $0810
    ldx #256
    stx $17db
    ldx #$fff8
    stx $17dd
    lda $b0
    and #$fd
    sta $b0
    lda #$61
    sta $2108
    inc $1546
    jsr $b6b2
    lda #2
    sta $0021,y
    rep #$20
    .a16
    lda #256
    sta $0026,y
    lda [$12]
    jsr .loword(AdjustLane)
    and #63
    asl a
    asl a
    sep #$20
    .a8
    jsr .loword(FlightSide)
    rep #$20
    .a16
    beq @position
    eor #$ffff
    clc
    adc #257
@position:
    sta $0024,y
    sep #$20
    .a8
    rts

FlightSide:
    pha
    lda $b9
    cmp #$81
    bne @default
    pla
    cpy #$1400
    rts
@default:
    pla
    cpy #$1440
    rts

; Multiply the column height in bytes by the cycling trail index.
TrailOffset:
    lda [$12]
    sta $4202
    lda $1548
    sta $4203
    inc $1548
    ldy #2
    lda [$12],y
    sec
    sbc #1
    cmp $1548
    bcs @offset
    stz $1548
@offset:
    ldy $4216
    rts

AdjustLane:
    .a16
    phx
    pha
    lda $14c7
    and #2
    beq @done
    lda $14d4
    and #$ff
    asl a
    tax
    pla
    clc
    adc f:LaneOffsets,x
    pha
@done:
    pla
    plx
    rts
LaneOffsets:
    .word 0,$ff80,$0080,0
    .a8
.assert * = $05f3aa, error, "projectile flight size changed"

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
