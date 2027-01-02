; Scene resources and the Raditz prologue. Included by launch.s.
.segment "SHIP_COLORS"
.org $049dad
.a8
.i16
.scope SceneSupport
savedFighter:
    sta $00
    ldx #0
@slot:
    lda $7e2801,x
    cmp $00
    bne @next
    lda $7e2800,x
    bpl @next
    and #64
    beq @absentSlot
    bra @found
@next:
    rep #$20
    txa
    clc
    adc #32
    tax
    sep #$20
    cpx #288
    bcc @slot
@absentSlot:
    lda #255
    rtl
@found:
    lda #0
@done:
    rtl

; Copy an actor sheet to the transfer queue and install its palette.
actorArt:
    xba
    lda #0
    xba
    asl
    tax
    rep #$20
    lda f:sheets,x
    tax
    sep #$20
    lda $040000,x
    sta $7f0000
    inx
    lda $040000,x
    sta $7f0001
    inx
    phx
    jsl $05be12
    jsl $008711
    jsl $008724
    txy
    plx
    lda #128
    sta $0800,y
    rep #$20
    lda $040000,x
    sta $0801,y
    inx
    inx
    lda #0
    sta $0803,y
    lda #$0a00
    sta $0806,y
    sep #$20
    lda #$7f
    sta $0805,y
    rep #$20
    lda $040000,x
    tax
    lda $7f2800
    sta $00
    lda $7f2802
    sta $02
    ldy #0
@ink:
    lda [$00],y
    sta $0200,x
    inx
    inx
    iny
    iny
    cpy #32
    bcc @ink
    inc $0715
    sep #$20
    jsl $008324
    rtl
sheets:
    .addr first, second, third, soundtrack, soundtrack, soundtrack, soundtrack, soundtrack
first:
    .word $0200,0,$0100
second:
    .word $020f,0,$0100
third:
    .word $020e,$1000,$0120

soundtrack:
    stz $1306
    jsr $9240
    lda f:banks,x
    cmp $1303
    beq @index
    ora #128
    sta $1303
    lda #128
    cmp $2140
    beq @load
    sta $2140
@wait:
    cmp $2140
    bne @wait
@load:
    jsl $04844a
@index:
    jsr $9240
@select:
    lda f:tracks,x
    bmi @done
    cmp $2140
    beq @done
    jsl $0485a1
@done:
    rtl
tracks:
    .byte 2,5,255,255,255,255,2,5,8,255,11,2,255,255,255,2
    .byte 5,2,5,255,5,5,255,255,255,5,11,255,255
banks:
    .byte 0,0,0,0,2
    .res 24,0
loadGraphics:
    php
    sep #$20
    rep #$10
    phx
    sty $83
    sta $85
    jsl $00c559
    jsl $00c68c
    plx
    stx $2116
    lda #128
    sta $2115
    jsl $0090e6
    plp
    rtl

compareCue:
    rep #$20
    and #255
    asl
    tay
    phy
    lda $121f
    and #255
    sta $04
    asl
    clc
    adc $04
    tax
    lda f:cueLists,x
    sta $04
    lda f:cueLists+2,x
    sta $06
    ply
    lda [$04],y
    tax
    sep #$20
    cpx $00
    beq @equal
    bcs @later
    lda #0
    rtl
@later:
    lda #255
    rtl
@equal:
    lda #128
    rtl
cueLists:
    .repeat 28
        .faraddr $04cd91
    .endrepeat

startBattle:
    sta $15e8
    lda $121f
    ora #128
    sta $121f
    lda #$84
    sta $24
    stz $ba
    rtl
resetEffects:
    lda $133d
    beq @done
    ldx #6
@slot:
    stz $1309,x
    dex
    dex
    bpl @slot
    stz $133d
@done:
    rtl
battleBank:
    lda #128
@wait:
    cmp $2140
    bne @wait
    lda $1303
    and #127
    cmp #2
    beq @done
    lda #$82
    sta $1303
    jsl $04844a
@done:
    rtl
.assert * = $049fdc, error, "scene support size"
.endscope

; See approach_raditz, hover_raditz and depart_raditz in field_opening.c.
.scope RaditzOpening
angle = $1200
scaleX = $1202
scaleY = $1204
panX = $1210
panY = $1214
pivotX = $1216
pivotY = $1218
phase = $1220
timer = $1221
motion = $1232
growing = $1234
message = $071b
frame = $4f
load:
    jsl $049904
    jsl $0090c1
    ldy #$4000
    sty $2116
    jsl $0090e6
    lda #4
    sta $121b
    lda #$83
    sta $121c
    jsl $048674
    rep #$20
    ldy #128
    sty pivotX
    sty pivotY
    stz angle
    ldx #10
