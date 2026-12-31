; Player movement and drawing. See engine/movement.c and engine/flight.c.
.scope Player
.segment "PLAYER"
.org $018000
.a8
.i16
mode = $01bc
kind = $01e2
pose = $01e3
direction = $0d59
course = $0d5e
speedX = $0d55
speedY = $0d57
pressure = $0d8a
worldX = $01a2
worldY = $01a4
clock = $004f
sound = $0485b6

update:
    sep #$20
    lda #0
    xba
    lda mode
    and #15
    asl
    tax
    jmp (.loword(steps),x)
steps:
    .addr walk,fly,changeAltitude
walk:
    lda a:$44
    and #15
    beq standing
    jsl walkingPose
    lda a:clock
    and #8
    beq standing
    inc pose
standing:
    stz $03
    lda direction
    cmp #3
    bne :+
    lda #$40
    sta $03
:   lda kind
    cmp #1
    bne :+
    lda #8
    bra lift
:   lda #12
lift:
    sta $1e
    stz $1f
    rep #$20
    lda kind
    sta $10
    lda worldY
    sec
    sbc $1e
    sta $0a
    lda worldX
    sta $0c
    sep #$20
    jsl draw
    lda $01e7
    and #2
    beq :+
    rep #$20
    lda kind
    sta $10
    lda worldY
    sec
    sbc #32
    sta $0a
    lda worldX
    sta $0c
    sep #$20
    lda kind
    sta $10
    lda #25
    sta $11
    lda #1
    sta $09
    jsl draw
:   rtl
walkingPose:
    lda #0
    xba
    lda direction
    asl
    tax
    lda $0183a8,x
    sta pose
    rtl

fly:
    lda a:$48
    bpl releaseBoost
    lda mode
    ora #$20
    bra saveSpeed
releaseBoost:
    and #$40
    beq boost
    lda #$88
    jsl sound
    lda #13
    jsl sound
    dec pressure
    rep #$20
    lda #2
    sta speedX
    sta speedY
    sep #$20
    jsl setCourse
    lda mode
    and #$bf
saveSpeed:
    sta mode
boost:
    lda a:$47
    and #$40
    beq airborne
    lda mode
    and #$40
    bne fast
    lda #$8d
    jsl sound
    lda #8
    jsl sound
    inc pressure
    lda pressure
    cmp #16
    bcc fast
    lda #15
    sta pressure
fast:
    rep #$20
    lda #4
    sta speedX
    sta speedY
    sep #$20
    jsl setCourse
    lda mode
    and #$ef
    ora #$40
    sta mode
airborne:
    lda mode
    bpl :+
    pha
    jsl flyingPose
    pla
:   and #$40
    beq :+
    jsl aura
:   jsl shadow
    rtl

aura:
    lda a:clock
    lsr
    bcc :++
    lda #0
    sta $03
    xba
    lda direction
    sta $00
    tax
    lda kind
    sta $10
    lda mode
    and #$20
    beq :+
    lda #2
    bra @draw
:   lda $0183b8,x
@draw:
    sta $11
    lda $00
    tax
    lda $0183a4,x
    sta $03
    rep #$20
    jsl flightPosition
    sep #$20
:   rtl
flyingPose:
    lda mode
    and #$20
    beq moving
    jsl $018a0e
    bra flap
moving:
    lda #0
    xba
    lda direction
    asl
    tax
    lda a:clock
    and #1
    bcc :+
    inx
:   lda $0183b0,x
    sta pose
flap:
    lda a:clock
    and #8
    beq :+
    inc pose
:   stz $03
    lda direction
    cmp #3
    bne :+
    lda #$40
    sta $03
:   rep #$20
    lda kind
    sta $10
flightPosition:
    lda worldY
    sec
    sbc #36
    sta $0a
    lda worldX
    sta $0c
    sep #$20
    lda a:clock
    and #8
    beq :+
    rep #$20
    inc $0a
    sep #$20
:   jsl draw
    rtl
shadow:
    lda mode
    and #$20
    bne @visible
    lda a:clock
    lsr
    bcc @end
@visible:
    jsl sampleSurface
    stz $03
    lda direction
    cmp #3
    bne :+
    lda #$40
    sta $03
:   lda $1648
    bpl :+
    lda $01d8
    cmp #72
    beq @end
:   lda kind
    sta $10
    stz $11
    rep #$20
    lda worldY
    clc
    adc #8
    sec
    sbc $05
    sta $0a
    lda worldX
    sta $0c
    sep #$20
    lda $0736
    bne :+
    rep #$20
    inc $0a
    inc $0a
    sep #$20
:   jsl draw
@end:
    rtl

redraw:
    lda $133e
    bmi $01822a
    lda mode
    and #15
    bne :+
    jmp .loword(standing)
:   cmp #2
    beq changeAltitude
    jmp .loword(airborne)
