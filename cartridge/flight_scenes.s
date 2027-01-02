; $04:8674. One plane carries either a fighter or an impact landscape.
; The source selection tables and curves are built by flyers.c.
.segment "BANK04_START"
.org $048674
.scope FlightScenes
.a8
.i16
angle = $1200
scaleX = $1202
scaleY = $1204
scrollX = $1210
scrollY = $1214
pivotX = $1216
pivotY = $1218
request = $121a
drawing = $121b
motion = $121c
stage = $121d
nextScene = $121e
chunkIndex = $122a
streakFrame = $1256
paused = $12dc
soundPlayed = $133d
soundBank = $1303
bankAngles = $048a8f
frame = $4f
load:
    stz $420c
    stz a:$0062
    ldx #0
    stx a:$0055
    jsl $0086a0
    jsl loadDrawing
    jsl queuePlane
    jsl setup
    stz soundPlayed
    stz a:$0062
    stz paused
    lda $24
    sta $25
    rtl
tick:
    jsl FlightPlane::upload
    jsl FlightPlane::rotate
    jsl pulse
    lda paused
    bmi @lines
    lda #0
    xba
    lda motion
    and #15
    asl
    tax
    jsr (.loword(updates),x)
    tya
    bpl @lines
    stz pivotX
    stz pivotY
    jsl finish
@lines:
    jsl streaks
    lda paused
    bmi @done
    lda soundPlayed
    bne @done
    lda motion
    and #15
    bne @fighter
    ldy scaleX
    cpy #768
    bcs @done
    lda soundBank
    and #15
    beq @alternate
    lda #44
    jsl $0485b6
    bra @played
@alternate:
    lda #15
    jsl $0485b6
    bra @played
@fighter:
    ldy scaleX
    cpy #512
    bcs @done
    lda soundBank
    and #15
    beq @quiet
    lda #17
    jsl $0485b6
    bra @played
@quiet:
    lda #7
    jsl $0485b6
@played:
    inc soundPlayed
@done:
    rtl

.macro directory address
    lda #address
    sta $00
    lda #4
    sta $02
.endmacro
.macro unpackSheet
    lda [$00],y
    sta $00
    lda [$00]
    sta a:$0083
    ldy #2
    lda [$00],y
    sta a:$0085
    sep #$20
    jsl $00c559
.endmacro
.macro copyFlightColors destination
    .local loop
    lda [$00],y
    sta $00
    lda [$00]
    sta $73
    ldy #2
    lda [$00],y
    sta $75
    txy
loop:
    lda [$73],y
    sta destination,y
    dey
    dey
    bpl loop
.endmacro

loadDrawing:
    php
    rep #$20
    lda drawing
    and #255
    pha
    cmp #128
    bcc @fighter
    directory $90fd
    bra @sheet
@fighter:
    directory $8fef
@sheet:
    pla
    pha
    and #63
    asl
    tay
    unpackSheet
    jsl $00c68c
    ldx #0
    jsl FlightPlane::expandTiles
    rep #$20
    jsl clearPlaneMap
    pla
    pha
    cmp #128
    bcs @landscape
    asl
    tay
    directory $9049
    sta $75
    lda [$00],y
    sta $73
    stz $76
    lda #$7f
    sta $78
    jsl $048282
    bra @colors
@landscape:
    and #15
    asl
    tay
    directory $9113
    unpackSheet
    jsl FlightPlane::copyMap
    rep #$20
@colors:
    directory $90a3
    ldx #30
    pla
    pha
    cmp #128
    bcc @palette
    directory $9129
@palette:
    pla
    and #63
    asl
    tay
    copyFlightColors $0200
    plp
    rtl

; The second Saiyan uses the lower half of the plane. Leave color zero
; transparent and offset every other pixel into its own palette.
secondDrawing:
    rep #$20
    and #63
    asl
    tay
    phy
    directory $8fef
    unpackSheet
    jsl $00c68c
    ldx #$4000
    jsl FlightPlane::expandTiles
    ldx #$4000
@pixel:
    lda $7f0001,x
    beq @skip
    ora #64
    sta $7f0001,x
@skip:
    inx
    inx
    cpx #$8000
    bcc @pixel
    rep #$20
    ply
    phy
    directory $9049
    sta $75
    lda [$00],y
    sta $73
    lda #$2000
    sta $76
    lda #$7f
    sta $78
    lda #128
    sta $7b
    jsl $048284
    directory $90a3
    ldx #30
    ply
    copyFlightColors $0280
    sep #$20
    rtl
