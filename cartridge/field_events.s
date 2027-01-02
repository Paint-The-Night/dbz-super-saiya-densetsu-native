; Field party search and training allowance.
.segment "FIND_HERO"
.org $03f021
.a8
.i16
findActivePath:
    sta $00
    ldy #0
@next:
    lda $0b00,y
    cmp #$c0
    bcc @skip
    lda $0b1c,y
    cmp $00
    beq @found
@skip:
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl
@found:
    clc
    rtl

resetTrainingSessions:
    lda #0
    xba
    lda $01a0
    tax
    lda f:sessionCounts,x
    sta $01e4
    rtl
sessionCounts:
.assert * = $03f04f, error, "training allowance offset changed"

.segment "MAP_EVENTS"
.org $03f163
checkMapEvents:
    lda $4f
    and #63
    bne @check
    jsl $02d37d
@check:
    lda $0716
    bne @done
    lda $24
    bmi @done
    lda $01bc
    lsr
    bcs @flying
    lda $01a1
    bpl @outdoors
    lda #0
    xba
    lda $01a0
    cmp #51
    bne @otherRoom
    lda #48
    bra @dispatch
@otherRoom:
    cmp #52
    bne @done
    lda #49
    bra @dispatch
@done:
    rtl
@outdoors:
    lda #0
    xba
    lda $01a0
@dispatch:
    asl
    tax
    jmp (.loword(mapHandlers),x)
@flying:
    lda #0
    xba
    lda $01a0
    cmp #16
    beq @dispatch
    rtl

mapHandlers:
    .word .loword(checkEarth)
    .repeat 4
        .word .loword(noMapEvent)
    .endrepeat
    .word .loword(checkInvasion), $f39e, $f39f, $f3a0, $f3a1, $f44b, $f488
    .repeat 4
        .addr noCaveTrigger
    .endrepeat
    .word $f4ae
    .repeat 7
        .addr noGinyuTrigger
    .endrepeat
    .word $f561
    .repeat 9
        .word $f582
    .endrepeat
    .word $f583
    .repeat 13
        .word $f5a2
    .endrepeat
    .word $f5a3, $f5cb

; See raditz_approaches in engine/party.c.
checkEarth:
    lda #11
    jsl $03aeac
    lda $0170,x
    and $11
    bne @done
    lda $0170
    and #8
    beq @done
    lda #0
    jsl findActivePath
    lda $0b02,y
    cmp #5
    bcs @approach
    lda #2
    jsl findActivePath
    lda $0b02,y
    cmp #4
    bcc @done
@approach:
    lda #2
    jmp $f7de
@done:
    rtl
noMapEvent:
    rtl
.assert * = $03f247, error, "map event section size changed"

; Arrival on Earth. See prepare_invasion in engine/party.c.
checkInvasion:
    lda $01d7
    bmi @contact
    lda $0173
    and #$20
    bne @contact
    lda $0173
    lsr
    bcs @contact
    jsl prepareInvasion
@contact:
    ldx #0
    lda $01d7
    bpl @return
    lda $1648
    bpl @first
@return:
    rtl
@first:
    jsl nearInvader
    bcc @start
    ldx #7
    jsl nearInvader
    bcs @done
@start:
    ldy #$0800
    sty $166c
    jsl $03e340
    jsl $008996
    stz $01d7
    inc $1661
    rep #$20
    lda #255
    ldy #$0b20
    ldx #$3a00
    mvn #$7e,#$00
    sep #$20
    lda #0
    pha
    plb
    jsl $01fe4b
    ldy #0
    stz $01bb
@count:
    lda $0b00,y
    bpl :+
    inc $01bb
:   jsl $008af1
    cpy #9*32
    bcc @count
    lda $0173
    ora #$80
    sta $0173
    stz $166e
    lda #1
    sta $0c40
    lda #2
    sta $24
    lda #$a1
    sta $0716
    lda #3
    sta $25
@done:
    sep #$20
    rtl

; Each axis includes offsets -24 through +27 from the player.
nearInvader:
    rep #$20
    lda $1182,x
    sec
    sbc $01a2
    clc
    adc #24
    cmp #52
    bcs @done
    lda $1184,x
    sec
    sbc $01a4
    clc
    adc #24
    cmp #52
@done:
    sep #$20
    rtl

prepareInvasion:
    lda #2
    jsl findActivePath
    bcs @gohan
    lda $0b02,y
    cmp #9
    bcs @arrival
    rtl
@gohan:
    lda #1
    jsl findActivePath
    bcs @done
    lda $0b02,y
    cmp #10
    bcs @arrival
@done:
    rtl
@arrival:
    lda $0173
    ora #$20
    sta $0173
    lda #8
    sta $0174
    lda $0172
    .repeat 4, ally
        lsr
        bcs :+
        pha
        lda $0173
        and #($ff-(2 << ally))
        sta $0173
        pla
:
    .endrepeat
    lda $0172
    ora #15
    sta $0172
    jsl $0393fa
    jsl faceInvaders
    rtl

invasionMusic:
    lda $1648
    bpl @done
    lda $01d8
    cmp #17
    bne @done
    lda $0173
    bpl @done
    lda $0173
    and #$7f
    sta $0173
    lda #$82
    sta $1303
    jsl $04844a
    lda #1
    jsl $0485a1
@done:
    rtl
    rtl
    rtl
    rtl
.assert * = $03f3a1, error, "invasion events size changed"

.segment "ENTRY_EVENTS"
.org $03d250
.a8
.i16
.scope StoryItems
removeDragonBalls:
    lda #33
@next:
    pha
    jsl $01c69b
    pla
    inc
    cmp #40
    bcc @next
    lda $1652
    cmp #6
    bcc @done
    lda $0170
    ora #1
    sta $0170
@done:
    rtl
saveWalkers:
    rep #$20
    .repeat 2, slot
        lda $1182+7*slot
        sta $7e2ae0+4*slot
        lda $1184+7*slot
        sta $7e2ae2+4*slot
    .endrepeat
    sep #$20
    rtl
checkCard:
    lda #23
    sta $1640
    jsl $01c6ae
    bcc @found
    lda $0170
    and #$fe
    sta $0170
    rtl
@found:
    lda $0170
    ora #1
    sta $0170
    rtl
restorePower:
    jsl $01fe7e
    rtl
dismissAndRestore:
    ldy #0
@next:
    lda $1180,y
    and #$3f
    cmp #30
    bne @skip
    lda #0
    sta $1180,y
@skip:
    jsl $008b07
    iny
    cpy #16*7
    bcc @next
    jsl $01fe7e
    rtl
.assert * = $03d2d0, error, "story item length"
.endscope

.segment "ENTRY_EVENTS"
.org $03d2d0
.a8
.i16
; Scene 109 restores Gohan's form and clears transient battle flags.
resetForm:
    lda #1
    jsl findActivePath
    bcs @clear
    lda #66
    sta $0b01,y
@clear:
    ldy #0
@next:
    lda $0b00,y
    and #$c0
    sta $0b00,y
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl

; FieldLoad calls this after populating the map. See apply_entry_poses.
.scope Entry
active = $1648
event = $01d8
command = $01d9
playerX = $01a2
playerY = $01a4
travel = $01bc
walkers = $1180
mode = $0027
onArrival:
    lda active
    bpl @destination
    lda command
    cmp #44
    bne @checkFlight
    lda #5
    sta a:mode
    lda $164b
    bmi @destination
    inc playerX+1
@checkFlight:
    lda event
    cmp #72
    bne @destination
    jmp .loword(flightCard)
@destination:
    lda $01a1
    bpl @outdoors
    jmp .loword(room)
@outdoors:
    lda $01a0
    cmp #5
    beq invasion
    cmp #9
    bne :+
    jmp .loword(map9)
:
checkMap11:
    cmp #11
    bne :+
    jmp .loword(map11)
:   cmp #16
    bne :+
    jmp .loword(map16)
:   cmp #22
    bne :+
    jmp .loword(map22)
:   cmp #24
    bne done
    jmp .loword(map24)
done:
    rtl

invasion:
    lda $0173
    and #$20
    beq @resume
    jsl faceInvaders
@resume:
    lda $01d7
    bpl checkMap11
    lda #8
    sta walkers+13
    lda $1665
    cmp #1
    bne checkMap11
    lda #4
    sta $1665
    ldy #$00a2
    jsl $0089ac
    stz $0725
    lda #1
    sta a:mode
    lda #3
    sta $0d5f
    inc $0d60
    lda #8
    sta $0d66
    lda #$80
    sta $0d67
    rtl
.assert * = $03d38b, error, "entry dispatch size changed"
faceInvaders:
    ldy #0
@next:
    lda $1180,y
    and #31
    cmp #20
    bcc @skip
    cmp #24
    bcs @skip
    sec
    sbc #20
    xba
    lda #0
    xba
    tax
    lda f:invasionPoses,x
    sta $1186,y
@skip:
    jsl $008b07
    iny
    cpy #16*7
    bcc @next
    rtl
invasionPoses:
    .byte 6,2,6,0
.assert * = $03d3b9, error, "invasion pose length"

