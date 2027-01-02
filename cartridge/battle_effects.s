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
    .word .loword(CliffBase),.loword(CliffFace),.loword(Debris),.loword(Debris),.loword(RushAura),.loword(OrbFull),0,.loword(LightColumns)
    .word .loword(SpeedLines),.loword(Radial),.loword(ColumnBands),.loword(HorizontalBands),.loword(Radial),.loword(Diagonal),.loword(DiagonalBand),.loword(Radial)
    .repeat 12
        .word .loword(Projectile)
    .endrepeat
    .word .loword(OrbLarge),.loword(OrbMedium),.loword(OrbSmall),.loword(FlashBand)
    .word .loword(HorizontalShot),.loword(HoldBall),.loword(PulseBall),.loword(ThrowBall),.loword(HorizontalShot),.loword(CycleBurst),.loword(DiagonalShot),.loword(WeaveBurst)
    .word .loword(KiSmall),.loword(KiMedium),.loword(KiLarge),.loword(KiFull),.loword(GlowStrip),.loword(LargeCharge),.loword(SmallCharge),.loword(LowCycle)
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
    .word .loword(SingleShard),.loword(AscendingShard),.loword(HorizontalShot),.loword(HighCycle),.loword(AlternatingShard),.loword(LargePulse),.loword(HorizontalShot),.loword(PairedShards)
    .word .loword(RisingShard),.loword(HorizontalShot),.loword(DescendingShard),.loword(HorizontalShot),.loword(HighBall),.loword(ClockBall),.loword(WeaveBall),.loword(DropShot)
    .word .loword(DropBall),.loword(VerticalBeam),.loword(CenterPulse),.loword(RiseRocks),.loword(RiseChips),.loword(SideDebris),.loword(ArcingWave),.loword(DiagonalVolley)
    .word .loword(BlinkBall),.loword(CollidingBalls),.loword(HorizontalShot),.loword(CliffChips),.loword(GrowSecondary),.loword(FinishSecondary)
    .word .loword(BlastMap),.loword(BlastMap),.loword(CompressedBlast)
    .word .loword(BlastMap),.loword(BlastMap),.loword(CompressedBlast),.loword(CompressedBlast)
    .word .loword(LargeStationaryBeam),.loword(VerticalBeam),.loword(RisingBall),.loword(LiftCharge),.loword(SecondaryShard),.loword(SecondaryPulse),.loword(FixedShard)
    .repeat 4
        .word .loword(Stop)
    .endrepeat
    .word .loword(SmokeCloud),0,.loword(AssignLayer),.loword(AssignLayer),.loword(SmokeCloud),.loword(StationaryBeam),.loword(BeamCharge)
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

.macro ChargeClock slot
    inc $1546
    lda $1546
    cmp #$bc
    bcc :+
    stz $1546
    stz slot
    rts
:
.endmacro

.org $05e260
SmokeCloud:
    lda $1546
    cmp #$80
    bne @check
    lda $155e
    sta $1566
    sta $156e
    stz $1561
    stz $1569
    ldx #8
    jsl ImpactSprites::StartSmoke
    ldx #16
    jsl ImpactSprites::StartSmoke
    ldy #96
    sty $155a
    ldy #128
    sty $155c
@first:
    lda #28
@next:
    clc
    adc #$81
    sta $1558
    lda #8
    sta $1559
@count:
    inc $1546
    inc $1546
    bne @done
    stz $1558
    stz $1560
    stz $1568
@done:
    rts
@check:
    lda $1559
    bne @count
    lda $1558
    cmp #31
    bcs @first
    bcc @next

FixedShard:
    ChargeClock $1558
    lda #$91
    sta $1558
    stz $155b
    stz $155d
    ldx #0
    lda $b7
    cmp #$28
    beq @place
    ldx #2
@place:
    lda f:ShardOrigins,x
    sta $155a
    lda f:ShardOrigins+1,x
    sta $155c
    rts
ShardOrigins:
    .byte 114,160,88,112

SecondaryPulse:
    ChargeClock $1560
    lsr
    lsr
    and #1
    ora #$82
    sta $1560
    ldy #104
    sty $1562
    ldy #144
    sty $1564
    rts

SecondaryShard:
    ChargeClock $1560
    lda #$a7
    sta $1560
    ldy #36
    sty $1562
    ldy #136
    sty $1564
    rts
.assert * = $05e342, error, "smoke and secondary sprites size"

.org $05e342
GrowSecondary:
    ldy #$8004
    bra Grow
FinishSecondary:
    ldy #$8406
Grow:
    sty $00
    lda $1546
    cmp #$80
    bne @wait
    lda $01
    sta $1560
    ldy #88
    sty $1562
    ldy #128
    sty $1564
    jsr .loword(UploadPage)
    bra @hold
@wait:
    lda $1561
    bne @done
    lda $1560
    cmp $00
    bcc @next
    cmp #4
    bne @stop
    lda #$84
    sta $1560
@stop:
    stz $1546
    rts
@next:
    inc
    ora #$80
    sta $1560
@hold:
    lda #8
    sta $1561
@done:
    rts

CliffChips:
    lda $1546
    cmp #$8a
    bcs @done
    ldx #0
