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
    .word loadMap, enterRoom, loadBattle, restoreMenus, changeScene, returnToMap, mapArrival, startScene
    .word specialScene, startAnimation, resetTravel, loadSpecial, loadNext, $9535, $9579, $95a9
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

; Restore the open window stack after switching displays. Skip
; portrait upload for a slot already replacing the fighter's body.
restoreMenus:
    lda $0d69
    bne @return
    ldy #0
    sty $0200
    sty $0238
    sty $023a
    sty $023c
    sty $023e
    inc $0715
    lda $61
    beq @fade
    jsl $008908
    jsl $008dac
    jsl alteredSlot
    bcc @portrait
    lda $15f1
    bmi @fade
    beq @fade
    ldy $15f2
@portrait:
    jsl $01c796
@fade:
    lda #$80
    jsl $0485b6
    lda #5
    sta $212c
    bra @transfer
@return:
    jsl menuPalette
    inc $0715
    lda $61
    beq @redraw
    jsl $01b6ac
    lda $01d6
    bpl @standard
    jsl $00965a
    bra @backdrop
@standard:
    jsl $01f4b2
    jsl $01b6bf
@backdrop:
    jsl $06ead4
@redraw:
    lda $0d67
    bmi @ready
    jsl $01a48f
    bra @redraw
@ready:
    lda $61
    lsr
    bcs :+
    jsl $008d0d
:   lda #$17
    sta $212c
@transfer:
    jsl $01b67a
    jsl $01b6bf
    jsl $008324
    lda #$41
    sta $0716
    stz $0d69
    rtl
alteredSlot:
    ldy #0
@scan:
    lda $0b00,y
    bpl @next
    and #2
    bne @found
@next:
    jsl $008af1
    cpy #9*32
    bcc @scan
    sec
    rtl
@found:
    clc
    rtl
changeScene:
    lda #2
    sta $61
    jmp $fcd3

; $05:9768 enters here at the end of each round. See open_commands
; in engine/encounter.c. Dende may heal again after this reset.
.assert * = $0091bd, error, "round reset moved"
resetRound:
    lda $01d6
    and #$40
    beq @mode
    lda #78
    bra @store
@mode:
    lda $0c42
    bmi @standard
    and #$40
    beq @standard
    lda #56
    bra @store
@standard:
    lda #34
@store:
    sta $7e4800
    inc $0c40
    bpl :+
    lda #$80
    sta $0c40
:   stz $0c3a
    stz $074b
    stz $0c38
    stz $0d81
    stz $0726
    stz $0727
    lda $0c41
    and #$7f
    sta $0c41
    ldx #0
@hero:
    lda $0b00,x
    cmp #$c0
    bcc @next
    lda $0b1c,x
    bne @clear
    lda $0c42
    and #32
    beq @normal
    inc $074b
    bra @unlock
@normal:
    lda $0c42
    and #$5f
    sta $0c42
@clear:
    lda #0
    sta $0b18,x
@unlock:
    lda $0b00,x
    and #$ef
    sta $0b00,x
@next:
    jsl $008afc
    cpx #9*32
    bcc @hero
    ldx #0
@enemy:
    lda #0
    sta $0e18,x
    sta $0e14,x
    jsl $008afc
    cpx #9*32
    bcc @enemy
    jsl clearChoices
    rtl
.assert * = $009251, error, "round reset length"

; Choose a return point when leaving a building or changing maps.
returnToMap:
    lda interior
    bmi @save
    stz facing
    lda $01e7
    bmi @checkMap
    lda map
    cmp #10
    beq @save
@checkMap:
    lda map
    cmp #15
    beq @load
    cmp #8
    beq @load
    cmp #27
    beq @position
    cmp #13
    bne @bounds
@position:
    lda playerX+1
    beq @load
@bounds:
    cmp #$20
    bcc @save
    cmp #$30
    bcc @load
@save:
    rep #$20
    lda playerX
    sta $01de
    lda playerY
    sta $01e0
    sep #$20
@load:
    jsl buildingExit
    jmp $8b7a
buildingExit:
    lda interior
    bmi :+
    jmp .loword(centerView)
:   lda #$80
    sta $0d90
    stz interior
    lda #0
    xba
    lda building
    tax
    lda f:$06f98d,x
    sta map
    lda $1648
    bpl @ordinary
    lda $01d8
    cmp #72
    bne @ordinary
    jsl $03cab9
    rep #$20
    lda savedPlayerY
    bra @offsetY
@ordinary:
    sep #$20
    lda building
    sta $4202
    lda #5
    sta $4203
    xba
    xba
    nop
    ldx $4216
    inx
    rep #$20
    .a16
    lda f:$02e629,x
    sta savedPlayerX
    inx
    inx
    lda f:$02e629,x