map9:
    lda active
    bpl @done
    lda event
    cmp #26
    bne @done
    lda $164f
    bpl @done
    stz $1084
@done:
    rtl
map11:
    lda active
    bpl @checkReturn
    lda event
    cmp #28
    bne @checkReturn
    ldy #2696
    sty playerX
    ldy #2880
    sty playerY
    lda #$c1
    sta travel
    stz $1000
    stz walkers
    lda #5
    sta a:mode
    rtl
@checkReturn:
    cmp #52
    bne @done
    ldy #0
    lda #16
    jsl $008954
    lda #5
    sta a:mode
@done:
    rtl

map16:
    lda active
    bpl @done
    lda event
    cmp #46
    bne @resident
    inc playerX+1
@done:
    rtl
@resident:
    lda $0171
    and #$40
    bne @done
    lda #54
    jsl $03bc53
    lda #$82
    sta walkers+6,y
    rtl

map22:
    lda active
    bpl @done
    lda event
    cmp #53
    bne @checkScene
    rep #$20
    lda playerY
    clc
    adc #192
    sta playerY
    sep #$20
    lda #5
    sta a:mode
@done:
    rtl
@checkScene:
    cmp #55
    bne @done
    lda $1228
    cmp #26
    bne @done
    lda #58
    jsl $03f7de
    stz $1228
    stz command
    stz $01dc
    stz $01dd
    inc playerX+1
    lda #5
    sta a:mode
    rtl
map24:
    lda $0171
    lsr
    bcc @done
    lda #22
    sta $01d3
    jsl $0087f9
@done:
    rtl
room:
    lda active
    bpl @building
    lda event
    cmp #52
    bne @building
    inc playerX+1
@building:
    lda $01bd
    cmp #50
    bne @done
    lda $0170
    and #4
    beq @done
    lda #$82
    sta walkers+6
@done:
    rtl
flightCard:
    lda #5
    sta mode
    lda #$e1
    sta travel
    rtl
testFlag:
    jsl $039b7f
    lda $0170,x
    and $11
    beq @unset
    sec
    rtl
@unset:
    clc
    rtl
.assert * = $03d4bf, error, "entry event size changed"
.endscope
faceInvaders = Entry::faceInvaders


.segment "NAMEK_EVENTS"
.org $03f3a1
.a8
.i16
namekEvents:
    lda $0170
    bmi @afterVillage
    rep #$20
    lda $01a2
    cmp #808
    bcc @outside
    cmp #960
    bcs @outside
    lda $01a4
    cmp #256
    bcc @outside
    cmp #400
    bcs @outside
    sep #$20
    lda #22
    bra @start
@outside:
    sep #$20
@afterVillage:
    lda $0173
    and #$20
    bne @ship
    lda $0170
    lsr
    bcc @ship
    lda $0173
    and #$40
    beq @ship
    lda #11
    sta $01d3
    lda #25
@start:
    sta $01d8
    lda #$80
    sta $1648
    rtl
@ship:
    lda $0173
    and #8
    beq @return
    lda $0170
    and #$89
    cmp #$89
    bne @return
    rep #$20
    lda $01a2
    sec
    sbc #336
    clc
    adc #24
    cmp #48
    bcs @far
    lda $01a4
    sec
    sbc #896
    clc
    adc #24
    cmp #48
    sep #$20
    bcs @far
    lda $0173
    lsr
    bcs @done
    lda $0173
    ora #1
    sta $0173
    lda #26
    bra @start
@done:
    rtl
@far:
    sep #$20
@tick:
    inc $1649
    bpl @return
    stz $1649
    ldy #$d1
    jsl $0089ac
    lda #1
    sta $25
@return:
    rtl
.assert * = $03f44b, error, "Namek events size changed"

.segment "CAVE_TRIGGER"
.org $03f44b
.a8
.i16
caveTrigger:
    lda $01a3
    cmp #5
    bcc @done
    rep #$20
    lda $01a4
    cmp #1280
    sep #$20
    bcs @done
    lda $0172
    and #$10
    bne @done
    lda #56
    sta $1672
    ora #$80
    sta $1671
    lda #0
    sta $1677
    ldy #1408
    sty $1673
    ldy #1024
    sty $1675
    lda #6
    sta $25
    stz $01da
@done:
    rtl
.assert * = $03f488, error, "cave trigger size changed"

; Map 11. Nail leaves after the audience, once per chapter.
nailFarewell:
    lda $0173
    and #8
    bne @reset
    lda $0170
    and #4
    beq @reset
    lda #81
    jsl $03f7de
    rtl
@reset:
    lda $01e7
    bmi @done
    ldy #$ffff
    sty $01e8
    tya
    sta $01ea
@done:
    rtl
.assert * = $03f4ad, error, "Nail farewell size changed"
noCaveTrigger:
    rtl

.segment "BOULDER"
.org $03f5f6
.a8
.i16
boulder:
    jsl $03b588
    lda $01da
    jsr $8000
    .word .loword(startRoll), .loword(roll), .loword(hit), .loword(recover)
startRoll:
    ldy #$0180
    sty $164b
    inc $01da
    rtl
roll:
    lda #$e0
    sta $2132
    jsl testContact
    bcs @move
    jsl crush
@move:
    jsl descend
    jsl checkPass
    rtl
descend:
    lda $4f
    lsr
    lsr
    and #3
    ora #$80
    sta $1677
    stz $164e
    stz $164f
    rep #$20
    lda $164d
    clc
    adc $164b
    sta $164d
    lda $1675
    clc
    adc $164e
    sta $1675
    sep #$20
    rtl
testContact:
    lda #28
    ldx #0
    jsl $039752
    rep #$20
    lda $1673,x
    sec
    sbc $01a2
    clc
    adc $04
    cmp $14
    bcs @done
    lda $1675,x
    sec
    sbc $01a4
    clc
    adc $06
    cmp $16
    bcs @done
@done:
    sep #$20
    rtl
crush:
    lda $01bc
    ora #$10
    sta $01bc
    lda #$b9
    sta $1678
    ldy $01a2
    sty $167a
    ldy $01a4
    sty $167c
    lda #$40
    sta $167e
    lda #2
    sta $01da
    jsl damageParty
    rtl
hit:
    ldy $1675
    jsl descend
    jsl impactPose
    rep #$20
    lda $01a4
    clc
    adc #160
    cmp $1675
    sep #$20
    bcs @done
    sty $1675
    inc $01da
    lda #1
    sta $1649
    lda $01bc
    and #$ef
    sta $01bc
    stz $1678
@done:
    rtl
checkPass:
    lda $01bc
    and #$10
    bne @done
    ldy $01a4
    cpy #1160
    bcs @distance
    jsl markPassed
@distance:
    rep #$20
    lda $01a4
    clc
    adc #160
    cmp $1675
    sep #$20
    bcs @done
    lda $0172
    and #$10
    beq @reset
    jmp .loword(clearBoulder)
@reset:
    stz $25
    stz $01da
@done:
    rtl
recover:
    jsl impactPose
    dec $1649
    bpl @done
    stz $1649
    stz $01da
    ldy $01a4
    cpy #1160
    bcs @south
    jmp .loword(clearBoulder)
@south:
    ldy $01a4
    cpy #1280
    bcc @retry
    stz $01da
    stz $25
    rtl
@retry:
    cpy #1152
    bcc clearBoulder
    ldy #1408
    sty $1673
    ldy #1024
    sty $1675
@done:
    rtl
clearBoulder:
    lda $01bc
    and #$ef
    sta $01bc
    stz $25
    stz $1671
    stz $1678
markPassed:
    lda $0172
    ora #$10
    sta $0172
    rtl
impactPose:
    lda $1649
    asl
    asl
    asl
    asl
    and #1
    ora #$40
    sta $167e
    rtl
damageParty:
    ldy #0
@next:
    lda $0b00,y
    bpl @skip
    lda $0b1c,y
    cmp #12
    beq @skip
    rep #$20
    lda $0b03,y
    lsr
    lsr
    sta $00
    lda $0b03,y
    sec
    sbc $00
    bmi @minimum
    cmp #6
    bcs @save
@minimum:
    lda #6
@save:
    sta $0b03,y
    sep #$20
@skip:
    jsl $008af1
    cpy #$0120
    bcc @next
    rtl
.assert * = $03f7a4, error, "boulder size changed"

; Event 27. The platform uses the first scenery slot in room 55.
.segment "MEDICAL_MACHINE"
.org $03bdff
.scope MedicalMachine
.a8
.i16
stage = $1669
delay = $1649
platformY = $1004
fade = $0716
    ldy #$8010
    sty $a8
    lda stage
    and #$7f
    jsr $8000
    .addr lower,wait,fadeOut,heal,wait,fadeIn,finish
lower:
    lda #$80
    sta stage
    sta $01a2
    inc platformY
    lda platformY
    cmp #88
    bcc @done
    inc stage
    lda #64
    sta delay
    lda #$91
    jsl $0485b6
@done:
    rtl
wait:
    dec delay
    bpl @done
    stz delay
    inc stage
@done:
    rtl