@piece:
    rep #$20
    lda f:ChipPoses,x
    sta $00
    sep #$20
    lda #5
    sta $02
    lda $1546
    and #$7f
    sta $03
    jsr .loword(ChipOffset)
    sta $0a
    inx
    jsr .loword(ChipOffset)
    sta $0c
    stz $03
    stz $09
    phx
    jsl Reactions::DrawWrapped
    plx
    inx
    cpx #14
    bcc @piece
@done:
    inc $1546
    rts

ChipOffset:
    lda f:ChipSpeeds,x
    and #$7f
    sta $4202
    lda $03
    sta $4203
    lda f:ChipSpeeds,x
    bmi @subtract
    lda f:ChipOrigins,x
    clc
    adc $4216
    rts
@subtract:
    lda f:ChipOrigins,x
    sec
    sbc $4216
    rts

; The cartridge stores vertical coordinates before horizontal coordinates.
ChipOrigins:
    .byte 100,112, 92,120, 84,112, 92,128, 84,136, 92,144, 100,140
ChipSpeeds:
    .byte 1,$82, 0,$84, $82,$83, $82,5, 2,3, 0,4, 1,2
ChipPoses:
    .repeat 7, piece
        .word .loword(ChipDrawings+6*piece)
    .endrepeat
ChipDrawings:
    .repeat 7, piece
        .byte 0,$fc,20+piece,$35,$fc,$80
    .endrepeat

CollidingBalls:
    lda $1546
    cmp #$80
    bne @approach
    lda #$83
    sta $1558
    sta $1560
    ldy #96
    sty $155a
    sty $1562
    ldy #$ffd0
    sty $155c
    ldy #304
    sty $1564
    lda $1559
    sta $1561
    sta $1569
    ldy $155e
    sty $1566
    sty $156e
    inc $1546
    rts
@approach:
    cmp #$81
    bne @center
    rep #$20
    .a16
    lda $155c
    clc
    adc #4
    sta $155c
    lda $1564
    sec
    sbc #4
    sta $1564
    sep #$20
    .a8
    lda $155c
    cmp #128
    bne @done
    stz $1558
    stz $1560
    ldy #$1084
    sty $1568
    ldy #96
    sty $156a
    ldy #128
    sty $156c
    inc $1546
@done:
    rts
@center:
    cmp #$82
    bne @split
    lda $1569
    bne @done
    ldy #$0084
    sty $1568
@restart:
    ldy #$0880
    sty $1558
    ldy #$0880
    sty $1560
    inc $1546
    rts
@split:
    cmp #$83
    bne @other
    rep #$20
    dec $155c
    dec $155c
    inc $155a
    inc $155a
    inc $1564
    inc $1564
    dec $1562
    dec $1562
    sep #$20
    lda $1559
    bne @done
    lda $1558
    cmp #6
    bcs @reset
@grow:
    inc
    ora #$80
    sta $1558
    sta $1560
    lda #5
    sta $1559
    sta $1561
    rts
@reset:
    ldy #96
    sty $155a
    sty $1562
    ldy #128
    sty $155c
    sty $1564
    bra @restart
@other:
    rep #$20
    inc $155c
    inc $155c
    inc $155a
    inc $155a
    dec $1564
    dec $1564
    dec $1562
    dec $1562
    sep #$20
    lda $1559
    bne @end
    lda $1558
    cmp #6
    bcc @grow
    stz $1546
    stz $1558
    stz $1560
    stz $1568
@end:
    rts

BlinkBall:
    lda $1546
    inc $1546
    cmp #$80
    bne @blink
    lda #$85
    sta $1558
    ldy #96
    sty $155a
    ldy #128
    sty $155c
    rts
@blink:
    cmp #$a0
    bcs @bounce
    and #4
    sta $155b
    eor #4
    sta $155f
    rts
@bounce:
    cmp #$c0
    bcc @offset
    stz $1546
    stz $1558
    stz $155f
    rts
@offset:
    and #4
    lsr
    ora #96
    sta $155a
    stz $155b
    rts

ArcingWave:
    lda $1546
    cmp #$80
    bne @move
    lda #$89
    sta $1558
    ldy #96
    sty $155a
    ldy #128
    sty $155c
    inc $1546
    rts
@move:
    jsr $b6b2
    ldx #$fffd
    lda $0021,y
    lsr
    bcc :+
    ldx #3
:   ldy #$fffd
    lda $1546
    cmp #$8c
    bcs :+
    ldy #3
:   rep #$20
    tya
    clc
    adc $155a
    sta $155a
    txa
    clc
    adc $155c
    sta $155c
    sep #$20
    inc $1546
    lda $1546
    cmp #$c0
    bcc @grow
    stz $1558
    stz $1546
    rts
@grow:
    and #$7f
    lsr
    lsr
    lsr
    clc
    adc #9
    cmp #14
    bcc :+
    lda #14
:   ora #$80
    sta $1558
    rts

SideDebris:
    lda $1546
    cmp #$80
    bne @move
    lda #$a5
    jsr .loword(StartDebris)
@move:
    lda $14c2
    lsr
    bcc @right
    lda $155c
    sec
    sbc #6
    sta $155c
    lda $156c
    sec
    sbc #4
    sta $156c
    bra @count