clearPlaneMap:
    .a16
    lda #0
    sta $73
    sep #$20
    lda #$7f
    sta $75
    ldy #0
    lda #255
@cell:
    sta [$73],y
    iny
    iny
    cpy #$7f80
    bcc @cell
    rep #$20
    lda #255
@blank:
    sta [$73],y
    iny
    iny
    cpy #$8000
    bcc @blank
    rtl

.a8
selectMotion:
    lda request
    cmp #45
    bcc @index
    sec
    sbc #45
    ora #128
    cmp #139
    bcc @index
    lda #0
@index:
    sta drawing
    cmp #128
    bcs @impact
    ldy #.loword(fighterMotions)
    sty $00
    lda #4
    sta $02
    bra @read
@impact:
    ldy #.loword(impactMotions)
    sty $00
    lda #4
    sta $02
@read:
    lda drawing
    and #63
    tay
    lda [$00],y
    sta motion
    rtl
fighterMotions:
    .byte 0,1,2,3,2,$80,1,2,3,2,3,2,3,2,2,3,2,3
    .repeat 24
        .byte 2
    .endrepeat
    .byte 1,2,1
impactMotions:
    .byte 4,5,6,4,5,6,4,5,6,4,4
    rtl

queuePlane:
    jsl $008711
    jsl $008724
    lda #128
    sta $0800,x
    rep #$20
    lda #0
    sta $0801,x
    lda #0
    sta $0803,x
    lda #$8000
    sta $0806,x
    sep #$20
    lda #$7f
    sta $0805,x
    inc $0715
    jsl $008324
    ldy #$ea49
    lda #$13
    ldx #$7000
    jsl $049ef2
    rtl

queueChunk:
    lda chunkIndex
    bmi @done
    cmp #16
    bcc @chunk
    beq @last
    lda #128
    sta chunkIndex
@done:
    rtl
@chunk:
    jsl $008711
    jsl $008724
    lda #128
    sta $0800,x
    rep #$20
    lda chunkIndex
    and #31
    xba
    asl
    asl
    sta $0801,x
    asl
    sta $0803,x
    lda #$0800
    sta $0806,x
    sep #$20
    lda #$7f
    sta $0805,x
    inc chunkIndex
    lda chunkIndex
    cmp #2
    bne @enable
    inc $0715
@enable:
    cmp #4
    bne @return
    lda #17
    sta $212c
@return:
    rtl
@last:
    jsl $01b67a
    rep #$20
    lda $0801,x
    cmp #$2c00
    bne @chunk
    lda #$5c00
    sta $0801,x
    sep #$20
    inc chunkIndex
    rtl

setup:
    stz $420c
    lda #7
    sta $2105
    lda #3
    sta $2101
    lda #17
    sta $212c
    stz $212d
    stz $212f
    stz $2124
    stz $2131
    lda #$e0
    sta $2132
    stz $2126
    stz $2127
    rep #$20
    stz $120e
    stz $1212
    stz scrollX
    stz scrollY
    stz angle
    lda #256
    sta scaleY
    sta scaleX
    lda #128
    sta pivotX
    lda #128
    sta pivotY
    stz frame
    lda motion
    and #15
    asl
    tax
    jsr (.loword(initializers),x)
    sep #$20
    jsl FlightPlane::rotate
    jsl FlightPlane::upload
    stz stage
    jsr .loword(lineColor)
    rtl
initializers:
    .addr banked, banked, offset, banked, ready, ready, ready, ready
banked:
    .a16
    lda drawing
    and #63
    tax
    sep #$20
    lda #0
    xba
    lda f:bankAngles,x
    bpl @store
    xba
    dec
    xba
    lda f:bankAngles,x
@store:
    rep #$20
    sta angle
    bra zoomIn
offset:
    jsr .loword(initialOffset)
zoomIn:
    lda #1024
    sta scaleY
    sta scaleX
    jmp .loword(saveColors)
ready:
    rts
.assert * = $048a8f, error, "flight angle table moved"

; Each handler returns a negative Y when the shot is complete.
.org $048abc
updates:
    .addr planet, straighten, followUp, movePivot, impact, spinRight, spinLeft, idle
.macro takeStep curve
    directory curve
    jsr .loword(advanceScale)
.endmacro
.macro endShot
    stz scaleX
    stz scaleY
    ldy #$ffff
.endmacro
planet:
    rep #$20
    lda scaleX
    bmi @end
    beq @end
    takeStep $8d17
    lda scaleX
    bmi @end
    ldy #0
    bra @done
@end:
    endShot
