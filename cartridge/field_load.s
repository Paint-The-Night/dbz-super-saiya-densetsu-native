; Field entry, including Continue and returning from another scene.
; Portable counterparts: load_destination, load_saved_map, room_entry_event
; and refresh_card_permissions.
.scope FieldLoad
.segment "FIELD_ENTRY"
.org $008b15
.a8
.i16
map = $01a0
interior = $01a1
playerX = $01a2
playerY = $01a4
savedScrollX = $01a6
savedScrollY = $01a8
savedPlayerX = $01aa
savedPlayerY = $01ac
travel = $01bc
building = $01bd
pose = $01e3
facing = $0d59
scrollX = $33
scrollY = $35

clearSlots:
    ldy #0
    lda #0
@next:
    sta $0d00,y
    iny
    iny
    iny
    iny
    cpy #64
    bcc @next
    rtl
    rtl

; Tear down the old scene's HDMA channels and pending transfers.
dispatch:
    lda $62
    and #$e7
    sta $62
    sta $420c
    ldx #127
@clear:
    lda #0
    sta $0800,x
    dex
    bpl @clear
    lda #$80
    jsl $0485b6
    jsl beforeFieldLoad
    lda #0
    xba
    lda $24
    and #$7f
    sta $24
    asl
    tax
    jmp (states,x)
states:
    .word loadMap, enterRoom, loadBattle, $9102, $91b6, $9251, $933a, $93ac
    .word $943f, $9444, $9459, $952b, $9530, $9535, $9579, $95a9
    .word $967e, $96a5, $9730

loadMap:
    jsl $03a6cb
    stz $00
    stz $01
    ldy #$2000
    sty $02
    ldy #$5000
    sty $2116
    jsl $008887
    stz $0d66
    stz $0725
    jsl $06e837
    jsl clearSlots
    jsl $039255

; Draw the initial tile window at a whole tile boundary. Outdoor
; positions recover their sub-tile offsets after the graphics upload.
    rep #$20
    .a16
    lda savedScrollX
    and #$fff8
    sta scrollX
    lda savedScrollY
    and #$fff8
    sta scrollY
    lda savedPlayerX
    and #$fff8
    sta playerX
    lda savedPlayerY
    and #$fff8
    sta playerY
    sep #$20
    .a8
    jsl $0086b6
    stz $0d00
    stz $61
    jsr $94e7
    jsr $9485
    jsl $01b61e
    jsl $01b67a
    jsl $01b6ac
    jsl $01b6bf
    jsl $008324

; Maps 20 and 21 are the two ship decks. They use indoor objects.
    lda map
    cmp #21
    bne @lower
    lda #158
    bra @ship
@lower:
    cmp #20
    bne @select
    lda #159
@ship:
    sta building
    stz $0d87
    lda #16
    sta $01e7
    lda #$80
    sta interior
@select:
    lda interior
    bmi @room
    jsl $02d37d
    jsl $0399b3
    jsl $0393fa
    jsl $06ec12
    stz interior
    ldy #$efb0
    sty $0707
    lda #$09
    sta $0709
    ldy #$8d4c
    sty $83
    lda #$08
    sta $85
    jmp upload
@room:
    ldy #$ffff
    sty $074c
    jsl $02d97d
    lda travel
    and #$f0
    sta travel
    jsl $039336
    jsl roomMap
    sta map
    ldy #$fa00
    sty $0707
    lda #$08
    sta $0709
    ldy #$bf20
    sty $83
    lda #$08
    sta $85

upload:
    lda #$80
    sta $2115
    jsl $00c559
    jsl $00c68c
    ldy #$3000
    sty $2116
    jsl uploadTiles
    jsl loadPortraits
    jsl $00877e
    jsl $0391fc
    lda travel
    lsr
    bcs @air
    lda #4
    sta pose
    rep #$20
    .a16
    lda #1
    sta $0d55
    sta $0d57
@air:
    sep #$20
    .a8
    jsl $03f7a4
    jsl loadLayout
    lda $0701
    sta $0700
    stz $27
    lda interior
    bmi @ready
    ldy savedScrollX
    sty scrollX
    ldy savedScrollY
    sty scrollY
    ldy savedPlayerX
    sty playerX
    ldy savedPlayerY
    sty playerY