@right:
    lda $155c
    clc
    adc #6
    sta $155c
    lda $156c
    clc
    adc #4
    sta $156c
@count:
    bra CountDebris

RiseChips:
    lda #$a5
    bra RiseDebris
RiseRocks:
    lda #$a4
RiseDebris:
    sta $00
    lda $1546
    cmp #$80
    bne @move
    lda $00
    jsr .loword(StartDebris)
@move:
    dec $155a
    dec $155a
    dec $155a
    dec $156a
    dec $156a
CountDebris:
    inc $1546
    bne @done
    stz $1558
    stz $1568
    stz $155f
    stz $156f
@done:
    rts
StartDebris:
    sta $1558
    sta $1568
    stz $155a
    stz $155c
    lda #128
    sta $156a
    sta $156c
    sta $155f
    sta $156f
    lda $155e
    sta $156e
    lda $1559
    sta $1569
    rts

CenterPulse:
    ChargeClock $1560
    lsr
    lsr
    and #1
    clc
    adc #$81
    sta $1560
    ldy #96
    sty $1562
    sty $1564
    rts
.assert * = $05e6d6, error, "impact sprites size"

.org $05e6d6
VerticalBeam:
    lda $1546
    cmp #$80
    beq @build
    cmp #$81
    bne @scroll
    jsr .loword(AuraPage)
    lda #$62
    sta $2108
    ldy #256
    lda $1540
    cmp #$76
    beq :+
    ldy #320
:   sty $17dd
    ldy #0
    sty $17db
    inc $1546
    rts
@scroll:
    lda $1540
    cmp #$76
    beq @down
    rep #$20
    .a16
    lda $17dd
    clc
    adc #3
    sta $17dd
    cmp #576
    sep #$20
    .a8
    bcc @done
    stz $1546
    rts
@down:
    rep #$20
    .a16
    lda $17dd
    sec
    sbc #3
    sta $17dd
    sep #$20
    .a8
    bcs @done
    stz $1546
@done:
    rts
@build:
    jsr .loword(ClearMap)
    lda #$17
    sta $02
    sta $06
    rep #$20
    .a16
    ldx #16
    lda $178000,x
    sta $04
    lda $178018,x
    sta $00
    ldx #0
    txy
@shaft:
    lda [$00],y
    sta $7f001e,x
    iny
    iny
    lda [$00],y
    sta $7f0020,x
    dey
    dey
    txa
    clc
    adc #64
    tax
    cpx #23*64
    bcc @shaft
    ldy #0
@tip:
    .repeat 4, column
        .if column
            iny
            iny
        .endif
        lda [$04],y
        sta $7f001c+2*column,x
    .endrepeat
    txa
    clc
    adc #64
    tax
    iny
    iny
    cpy #40
    bcc @tip
    sep #$20
    .a8
    lda $1540
    cmp #$76
    beq @upload
    lda #$7f
    sta $02
    ldx #0
    stx $00
    ldy #31*64
    rep #$20
    .a16
@row:
    lda #31
    sta $10
@swap:
    lda $7f0000,x
    pha
    lda [$00],y
    eor #$8000
    sta $7f0000,x
    pla
    eor #$8000
    sta [$00],y
    inx
    inx
    iny
    iny
    dec $10
    bpl @swap
    tya
    sec
    sbc #128
    tay
    cpx #10*64
    bcc @row
    ldx #31*64
    lda #0
@clear:
    sta $7f0000,x
    inx
    inx
    cpx #32*64
    bcc @clear
    sep #$20
    .a8
@upload:
    jsr .loword(QueueMap)
    ldy #2048
    sty $0806
    inc $1546
    rts
.assert * = $05e7ff, error, "vertical beam size"

ClockBall:
    rep #$20
    lda $51
    lsr
    lsr
    sta $4204
    sep #$20
    lda #3
    sta $4206
    lda $b7
    sec
    sbc #$36
    cmp #2
    bcc :+
    lda #1
:   ora #$80
    clc
    adc $4216
    sta $1558
    jsr $b6b2
    ldx #68
    lda $0001,y
    cmp #$21
    beq :+
    ldx #96
:   stx $155a
    ldy #112
    sty $155c
    lda $155e
    ora #$20
    sta $155e
    rts

HighBall:
    lda #$80
    sta $00
    ChargeClock $1558
    cmp #$9e
    bcc :+
    inc $00
:   lsr
    lsr
    and #1
    clc
    adc $00
    sta $1558
    ldy #76
    sty $155a
    ldy #112
    sty $155c
    lda $155e
    ora #$20
    sta $155e
    rts

DescendingShard:
    lda $1546
    cmp #$8a
    bcs @pose
    lda #$97
    sta $1558
    ldy #64
    sty $155a
    ldy #192
    sty $155c
    lda $155e
    ora #$80
    sta $155e
    inc $1546
    rts
@pose:
    lda $1558
    cmp #$93
    beq @move
    lda $155c
    .repeat 5
        lsr
    .endrepeat
    clc
    adc #$91
    sta $1558
@move:
    rep #$20
    .a16
    lda $155c
    sec
    sbc #3
    sta $155c
    lda $155a
    clc
    adc #2
    sta $155a
    cmp #240
    sep #$20
    .a8
    bcc @done
    stz $1546
    stz $1558