setCourse:
    lda #0
    xba
    lda direction
    tax
    lda $0183c9,x
    sta course
    rtl
changeAltitude:
    stz $03
    lda direction
    cmp #3
    bne :+
    lda #$40
    sta $03
:   rep #$20
    lda kind
    sta $10
    lda $0d5c
    sec
    sbc #12
    sta $0a
    lda $0d5a
    sta $0c
    sep #$20
    jsl draw
    lda kind
    sta $10
    stz $11
    jsl groundPosition
    rtl
groundPosition:
    rep #$20
    lda worldY
    sta $0a
    lda worldX
    sta $0c
    sep #$20
draw:
    lda mode
    and #$10
    bne @end
    lda #0
    xba
    lda $10
    asl
    tax
    rep #$20
    lda $028000,x
    sta $18
    sep #$20
    lda #2
    sta $1a
    sta $02
    lda #0
    xba
    lda $11
    asl
    tay
    lda [$18],y
    sta $00
    iny
    lda [$18],y
    sta $01
    lda $11
    cmp #25
    bne :+
    jsl $0085cf
    rtl
:   jsl $00849c
@end:
    rtl
relative:
    lda worldY
    sec
    sbc $35
    sta $0a
    lda worldX
    sec
    sbc $33
    sta $0c
    jmp .loword(draw)

movePlayer:
    stz $0700
    lda mode
    lsr
    bcc onFoot
    lda a:$48
    and #15
    beq :+
    sta course
    lda mode
    and #$df
    sta mode
:   lda mode
    and #$20
    beq :+
    rtl
:   lda course
    bra check
onFoot:
    lda a:$44
check:
    pha
    lda $01a1
    bpl :+
    clc
    bra :++
:   lda $01e7
    lsr
    lsr
:   pla
    bcc :+
:   lsr
    bcc left
    lda #$f0
    sta $00
    lda $0703
    dec
    sta $01
    rep #$20
    lda worldX
    cmp $00
    bcs stop
    clc
    adc speedX
    sta worldX
    sep #$20
    bra moved
left:
    lsr
    bcc down
    rep #$20
    lda worldX
    cmp #16
    bcc stop
    sec
    sbc speedX
    sta worldX
    sep #$20
    bra moved
down:
    lsr
    bcc up
    lda #$f0
    sta $00
    lda $0702
    dec
    sta $01
    rep #$20
    lda worldY
    cmp $00
    bcs stop
    clc
    adc speedY
    sta worldY
    sep #$20
    bra moved
up:
    lsr
    bcc stop
    rep #$20
    lda worldY
    cmp #16
    bcc stop
    sec
    sbc speedY
    sta worldY
    sep #$20
moved:
    lda #0
    xba
    lda direction
    tax
    lda $0183a0,x
    sta $0700
stop:
    sep #$20
    rtl
.assert * = $0183a0, error, "field movement length"

; Direction masks use the order right, left, down, up.
.segment "GROUND"
.org $0183cd
.a16
stepUnbounded:
    lsr
    bcc @left
    lda worldX
    clc
    adc speedX
    bra @writeX
@left:
    lsr
    bcc @down
    lda worldX
    sec
    sbc speedX
@writeX:
    sta worldX
    rtl
@down:
    lsr
    bcc @up
    lda worldY
    clc
    adc speedY
    bra @writeY
@up:
    lsr
    bcc @end
    lda worldY
    sec
    sbc speedY
@writeY:
    sta worldY
@end:
    rtl

.a8
heading:
    lda mode
    and #1
    beq @walk
    lda a:$48
    bra @right
@walk:
    lda a:$44
@right:
    lsr
    bcc @left
    lda #3
    bra @face
@left:
    lsr
    bcc @down
    lda #2
    bra @face
@down:
    lsr
    bcc @up
    lda #0
    bra @face
@up:
    lsr
    bcc @end
    lda #1
@face:
    sta direction
@end:
    rtl

; The same 32-pixel cell selects the battle backdrop and shadow height.
landscapeTile = $0736
playerFlags = $01e7
lookupTile = $06f089
sampleSurface:
    rep #$20
    lda worldX
    and #$ffe0
    sta $00
    lda worldY
    and #$ffe0
    sta $02
    sep #$20
    jsl lookupTile
    rep #$20
    lda landscapeTile
    lsr
    and #$000f
    sta $1e
    lda landscapeTile
    lsr
    lsr
    and #$0ff0
    ora $1e
    tax
    stz $05
    sep #$20
    lda $0186d8,x
    sta landscapeTile
    cmp #1
    beq @water
    asl
    asl
    sta $05
    lda playerFlags
    and #$fb
    sta playerFlags
    rtl
@water:
    lda playerFlags
    ora #4
    sta playerFlags
    rtl

; See check_ground and blocks_slope in engine/movement.c.
rule = $0d88
interior = $01a1
contact:
    jml probes