fadeOut:
    lda #$81
    sta fade
    lda #$80
    sta $0717
    inc stage
    rtl
heal:
    lda fade
    bne @done
    jsl $01d718
    inc stage
    lda #64
    sta delay
@done:
    rtl
fadeIn:
    lda #48
    sta platformY
    ldy #168
    sty $01a4
    lda #$41
    sta fade
    lda $25
    sta a:$27
    inc stage
    rtl
finish:
    lda fade
    bne @done
    sta stage
@done:
    rtl
.assert * = $03be89, error, "medical machine length"
.endscope

; Save the player and camera before switching views.
captureView:
    ldy $01a2
    sty $01aa
    ldy $01a4
    sty $01ac
    ldy $33
    sty $01a6
    ldy $35
    sty $01a8
    rtl
removeKindFour:
    lda #4
    jmp $bc33
clearWindow:
    jsl $01b61e
    jsl $01b67a
    rtl
mergeFlags:
    lda $0183
    ora $164f
    sta $0183
    rtl
.assert * = $03beb8, error, "room event helpers length"

; Switches in the southern Namek cave. See record_map in dialogue.c.
.segment "CAVE_SWITCHES"
.org $03beb8
.a8
.i16
recordSwitch:
    lda $0174
    and #7
    sta $0174
    lda $0175
    and #$fc
    sta $0175
    .repeat 3, i
        .if i < 2
            lda $01e9-i
        .else
            lda $01a0
        .endif
        sta $01ea-i
        beq :+
        jsl markSwitch
:
    .endrepeat
    jsl discardDuplicate
    .repeat 3, i
        lda $01e8+i
        jsl correctSwitch
        bcc @done
    .endrepeat
    lda #0
    jsl markSwitch
    lda $0183
    ora #$40
    sta $0183
@done:
    rtl
correctSwitch:
    cmp #36
    beq @yes
    cmp #38
    beq @yes
    cmp #41
    beq @yes
    clc
    rtl
@yes:
    sec
    rtl
markSwitch:
    jsl $03aeac
    lda $0170,x
    ora $11
    sta $0170,x
    rtl
discardDuplicate:
    lda $01e8
    cmp $01ea
    bne @second
@oldest:
    stz $01ea
    rtl
@second:
    lda $01e8
    cmp $01e9
    bne @previous
    stz $01e9
    rtl
@previous:
    lda $01e9
    cmp $01ea
    beq @oldest
    rtl
.assert * = $03bf58, error, "Switch puzzle size changed"

; The Force pursues the party outside the landing zone. Once the
; second battle is over, use the smaller area around the ship.
.segment "GINYU_TRIGGERS"
.org $03f4ae
.a8
.i16
ginyuTriggers:
    lda #31
    jsl $03aeac
    lda $0170,x
    and $11
    bne @ship
    rep #$20
.a16
    lda $01a2
    cmp #384
    bcc @outside
    cmp #1408
    bcs @outside
    lda $01a4
    cmp #1536
    bcc @outside
    cmp #2560
    bcs @outside
    sep #$20
    rtl
@outside:
    sep #$20
.a8
    lda $0174
    and #2
    beq @pursuit
    rtl
@pursuit:
    lda $01bc
    lsr
    bcc @flank
    lda $0d88
    bne @done
    lda $0171
    ora #2
    sta $0171
@flank:
    lda #49
    jmp $f7de
@ship:
    lda #34
    jsl $03aeac
    lda $0170,x
    and $11
    bne @afterCaptain
    rep #$20
.a16
    lda $01a2
    cmp #1856
    bcc @done
    cmp #2112
    bcs @done
    lda $01a4
    cmp #736
    bcc @done
    cmp #992
    bcs @done
    sep #$20
.a8
    lda $01bc
    lsr
    bcc @captain
    lda $0d88
    bne @done
    lda $0171
    ora #1
    sta $0171
@captain:
    lda #50
    jmp $f7de
@done:
    sep #$20
    rtl
@afterCaptain:
    lda #26
    jsl $03aeac
    lda $0170,x
    and $11
    beq @done
    lda $1648
    bmi @done
    lda #52
    jsl $03f7de
    lda #17
    sta $01d3
    rtl
.assert * = $03f560, error, "Ginyu trigger size changed"
noGinyuTrigger:
    rtl

; The two Nails, the lift in house 63 and the audience upstairs.
.segment "ELDER_TRIGGERS"
.org $03f583
.a8
.i16
meetNail:
    lda #3
    jsl $03aeac
    lda $0170,x
    and $11
    bne @done
    lda $01a4
    cmp #200
    bcs @done
    lda #41
    sta $01d8
    lda #$80
    sta $1648
@done:
    rtl
    rtl
elderLift:
    lda $01a2
    cmp #120
    bcc @done
    cmp #136
    bcs @done
    lda $01a4
    cmp #108
    bcc @done
    cmp #120
    bcs @done
    lda $01bd
    cmp #63
    bne @done
    lda #42
    sta $01d8
    lda #$80
    sta $1648
@done:
    rtl
meetElder:
    lda $1648
    bmi @done
    lda #2
    jsl $03aeac
    lda $0170,x
    and $11
    bne @done
    lda $01a2
    cmp #120
    bcc @done
    cmp #136
    bcs @done
    lda $01a4
    cmp #122
    bcs @done
    lda #45
    jsl $03f7de
@done:
    rtl
.assert * = $03f5f6, error, "Elder triggers size changed"

.segment "ELDER_FLASH"
.org $03d003
.a8
.i16
.scope FieldCast
saveFieldArt:
    stz $01d2
    lda #$80
    sta $01d4
    lda $01d3
    sta $01d5
    rtl
centerReturnView:
    rep #$20
    .a16
    lda $01a2
    sta $01aa
    sec
    sbc #128
    sta $01a6
    lda $01a4
    sta $01ac
    sec
    sbc #120
    sta $01a8
    sep #$20
    .a8
    rtl
dismissWalkers:
    lda $0183
    and #4
    beq @start
    lda $164d
    cmp #4
    bcc @start
    lda $0170
    ora #$80
    sta $0170
@start:
    ldy #0
@next:
    lda $1180,y
    and #$3f
    cmp #39
    bne @skip
    lda #0
    sta $1180,y
@skip:
    jsl $008b07
    iny
    cpy #16*7
    bcc @next
    rtl
freezeCast:
    stz $2130
    lda #$82
    sta $2131
    lda #$ec
    sta $2132
    lda #$b6
    sta $1671
    lda #$83
    sta $1677
    ldy #900
    sty $1673
    ldy #1968
    sty $1675
    ldy #0
@next:
    lda $1186,y
    ora #$80
    sta $1186,y
    jsl $008b07
    iny
    cpy #6*7
    bcc @next
    rtl
clearFrozenCast:
    stz $1671
    lda #32
    jsl $03bc33
    lda #54
    jsl $03bc33
    rtl
resumeWalkers:
    stz $2130
    lda #$e0
    sta $2132
    ldy #0
@next:
    lda $1186,y
    and #$7f
    sta $1186,y
    jsl $008b07
    iny
    cpy #6*7
    bcc @next
    rtl
stagePair:
    lda #16
    sta $01bc
    lda #$9d
    sta $1671
    lda #$a7
    sta $1678
    stz $1677
    stz $167e
    rep #$20
    .a16
    ldy #656
    sty $1673
    ldy #1104
    sty $1675
    ldy #624
    sty $167a
    ldy #1136
    sty $167c
    lda #512
    sta $01a6
    clc
    adc #128
    sta $01aa
    lda #1024
    sta $01a8
    clc
    adc #120
    sta $01ac
    sep #$20
    .a8
    rtl
refreshFieldCast:
    jsl $0393fa
    jsl $008921
    rtl
tradePair:
    lda #16
    jsl $01c6ae
    bcs @done
    lda #17
    jsl $01c6ae
    bcs @done
    lda $0172
    ora #16
    sta $0172
    lda #16
    jsl $01c69b
    lda #17
    jsl $01c69b
@done:
    rtl
.assert * = $03d144, error, "field cast length"
.endscope

; The Grand Elder's palette flash. See tick_palette_flash in story.c.
.segment "ELDER_FLASH"
.org $03d144
.a8
.i16
elderFlash:
    lda $1669
    and #$7f
    jsr $8000
    .word .loword(@save), .loword(@tick)
@save:
    lda #$81
    sta $1669
    rep #$20
.a16
    lda #127
    ldy #$3b60
    ldx #$0240
    mvn #$00, #$7e
    sep #$20
.a8
    lda #0
    pha
    plb
    lda #112
    sta $1649
    rtl
@tick:
    dec $1649
    bmi @finish
    lda $1649
    and #3
    bne @done
    inc $0715
    lda $1649
    and #4
    beq @white
@restore:
    rep #$20
.a16
    lda #127
    ldy #$0240
    ldx #$3b60
    mvn #$7e, #$00
    sep #$20
.a8
    lda #0
    pha
    plb
@done:
    rtl
@finish:
    stz $1669
    stz $1649
    bra @restore
@white:
    ldx #126
    rep #$20
