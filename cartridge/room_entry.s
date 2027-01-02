; The indoor branch corresponds to room_entry_event in engine/residents.c.
.segment "ROOM_ENTRY"
.org $03f7a4
.a8
.i16
checkRoomEntry:
    stz $4f
    lda $01a1
    bmi @indoors
    lda $1648
    bpl @outside
    jmp .loword(resumeOutdoorStory)
@outside:
    jmp .loword(checkNamekExit)
@indoors:
    lda $01bd
    cmp #4
    bne @next
    jmp .loword(@rescue)
@next:
    cmp #9
    bne @last
    jmp .loword(@solo)
@last:
    cmp #50
    bne @done
    jmp .loword(@exit)
@done:
    rtl
@rescue:
    lda #3
    jsl $03aeac
    lda $0170,x
    and $11
    bne @return
    lda #0
@start:
    sta $01d8
    lda #$80
    sta $1648
@return:
    rtl
@solo:
    lda #0
    jsl $03aeac
    lda $0170,x
    and $11
    bne @return
    lda #4
    bra @start
@exit:
    rtl
.assert * = $03f7f9, error, "room entry size changed"

; A map load during an event resumes the scene that requested it.
resumeOutdoorStory:
.scope OutdoorStory
loadArt = $0087f9
waitArt = $008324
locateFlag = $03aeac
playerX = $01a2
playerY = $01a4
cameraX = $01a6
cameraY = $01a8
savedX = $01aa
savedY = $01ac
stage = $165f
battleStage = $1661
actor = $1671
actorX = $1673
actorY = $1675
pose = $1677
dispatch:
    lda $01d8
    cmp #5
    beq :+
    jmp .loword(zarbon)
:   rep #$20
.a16
    lda #360
    sta savedX
    sta playerX
    sec
    sbc #128
    sta cameraX
    sta a:$0033
    lda #300
    sta savedY
    sta playerY
    sec
    sbc #120
    sta cameraY
    sta a:$0035
    sep #$20
.a8
    lda #1
    sta $0d59
    rtl
zarbon:
    cmp #46
    beq :+
    jmp .loword(copyMan)
:   lda $01a0
    cmp #16
    beq @ship
    lda playerX+1
    cmp #3
    beq @pair
    ldy #1920
    sty playerX
    rtl
@pair:
    lda #9
    jsl loadArt
    lda #5
    jsl loadArt
    rtl
@ship:
    lda #3
    jsl loadArt
    rtl
copyMan:
    cmp #51
    beq :+
    jmp .loword(nail)
:   lda #25
    jsl locateFlag
    lda $0170,x
    and $11
    beq :+
    lda #$87
    sta $1180
:   rtl

nail:
    cmp #52
    beq :+
    jmp .loword(piccolo)
:   lda stage
    jsr $8000
    .addr companions, challenge, idle, afterDuel, returnToShip
companions:
    ldy #0
    sty $20
@next:
    lda $0b00,y
    bpl @skip
    lda $0b1c,y
    cmp #3
    beq @include
    cmp #4
    beq @include
    cmp #5
    beq @include
    cmp #6
    beq @include
    cmp #7
    bne @skip
@include:
    sta $00
    jsl locateFlag
    lda $0170,x
    ora $11
    sta $0170,x
    phy
    jsl placeCompanion
    lda #0
    sta pose,y
    stz $01
    ldx $00
    lda f:kinds,x
    ora #$80
    sta actor,y
    lda #0
    xba
    lda $20
    sec
    sbc #4
    lsr
    lsr
    tax
    lda f:directions,x
    sta pose,y
    ply
@skip:
    jsl $008af1
    cpy #6*32
    bcc @next
    jsl placeCompanion
    lda #$b6
    sta actor,y
    ldx #5*4
    jsl setPosition
    lda #0
    sta pose,y
    lda #23
    jsl loadArt
    jsl waitArt
    lda #1
    sta $0d59
    lda #6
    sta $01e3
    ldy #160
    lda #21
    jsl $008954
    inc stage
    rtl

; Each coordinate pair occupies four bytes and each actor seven.
placeCompanion:
    ldx $20
    txa
    lsr
    lsr
    sta $4202
    lda #7
    sta $4203
    xba
    xba
    nop
    ldy $4216
setPosition:
    rep #$20
    lda f:positions,x
    sta actorX,y
    inx
    inx
    lda f:positions,x
    sta actorY,y
    inx
    inx
    stx $20
    sep #$20
    rtl
positions:
    .word 1916,844, 1896,856, 1940,852, 1896,876, 1940,876, 1916,860