@ready:
    lda #8
    sta $02
    rep #$20
    .a16
    lda #$c000
    sta $00
    sep #$20
    .a8
    lda #0
    xba
    lda facing
    tax
    lda f:standingPose,x
    sta pose
    jsl $01c535
    lda #$61
    sta $0716
    lda #0
    sta $29
    jsl $008d4e
    jsl Entry::onArrival
    jsl $02d844
    stz $4f
    jsl $06ebc1
    lda #$80
    jsl $0485b6
    lda travel
    lsr
    bcc @done
    lda travel
    and #$40
    bne @boost
    lda #13
    bra @play
@boost:
    lda #8
@play:
    jsl $0485b6
@done:
    rtl

; Building records occupy five bytes. Their low five bits select
; the scenery kind, whose room index follows the 48 outdoor maps.
roomMap:
    lda building
    sta $4202
    lda #5
    sta $4203
    xba
    xba
    nop
    ldx $4216
    lda #0
    xba
    lda f:$02e629,x
    and #31
    tax
    lda f:$02e3fb,x
    clc
    adc #48
    rtl
.assert * = $008d4e, error, "field load size changed"

.segment "FIELD_RESOURCES"
.org $008dac
loadPortraits:
    ldy #0
@next:
    lda #0
    xba
    lda $0b01,y
    sta $12
    stz $13
    rep #$20
    .a16
    asl
    clc
    adc $12
    tax
    phx
    tya
    lsr
    lsr
    lsr
    lsr
    tax
    lda f:$008de4,x
    sta $00
    plx
    sep #$20
    .a8
    phy
    jsl $01c9f9
    jsl $008324
    ply
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl
.assert * = $008de4, error, "field portrait upload size changed"

.segment "FIELD_RESOURCES"
.org $008df6
standingPose:
    .byte 4,6,8,8
loadLayout:
    jsl lookupLayout
    lda map
    sta $03
    jsl $0088ae
    lda map
    sta $03
    jsl $008921
    jsl $008908
    jsl uploadFont
    jsl $0086c8
    lda #32
    sta $0700
    jsl $06f14d
    rtl

; Read the width and height, leaving the stream pointer past both.
lookupLayout:
    lda #0
    xba
    lda map
    pha
    tax
    cmp #48
    bcs @indoor
    lda f:$02e41b,x
    sta $01e7
@indoor:
    pla
    asl
    rep #$20
    .a16
    sta $03
    clc
    adc #$f2de
    sta $00
    sep #$20
    .a8
    lda #6
    sta $02
    sta $05
    sta $0706
    ldy #0
    lda [$00],y
    sta $03
    clc
    adc #2
    sta $0704
    iny
    lda [$00],y
    sta $04
    adc #0
    sta $0705
    ldy #0
    lda [$03],y
    sta $0703
    iny
    lda [$03],y
    sta $0702
    rtl
.assert * = $008e76, error, "field layout size changed"

enterRoom:
    rep #$20
    .a16
    lda playerX
    sta $01de
    lda playerY
    sta $01e0
    sep #$20
    .a8
    lda #$80
    sta interior
    jsl roomMap
    jsl $02d812
    jmp loadMap

; Switch from field layers to the battle backdrop and card windows.
; A chained encounter retains the saved field position.
loadBattle:
    jsl $03ef29
    lda $62
    and #$e7
    sta $62
    sta $420c
    jsr $94b2
    lda $62
    and #7
    sta $62
    stz $0d00
    stz $0d04
    stz $0ea1
    lda $0c40
    bne @layers
    rep #$20
    .a16
    lda scrollX
    sta savedScrollX
    lda scrollY
    sta savedScrollY
    lda playerX
    sta savedPlayerX
    lda playerY
    sta savedPlayerY
    sep #$20
    .a8