.a16
    lda #$7fff
@next:
    sta $0240,x
    dex
    dex
    bpl @next
    sep #$20
.a8
    rtl
.assert * = $03d1b4, error, "Palette flash size changed"

; Replace a scheduled random fight with a Namek story event.
.segment "FRIEZA_ENCOUNTERS"
.org $02d1f6
.a8
.i16
; See advance_encounter in engine/flight.c. Only alternate movement
; frames count. A missed roll raises the next roll's threshold.
.scope FieldEncounter
zone = $0d8b
pressure = $0d8a
countdown = $aa
flight = $01bc
pursuit = $01bf
frame = $51
    lda zone
    beq done
    lda $0716
    bne done
    lda $24
    bmi done
    lda frame
    lsr
    bcs done
    lda flight
    lsr
    bcs airborne
    lda $44
    and #15
    bne moving
    rtl
airborne:
    lda flight
    and #$20
    bne done
moving:
    dec countdown
    bpl done
    lda #59
    sta countdown
    lda pressure
    beq done
    lda $01a1
    bmi done
    lda frame
    and #15
    inc
    sta $00
    lda pressure
    cmp $00
    bcs encounter
    inc pressure
done:
    rtl
encounter:
    jsl $02d289
    bcs finish
    inc $01b0
    lda #13
    jsl $0485a1
    jsl $02d34a
    jsl $0097e9
    jsl $02d314
    lda #$80
    jsl $0485b6
    lda pursuit
    bmi finish
    lda flight
    and #$41
    cmp #$41
    bne clear
    lda #0
    xba
    lda a:$002f
    and #7
    tax
    lda $02d49c,x
    beq clear
    ora #$80
    sta pursuit
finish:
    rtl
clear:
    stz pursuit
    rtl
.endscope
.assert * = $02d289, error, "encounter tick size"
friezaEncounters:
    lda $01be
    bpl @field
    jmp $d33c
@field:
    lda $01a0
    cmp #24
    beq @pursuit
    cmp #22
    bne @ordinary
    jmp $d2f0
@ordinary:
    clc
    rtl
@pursuit:
    lda $0171
    lsr
    bcs @ordinary
    lda $0170
    and #1
    beq @ordinary
    lda $01b0
    cmp #3
    bcc @ordinary
    cmp #5
    bcs @interrupt
    lda a:$004f
    lsr
    bcc @ordinary
@interrupt:
    inc $01b1
    lda $01b1
    cmp #4
    beq @showdown
    lda #13
    jsl $0485a1
    lda #61
    bra @event
@showdown:
    stz $01b1
    stz $01b0
    stz $1661
    stz $0d8a
    stz $01bf
    lda #13
    jsl $0485a1
    lda #63
@event:
    jsl $03f7de
    sec
    rtl
@firstForm:
    lda $0183
    lsr
    bcc @normal
    lda $01b0
    cmp #5
    bcc @normal
    lda #83
    sta $0ea3
    lda $0183
    and #$fe
    sta $0183
    lda #66
    jsl $03f7de
    sec
    rtl
@normal:
    clc
    rtl
.assert * = $02d314, error, "Frieza encounter selector size changed"

; The carry from CMP tells the caller whether to skip the fight.
.segment "BUBBLES"
.org $02d33c
    inc $01be
    lda #$85
    cmp $01be
    bcs @done
    stz $01be
@done:
    rtl
.assert * = $02d34a, error, "Bubbles counter size changed"

; The map dispatcher has selected Namek. Check the high bytes of
; both world coordinates to catch Goku anywhere on the island page.
.segment "GOKU_REUNION"
.org $03f561
.a8
.i16
gokuReunion:
    lda $0171
    lsr
    bcc @away
    lda $01a3
    cmp #8
    bne @away
    lda $01a5
    cmp #10
    bne @away
    lda #64
    jsl $03f7de
    stz $01d9
    stz $1661
@away:
    rtl
    rtl
.assert * = $03f583, error, "Goku reunion trigger size changed"

; Restrictions applied after choosing the region and encounter pressure.
.segment "ENCOUNTER_LIMITS"
.org $02d34a
.a8
.i16
.scope FieldRegions
map = $01a0
zone = $0d8b
pressure = $0d8a
pursuit = $01bf
flight = $01bc
; Each zone has eight equally weighted entries.
chooseGroup:
    lda #2
    sta $02
    lda #0
    xba
    lda map
    rep #$20
    asl
    clc
    adc #$d6ea
    sta $00
    lda [$00]
    sta $00
    sep #$20
    lda #0
    xba
    lda zone
    dec
    asl
    asl
    asl
    sta $10
    lda $51
    and #7
    clc
    adc $10
    tay
    lda [$00],y
    sta $0ea3
    rtl
refresh:
    lda $01a1
    bmi @done
    jsl $02d38b
    jsl $02d428
@done:
    rtl
; Compare the camera page against inclusive region rectangles.
findRegion:
    lda #2
    sta $02
    lda #0
    xba
    lda map
    cmp #48
    bcs leave
    rep #$20
    asl
    clc
    adc #$d4a4
    sta $00
    lda [$00]
    sta $00
    ldy #0
resumeScan:
    sep #$20
    lda [$00],y
    cmp #255
    beq done
    sta $10
    iny
    lda [$00],y
    inc
    sta $11
    iny
    lda [$00],y
    sta $12
    iny
    lda [$00],y
    inc
    sta $13
    iny
    lda $34
    cmp $10
    bcc next
    cmp $11
    bcs next
    lda $36
    cmp $12
    bcc next
    cmp $13
    bcs next
    lda [$00],y
    sta zone
    lda #0
    xba
    lda map
    asl
    asl
    clc
    adc zone
    tax
    lda $28
    bmi leave
    lda pursuit
    bpl ordinary
    stz $aa
    dec pursuit
    bmi immediate
    stz pursuit
    lda #91
    sta $aa
immediate:
    lda #15
    sta pressure
leave:
    rtl
ordinary:
    lda $02d62a,x
    sta pressure
    beq done
    lda flight
    lsr
    bcc done
    inc pressure
    lda flight
    and #$40
    beq done
    inc pressure
done:
    rtl
next:
    iny
    bra resumeScan
.endscope
.assert * = $02d428, error, "region lookup size"
encounterLimits:
    lda $01a0
    bne @other
    jmp .loword(@earth)
@other:
    cmp #32
    bcc @outdoors
    stz $0d8b
    stz $0d8a
    rtl
@outdoors:
    cmp #5
    bne @cave
    jmp .loword(@invasion)
@cave:
    cmp #2
    bne @namek
    jmp .loword(@earth)
@namek:
    cmp #24
    bne @return
    lda $0171
    lsr
    bcc @return
    stz $0d8b
    stz $0d8a
    stz $01b0
@return:
    rtl
@invasion:
    lda $0173
    and #$40
    bne @doneInvasion
    lda $0173
    and #$20
    beq @checkArrival
    stz $0d8b
    stz $0d8a
@doneInvasion:
    rtl
@checkArrival:
    jsl prepareInvasion
    rtl
@earth:
    lda #0
    jsl $03f021
    bcs @done
    lda $0b02,y
    cmp #5
    bcs @disable
    lda #2
    jsl $03f021
    bcs @done
    lda $0b02,y
    cmp #4
    bcc @done
@disable:
    stz $0d8b
    stz $0d8a
@done:
    rtl
.assert * = $02d49c, error, "Encounter restrictions size changed"


.segment "ENDING_CAST"
.org $967e
.a8
.i16
; State 16 loads the battle sound bank. Ki training shares the
; track used on King Kai's planet.
.scope TrainingTransition
    lda #$82
    sta $1303
    jsl $04844a
    lda $01d6
    beq @ordinary
    cmp #$60
    beq @ki
    lda #1
    bra @play
@ki:
    lda #7
@play:
    jsl $0485a1
    lda #4
    sta $24
    jmp $91b6
@ordinary:
    lda #1
    bra @play
.endscope
; Select the surviving fighters for the flight over Namek.
    jsl $03f08d
.assert * = $96a9, error, "training transition length"
.a8
.i16
endingCast:
    lda #0
    jsl $03f021
    bcs @withdraw
    lda $0b01,y
    cmp #59
    beq @mask
@withdraw:
    lda #7
    jsl $03f021
    bcs @mask
    lda #$80
    sta $0b00,y
@mask:
    stz $82
    stz $00
@nextPath:
    lda $00
    cmp #8
    bcs @done
    jsl $03f021
    bcs @skip
    lda #0
    xba
    lda $00
    tax
    lda f:$009728,x
    ora $82
    sta $82
@skip:
    inc $00
    bra @nextPath
@done:
.assert * = $96e7, error, "Ending cast selector size changed"

    jsl $00b013
    lda $82
    bmi :+
    rtl
; Vegeta's role occupies the top bit of the flight mask.
:   lda #7
    sta $164c
    jsl $03cf8c
    lda #75
    sta $0e01
    lda #111
    sta $0ea3
    lda #1
    sta $0ea0
    lda #64
    sta $0c41
    lda #32
    sta $0ea2
    stz $0c40
    jsl $008996
    stz $0ea1
    stz $1648
    stz $0c37
    stz $0c36
    jmp $8e96