probe:
    jsl lookupTile
    lda $71
    sta $0d51
    rep #$20
    lda $00
    and #8
    lsr
    lsr
    lsr
    sta $04
    lda $02
    and #8
    asl
    asl
    ora $04
    rep #$20
    and #$21
    clc
    adc landscapeTile
    tax
    sep #$20
    lda interior
    bmi @room
    lda $06e035,x
    bra @test
@room:
    lda $06e575,x
@test:
    sta rule
    bpl :+
    jmp .loword(slope)
:   beq clear
    cmp #2
    beq barrier
    cmp #1
    beq walkOnly
    cmp #$10
    beq entrance
    and #$40
    bne trigger
clear:
    clc
    rtl
entrance:
    lda mode
    lsr
    bcs blocked
    lda #$84
    jsl $0485a1
    lda #5
    sta a:$24
    lda #$a1
    sta $0716
    lda #3
    sta a:$25
    rtl
barrier:
    lda mode
    lsr
    bcc blocked
    lda mode
    ora #$20
    sta mode
    sec
    rtl
walkOnly:
    lda mode
    and #$0f
    bne clear
blocked:
    sec
    rtl
trigger:
    lda mode
    and #$0f
    bne clear
    lda interior
    bpl blocked
    lda rule
    and #$0f
    beq @default
    cmp #1
    beq @blocked
    cmp #2
    beq @event43
    cmp #3
    beq @event69
    cmp #4
    beq @blocked
    cmp #5
    beq @event77
@default:
    jsl $03fe0e
    lda #27
@begin:
    sta $01d8
    lda #$80
    sta $1648
@blocked:
    sec
    rtl
@event43:
    lda #43
    bra @begin
@event69:
    stz $0d62
    stz $1149
    lda #69
    bra @begin
@event77:
    lda #77
    bra @begin

slope:
    and #$0f
    sta $10
    lda mode
    and #$0f
    bne @free
    lda $00
    and #7
    sta $20
    lda $02
    and #7
    sta $22
    lda #0
    xba
    lda $10
    asl
    tax
    jmp (.loword(@shapes),x)
@free:
    clc
    rtl
@shapes:
    .addr halfUp, halfDown, rising, falling, west, east
halfUp:
    lda direction
    beq halfBlocked
    cmp #1
    beq :+
    sec
    rtl
:   lda $22
    cmp #4
    bcc halfFree
halfBlocked:
    sec
    rtl
halfFree:
    clc
    rtl
halfDown:
    lda direction
    beq :+
    cmp #1
    beq halfBlocked
    lda $22
    cmp #4
    bcs halfBlocked
    clc
    rtl
:   lda $22
    cmp #4
    bcc halfFree
    sec
    rtl
rising:
    lda direction
    beq @forward
    cmp #1
    beq @back
    cmp #2
    beq @back
@forward:
    lda $20
    clc
    adc $22
    cmp #7
    bcs seamBlocked
    clc
    rtl
@back:
    lda $20
    clc
    adc $22
    cmp #8
    bcc seamBlocked
    clc
    rtl
falling:
    lda direction
    beq fallingBack
    cmp #1
    beq @forward
    cmp #2
    beq fallingBack
@forward:
    lda $20
    cmp $22
    bcs seamBlocked
seamFree:
    clc
    rtl
fallingBack:
    lda $22
    cmp $20
    bcs seamBlocked
    clc
    rtl
west:
    lda direction
    cmp #2
    beq :+
    cmp #3
    beq seamBlocked
    lda $20
    beq seamBlocked
    clc
    rtl
:   lda $20
    bne seamFree
seamBlocked:
    sec
    rtl
east:
    lda direction
    cmp #3
    beq :+
    cmp #2
    beq seamBlocked
    lda $20
    cmp #7
    beq seamBlocked
    clc
    rtl
:   lda $20
    cmp #7
    bcc seamFree
    sec
    rtl

probes:
    lda #0
    xba
    lda direction
    asl
    tax
    jmp (.loword(@directions),x)
@directions:
    .addr probeDown,probeUp,probeLeft,probeRight
.macro horizontal name, operation, carry
name:
    rep #$20
    lda worldX
    carry
    operation #8
    sta $00
    lda worldY
    sta $02
    sep #$20
    jsl probe
    rtl
.endmacro
.macro vertical name, operation, carry
name:
    .repeat 2, side
    rep #$20
    lda worldY
    carry
    operation #4
    sta $02
    lda worldX
    .if side = 0
    clc
    adc #4
    .else
    sec
    sbc #4
    .endif
    sta $00
    sep #$20
    jsl probe
    .if side = 0
    bcc :+
    rtl
:
    .else
    rtl
    .endif
    .endrepeat
.endmacro
horizontal probeRight, adc, clc
horizontal probeLeft, sbc, sec
vertical probeDown, adc, clc
vertical probeUp, sbc, sec
.delmacro horizontal
.delmacro vertical
.assert * = $0186d8, error, "collision length"
.endscope