@done:
    rts

RisingShard:
    lda $1546
    cmp #$80
    bne @move
    lda #$90
    sta $1558
    ldy #80
    sty $155a
    ldy #144
    sty $155c
    lda $155e
    ora #$40
    sta $155e
    inc $1546
    rts
@move:
    rep #$20
    .a16
    lda $155c
    sec
    sbc #4
    sta $155c
    lda $155a
    sec
    sbc #2
    sta $155a
    sep #$20
    .a8
    bcs @done
    stz $1546
    stz $1558
@done:
    rts

PairedShards:
    lda $1546
    cmp #$80
    bne @move
    lda #$90
    sta $1560
    ldy #72
    sty $1562
    ldy #168
    sty $1564
    lda #$c0
    sta $1566
    ldy #$1091
    sty $1558
    ldy #64
    sty $155a
    ldy #160
    sty $155c
    stz $155e
    inc $1546
    rts
@move:
    rep #$20
    .a16
    lda $1564
    sec
    sbc #4
    sta $1564
    lda $1562
    clc
    adc #2
    sta $1562
    cmp #224
    sep #$20
    .a8
    bcc @done
    stz $1546
    stz $1560
@done:
    rts

LargePulse:
    ChargeClock $1560
    lsr
    lsr
    and #1
    ora #$84
    sta $1560
    ldy #64
    sty $1562
    ldy #184
    sty $1564
    rts

AlternatingShard:
    lda $1546
    lsr
    lsr
    ldy #112
    bcc :+
    ldy #144
:   sty $155c
    ldy #80
    sty $155a
    lda $155e
    ora #$20
    sta $155e
    lda #$92
    sta $1558
    lda $51
    and #3
    beq @done
    inc $1546
    bne @done
    stz $1558
@done:
    rts

AscendingShard:
    lda $1546
    cmp #$8a
    bcs @pose
    lda #$93
    sta $1558
    ldy #160
    sty $155a
    ldy #208
    sty $155c
    inc $1546
    rts
@pose:
    lda $1558
    cmp #$97
    beq @move
    lda $155c
    .repeat 5
        lsr
    .endrepeat
    sta $00
    lda #$99
    sec
    sbc $00
    sta $1558
@move:
    ldy #64
    bra MoveShard
SingleShard:
    ldy #$fff0
    lda $1546
    cmp #$80
    bne MoveShard
    lda #$8f
    sta $1558
    ldy #104
    sty $155a
    ldy #160
    sty $155c
    inc $1546
    rts
MoveShard:
    sty $00
    rep #$20
    .a16
    lda $155c
    sec
    sbc #3
    sta $155c
    lda $155a
    sec
    sbc #2
    sta $155a
    cmp $00
    sep #$20
    .a8
    bne @done
    stz $1546
    stz $1558
@done:
    rts
.assert * = $05ea52, error, "shard and clock sprite size"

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

; Both weaving effects use the same motion, with different ranges of poses.
.org $05eb31
WeaveBall:
    ldy #$0600
    bra Weave
WeaveBurst:
    ldy #$0e09
Weave:
    sty $10
    lda $1546
    cmp #$80
    bne @horizontal
    lda $10
    ora #$80
    sta $1558
    ldy #112
    sty $155a
    ldy #128
    sty $155c
    lda #1
    sta $1547
    ldy #$0300
    sty $1548
    ldy #$0080
    sty $154a
    lda #4
    sta $154c
    ldy #0
    sty $154d
    ldy #$0080
    sty $154f
    inc $1546
    rts
@horizontal:
    lda $1549
    sta $01
    stz $02
    lda $1547
    cmp #1
    rep #$20
    .a16
    bne @right
    lda $155c
    sec
    sbc $01
    sta $155c
    cmp #128
    bcs :+
    sep #$20
    .a8
    pha
    lda #4
    sta $154c
    pla
    rep #$20
    .a16
:   cmp #112
    bcc @brake
    bcs @accelerate
@right:
    lda $155c
    clc
    adc $01
    sta $155c
    cmp #128
    bcc :+
    sep #$20
    .a8
    pha
    lda #8
    sta $154c
    pla
    rep #$20
    .a16
:   cmp #144
    bcc @accelerate
@brake:
    lda $154a
    clc
    adc #6
    sta $154a
    lda $1548
    sec
    sbc $154a
    sta $1548
    bcs @check
    stz $1548
    bra @check
@accelerate:
    lda $1548
    clc
    adc $154a
    sta $1548
@check:
    lda $1548
    sep #$20
    .a8
    bne @vertical
    lda $1547
    eor #3
    sta $1547
@vertical:
    lda $154e
    sta $01
    lda $154c
    cmp #4
    rep #$20
    .a16
    bne @down
    lda $155a
    sec
    sbc $01
    sta $155a
    cmp #80
    bcc @slow
    bcs @fast
@down:
    lda $155a
    clc
    adc $01
    sta $155a
    cmp #96
    bcc @fast
@slow:
    lda $154d
    sec
    sbc $154f
    sta $154d
    bcs @animate
    stz $154d
    bra @animate