.assert * = $9728, error, "ending battle setup length"

.segment "FLIGHT_LANDING"
.org $03c5d2
.a8
.i16
.scope NamekParty
nextHero = $008af1
nextFighter = $008afc
checkLoss = $05a136

leadWithPiccolo:
    lda #1
    sta $01bb
    jsl storeTeam
    jsl savePartyOrder
    ldx #0
@find:
    lda $0190,x
    cmp #2
    beq @swap
    inx
    bra @find
@swap:
    lda $0190
    sta $0190,x
    lda #2
    sta $0190
    jsl restorePartyOrder
    ldx #0
    ldy #32
@next:
    lda f:leadOrder,x
    cmp #$ff
    bne @check
    rtl
@check:
    pha
    xba
    lda #0
    xba
    rep #$20
    .repeat 5
        asl
    .endrepeat
    sep #$20
    phx
    tax
    lda $7e2800,x
    plx
    cmp #$c0
    pla
    bcc @skip
    inc $01bb
    jsl loadSavedHero
    jsl nextHero
@skip:
    inx
    bra @next
leadOrder:
    .byte 1,3,4,5,6,7,11,$ff

transition:
    lda #6
    sta a:$0024
    lda #$82
    sta $0716
    lda #3
    sta a:$0025
    rtl

trainHero:
    lda $164d
    sta $10
    ldx #0
@next:
    lda $0b00,x
    bpl @skip
    lda $0b1c,x
    cmp $164c
    beq @train
@skip:
    jsl nextFighter
    cpx #9*32
    bcc @next
    rtl
@train:
    jsl Growth::trainHero
    rtl

setReturnView:
    lda $0183
    ora #4
    sta $0183
    rep #$20
    .a16
    lda #448
    sta $01a6
    clc
    adc #128
    sta $01aa
    lda #528
    sta $01a8
    clc
    adc #120
    sta $01ac
    sep #$20
    .a8
    rtl

gatherAllies:
    jsl savePartyOrder
    lda #2
    jsl findActivePath
    bcs @store
    lda $0b09,y
    sta $7e4c08
    rep #$20
    lda $0b07,y
    sta $7e4c06
    sep #$20
@store:
    jsl storeTeam
    jsl clearFieldTeam
    stz $01bb
    ldy #0
    sty $20
@next:
    lda #0
    xba
    ldx $20
    lda f:gatherOrder,x
    cmp #$ff
    beq @done
    sta $00
    jsl alreadyMarching
    bcs @skip
    lda #0
    xba
    lda $00
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tax
    sep #$20
    lda $7e2800,x
    bpl @skip
    and #$40
    beq @skip
    inc $01bb
    lda $00
    jsl loadSavedHero
    jsl nextHero
@skip:
    inc $20
    bra @next
@done:
    rtl
alreadyMarching:
    phx
    ldx #0
@next:
    lda $0190,x
    cmp #2
    beq @skip
    cmp #$ff
    beq @absent
    cmp $00
    beq @found
@skip:
    inx
    bra @next
@absent:
    clc
    plx
    rtl
@found:
    sec
    plx
    rtl
gatherOrder:
    .byte 1,3,4,5,6,7,11,$ff

; Approach Frieza horizontally first. Only complete four-pixel steps count.
walkToPoint:
    lda #0
    xba
    lda $0d59
    tax
    lda $0183a0,x
    sta $0700
    lda $1669
    and #$7f
    jsr $8000
    .addr horizontal, walkAxis, vertical, walkAxis, arrived
horizontal:
    ldy #4
    sty $1650
    lda #$80
    sta $1669
    lda #3
    sta $164f
    rep #$20
    .a16
    lda #2176
    sec
    sbc $01a2
    bcs @distance
    dec $164f
    lda $01a2
    sec
    sbc #2176
@distance:
    sta $4204
    sep #$20
    .a8
countSteps:
    lda #4
    sta $4206
    .repeat 8
        nop
    .endrepeat
    ldy $4214
    sty $164d
    inc $1669
    rtl
walkAxis:
    rep #$20
    dec $164d
    bpl @move
    sep #$20
    inc $1669
    rtl
@move:
    sep #$20
    jsl $06ed69
    jsl $03b0f3
    rtl
vertical:
    stz $164f
    rep #$20
    .a16
    lda #2688
    sec
    sbc $01a4
    bcs @distance
    inc $164f
    lda $01a4
    sec
    sbc #2688
@distance:
    sta $4204
    sep #$20
    .a8
    jmp .loword(countSteps)
arrived:
    stz $1669
    stz $01bc
    lda #1
    sta $0d59
    lda #6
    sta $01e3
    rtl

; Carry the opponent's current and maximum HP into encounter 86.
reinforcements:
    lda #2
    sta $24
    inc $0c40
    lda #$a1
    sta $0716
    lda #3
    sta $25
    lda #4
    sta $164b
    inc $1661
    lda #86
    sta $0ea3
    lda #1
    sta $0ea0
    lda #56
    sta $0e01
    sta $0e1c
    jsl $01f719
    rep #$20
    lda $7e2b03
    sta $0e03
    lda $7e2b0a
    sta $0e0a
    sep #$20
    jsl storeTeam
    jsl clearFieldTeam
    ldy #0
    ldx #0
    txa
    jsl loadSavedHero
    lda #1
    sta $01bb
    ldx #0
    ldy #32
@next:
    lda $7e2aa0,x
    cmp #$ff
    beq @ready
    inc $01bb
    jsl loadSavedHero
    inx
    jsl nextHero
    bra @next
@ready:
    lda $01bb
    sta $0d9a
    jsl $01fe4b
    ldy #$1680
    sty $01d4
    rtl

markEarthFighters:
    lda #$c0
    sta $7e2800
    ldx #3*32
@clear:
    lda #0
    sta $7e2800,x
    jsl nextFighter
    cpx #7*32
    bcc @clear
    ldy #0
@next:
    lda $0b00,y
    bpl @skip
    lda $0b1c,y
    cmp #3
    beq @mark
    cmp #4
    beq @mark
    cmp #5
    beq @mark
    cmp #6
    bne @skip
@mark:
    sta $4202
    lda #32
    sta $4203
    xba
    xba
    nop
    ldx $4216
    lda #$c0
    sta $7e2800,x
@skip:
    jsl nextHero
    cpy #9*32
    bcc @next
    rtl

returnLeader:
    ldy #0
@next:
    lda $0b00,y
    bmi @skip
    lda #0
    jsl loadSavedHero
    inc $01bb
    lda #0
    xba
    lda $0b1c,y
    sta $00
    asl
    clc
    adc $00
    tax
    lda $0b09,y
    sta $7e4c02,x
    rep #$20
    lda $0b07,y
    sta $7e4c00,x
    sep #$20
    rtl
@skip:
    jsl nextHero
    cpy #9*32
    bcc @next
    rtl

checkTrainingTime:
    lda $01b6
    cmp #4
    bcs @done
    lda $0170
    ora #2
    sta $0170
@done:
    rtl

fieldDamage:
    lda $1669
    and #$7f
    jsr $8000
    .addr damageParty, reportFallen, waitForMessage
damageParty:
    ldy #0
@next:
    lda $0b00,y
    bpl @skip
    lda $0b1c,y
    cmp #12
    beq @skip
    rep #$20
    .a16
    lda $0b03,y
    sec
    sbc $1651
    bmi @critical
    cmp #6
    bcs @save
@critical:
    sep #$20
    .a8
    lda $0b1c,y
    cmp #11
    bcc @fallen
    rep #$20
    .a16
    lda #6
    bra @save
@fallen:
    sep #$20
    .a8
    lda #$80
    sta $0b00,y
    rep #$20
    .a16
    lda #0
@save:
    sta $0b03,y
    sep #$20
    .a8
@skip:
    jsl nextHero
    cpy #9*32
    bcc @next
    lda #$81
    sta $1669
    stz $164d
    stz $164e
    rtl
reportFallen:
    ldx $164d
    lda $0b00,x
    bpl @skip
    and #$40
    bne @skip
    lda $0b01,x
    sta $1640
    lda #$80
    sta $1641
    inc $1669
    jsl nextFighter
    stx $164d
    ldy #294
    jsl $0089ac
    jsl checkLoss
    beq @done
    lda #$8d
    sta $24
@done:
    rtl
@skip:
    jsl nextFighter
    stx $164d
    cpx #9*32
    bcc reportFallen
    stz $1669
    jsl removeFallen
    rtl
waitForMessage:
    lda $071b
    bne @done
    lda #$81
    sta $1669
@done:
    rtl

; The burst offsets share carry across consecutive coordinate calculations.
objectBurst:
    lda $1669
    and #$7f
    jsr $8000
    .addr startBurst, finishBurst