kinds:
    .byte 0,0,0,20,22,21,23,19
directions:
    .byte 0,6,4,6,4
challenge:
    inc savedX+1
    inc stage
    ldy #888
    sty actorX
    ldy #904
    sty actorX+7
    ldy #552
    sty actorY
    sty actorY+7
    lda #$9d
    sta actor
    lda #$a7
    sta actor+7
    stz pose+7
    stz actor+14
idle:
    rtl
afterDuel:
    lda $15fa
    bpl @done
    ldy #640
    sty actorX
    sty actorX+7
    ldy #1136
    sty actorY
    ldy #1152
    sty actorY+7
    lda #$a8
    sta actor+7
    inc savedX+1
@done:
    rtl
returnToShip:
    lda #$a9
    sta actor
    stz pose
    ldy #1920
    sty actorX
    ldy #864
    sty actorY
    rep #$20
.a16
    lda #1792
    sta cameraX
    sta a:$0033
    clc
    adc #128
    sta savedX
    sta playerX
    lda #768
    sta cameraY
    sta a:$0035
    clc
    adc #120
    sta savedY
    sta playerY
    sep #$20
.a8
    rtl
piccolo:
    cmp #56
    beq :+
    jmp .loword(recovery)
:   lda $1228
    cmp #22
    bne @done
    stz $1228
    ldy #2112
    sty cameraX
    ldy #1136
    sty cameraY
    jsl centerChapterPlayer
    stz $01d9
    lda #2
    sta $01d2
    sta $01e2
    jsl loadArt
    stz $0d59
@done:
    rtl
recovery:
    cmp #63
    beq :+
    jmp .loword(invasion)
@done:
    rtl
:   lda battleStage
    cmp #3
    bne @done
    inc battleStage
    ldy #1840
    sty cameraX
    ldy #744
    sty cameraY
    jsl centerChapterPlayer
    lda #0
    sta $01e2
    sta $01d2
    jsl loadArt
    ldx #0
    lda #0
    jsl findActivePath
    lda #49
    sec
    sbc $0b02,y
    sta $164d
    stz $164c
    jsl $03c64a
    stz $1648
    stz $0d60
    rtl
invasion:
    cmp #17
    beq selectLeader
    jmp .loword(restoreWalkers)
    rtl
selectLeader:
    lda battleStage
    cmp #9
    bcs @done
    lda #0
    jsl findActivePath
    bcc @goku
    lda #2
    jsl findActivePath
    bcc @done
    lda #1
    bra @show
@goku:
    lda #0
@show:
    sta $01d2
    sta $01e2
    ora #$80
    sta $01d4
    jsl loadArt
@done:
    rtl
restoreWalkers:
    cmp #49
    beq @pursuit
    cmp #50
    beq @duel
    rtl
@pursuit:
    lda $0174
    and #2
    beq @done
    lda $0173
    bmi @done
@restore:
    rep #$20
    lda f:$7e2ae0
    sta $1182
    lda f:$7e2ae2
    sta $1184
    lda f:$7e2ae4
    sta $1189
    lda f:$7e2ae6
    sta $118b
@done:
    sep #$20
    rtl
@duel:
    lda $0174
    and #2
    beq :+
    lda $0173
    and #$40
    beq @restore
:   rtl
.endscope
.assert * = $03fb07, error, "outdoor scene dispatch length"

; Outdoor dispatch after the Grand Elder visit. This is checked only
; when the field loads, including the return from the spring cave.
.segment "ZARBON_ENTRY"
.org $03fb07
.a8
.i16
checkNamekExit:
    lda $01a0
    cmp #11
    beq @namek
    jmp .loword(checkShipExit)
@namek:
    lda #2
    jsl $03aeac
    lda $0170,x
    and $11
    beq @done
    lda $1648
    bmi @done
    ldy $01a4
    cpy #980
    bcc @done
    lda #46
    jsl $03f7de
    lda #9
    jsl $0087f9
    lda #15
    jsl $0087f9
    jsl $008324
@done:
    rtl
.assert * = $03fb42, error, "Zarbon entry size changed"

checkShipExit:
    cmp #16
    beq :+
    jmp .loword(checkEarthExit)
:   lda #26
    jsl $03aeac
    lda $0170,x
    and $11
    beq :+
    lda #17
    sta $01d3
    jsl $0087f9
:   rtl
checkEarthExit:
    cmp #5
    beq :+
    rtl
:   jmp .loword(OutdoorStory::selectLeader)

centerChapterPlayer:
    rep #$20