@offsetY:
    clc
    adc #16
    sta savedPlayerY
centerView:
    rep #$20
    lda savedPlayerX
    sec
    sbc #128
    bpl :+
    lda #0
:   sta savedScrollX
    lda savedPlayerY
    sec
    sbc #120
    bpl :+
    lda #0
:   sta savedScrollY
    sep #$20
    .a8
    jsl $008e26
    lda savedScrollX+1
    inc
    cmp $0703
    bcc :+
    stz savedScrollX
:   lda savedScrollY+1
    inc
    cmp $0702
    bcc :+
    stz savedScrollY
:   rtl

; Save two copies of the arrival point and camera for later returns.
mapArrival:
    lda #0
    xba
    lda map
    asl
    asl
    tax
    rep #$20
    .a16
    lda f:$06fcdf,x
    sta savedPlayerX
    sta $01c0
    sta $01c4
    sec
    sbc #128
    sta $01c8
    sta $01cc
    inx
    inx
    lda f:$06fcdf,x
    sta savedPlayerY
    sta $01c2
    sta $01c6
    sec
    sbc #120
    sta $01ca
    sta $01ce
    sep #$20
    .a8
    jsl $008e26
    lda $01c9
    cmp $0703
    bcc :+
    stz $01c8
    stz $01cc
:   lda $01cb
    cmp $0702
    bcc :+
    stz $01ca
    stz $01ce
:   jsl centerView
    jsl $03ea1e
    lda map
    cmp #16
    beq :+
    jmp $8b7a
:   jmp .loword(startScene)

; The scene loader builds a JSL/RTL pair in WRAM. The low five
; bits of the scene ID select its 24-bit destination.
startScene:
    jsl $03b68f
    jsl $039255
    ldx #4
:   lda f:sceneCall,x
    sta $1223,x
    dex
    bpl :-
    lda #0
    xba
    lda $121f
    and #31
    asl
    sta $00
    lda $121f
    and #31
    clc
    adc $00
    tax
    ldy #0
:   lda f:sceneAddresses,x
    sta $1224,y
    inx
    iny
    cpy #3
    bcc :-
    jmp $1223
sceneCall:
    jsl $049fdc
    rtl
sceneAddresses:
    .faraddr $049fdc,$04a304,$04a68a,$04a81e,$04a915,$04a95e
    .faraddr $04aa32,$04b09e,$04b29b,$04b906,$04bb71,$04be3f
    .faraddr $04bfb7,$049235,$049235,$04bfc7,$04c715,$04ca53
    .faraddr $04cdc5,$049235,$04d39b,$04d546,$049235,$049235
    .faraddr $049235,$04d709,$1af8ba
.assert * = $00943f, error, "scene address table length"
specialScene:
    jsl $04d85b
    rtl
startAnimation:
    lda #12
    sta $121b
    lda #$80
    sta $121c
    lda #0
    jsl $048eba
    lda #9
    sta $25
    rtl
resetTravel:
    stz $420c
    stz $10c0
    stz travel
    jsl $03ef1a
    jsl $02efe1
    lda #10
    sta $25
    rtl
menuPalette:
    sep #$20
    lda #8
    sta $02
    ldy #$dd44
    sty $00
    ldx #62
    ldy #62
    jsl $0088c5
    rtl

; Mode 1 with three backgrounds and the third layer in front.
setupMenuLayers:
    lda #9
    sta $2105
    lda #$68
    sta $2107
    lda #$61
    sta $2108
    lda #$2c
    sta $2109
    lda #$35
    sta $210b
    lda #2
    sta $210c
    lda #0
    sta $2101
    lda #4
    sta $2133
    lda #$17
    sta $212c
    lda #0
    sta $420c
    sta $212d
    .repeat 6, reg
        sta $210d+reg
        sta $210d+reg
    .endrepeat
    sta $37
    sta $38
    sta $39
    sta $3a
    rts

; Clear unused entries from the party and its reorder buffer.
; Cargo uses a slot beyond the regular party count.
clearExtraMembers:
    lda #0
    xba
    lda $01bb
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tax
@next:
    sep #$20
    cpx #9*32
    bcs @return
    lda $0b01,x
    cmp #84
    beq @skip
    lda #0
    sta $0b00,x
    sta $7e3800,x
@skip:
    rep #$20
    .a16
    txa
    clc
    adc #32
    tax
    bra @next
@done:
    sep #$20
    .a8
@return:
    rts
clearChoices:
    ldx #126
    rep #$20
    .a16
:   lda #0
    sta $1100,x
    dex
    dex
    bpl :-
    sep #$20
    .a8
    rtl
loadSpecial:
    jsl $02f462
    rtl
loadNext:
    jsl $048674
    rtl
.assert * = $009535, error, "field transition length"

.endscope