startBurst:
    lda #0
    sta $7e2265
    rep #$20
    .a16
    lda $7e2264
    tax
    lda $1002,x
    sta $167a
    lda $1004,x
    sta $167c
    lda $1002,x
    adc #1
    sta $1681
    lda $1004,x
    adc #9
    sta $1683
    lda $1002,x
    sbc #10
    sta $1688
    lda $1004,x
    sbc #4
    sta $168a
    lda $1002,x
    adc #10
    sta $168f
    lda $1004,x
    sbc #2
    sta $1691
    sep #$20
    .a8
    lda #$80
    sta $1671
    lda #$f0
    sta $1673
    jmp $bd90
finishBurst:
    jsl $03bda7
    ldy #$8016
    sty $a8
    lda $1669
    bne @done
    lda #0
    xba
    lda $7e2264
    tax
    lda #0
    sta $1000,x
@done:
    rtl
.assert * = $03ca2d, error, "party scenes length"
.endscope

.scope FlightCard
.a8
.i16
.segment "FLIGHT_CARD"
.org $01eba1
    jsl suspend
    jsl $018bc1
    stz $0100,x
    stz $0101,x
    jsl $01c639
    lda #72
    jsl $03f7de
    stz $0d60
    stz $073b
    stz $073c
    stz $073d
    stz $0d6a
    stz $0d68
    stz $0d69
    stz $0d63
    lda #5
    sta $25
    lda $01bc
    lsr
    bcc @ground
    lda $0174
    ora #1
    sta $0174
@ground:
    rtl
.assert * = $01ebe4, error, "Flight card size changed"

.segment "RETURN_POINTS"
.org $02d812
; The three special entries replace both the current and parent points.
    cmp #$35
    beq @both
    cmp #$37
    beq @both
    cmp #$33
    beq @both
    rtl
@both:
    .repeat 4, i
        .if i < 2
            ldy $01a2+2*i
            sty $01c0+2*i
            sty $01c4+2*i
        .else
            ldy a:$0033+2*(i-2)
            sty $01c8+2*(i-2)
            sty $01cc+2*(i-2)
        .endif
    .endrepeat
    rtl
remember:
    lda $24
    cmp #5
    bne @done
    lda $01e7
    bpl @parent
    lda $01e5
    cmp #32
    bcc @which
    cmp #48
    bcs @which
    stz $01e5
    bra @done
@which:
    lda $01a0
    cmp #32
    bcc @save
    cmp #48
    bcc @done
@save:
    ldy $01a2
    sty $01c0
    ldy $01a4
    sty $01c2
    ldy a:$0033
    sty $01c8
    ldy a:$0035
    sty $01ca
@done:
    rtl
@parent:
    lda $0d90
    bmi @room
    .repeat 4, i
        ldy $01c4+(i/2)*8+(i .mod 2)*2
        sty $01c0+(i/2)*8+(i .mod 2)*2
    .endrepeat
    rtl
@room:
    stz $0d90
    rtl
.assert * = $02d8a5, error, "Return point size changed"

.segment "FLIGHT_LANDING"
.org $03ca2d
landing:
    lda $1669
    cmp #$81
    beq @wait
    lda #$81
    sta $1669
    sta $0716
    lda $01a1
    bpl @outdoor
    lda #5
    sta $24
    rtl
@outdoor:
    stz $24
@done:
    rtl
@wait:
    lda $0716
    bne @done
    stz $1669
    lda $01a0
    cmp #8
    beq @fixed
    cmp #15
    beq @fixed
    cmp #12
    beq @fixed
    cmp #26
    beq @fixed
    cmp #19
    beq @fixed
    cmp #34
    bne @ordinary
@fixed:
    lda $01f0
    cmp #19
    beq @north
    sta $01a0
    ldy #1664
    sty $01aa
    ldy #1504
    sty $01ac
    ldy #1536
    sty $01a6
    ldy #1280
    sty $01a8
    rtl
@north:
    sta $01a0
    ldy #128
    sty $01aa
    ldy #480
    sty $01ac
    ldy #0
    sty $01a6
    ldy #256
    sty $01a8
    rtl
@ordinary:
    cmp #32
    bcc restore
    cmp #48
    bcs restore
    lda $01e5
    sta $01a0
restore:
    ldy $01c0
    sty $01aa
    ldy $01c2
    sty $01ac
    ldy $01c8
    sty $01a6
    ldy $01ca
    sty $01a8
    lda $01e7
    and #2
    beq @done
    ldy #0
    sty $01a6
    sty $01a8
@done:
    rtl
.assert * = $03cae2, error, "Flight landing size changed"

.segment "RESUME_EVENT"
.org $03cf71
    .repeat 3, i
        lda $07bd+i
        .if i = 0
            sta $1648
        .else
            sta $01d7+i
        .endif
    .endrepeat
    ldy $07c0
    sty $01dc
    jmp $ace3
.assert * = $03cf8c, error, "Resume event size changed"

.segment "SUSPEND_EVENT"
.org $03fe0e
suspend:
    lda $1648
    sta $07bd
    lda $01d8
    sta $07be
    lda $01d9
    sta $07bf
    ldy $01dc
    sty $07c0
    stz $01d9
    rtl
.assert * = $03fe2a, error, "Suspend event size changed"
.endscope

.segment "RESUME_EVENT"
.org $03cf8c
.a8
.i16
.scope ElderParty
removeHero:
    jsl storeTeam
    lda $164c
    jsl findActivePath
    bcs @done
    cpy #8*32
    beq @clear
@shift:
    lda $0b20,y
    sta $0b00,y
    iny
    cpy #8*32
    bcc @shift
@clear:
    lda #0
    sta $0b00,y
    lda $164c
    cmp #12
    beq @done
    dec $01bb
@done:
    rtl

; Pass a gain of two to the level loop, then refresh party ratings.
trainParty:
    ldy #0
@next:
    lda $0b00,y
    bpl @skip
    lda #0
    xba
    lda $0b1c,y
    cmp #8
    beq @skip
    cmp #11
    bcs @skip
    sta $164c
    tax
    lda $03cffc,x       ; elder_forms in party.c
    sta $0b01,y
    lda #2
    sta $164d
    phy
    jsl NamekParty::trainHero
    ply
@skip:
    jsl $008af1
    cpy #9*32
    bcc @next
    jsl $06e8ee
    lda $0183
    ora #$20
    sta $0183
    rtl
.assert * = $03cffc, error, "Elder party length"
.endscope

; Story commands after the Flight card landing.
.segment "FLIGHT_LANDING"
.org $03cae2
.a8
.i16
.scope TrainingScenes
setPinkTint:
    ldy #$41df
    sty $03dc
    inc $0715
    rtl
setBlueTint:
    ldy #$7fda
    sty $03dc
    inc $0715
    rtl

; A set bit excludes that fighter. The flags follow menu order, not path order.
selectFighters:
    jsl storeTeam
    jsl savePartyOrder
    jsl clearFieldTeam
    stz $10
    ldy #0
    lda $0174
    and #8
    beq @first
    lda $0173
    lsr
    bra @choose
@first:
    lda $0172
@choose:
    .macro recruitIfMissing path
        lsr
        bcs :+
        pha
        lda #path
        jsl addFighter
        pla
:
    .endmacro
    recruitIfMissing 3   ; Krillin
    recruitIfMissing 5   ; Yamcha
    recruitIfMissing 4   ; Tien
    recruitIfMissing 6   ; Chiaotzu
    .delmacro recruitIfMissing
    lda $10
    sta $01bb
    rtl
addFighter:
    pha
    jsl loadSavedHero
    pla
    sta $0b1c,y
    jsl $008af1
    inc $10
    rtl

recallParty:
    ldy #0
@next:
    lda $0b00,y
    bpl @restore
    lda #$80
    sta $0b00,y
    jsl $008af1
    cpy #4*32
    bcc @next
@restore:
    jsl storeTeam
    jsl clearFieldTeam
    jsl restorePartyOrder
    lda $10
    sta $01bb
    rtl

checkProgress:
    lda $0173
    and #$20
    beq @first
    lda $0173
    and #$1e
    cmp #$1e
    bcc @done
@complete:
    lda $0173
    ora #1
    sta $0173
@done:
    rtl
@first:
    lda $0172
    and #15
    cmp #15
    bcs @complete
    rtl

trainingBurst:
    lda $1669
    and #$7f
    jsr $8000
    .addr NamekParty::startBurst, animateBurst
animateBurst:
    jsl $03bda7
    lda #$80
    sta $a9
    lda $01e2
    cmp #1
    beq @alternate
    lda #24
    bra @show
@alternate:
    lda #20
@show:
    sta $a8
    rtl

moveGuestBack:
    jsl savePartyOrder
    jsl storeTeam
    ldx #0
@find:
    lda $0190,x
    cmp #$ff
    beq @done
    cmp #12
    beq @guest
    inx
    bra @find
@guest:
    lda $0191,x
    cmp #$ff
    beq @done
    sta $0190,x
    lda #12
    sta $0191,x
    jsl restorePartyOrder
@done:
    rtl
levelsToEleven:
    lda #11
    sec
    sbc $0b02
    sta $164d
    rtl