.a16
    lda $01a6
    sta a:$0033
    clc
    adc #128
    sta $01a2
    sta $01aa
    lda $01a8
    sta a:$0035
    clc
    adc #120
    sta $01a4
    sta $01ac
    sep #$20
.a8
    rtl
.assert * = $03fb8d, error, "outdoor return length"

; Decide which scene to load when a battle or scripted transition ends.
beforeFieldLoad:
.scope ReturnScene
active = $1648
event = $01d8
result = $15fa
battleStage = $1661
mode = $24
    lda active
    bpl checkTeam
    lda event
    cmp #72
    beq done
    cmp #50
    bne :+
    jmp .loword(ginyu)
:   cmp #54
    bne :+
    jmp .loword(firstForm)
:   cmp #66
    bne checkTeam
    jmp .loword(firstForm)
checkTeam:
    lda $01d6
    and #$40
    beq :+
    jmp .loword(nextStage)
:   lda $01a0
    cmp #5
    beq earth
    cmp #24
    bne done
    jmp .loword(namek)
done:
    rtl
earth:
    lda a:mode
    and #$7f
    beq field
    cmp #2
    beq battle
    cmp #7
    bne :+
    jmp .loword(restoreOrder)
:   rtl
field:
    lda $01d7
    bpl lastStage
    and #$40
    bne checkWin
    lda active
    bpl resume
    lda result
    cmp #$80
    bne resume
    bra leave
lastStage:
    lda battleStage
    cmp #11
    bne resume
checkWin:
    lda active
    bpl trySolo
    lda result
    cmp #$80
    bne trySolo
leave:
    lda #7
    jmp .loword(finish)
trySolo:
    jsl switchToSolo
    bcc resume
    jsl $008996
    lda #2
    sta mode
    lda #1
    jsl $0485a1
resume:
    rtl
battle:
    lda $01d7
    bpl resume
    jsl checkInvasion
    bcs @field
    jsl switchToCompanions
    bcc resume
@field:
    stz a:mode
    rtl
checkSoloWin:
    lda battleStage
    cmp #10
    bne earth
    lda active
    bpl earth
    lda result
    cmp #$80
    bne earth
    pla
finish:
    lda #7
    sta $121f
    stz a:$0061
    lda a:$0062
    and #$e7
    sta a:$0062
    sta $420c
    stz $0d66
    jsl $01b61e
    jsl $01b67a
    jsl $008324
    stz active
    stz $01d7
    lda #7
    sta mode
    rtl
checkInvasion:
    lda active
    bpl @no
    lda event
    cmp #17
    beq @check
@no:
    clc
    rtl
    sec
    rtl
@check:
    lda result
    bpl @no
    lda #0
    sta $01e2
    sta $01d2
    sec
    rtl

; The normal encounter check suppresses random battles during Goku's
; flight. This handler also covers a saved battle count of four or more.
namek:
    lda a:mode
    and #$7f
    bne @done
    lda $0171
    lsr
    bcc @done
    lda $01b0
    cmp #4
    bcc @done
    lda #$c0
    sta active
    lda #63
    sta event
    lda #4
    sta $164b
    lda #2
    sta mode
    lda f:$7e2ae0
    bpl :+
    lda #1
:   sta $0c40
    inc
    inc
    sta f:$7e2ae0
    jsl restoreFriezaTeams
    lda $0171
    and #$fe
    sta $0171
    stz $01bc
    jsl $008996
    stz $0d67
    rep #$20
.a16
    lda #$2122
    sta f:$7e4800
    sep #$20
.a8
@done:
    rtl
restoreOrder:
    jsl storeTeam
    lda $01bb
    cmp #1
    bne :+
    jsl restorePartyOrder
:   rtl
ginyu:
    lda result
    cmp #$80
    bne @done
    lda $0ea3
    cmp #81
    beq @done
    lda $0171
    and #$10
    bne @done
    lda $0171
    ora #$10
    sta $0171
    lda #$50
    sta $1641
    lda #33
    sta $1640
@done:
    rtl
firstForm:
    lda $0c40
    beq @done
    lda mode
    and #$7f
    cmp #13
    beq @done
    lda #8
    sta mode
    lda #$84
    jsl $0485a1
@done:
    rtl
nextStage:
    lda $01d6
    and #$20
    bne @done
    lda result
    bpl @done
    and #1
    bne @done
    lda mode
    and #$7f
    bne @done
    lda #2
    sta mode
    lda #1
    sta battleStage
@done:
    rtl
    stz $10c5
    stz battleStage
    rtl
.endscope
.assert * = $03fd64, error, "field transition checks length"