@fast:
    lda $154d
    clc
    adc $154f
    sta $154d
@animate:
    sep #$20
    .a8
    inc $1546
    lda $1546
    and #$7f
    .repeat 4
    lsr
    .endrepeat
    clc
    adc $10
    cmp $11
    bcc :+
    lda $11
:   ora #$80
    sta $1558
    rts

.macro StartDiagonal delay
    lda #$87
    sta $1558
    .if delay
        lda #delay
        sta $1559
    .endif
    ldy #64
    sty $155a
    ldy #192
    sty $155c
    inc $1546
    rts
.endmacro

; The pose grows every sixteen pixels below the origin.
.macro DiagonalSize
    sep #$20
    .a8
    lda $155a
    sec
    sbc #64
    .repeat 4
    lsr
    .endrepeat
    clc
    adc #8
    cmp #14
    bcc :+
    lda #14
:   ora #$80
    sta $1558
    lda $155d
.endmacro

DiagonalVolley:
    lda $1546
    cmp #$80
    bne @move
    StartDiagonal 0
@move:
    lda #0
    xba
    lda $1548
    asl
    asl
    tax
    rep #$20
    lda $155a
    clc
    adc f:VolleySteps,x
    sta $155a
    lda $155c
    sec
    sbc f:VolleySteps+2,x
    sta $155c
    DiagonalSize
    beq @done
    inc $1548
    lda $1548
    cmp #4
    bcs @finish
    lda #$80
    sta $1546
    rts
@finish:
    stz $1558
    stz $1546
@done:
    rts
VolleySteps:
    .word 4,6, 3,7, 5,5, 4,6

DiagonalShot:
    lda $1546
    cmp #$80
    bne @wait
    StartDiagonal 10
@wait:
    lda $1559
    bne @done
    rep #$20
    .a16
    lda $155a
    clc
    adc #2
    sta $155a
    lda $155c
    sec
    sbc #3
    sta $155c
    DiagonalSize
    beq @done
    stz $1558
    stz $1546
@done:
    rts

HighCycle:
    lda #$83
    bra CycleThree
LowCycle:
    lda #$80
CycleThree:
    sta $00
    ChargeClock $1558
    sta $4204
    stz $4205
    lda #3
    sta $4206
    .repeat 8
    nop
    .endrepeat
    lda $4216
    clc
    adc $00
    sta $1558
    ldy #104
    sty $155a
    ldy #160
    sty $155c
    rts

.macro PulseCharge slot
    ChargeClock slot
    lsr
    lsr
    and #1
    clc
    adc #$81
    sta slot
    stz slot+3
    stz slot+5
.endmacro

BeamCharge:
    PulseCharge $1560
    lda #96
    sta $1562
    lda #112
    sta $1564
    rts

SmallCharge:
    PulseCharge $1558
    jsr $b6b2
    ldx #2
    lda $0034,y
    cmp #5
    beq @place
    ldx #4
    cmp #7
    beq @place
    ldx #0
@place:
    lda f:SmallOrigins,x
    sta $155a
    lda f:SmallOrigins+1,x
    sta $155c
    rts
SmallOrigins:
    .byte 96,104,64,76,48,184

LargeCharge:
    ChargeClock $1558
    lsr
    lsr
    and #1
    ora #$82
    sta $1558
    stz $155b
    stz $155d
    lda $b7
    cmp #$60
    bcs @default
    cmp #$29
    bne @other
    jsr $b6b2
    lda $0034,y
    ldx #0
    cmp #14
    bne @place
    ldx #2
    bra @place
@other:
    ldx #4
    cmp #$30
    beq @place
@default:
    ldx #6
@place:
    lda f:LargeOrigins,x
    sta $155a
    lda f:LargeOrigins+1,x
    sta $155c
    rts
LargeOrigins:
    .byte 100,168,56,168,72,184,104,184

LiftCharge:
    lda $1546
    cmp #$80
    bne @pulse
    lda #$82
    sta $1558
    ldy #96
    sty $155a
    ldy #128
    sty $155c
    inc $1546
    rts
@pulse:
    lsr
    lsr
    and #1
    ora #$82
    sta $1558
    lda $b7
    cmp #$5a
    bne :+
    lda #$82
    sta $1558
:   lda $1546
    cmp #$9e
    bcs Rise
    inc $1546
    rts

RisingBall:
    lda $1546
    cmp #$80
    bne Rise
    lda #$82
    sta $1558
    ldy #208
    sty $155a
    ldy #112
    sty $155c
    lda $155e
    ora #$20
    sta $155e
    inc $1546
    rts
Rise:
    rep #$20
    .a16
    lda $155a
    sec
    sbc #2
    sta $155a
    sep #$20
    .a8
    bpl @done
    stz $1546
    stz $1558
@done:
    rts
.assert * = $05eed4, error, "charge sprite handlers size"

.org $05eed4
PulseBall:
    inc $1546
    lda $1546
    cmp #$bc
    bcc @pulse
    stz $1546
    stz $1558
    rts
@pulse:
    lsr
    lsr
    and #1
    ora #$80
    sta $1558
    stz $155b
    stz $155d
    ldx #0
    lda $b7
    cmp #$38
    beq @place
    ldx #2
    cmp #$3d
    beq @place
    ldx #4