timedTraining:
    lda #1
    sta $164b
    lda #26
    sta $0ea3
    ldy #$8000
    sty $1640
    lda $01e2
    beq @music
    lda #1
    sta $1640
@music:
    lda #132
    jsl $0485a1
    ldy #$8081
    sty $1620
    lda #$ff
    sta $1622
    lda #0
    xba
    lda $01db
    tax
    lda $03cc5c,x       ; training_round_limits in dialogue.c
    sta $07b7
    txa
    jsr $8000
    .addr tenRounds, sixRounds, threeRounds
tenRounds:
    ldy #$8081
    sty $1610
    lda #$ff
    sta $1612
    rtl
sixRounds:
    ldy #$ff86
    sty $1610
    rtl
threeRounds:
    ldy #$ff83
    sty $1610
    rtl
.assert * = $03cc5c, error, "timed training length"

.segment "TRAINING_RESULTS"
.org $03cc5f
checkYamcha:
    lda #5
    jsl findActivePath
    bcs @done
    lda $0174
    ora #2
    sta $0174
@done:
    rtl
checkKrillin:
    lda #3
    jsl findActivePath
    bcs @absent
    lda $0173
    ora #1
    sta $0173
    rtl
@absent:
    lda $0173
    and #$fe
    sta $0173
    rtl

sideBattle:
    lda $1669
    and #$7f
    jsr $8000
    .addr startBattle, finishBattle
startBattle:
    lda $01e7
    lsr
    bcc @normal
    lda #4
    bra @start
@normal:
    lda #0
@start:
    sta $164b
    lda #$81
    sta $1669
    lda #132
    jsl $0485a1
    jsl $0097e9
    lda #32
    sta $0c41
    rtl
finishBattle:
    stz $01bc
    stz $1669
    rtl
countWin:
    inc $01db
    lda $01db
    cmp #3
    bcc @done
    lda $0170
    ora #1
    sta $0170
@done:
    rtl

; Compare HP against three times the low byte of floor(max HP / 10).
checkTrainingHp:
    ldy $0b0a
    sty $4204
    lda #10
    sta $4206
    .repeat 8
        nop
    .endrepeat
    ldy $4214
    tya
    sta $4202
    lda #3
    sta $4203
    xba
    xba
    nop
    ldy $4216
    cpy $0b03
    bcc @healthy
    lda $0171
    and #$fe
    sta $0171
    rtl
@healthy:
    lda $0171
    ora #1
    sta $0171
    rtl

gravityWin:
    lda #0
    xba
    lda $1651
    tax
    inc $0136,x
    inc $0180
    lda $0180
    cmp $164c
    bcc @done
    lda $0170
    ora #1
    sta $0170
@done:
    rtl
gravityReward:
    ldx #0
    stx $20
    stx $164e
@row:
    lda #0
    xba
    lda $20
    cmp #10
    bcs @award
    asl
    tax
    rep #$20
    lda $03cdb1,x       ; rev1_story.gravityRewards
    sta $17ed
    stz $17eb
    sep #$20
    ldx $20
    lda $0136,x
    sta $17ea
    jsl $1c806c
    rep #$20
    lda $17ef
    clc
    adc $164e
    sta $164e
    sep #$20
    inc $20
    bra @row
@award:
    stz $1650
    rep #$20
    lda $0b0f
    clc
    adc $164e
    sta $0b0f
    sep #$20
    lda $0b11
    adc $1650
    sta $0b11
    ldy #0
    jsl Growth::awardLevels
    lda $0b02
    sta $00
    stz $01
    stz $03
    jsl $06ea0e
    jsl $06eaa8
    lda $0d6d
    sta $1610
    lda $0d6c
    sta $1611
    lda #$ff
    sta $1612
    rtl
.assert * = $03cdb1, error, "gravity reward length"

.segment "ROOM_FORK"
.org $03cdc5
gravityRemaining:
    lda $0180
    beq @ten
    lda #10
    sec
    sbc $0180
    ora #$80
    sta $1610
    lda #$ff
    sta $1611
    rtl
@ten:
    ldy #$8081
    sty $1610
    lda #$ff
    sta $1612
    rtl
.assert * = $03cde7, error, "gravity counter length"
.endscope

; Room 63 has a working door on the left and a broken one on the right.
.segment "ROOM_FORK"
.org $03cde7
.a8
.i16
.scope RoomFork
    lda $01a2
    bmi broken
    lda $0181
    ora #1
    sta $0181
    lda $01bd
    sta $0182
    lda #127
    sta $01bd
    lda #$a1
    sta $0716
    stz $24
    lda #3
    sta $25
    stz $1648
    stz $01d9
    lda #12
    sta $0d87
    rtl
broken:
    lda $0172
    and #$7f
    sta $0172
    inc $01a4
    inc $01a4
    rtl
.assert * = $03ce25, error, "ship doors length"
.endscope

.segment "TRAINER"
.org $03a3a8
.a8
.i16
.scope Trainer
mode = $07af
phase = $07b0
column = $0734
row = $0735
stake = $10c6
wins = $10c5
balance = $01b4
    and #$40
    bne dispatch
    jsl $01cbe0
    lda $0d67
    bmi :+
    jsl $01a4eb
:   lda $071b
    bpl dispatch
    rtl
dispatch:
    lda mode
    and #63
    jsr $8000
    .addr training, $a6e1, $ab4d
training:
    lda phase
    jsr $8000
    .addr menu, choose, kiIntro, roster, trainee, battleIntro, confirm, cancel
menu:
    ldy #63
    lda #$80
    sta $0d67
message:
    jsl $0089ac
    inc phase
    rtl
choose:
    ldx #$05dc
    jsl $01d54f
    lda $47
    bpl @back
    stz $1661
    lda column
    sta $07b1
    stz column
    beq @battle
    inc phase
    rtl
@battle:
    lda #5
    sta phase
    rtl
@back:
    lda a:$0048
    bpl :+
    lda #7
    sta phase
:   rtl
kiIntro:
    ldy #64
    jmp .loword(message)
roster:
    jsl $01b72b
    ldy #0
@hero:
    lda $0b00,y
    and #$40
    beq @next
    rep #$20
    tya
    .repeat 4
        lsr
    .endrepeat
    tax
    lda f:cells,x
    inc
    inc
    tax
    sep #$20
    lda $0b01,y
    phy
    jsl $01bc49
    ply
@next:
    jsl $008af1
    cpy #$120
    bcc @hero
    inc phase
    stz $10
    stz $11
    rep #$20
@grid:
    lda $10
    cmp #9
    bcs @done
    asl
    tax
    lda f:cells,x
    tax
    lda #$2532
    sta $7e3000,x
    inc $10
    bra @grid
@done:
    sep #$20
    rtl
cells:
    .word $05ca,$05da,$05ea, $064a,$065a,$066a, $06ca,$06da,$06ea
trainee:
    jsl $0188eb
    lda $48
    and #15
    beq @draw
    jsl cursor
    jsl move
    rep #$20
    lda #$2801
    sta $7e3000,x
    sep #$20
@draw:
    jsl cursor
    jsl $01d206
    lda $47
    bpl @back
    lda #0
    xba
    lda row
    asl
    clc
    adc row
    adc column
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tay
    sep #$20
    lda $0b00,y
    and #$40
    beq @done
    lda $0b1c,y
    cmp #8
    bcc @accept
@refuse:
    lda #11
    jsl $0485b6
    rtl
@accept:
    stz $0d86
    stz mode
    sty $07b9
    lda #$60
    sta $01d6
    jsl $03fe0e
    lda #79
    jsl $03f7de
@reset:
    stz phase
    stz column
@done: rtl
@back:
    lda a:$0048
    bmi @reset
    rtl
cursor:
    lda #0
    xba
    lda row
    asl
    clc
    adc row
    adc column
    asl
    tax
    rep #$20
    lda f:cells,x
    tax
    dex
    dex
    sep #$20
    rtl
move:
    lda $48
    and #15
    beq @done
    lda #1
    jsl $0485b6
    lda $48
    lsr
    bcc @left
    inc column
    lda column
    cmp #3
    bcc @done
    stz column
@done:
    rtl
@left:
    lsr
    bcc @down
    dec column
    lda column
    bpl @done
    lda #2
    sta column
    rtl
@down:
    lsr
    bcc @up
    inc row
    lda row
    cmp #3
    bcc @done
    stz row
    rtl
@up:
    lsr
    bcc @done
    dec row
    lda row
    bpl @done
    lda #2
    sta row
    rtl
battleIntro:
    jsl quote
    ldy #65
    jsl $0089ac
    inc phase
    rtl

; The highest level among living heroes sets the stake. The player
; must also be able to pay the extra stake charged for fleeing.
quote:
    stz $00
    ldy #0
    sty $10
@hero:
    lda $0b00,y
    cmp #$c0
    bcc @next
    lda $0b02,y
    cmp $00
    bcc @next
    sta $00
@next:
    jsl $008af1
    cpy #$120
    bcc @hero
    lda $00
    .repeat 4, i
        cmp #(11+i*10)
        bcc @price
        inc $10
    .endrepeat