@layers:
    ldy #0
    sty scrollX
    sty scrollY
    lda #$68
    sta $2107
    lda #$60
    sta $2108
    lda #$2c
    sta $2109
    lda #$35
    sta $210b
    lda #2
    sta $210c
    lda #$17
    sta $212c
    lda #9
    sta $2105
    lda #0
    sta $2101
    sta $00
    sta $01
    ldy #$2000
    sty $02
    ldy #$5000
    sty $2116
    jsl $008887
    lda $01e7
    and #$10
    beq @ordinary
    ldy #$f233
    sty $83
    lda #$0c
    bra @graphics
@ordinary:
    ldy #$83fa
    sty $83
    lda #9
@graphics:
    sta $85
    lda #$80
    sta $2115
    jsl $00c559
    jsl $00c68c
    ldy #$3000
    sty $2116
    jsl uploadTiles
    jsl uploadFont
    jsl $06ead4
    jsl $06eb52
    stz $26
    lda #3
    sta $25
    lda #2
    sta $27
    lda #$61
    sta $0716
    lda $29
    and #$f0
    sta $29
    stz $0d68
    lda $0700
    sta $0701
    lda #1
    sta $61
    lda #$23
    sta $0d66
    jsl $01b61e
    jsl $03f06f
    jsl resetBattleCards
    jsl $01c535
    ldx #0
@fighter:
    lda #0
    sta $0b12,x
    jsl $008afc
    cpx #9*32
    bcc @fighter
    lda $1648
    bpl @resume
    jsl BattleEntry::resume
@resume:
    lda $07bc
    bpl @done
    stz $07bc
    lda $07bb
    sta $0c40
@done:
    rtl
resetBattleCards:
    jsl $03fd64
.assert * = $008fb6, error, "battle initialization size changed"

; hand.s clears the per-round Grandpa restriction before continuing here.
.segment "BATTLE_INTRO"
.org $008fbe
    lda $01d6
    bpl @ordinary
    jmp $95b7
@ordinary:
    lda $1648
    bmi @windows
    lda $01ae
    bpl @windows
    lda #$20
    sta $0c41
@windows:
    jsl $01b6ac
    lda $01d7
    bpl @checkChain
    and #$40
    bne @checkChain
    jmp alternateIntro
@checkChain:
    lda $0c40
    beq @new
    jmp alternateIntro
@new:
    jsl $02d8a5
    lda travel
    lsr
    bcc @display
    lda travel
    ora #$20
    sta travel
@display:
    lda #$e0
    sta $2132
    jsl $01fe4b
    jsl $00982c
    lda #16
    sta $0d5f
    lda #18
    jsl $01be70
    stz $0d67
@draw:
    jsl $01a48f
    lda $0d67
    bpl @draw
    jsl $01b6bf
    jsl $008324
    lda $1648
    bmi @music
@wait:
    lda $2140
    cmp #$80
    bne @wait
@music:
.assert * = $009037, error, "battle introduction size changed"

; The bank switch and track selection are in sound.s.
.segment "BATTLE_DISPLAY"
.org $009061
    lda $01d6
    and #$40
    bne finishIntro
    lda $01ae
    bpl finishIntro
    lda #2
    sta $073c
    jsl $01f455
finishIntro:
    jsl $01f4a2
    jsl $00fcdd
flushIntro:
    jsl $008324
    rtl
alternateIntro:
    jsl $01f802
    jsl $01f4b2
    jsl $01b6bf
    jsl $008324
    lda #$80
    sta $0ea1
    jsl $03f375
    lda $0c41
    bpl @begin
    jsl $008996
    rep #$20
    .a16
    lda #$2137
    sta f:$7e4800
    stz $0d7d
    sep #$20
    .a8
@begin:
    stz $0d67
@draw:
    jsl $01a48f
    lda $0d67
    bpl @draw
    bra flushIntro

uploadFont:
    ldy #$8000
    sty $83
    lda #8
    sta $85
    lda #$80
    sta $2115
    jsl $00c559
    jsl $00c68c
    ldy #$2000
    sty $2116
    jsl uploadTiles
    jsl $00946f
    rtl

; DMA channel 0 alternates the low and high VRAM write ports.
uploadTiles:
    ldy #$9000
    sty $4302
    ldy #$1801
    sty $4300
    lda #$7e
    sta $4304
    ldy $89
    sty $4305
    lda #1
    sta $420b
    rtl
.assert * = $009102, error, "tile upload size changed"
.endscope