@place:
    lda f:PulseOrigins,x
    sta $155a
    lda f:PulseOrigins+1,x
    sta $155c
    cpx #2
    bne @done
    lda #$80
    sta $1558
@done:
    rts
PulseOrigins:
    .byte 76,120,64,120,32,124

ThrowBall:
    lda $1546
    cmp #$80
    beq StartBall
    lda $b9
    lsr
    rep #$20
    bcs @right
    dec $155c
    dec $155c
    bra @up
@right:
    inc $155c
    inc $155c
@up:
    dec $155a
    dec $155a
    sep #$20
    jsr .loword(GrowBall)
    lda $1559
    cmp #8
    bne @done
    lda #2
    sta $1559
@done:
    rts

HoldBall:
    lda $1546
    cmp #$80
    bne GrowBall
StartBall:
    sta $1558
    ldy #84
    sty $155a
    jsr $b6b2
    ldx #128
    lda $0034,y
    cmp #3
    beq @place
    lda #88
    sta $155a
    lda $b7
    cmp #$50
    beq @place
    cmp #$31
    beq @place
    cmp #$27
    beq @place
    cmp #$29
    bne @pose
    lda $0034,y
    and #$fe
    cmp #24
    beq @left
    bne @place
@pose:
    ldx #144
    lda $0021,y
    and #$7f
    cmp #25
    beq @place
@left:
    ldx #112
@place:
    stx $155c
    jsr .loword(UploadPage)
    bra HoldSize
GrowBall:
    lda $1559
    bne BallDone
    lda $1558
    cmp #6
    bcc NextSize
    stz $1546
    rts
NextSize:
    inc
    ora #$80
    sta $1558
HoldSize:
    lda #8
    sta $1559
BallDone:
    rts

CycleBurst:
    lda $1546
    cmp #$80
    bne @update
@restart:
    lda #$87
    sta $1558
    ldy #72
    sty $155a
    ldy #120
    sty $155c
    inc $1546
    bra HoldSize
@update:
    lda $1559
    bne @done
    lda $1558
    cmp #9
    bcc NextSize
    lda $1546
    cmp #$83
    bcc @restart
    stz $1546
@done:
    rts
.assert * = $05f000, error, "energy ball size"

; Upload the next 2 KiB of an effect sheet per update.
.org $05f000
UploadPage:
    ldy #$0400
    lda $1546
    cmp #$80
    beq @decode
    ldy #$0800
    cmp #$81
    bne @done
@decode:
    phy
    lda $1540
    jsr .loword(DecodeSheet)
    jsr .loword(QueueMap)
    jsr $b6b2
    lda $1541
    cmp #$10
    beq @first
    cmp #$11
    beq @second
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
@first:
    rep #$20
    lda #0
    cpy #$1400
    bra @sprite
@second:
    rep #$20
    lda #0
    cpy #$1440
@sprite:
    beq @destination
    lda #$1000
@destination:
    sta $12
    pla
    sta $10
    asl $10
    clc
    adc $12
    sta $0801
    lda #$0800
    sta $0806
    lda $10
    sta $0803
    sep #$20
    .a8
    inc $1546
@done:
    rts
.assert * = $05f06a, error, "page upload length"

.org $05f06a
HorizontalShot:
    lda $1546
    cmp #$80
    bne @select
    lda $14c2
    lsr
    ldy #$ffe0
    bcc @start
    ldy #288
@start:
    sty $155c
    inc $1546
    rts
@select:
    lda $1540
    cmp #$7f
    bne :+
    lda #$a6
    bra @move
:   cmp #$6e
    bne :+
    lda #$9a
    bra @move
:   cmp #$6b
    bne :+
    lda #$98
    bra @move
:   cmp #$67
    bne :+
    lda #$85
    bra @move
:   cmp #$70
    bne :+
    lda #$84
    bra @move
:   and #4
    lsr
    lsr
    ora #$98
@move:
    sta $1558
    lda $14c2
    lsr
    rep #$20
    .a16
    lda #6
    bcc :+
    lda #$fffa
:   clc
    adc $155c
    sta $155c
    lda #$0300
    jsr .loword(AdjustLane)
    lsr
    lsr
    lsr
    sta $155a
    sep #$20
    .a8
    lda $14c2
    lsr
    bcs @done
    lda $155e
    ora #$40
    sta $155e
@done:
    rts

DropShot:
    lda #$9c
    bra Fall
DropBall:
    lda #$82
Fall:
    sta $1558
    lda $1546
    cmp #$80
    bne @move
    ldy #$ffe0
    sty $155a
    ldy #128
    sty $155c
    inc $1546
    rts
@move:
    rep #$20
    .a16
    lda $155a
    clc
    adc #3
    sta $155a
    sep #$20
    .a8
    rts
.assert * = $05f119, error, "shot movement size"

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
    jsr .loword(ShowLayer)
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

.org $05f3aa
CliffBase:
    jsr .loword(ClearMap)
    lda $1546
    cmp #$80
    bne @second
    lda $b0
    and #$fd
    sta $b0
    ldx #$0162
    stx $10
    ldx #0
    stx $17dd
    jsl $0599e7
    ldx #80
    jsr $b6b2
    cpy #$1440
    beq @position
    jsr .loword(MirrorMap)
    ldx #$ffb0