@actor:
    lda f:faces,x
    sta $0d00,x
    dex
    dex
    bpl @actor
    sep #$20
    ldy #0
@portrait:
    phy
    tya
    ora #$a0
    sta $0d75
    tya
    asl
    tax
    rep #$20
    lda f:destinations,x
    sta $0d7a
    sep #$20
    jsl $01c987
    jsl $0098d5
    jsl $008324
    ply
    iny
    cpy #3
    bcc @portrait
    jsl $01b61e
    lda #0
    jsl $049259
    lda #16
    sta a:$0061
    jsl $049add
    ldy #0
    sty motion
    stz $133d
    rtl
faces:
    .byte $20,0,136,40, $22,1,136,216, $24,131,48,128
destinations:
    .word $6000,$6080,$6200

; Outside the hover interval use the normal flight close-up.
tick:
    jsl $048000
    rep #$20
    lda scaleX
    cmp #256
    bcs @fly
    cmp #240
    bcc @fly
    bra @story
@fly:
    sep #$20
    lda #0
    xba
    lda $121c
    and #15
    asl
    tax
    jsr ($8abc,x)
    tya
    bpl @draw
    jsl $04997c
    rtl
@draw:
    jsl $048d9e
@matrix:
    jsl $0480a9
    jsl $048f1e
    rtl
    inc timer
    rtl
@story:
    sep #$20
    jsr $924a
    jsr (.loword(pages),x)
    jsr .loword(hover)
    jsl $01cbe0
    rep #$20
    lda $0801,x
    cmp #$2c00
    bne @faces
    lda #$5c00
    sta $0801,x
@faces:
    sep #$20
    lda $0d04
    bpl @show
    lda #$a0
    sta $0d00
@show:
    inc $0715
    jsl $0098d5
    bra @matrix
pages:
    .addr intro, waitText, reveal, reveal, reveal, resume, waitText, depart
intro:
    inc timer
    lda timer
    cmp #32
    bcc @pulse
    ldy #47
    jsl $0089ac
    inc phase
    stz timer
    lda #$f0
    sta $62
@pulse:
    jsl $048d9e
    rts
resume:
    lda $122e
    beq waitText
    sta message
    stz $122e
waitText:
    lda message
    cmp #$83
    bne @done
    lda $47
    bmi @confirm
    bra @done
@confirm:
    stz timer
    inc phase
@done:
    rts
reveal:
    lda message
    beq @tick
    sta $122e
    stz message
@tick:
    inc timer
    lda timer
    cmp #32
    bcc @done
    lda #0
    xba
    lda phase
    dec
    dec
    asl
    asl
    tax
    lda $0d00,x
    ora #$a0
    sta $0d00,x
    stz timer
    inc phase
@done:
    rts
depart:
    rep #$20
    lda scaleX
    sec
    sbc #4
    sta scaleX
    sta scaleY
    sep #$20
    jsl close
    lda $133d
    bne @done
    lda #7
    jsl $0485b6
    inc $133d
@done:
    rts

shake:
    lda frame
    and #$33
    bne @done
    lda #0
    xba
    lda frame
    lsr
    and #6
    tax
    rep #$20
    jsr (.loword(shifts),x)
    sep #$20
@done:
    rtl
shifts:
    .addr up1,down1,down2,up2,up1,down1,down2,up2
.a16
up1:
    dec panY
    rts
down1:
    inc panY
    rts
down2:
    inc panY
    rts
up2:
    dec panY
    rts
.a8
close:
    lda #7
    sta $2105
    lda #1
    sta $212c
    stz $62
    stz $420c
    stz timer
    rtl

hover:
    lda message
    cmp #128
    bne @active
    rts
@active:
    lda phase
    cmp #7
    bcs @sync
    rep #$20
    lda growing
    lsr
    bcs @grow
    lda scaleX
    cmp #241
    bcc @turn
    dec scaleX
    bra @pan
@grow:
    lda scaleX
    cmp #255
    bcs @turn
    inc scaleX
    bra @pan
@turn:
    inc growing
@pan:
    sep #$20
@sync:
    ldy scaleX
    sty scaleY
    lda #0
    xba
    lda motion
    and #15
    asl
    tax
    jmp (.loword(moves),x)
moves:
    .addr rise,fall,pause,forward,forward,backward,backward,forward
    .addr backward,bankLeft,bankRight,level,down,up,shortPause,longWait
rise:
    lda frame
    and #3
    bne @done
    ldy panY
    cpy #8
    bcs @next
    rep #$20
    inc panY
    sep #$20