@done:
    sep #$20
    rts

straighten:
    rep #$20
    lda scaleX
    bmi @end
    beq @end
    takeStep $8d27
    ldy #0
    lda scaleX
    bmi @end
    cmp #320
    bcs @done
    lda drawing
    and #63
    tax
    sep #$20
    lda f:bankAngles,x
    bmi @left
    rep #$20
    lda angle
    beq @done
    dec angle
    bra @done
@left:
    rep #$20
    lda angle
    beq @done
    inc angle
    bra @done
@end:
    endShot
@done:
    sep #$20
    rts

followUp:
    rep #$20
    lda scaleX
    bmi @end
    beq @end
    takeStep $8d37
    lda scaleX
    bmi @end
    jsr .loword(bank)
    ldy #0
    bra @done
@end:
    endShot
@done:
    sep #$20
    rts

movePivot:
    rep #$20
    ldy scaleX
    cpy #288
    bcs @next
    inc pivotY
    lda drawing
    and #63
    tax
    sep #$20
    lda f:bankAngles,x
    bmi @left
    rep #$20
    inc pivotX
    bra @next
@left:
    rep #$20
    dec pivotX
@next:
    sep #$20
    jmp .loword(straighten)

impact:
    rep #$20
beginImpact:
    ldy #0
    lda a:frame
    cmp #16
    bcc impactDone
    lda scaleX
    beq @landed
    takeStep $8d47
    lda scaleX
    bpl impactDone
    stz scaleX
    stz scaleY
    bra @forceFlash
@landed:
    sep #$20
    lda frame
    cmp #53
    bne @flash
    lda soundBank
    and #15
    beq @flash
    lda drawing
    cmp #$82
    beq @splash
    cmp #$84
    beq @splash
    lda #31
    bra @play
@splash:
    lda #32
@play:
    jsl $0485b6
@flash:
    lda frame
    cmp #96
    bcs @end
    and #7
    bne impactDone
@forceFlash:
    ldx #0
    lda a:frame
    and #8
    beq @visible
    stz $212c
    stz $2121
    lda #255
    sta $2122
    lda #127
    sta $2122
    rts
@visible:
    lda #1
    sta $212c
    rts
@end:
    ldy #$ffff
impactDone:
    sep #$20
    rts
spinRight:
    rep #$20
    lda scaleX
    bmi @done
    cmp #256
    bcs @done
    inc angle
@done:
    jmp .loword(beginImpact)
spinLeft:
    rep #$20
    lda scaleX
    bmi @done
    cmp #256
    bcs @done
    dec angle
@done:
    jmp .loword(beginImpact)
idle:
    rts

; Select the new stage before subtracting the current stage's step.
advanceScale:
    lda stage
    and #7
    asl
    tay
    lda [$00],y
    sta $00
    lda [$00]
    cmp scaleX
    bcc @subtract
    sep #$20
    lda stage
    cmp #7
    bcs @restore
    inc stage
@restore:
    rep #$20
@subtract:
    ldy #2
    lda [$00],y
    and #255
    sta $04
    lda scaleX
    sec
    sbc $04
    sta scaleX
    sta scaleY
    rts

; Pan along the approach, then turn one step beyond the bank angle.
bank:
    lda drawing
    and #63
    tax
    lda scaleX
    cmp #224
    bcc @turn
    inc scrollY
    sep #$20
    lda f:bankAngles,x
    bmi @left
    rep #$20
    beq @turn
    inc scrollX
    bra @turn
@left:
    rep #$20
    dec scrollX
@turn:
    lda scaleX
    cmp #240
    bcs @done
    sep #$20
    lda f:bankAngles,x
    bmi @negative
    rep #$20
    lda f:bankAngles,x
    and #255
    beq @done
    cmp angle
    bcc @done
    inc angle
    bra @done
@negative:
    rep #$20
    lda f:bankAngles,x
    ora #$ff00
    sta $04
    lda angle
    beq @decrement
    cmp $04
    bcc @done
@decrement:
    dec angle
@done:
    rts
initialOffset:
    lda #$ffc0
    sta scrollY
    lda drawing
    and #63
    tax
    sep #$20
    lda f:bankAngles,x
    bmi @left
    rep #$20
    beq @done
    lda #$ffc0
    sta scrollX
    bra @done
@left:
    rep #$20
    lda #64
    sta scrollX
@done:
    rts
.assert * = $048d17, error, "zoom directory moved"

; The C builder packs the four directories and three sets of stages.
.org $048d8d
saveColors:
    ldy #0