@position:
    stx $17db
    jsr .loword(QueueMap)
    inc $1546
    rts
@second:
    jsr .loword(QueueMap)
    ldy #$6400
    sty $0801
    ldy #$0800
    sty $0803
    ldx #63
@colors:
    lda $0280,x
    sta $0240,x
    dex
    bpl @colors
    inc $0715
    lda #$42
    sta $210b
    lda #$61
    sta $2108
    stz $1546
    rts

CliffFace:
    jsr .loword(ClearMap)
    ldy #$91b5
    sty $00
    lda #$10
    sta $02
    ldy #0
    ldx #10*64+5*2
@row:
    lda #20
    sta $03
@column:
    lda [$00],y
    sta $7f0000,x
    iny
    inx
    inx
    dec $03
    bpl @column
    rep #$20
    .a16
    txa
    clc
    adc #22
    tax
    sep #$20
    .a8
    cpx #22*64
    bcc @row
    lda $01d6
    and #$60
    cmp #$60
    bne @battle
    ldx #0
    ldy $14cd
    beq @place
    ldx #$ff00
    bra @place
@battle:
    ldx #$ffc0
    jsr $b6b2
    cpy #$1400
    beq @place
    jsr .loword(MirrorMap)
    ldx #56
@place:
    stx $17db
    ldx #0
    stx $17dd
    jsr .loword(QueueMap)
    jsr .loword(ShowLayer)
    stz $1546
    jsl $1d89d1
    rts

; Each of the four stages draws a map, uploads the second tile page,
; then advances on the third update.
Debris:
    lda $1547
    beq @draw
    inc $1547
    lda $1547
    cmp #3
    bcc @upload
    lda $1546
    inc a
    cmp #$84
    bcc @advance
    lda #0
@advance:
    sta $1546
    stz $1547
    rts
@upload:
    cmp #2
    bne @return
    lda $1540
    jsr .loword(DecodeSheet)
    ldx #0
    rep #$20
    .a16
@overwrite:
    lda #0
    sta $7f1000,x
    lda #$ff00
    sta $7f1020,x
    inx
    inx
    cpx #16
    bcc @overwrite
    sep #$20
    .a8
    jsr .loword(QueueMap)
    rep #$20
    .a16
    lda #$3800
    sta $0801
    lda $89
    sec
    sbc #$1000
    sta $0806
    lda #$1000
    sta $0803
    sep #$20
    .a8
@return:
    rts
@draw:
    jsr .loword(ClearMap)
    inc $1547
    ldy #0
    ldx #0
@row:
    phx
    phy
    txy
    stz $03
    lda #0
    xba
    lda $1546
    and #3
    asl a
    tax
    lda #$10
    sta $02
    lda $1540
    cmp #3
    beq @dust
    rep #$20
    lda $108f8c,x
    sta $00
    lda [$00],y
    sta $00
    sep #$20
    lda $1546
    cmp #$83
    bne @expand
    inc $03
    bra @expand
@dust:
    rep #$20
    lda $108ed4,x
    sta $00
    lda [$00],y
    sta $00
    sep #$20
@expand:
    ply
    plx
    jsr .loword(ExpandRow)
    inx
    inx
    cpx #44
    bcc @row
    jsr .loword(QueueMap)
    ldy #0
    sty $17db
    sty $17dd
ShowLayer:
    lda $b0
    ora #2
    sta $b0
    rts
.assert * = $05f54f, error, "cliff and debris length"

; Unlike a projectile, the aura scrolls behind the fighter by one
; update. Extend the glow with a repeated pair of vertical columns.
RushAura:
    lda $1546
    cmp #$80
    bne @next
    jmp .loword(StartAura)
@next:
    cmp #$82
    beq @extend
    lda $17dc
    bne @follow
    inc $1546
@follow:
    jmp .loword(FollowFighter)
@extend:
    jsr $b6b2
    lda $17dc
    cpy #$1440
    beq @second
    cmp #0
    bne @draw
    bra FollowFighter
@second:
    cmp #$ff
    beq FollowFighter
@draw:
    jsl $008711
    lda $17dc
    lsr a
    ldy #$64e0
    bcc @page
    ldy #$60e0
@page:
    jsr .loword(AuraLane)
    sty $00
    jsr $b6b2
    cpy #$1440
    beq @columns
    lda $01
    eor #4
    sta $01
@columns:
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
    lda #16
    sta $0806,x
    sta $080e,x
    lda #$8d2c
    sta $0803,x
    sta $080b,x
    sep #$20
    .a8
    lda #$10
    sta $0805,x
    sta $080d,x
    lda #$81
    sta $0800,x
    sta $0808,x
    stz $0810,x
FollowFighter:
    lda $b0
    and #$fd
    sta $b0
    jsr $b6b2
    lda $0021,y
    cmp #2
    bne @remember
    jsr .loword(ShowLayer)
    rep #$20
    .a16
    lda #128
    sec
    sbc $0037,y
    sta $17db
    sep #$20
    .a8
@remember:
    rep #$20
    .a16
    lda $0024,y
    sta $0037,y
    sep #$20
    .a8
    rts