@done:
    rts
@next:
    inc motion
    rts
fall:
    lda frame
    and #1
    bne @done
    ldy panY
    beq @next
    rep #$20
    dec panY
    sep #$20
@done:
    rts
@next:
    inc motion
    rts
pause:
    jmp .loword(longWait)
forward:
    lda frame
    and #1
    bne @done
    rep #$20
    inc panX
    sep #$20
@done:
    jmp .loword(shortWait)
backward:
    lda frame
    and #1
    bne @done
    rep #$20
    dec panX
    sep #$20
@done:
    jmp .loword(shortWait)
bankLeft:
    ldy angle
    bpl @turn
    cpy #$fff0
    bcc @next
@turn:
    rep #$20
    dec angle
    sep #$20
    rts
@next:
    inc motion
    rts
bankRight:
    ldy angle
    bmi @turn
    cpy #5
    bcs @next
@turn:
    rep #$20
    inc angle
    sep #$20
    rts
@next:
    inc motion
    rts
level:
    rep #$20
    ldy angle
    bmi @negative
    beq @done
    dec angle
    bra @done
@negative:
    inc angle
@done:
    sep #$20
    jmp .loword(shortWait)
down:
    lda frame
    and #1
    bne @done
    rep #$20
    dec panY
    sep #$20
@done:
    jmp .loword(shortWait)
up:
    lda frame
    and #1
    bne finishUp
    rep #$20
    inc panY
finishUp:
    sep #$20
shortPause:
    jmp .loword(shortWait)
longWait:
    lda frame
    and #31
    bne @done
    inc motion
@done:
    rts
shortWait:
    lda frame
    and #7
    bne @done
    inc motion
@done:
    rts
.assert * = $04a304, error, "Raditz flight size"
.endscope

.scope ChapterScenes
phase = $1220
timer = $1221
message = $071b
layers = $212c
posX = $01a2
posY = $01a4
pose = $01bc
facing = $0d59
drawX = $0d5a
drawY = $0d5c
steps = $0d5e
tile = $01e3

chase:
    jsl $049d63
    bmi @done
    jsl $049904
    jsl $049677
    jsl $049b99
    lda #0
    jsl $049ca9
    lda #0
    jsl $0496fa
    lda #0
    jsl $0497b1
    jsl $049add
@done:
    rtl
@tick:
    jsl $048000
    jsr $924a
    jmp (.loword(chaseActions),x)
chaseActions:
    .addr greeting, approach, waitReply, climb, pursue, waitReply, finish
greeting:
    lda timer
    bmi @wait
    inc timer
    bpl @draw
    ldy #71
    jsl $0089ac
    bra @draw
@wait:
    lda message
    bne @draw
    lda #$13
    sta layers
    inc phase
@draw:
    jmp .loword(drawChase)
approach:
    lda #1
    jsl move
    lda posX
    cmp #120
    bcc @draw
    lda $1673
    sec
    sbc #8
    sta $1673
    lda #$84
    sta $167e
    stz $168c
    inc phase
    ldy #72
    jsl $0089ac
@draw:
    jmp .loword(drawChase)
waitReply:
    lda #$17
    sta layers
    lda message
    bne @draw
    inc phase
    stz timer
@draw:
    jmp .loword(drawChase)
climb:
    lda #$13
    sta layers
    lda #$90
    jsl move
    lda pose
    cmp #$e1
    beq @hover
    dec $1675
    lda $4f
    lsr
    bcc @draw
    inc $168a
    bra @draw
@hover:
    lda timer
    cmp #32
    bcc @tick
    lda #120
    sta $1673
    lda #108
    sta $1675
    inc phase
    lda #$0f
    jsl $0485b6
@tick:
    inc timer
@draw:
    bra drawChase
pursue:
    lda #$80
    sta $168c
    lda $1673
    clc
    adc #4
    sta $1673
    lda #$82
    jsl move
    lda posX
    cmp #64
    bne @distance
    lda #$8f
    jsl $0485b6
    lda #$86
    sta $167e
@distance:
    rep #$20
    lda posX
    cmp #$300
    bcc @draw
    sep #$20
    lda #255
    sta $1675
    ldy posX
    cpy #$3e0
    bcc @draw
    inc phase
    ldy #73
    jsl $0089ac
@draw:
    sep #$20
    bra drawChase
finish:
    lda #$13
    sta layers
    jsl $04997c
drawChase:
    lda $1678
    pha
    stz $1678
    jsl $049b7b
    jsl $01822b
    pla
    sta $1678
    jsl $049b7b
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    rtl