@price:
    ldx $10
    lda #0
    xba
    lda f:fees,x
    sta stake
    tay
    jsl digits
    lda $0d6d
    sta $1610
    lda $0d6c
    sta $1611
    lda #$ff
    sta $1612
    lda #0
    xba
    lda stake
    asl
    tay
amount:
    jsl digits
    cpy #100
    bcs @three
    lda $0d6d
    sta $1620
    lda $0d6c
    sta $1621
    lda #$ff
    sta $1622
    rtl
@three:
    lda $0d6e
    sta $1620
    lda $0d6d
    sta $1621
    lda $0d6c
    sta $1622
    lda #$ff
    sta $1623
    rtl
digits:
    phy
    sty $00
    stz $02
    stz $03
    stz $04
    jsl $06e9db
    jsl $06ea7d
    ply
    rtl
fees:
    .byte 10,20,30,40,50
payout:
    lda wins
    sta $4202
    lda stake
    sta $4203
    sta $10
    stz $11
    nop
    nop
    ldy $4216
    sty $00
    rep #$20
    tya
    lsr
    clc
    adc $10
    tay
    clc
    adc balance
    cmp #999
    bcc :+
    lda #999
:   sta balance
    sep #$20
    jsl amount
    rtl
confirm:
    ldx #$0666
    jsl $01d54f
    lda $47
    bpl @done
    lda column
    bne @decline
    lda stake
    sta $10
    stz $11
    rep #$20
    lda balance
    sec
    sbc $10
    sta balance
    sep #$20
    dec $01e4
    lda #1
    sta wins
    jsl $03fe0e
    lda #75
    jsl $03f7de
@close:
    stz mode
    stz $0d86
    stz phase
    stz column
@done: rtl
@decline:
    ldy #67
    jsl $0089ac
    stz $01d6
    bra @close
cancel:
    ldy #330
    jsl $0089ac
    stz mode
    stz phase
    stz $01d6
    rtl
restoreParty:
    lda $01d6
    cmp #$60
    bne :+
    stz $01d6
    jsl $03e419
    jsl $03e4f4
    stz $01bc
:   rtl
.assert * = $03a6e1, error, "training menu length"
.endscope

.segment "ROOM_FORK"
.org $03ce25
.a8
.i16
.scope SideActions
; Prefer the second enemy slot if both party members survived.
survivors:
    ldy #$20
@slot:
    rep #$20
    lda $0e03,y
    bne @alive
    sep #$20
    jsl $008af1
    cpy #$60
    bcc @slot
    sep #$20
    rtl
@alive:
    sep #$20
    cpy #$20
    beq @second
    lda $0173
    and #$ef
    sta $0173
    bra @refresh
@second:
    lda $0173
    and #$df
    sta $0173
@refresh:
    jsl $0393fa
    rtl

panel:
    lda $1669
    bmi @close
    lda #$c0
    sta $0d75
    stz $0d01
    lda #$a1
    sta $0d00
    ldy #$1200
    sty $0d7a
    ldy #$20c8
    sty $0d02
    jsl $01c987
    lda #$51
    sta $1669
    rtl
@close:
    lda $0d00
    ora #$80
    sta $0d00
    stz $0d04
    stz $1669
    rtl

; Save the roster by growth path and load only the selected trainee.
ki:
    jsl $03e4d1
    jsl $03e419
    ldy $07b9
    lda $0b1c,y
    pha
    jsl $03effd
    pla
    ldy #0
    jsl $03e461
    lda #16
    sta $24
    lda #3
    sta $25
    lda #$a1
    sta $0716
    lda #$84
    jsl $0485a1
    rtl

; Each chase hit costs max(1, low byte of HP / 10). Leave at least six HP.
returnFromChase:
    stz $00
    stz $01
    ldy #$2000
    sty $02
    ldy #$2000
    sty $2116
    jsl $008887
    jsl $00c08a
    lda #$84
    jsl $0485a1
    stz $01bc
    lda $7f
    bne @penalty
    lda $0172
    ora #8
    sta $0172
    bra @place
@penalty:
    ldx #0
@hero:
    lda $0b00,x
    cmp #$c0
    bcc @next
    rep #$20
    lda $0b03,x
    sta $4204
    sep #$20
    lda #10
    sta $4206
    .repeat 8
        nop
    .endrepeat
    ldy $4214
    tya
    bne :+
    lda #1
:   sta $4202
    lda $7f
    sta $4203
    xba
    xba
    nop
    ldy $4216
    sty $00
    lda $0b1c,y
    cmp #12
    beq @next
    rep #$20
    lda $0b03,x
    sec
    sbc $00
    bcc @floor
    cmp #6
    bcs @store
@floor:
    lda #6
@store:
    sta $0b03,x
@next:
    sep #$20
    jsl $008afc
    cpx #$120
    bcc @hero
@place:
    lda $0183
    ora #2
    sta $0183
    ldy #$0a00
    sty $01a6
    sty $01a8
    ldy #$0a80
    sty $01aa
    ldy #$0a78
    sty $01ac
    lda #$80
    sta $24
    rtl
.assert * = $03cf71, error, "side actions length"
.endscope

; Foreground details at cave entrances, drawn after residents. Each slot
; holds flags, X and Y. The C tables live in engine/cast.c.
.scope FieldOverlays
.segment "FIELD_OVERLAYS"
.org $03994c
.a8
.i16
slots = $0c43
cameraX = $33
cameraY = $35
screenX = $0c
screenY = $0a
nextSlot = $22
sites = $02ef4e

draw:
    ldx #0
@slot:
    lda slots,x
    bpl @end
    rep #$20
.a16
    lda slots+1,x
    sec
    sbc cameraX
    sta screenX
    cmp #255
    bcs @next
    lda slots+3,x
    sec
    sbc cameraY
    sta screenY
    cmp #255
    bcs @next
    sep #$20
.a8
    lda #2
    sta $02
    lda #0
    xba
    lda slots,x
    and #1
    rep #$20
.a16
    asl
    clc
    adc #$82fe
    sta $00
    lda [$00]
    sta $00
    sep #$20
.a8
    stz $03
    lda slots,x
    and #1
    beq @entrance
    jsl $0085e9
    bra @next
@entrance:
    lda #1
    sta $10
    stz $12
    jsl $0085f5
@next:
    sep #$20
    .repeat 5
        inx
    .endrepeat
    cpx #8*5
    bcc @slot
@end:
    rtl

.assert * = $0399b3, error, "overlay loader address"
load:
    ldx #0
    txa
@clear:
    sta slots,x
    .repeat 5
        inx
    .endrepeat
    cpx #8*5
    bcc @clear
    lda #2
    sta $02
    lda #0
    xba
    lda $01a0
    cmp #32
    bcc @map
@done:
    rtl
@map:
    rep #$20
.a16
    asl
    clc
    adc #$ef8a
    sta $00
    lda [$00]
    sta $00
    sep #$20
.a8
    ldy #0
    sty nextSlot
@site:
    lda #0
    xba
    lda [$00],y
    cmp #$ff
    beq @done
    asl
    asl
    tax
    phy
    ldy nextSlot
    lda #$80
    sta slots,y
    rep #$20
.a16
    lda sites,x
    bpl @position
    ; Transfer the high bit of X into the shape selector.
    pha
    lda slots,y
    inc
    sta slots,y
    pla
    and #$7fff
@position:
    sta slots+1,y
    inx
    inx
    lda sites,x
    sta slots+3,y
    sep #$20
.a8
    .repeat 5
        iny
    .endrepeat
    sty nextSlot
    ply
    iny
    bra @site
.assert * = $039a28, error, "overlay loader length"
.endscope

.segment "ELDER_FLASH"
.org $03d1b4
.a8
.i16
.scope PiccoloTraining
fusePiccolo:
    lda #2
    jsl Growth::enterForm
    jsl $06e8ee
    rtl

; Collect the Earth fighters who are absent from the field party.
trainReserves:
    jsl $01fe4b
    jsl storeTeam
    lda #61
    sta $7e2841
    lda #0
    sta $7e285b
    lda #3
    sta $00
    ldy #0
    ldx #3*32
@collect:
    lda $7e2800,x
    cmp #$c0
    bcs @skip
    lda $00
    sta $0190,y
    iny
@skip:
    inc $00
    jsl $008afc
    cpx #7*32
    bcc @collect
    lda #$ff
    sta $0190,y
    jsl clearFieldTeam
    jsl restorePartyOrder
    ldy #0
@train:
    lda $0b00,y
    bpl @advance
    lda $0b02,y
    inc
    sta $00
    lda $7e2842
    sec
    sbc $00
    sta $164d
    lda $0b1c,y
    sta $164c
    xba
    lda #0
    xba
    tax
    lda $03d249,x       ; reserve_forms in party.c
    sta $0b01,y
    phy
    jsl NamekParty::trainHero
    ply
@advance:
    jsl $008af1
    ; Rev 1 tests X even though Y is the active party offset.
    cpx #7*32
    bcc @train
    jsl $01fe4b
    jsl $06e8ee
    jsl storeTeam
    rtl
.assert * = $03d249, error, "reserve training length"
.endscope