StartAura:
    jsr .loword(ClearMap)
    ldx #0
    stx $00
    lda #$7f
    sta $02
    stz $03
    ldx #0
    .repeat 4, row
        ldy #$01d6+row*64
        jsr .loword(AuraRow)
    .endrepeat
    lda #$80
    sta $03
    .repeat 4, row
        ldx #(3-row)*15
        ldy #$02d6+row*64
        jsr .loword(AuraRow)
    .endrepeat
    jsr $b6b2
    lda #0
    sta $0021,y
    cpy #$1440
    beq @upload
    jsr .loword(MirrorMap)
@upload:
    jsr .loword(QueueMap)
    jsr .loword(AuraPage)
    ldx #256
    stx $17db
    ldx #$fff8
    stx $17dd
    lda #$61
    sta $2108
    inc $1546
    rts
AuraPage:
    ldy #$6480
    jsr .loword(AuraLane)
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
    rts
AuraLane:
    lda $b7
    cmp #$12
    bcs @done
    rep #$20
    .a16
    tya
    clc
    adc #64
    tay
    sep #$20
    .a8
@done:
    rts
AuraRow:
    lda $b7
    cmp #$12
    bcs @start
    rep #$20
    .a16
    tya
    clc
    adc #128
    tay
    sep #$20
    .a8
@start:
    lda #14
    sta $04
@tile:
    lda $108cf0,x
    sta $05
    inx
@write:
    sta [$00],y
    iny
    lda $03
    sta [$00],y
    iny
    dec $04
    bpl @tile
    rep #$20
    .a16
    tya
    and #63
    sep #$20
    .a8
    beq @done
    lda $05
    bra @write
@done:
    rts
.assert * = $05f6ef, error, "rush aura length"

; Offsets into the variable-length lists of half-row pointers.
KiSmall:
    ldx #$009e
    bra Glow
KiMedium:
    ldx #$00c4
    bra Glow
KiLarge:
    ldx #$00ea
    bra Glow
KiFull:
    ldx #$0112
    bra Glow
GlowStrip:
    ldx #$013e
    bra Glow
OrbFull:
    ldx #0
    bra Glow
OrbLarge:
    ldx #$002e
    bra Glow
OrbMedium:
    ldx #$0058
    bra Glow
OrbSmall:
    ldx #$007c
Glow:
    phx
    jsr .loword(ClearMap)
    plx
    ldy #0
@row:
    rep #$20
    lda $108add,x
    sta $00
    sep #$20
    beq @upload
    lda #$10
    sta $02
    lda #0
    cpx #$009e
    bcs @expand
    cpy #12*64
    bcc @expand
    lda #$80
@expand:
    sta $03
    jsr .loword(ExpandRow)
    inx
    inx
    bra @row
@upload:
    jsr .loword(QueueMap)
    jsr .loword(SelectLayer)
    jsr .loword(ResetScroll)
    lda $01d6
    and #$60
    cmp #$60
    bne @visibility
    ldy #$fff0
    sty $17dd
@visibility:
    lda $b7
    cmp #$20
    bcs @done
    jsr .loword(ShowLayer)
@done:
    rts

LightColumns:
    lda #0
    ldx #0
    jsr .loword(LoadBackdrop)
    ldy #$0800
    sty $0806
    rts
SpeedLines:
    lda #0
    ldx #3
    jmp .loword(LoadBackdrop)
Radial:
    lda $1546
    cmp #$82
    beq @ready
    jsr .loword(UploadPage)
    ldx #15
@clear:
    lda #0
    sta $7f1760,x
    dex
    bpl @clear
    rts
@ready:
    ldx #6
    lda $1540
    cmp #9
    beq @load
    ldx #15
    cmp #12
    beq @load
    ldx #24
@load:
    jsr .loword(SpecialAction)
    jmp .loword(LoadBackdrop)
ColumnBands:
    lda #0
    ldx #9
    jsr .loword(LoadBackdrop)
    ldy #$0800
    sty $0806
    rts
HorizontalBands:
    lda #0
    ldx #12
    jmp .loword(LoadBackdrop)
Diagonal:
    jsr $b6b2
    lda $b7
    cmp #$24
    bne @special
    lda $0034,y
    cmp #5
    beq @mirror
@special:
    lda $b7
    cmp #$29
    bne @other
    lda $0034,y
    cmp #$16
    beq @mirror
@other:
    lda $b7
    cmp #$31
    beq @side
    cmp #$33
    beq @normal
    cmp #$36
    beq @side
    cmp #$37
    beq @side
    cmp #$57
    beq @side
    cmp #$5d
    beq @side
    cmp #$5e
    bne @default
    lda $0001,y
    cmp #$30
    beq @default
@side:
    lda $14c2
    and #1
    bra @load
@normal:
    lda #0
    bra @load
@default:
    jsr .loword(SpecialAction)
@mirror:
@load:
    ldx #18
    jmp .loword(LoadBackdrop)
DiagonalBand:
    lda $b7
    cmp #$28
    beq @load
    lda #0
@load:
    ldx #21
.assert * = $05f82b, error, "glow and backdrop length"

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
.include "battle_palettes.s"