@pair:
    lda $0200,y
    sta $0240,y
    iny
    iny
    cpy #32
    bcc @pair
    rts

; Backdrop palette cycle. Each phase calls its color step twice.
.a8
pulse:
    lda motion
    cmp #128
    bcc @done
    lda #0
    xba
    lda a:frame
    and #12
    lsr
    tax
    rep #$20
    jsr (.loword(phases),x)
    sep #$20
    lda paused
    bmi @done
    inc $0715
@done:
    rtl
phases:
    .addr whiten, fromWhite, darken, fromBlack
.a16
whiten:
    jsr .loword(@step)
@step:
    lda #31
    sta $00
    jsr .loword(addRed)
    lda #$03e0
    sta $00
    jsr .loword(addGreen)
    lda #$7c00
    sta $00
    jmp .loword(addBlue)
fromWhite:
    jsr .loword(@step)
@step:
    lda $0240
    and #31
    sta $00
    jsr .loword(subRed)
    lda $0240
    and #$03e0
    sta $00
    jsr .loword(subGreen)
    lda $0240
    and #$7c00
    sta $00
    jmp .loword(subBlue)
darken:
    jsr .loword(@step)
@step:
    stz $00
    jsr .loword(subRed)
    stz $00
    jsr .loword(subGreen)
    stz $00
    jmp .loword(subBlue)
fromBlack:
    jsr .loword(@step)
@step:
    lda $0240
    and #31
    sta $00
    jsr .loword(addRed)
    lda $0240
    and #$03e0
    sta $00
    jsr .loword(addGreen)
    lda $0240
    and #$7c00
    sta $00
    jmp .loword(addBlue)

.macro ramp unit, down
    .local done
    lda $0200
    and #31*unit
    .if down
        beq done
        cmp $00
        bcc done
        .if unit = 1
            dec $0200
        .else
            lda $0200
            sec
            sbc #unit
            sta $0200
        .endif
    .else
        cmp $00
        bcs done
        .if unit = 1
            inc $0200
        .else
            lda $0200
            clc
            adc #unit
            sta $0200
        .endif
    .endif
done:
    rts
.endmacro
addRed:
    ramp 1,0
addGreen:
    ramp 32,0
addBlue:
    ramp 1024,0
subRed:
    ramp 1,1
subGreen:
    ramp 32,1
subBlue:
    ramp 1024,1
.a8
finish:
    lda nextScene
    ora #128
    sta $24
    rtl
saiyans:
    php
    sep #$20
    pha
    jsl loadDrawing
    pla
    jsl secondDrawing
    jsl queuePlane
    lda #1
    jsl $049259
    jsl $04af00
    jsl $04af36
    jsr .loword(saveColors)
    rep #$20
    stz $1221
    sep #$20
    lda #3
    sta $2101
    lda #7
    sta $2105
    lda #17
    sta $212c
    stz soundPlayed
    plp
    rtl
lineColor:
    rep #$20
    stz $0382
    sep #$20
    lda drawing
    bmi @done
    and #63
    xba
    lda #0
    xba
    tax
    lda $048fc2,x
    beq @done
    rep #$20
    lda #$ffff
    sta $0382
    sep #$20
@done:
    inc $0715
    rts

streaks:
    lda paused
    bmi @hold
    inc streakFrame
@hold:
    lda streakFrame
    cmp #12
    bcc @select
    stz streakFrame
@select:
    ldx #.loword(flightLines)
    lda drawing
    bpl @offset
    ldx #.loword(impactLines)
@offset:
    rep #$20
    lda streakFrame
    and #15
    asl
    asl
    sta $00
    txa
    clc
    adc $00
    tax
    sep #$20
    ldy #3
@quadrant:
    phy
    phx
    lda $040000,x
    jsl $13eb47
    plx
    ply
    inx
    dey
    bpl @quadrant
    rtl

; Twelve frames, four reflected quadrants per frame.
.macro lineFrames base
    .repeat 2
        .byte base,base+1,base+2,base+3
    .endrepeat
    .repeat 3
        .byte base,base+1,base+6,base+3
    .endrepeat
    .repeat 2
        .byte base+4,base+5,base+6,base+7
    .endrepeat
    .repeat 2
        .byte base+8,base+5,base+10,base+7
    .endrepeat
    .byte base+8,base+5,base+10,base+11
    .repeat 2
        .byte base+8,base+9,base+10,base+11
    .endrepeat
.endmacro
flightLines:
    lineFrames 33
impactLines:
    lineFrames 45
.assert * = $048fc2, error, "line palette choices moved"
.endscope