; Duplicate the command so the sign still denotes flight in 16-bit mode.
move:
    pha
    lda #0
    xba
    pla
    sta $00
    sta $01
    and #15
    asl
    tax
    jmp (.loword(commands),x)
commands:
    .addr lift, stride, dash, south, south, north, west, east
    .repeat 8
    .addr idle
    .endrepeat
lift:
    stz steps
    lda $00
    bpl @done
    lda pose
    and #$20
    bne @done
    lda #0
    xba
    lda facing
    tax
    lda f:liftTiles,x
    sta tile
    lda #$82
    sta pose
    lda posY
    sec
    sbc #24
    sta $00
    lda drawY
    cmp $00
    bcc @hover
    dec drawY
    bra @done
@hover:
    lda #$a1
    sta pose
    lda $01
    and #16
    beq @done
    lda #$e1
    sta pose
@done:
    rtl
liftTiles:
    .byte 10,13,16,16

.macro strideAxis change, position, sprite, base, exitOp
    .local ground
    lda $00
    bpl ground
    change position
    change position
    change sprite
    change sprite
    jsr .loword(flying)
    .if .xmatch({exitOp},{bra})
    bra moved
    .else
    jmp .loword(moved)
    .endif
ground:
    change position
    lda position
    sta sprite
    lda #base
    jsr .loword(walking)
    .if .xmatch({exitOp},{bra})
    bra moved
    .else
    jmp .loword(moved)
    .endif
.endmacro
stride:
    rep #$20
    lda facing
    and #3
    asl
    tax
    jmp (.loword(directions),x)
directions:
    .addr down, up, left, right
down:
    strideAxis inc,posY,drawY,4,jmp
up:
    strideAxis dec,posY,drawY,6,jmp
left:
    strideAxis dec,posX,drawX,8,bra
right:
    strideAxis inc,posX,drawX,8,bra
moved:
    sep #$20
    rtl

.macro dashAxis carryOp, adjust, position, sprite
    lda $00
    .local skip
    bpl skip
    lda position
    carryOp
    adjust #4
    sta position
    lda sprite
    carryOp
    adjust #4
    sta sprite
    jsr .loword(fast)
skip:
    jmp .loword(moved)
.endmacro
dash:
    rep #$20
    lda facing
    and #3
    asl
    tax
    jmp (.loword(fastDirections),x)
fastDirections:
    .addr fastDown,fastUp,fastLeft,fastRight
fastDown:
    dashAxis clc,adc,posY,drawY
fastUp:
    dashAxis sec,sbc,posY,drawY
fastLeft:
    dashAxis sec,sbc,posX,drawX
fastRight:
    dashAxis clc,adc,posX,drawX

.a8
.macro turnTo direction, base
    .local done
    lda #direction
    sta facing
    lda $00
    bmi done
    lda #base
    sta tile
done:
    rtl
.endmacro
south:
    turnTo 0,4
north:
    turnTo 1,6
west:
    turnTo 2,8
east:
    turnTo 3,10
idle:
    rtl
walking:
    sep #$20
    sta $02
    lda #8
    sta $05
    dec
    sta $04
    inc steps
    lda steps
    and $04
    bne @done
    lda steps
    and $05
    beq @set
    inc $02
@set:
    lda $02
    sta tile
@done:
    rts
flying:
    sep #$20
    lda #$81
    sta pose
    rts
fast:
    sep #$20
    lda #$c1
    sta pose
    rts
.assert * = $04a68a, error, "chapter movement size"

; Two pods move against two independently scrolling backgrounds.
pods:
    jsl $049d63
    bpl @load
    rtl
@load:
    jsl $049904
    jsl $049677
    stz $01a1
    lda #5
    sta $01a0
    jsl $00877e
    jsl $008921
    inc $0715
    jsl $008324
    ldy #$e5a2
    lda #$13
    ldx #$3000
    jsl $049ef2
    jsl $0090c1
    jsl $049cdb
    jsl $049d4d
    jsl $01b6bf
    jsl $01b700
    jsl $01b61e
    jsl $01b67a
    inc $0200
    jsl $008324
    jsl $049add
    lda #0
    jsl $049874
    ldy #0
    sty $33
    sty $35
    ldy #80
    sty $124c
    ldy #$ffe0
    sty $1214
    lda #$60
    sta $2108
    lda #$33
    sta $210b
    stz a:$0062
    rtl
scroll:
    jsl $048000
    rep #$20
    lda a:$004f
    lsr
    bcc @dispatch
    lsr
    bcc @near
    dec $124a
@near:
    dec $1210
@dispatch:
    sep #$20
    jsr $924a
    jmp (.loword(podActions),x)
podActions:
    .addr enterPods, pausePods, talkPods, launchPods, exitPods, finishPods
.macro movePods speed
    rep #$20
    lda $1002
    sec
    sbc #speed
    sta $1002
    lda $1008
    sec
    sbc #speed
    sta $1008
    sep #$20
    ldy $1002
.endmacro
enterPods:
    movePods 2
    cpy #128
    bcs @draw
    inc phase
@draw:
    jmp .loword(drawPods)
pausePods:
    lda timer
    cmp #64
    bcc @tick
    ldy #87
    jsl $0089ac
    inc phase
@tick:
    inc timer
    lda timer
    cmp #16
    bcc @draw
    jsr .loword(drift)
@draw:
    jmp .loword(drawPods)
talkPods:
    lda message
    bne @tick
    lda #$13
    sta layers
    inc phase
    stz timer
@tick:
    jsr .loword(drift)
    jmp .loword(drawPods)
launchPods:
    lda timer
    cmp #64
    bcc @tick
    inc phase
    lda #14
    jsl $0485b6
    lda #7
    jsl $0485b6
@tick:
    jsr .loword(drift)
    inc timer
    jmp .loword(drawPods)
exitPods:
    movePods 8
    bpl @draw
    cpy #$ffc0
    bcs @draw
    inc phase
    lda #$80
    jsl $0485b6
@draw:
    bra drawPods
finishPods:
    jsl $04997c
drawPods:
    jsl $01cbe0
    jsl $01c987
    jsl $039158
    jsl $0098d5
    rtl
drift:
    ldy #$1002
    sty $00
    ldy #$1008
    sty $02
    lda $4f
    and #7
    bne @done
    lda $4f
    and #32
    beq @reverse
    lda ($00)
    dec
    sta ($00)
    lda ($02)
    inc
    sta ($02)
    bra @done
@reverse:
    lda ($00)
    inc
    sta ($00)
    lda ($02)
    dec
    sta ($02)
@done:
    rts

departure:
    jsl $049d63
    bmi @done
    jsl $049904
    jsl $049677
    jsl $049b99
    lda #0
    jsl $049ca9
    jsl $008324
    lda #0
    jsl $0496fa
    stz $1678
    stz $167f
    stz $1686
    lda #1
    jsl $0497b1
    jsl $049add
@done:
    rtl
@tick:
    jsl $048000
    jsr $924a
    jmp (.loword(departActions),x)
departActions:
    .addr pause, waitText, rise, cross, waitExit, leave
pause:
    lda timer
    cmp #96
    bcc @tick
    ldy #74
    jsl $0089ac
    inc phase
@tick:
    inc timer
    jmp .loword(drawDeparture)
waitText:
    lda message
    bne @draw
    inc phase
    stz timer
@draw:
    jmp .loword(drawDeparture)
rise:
    lda #$13
    sta layers
    lda #$90
    jsl move
    lda pose
    cmp #$e1
    beq @hover
    bra @draw
@hover:
    lda timer
    cmp #32
    bcc @tick
    inc phase
    lda #15
    jsl $0485b6
@tick:
    inc timer
@draw:
    bra drawDeparture
cross:
    lda #$82
    jsl move
    lda posX
    cmp #64
    bne @distance
    lda #$8f
    jsl $0485b6
@distance:
    rep #$20
    lda posX
    cmp #$4e0
    bcc @draw
    sep #$20
    inc phase
    ldy #75
    jsl $0089ac
@draw:
    sep #$20
    bra drawDeparture
waitExit:
    lda #$17
    sta layers
    lda message
    bne @draw
    inc phase
    stz timer
@draw:
    bra drawDeparture
leave:
    lda #$13
    sta layers
    jsl $04997c
drawDeparture:
    jsl $01822b
    jsl $049b7b
    jsl $01cbe0
    jsl $01c987
    jsl $0098d5
    rtl

; Synchronize the sound port before resuming the scene.
transition:
    lda $121f
    bmi @resume
    jsl $049d63
    bmi @done
    jsl $049904
    jsl $049677
    lda #$80
    sta $2140
    jsl $049fc2
    lda #$80
@ready:
    cmp $2140
    bne @ready
    lda #16
    jsl $049f9d
@blank:
    bit $4210
    bpl @blank
    ldx #0
    lda #7
    sta $2140
@ack:
    inx
    beq @blank
    cmp $2140
    bne @ack
    rtl
@resume:
    lda phase
    beq @done
    jsl $0499f0
@done:
    rtl
.assert * = $04a95e, error, "chapter scene size"
.endscope
