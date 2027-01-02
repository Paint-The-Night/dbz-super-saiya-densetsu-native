; Shared menu frames and the stack of open layouts.
; See draw_menu_layout and draw_window in engine/text.c.
.scope Menu
.a8
.i16
layout = $0d5f
state = $0d60
choice = $0d62
page = $0d66
step = $0d68
depth = $0d7d
windows = $7e4800
text = $7e3000
portraits = $7e4000
queue = $0800
itemCount = $01b2
partySize = $01bb

.segment "FIELD_MENU"
.org $01881d
fieldUpdate:
    rep #$10
    lda $0d75
    bmi @busy
    lda $073b
    bpl @check
    jsl $01dbdc
    jsl $01edfa
    lda $071b
    bmi @message
    lda $0d67
    bpl @refresh
@busy:
    rtl
@check:
    lda $071b
    bpl @commands
@message:
    jsl $01cbe0
    rtl
@commands:
    lda $0d67
    bpl @refresh
    jsl handleMenu
    rtl
@refresh:
    jsl redrawGroup
    rtl

; While the player changes altitude the cursor stays in place.
handleMenu:
    lda layout
    cmp #17
    bne :+
    sta state
:   lda $01bc
    and #2
    bne @buttons
    lda layout
    cmp #22
    beq @buttons
    cmp #21
    bne @checkBattle
    lda step
    cmp #3
    beq @buttons
    bra @cursor
@checkBattle:
    cmp #16
    bne @cursor
    lda $01ae
    bpl @cursor
    lda $01d6
    and #$40
    bne @cursor
    lda $071b
    bpl @buttons
@cursor:
    jsl $01b7c4
    jsl $01b878
@buttons:
    lda state
    bne @action
    lda $47
    bmi @sound
    lda $48
    bpl @wait
@sound:
    jsl inputSound
@action:
    lda layout
    jsr .loword(dispatch)
    .addr fieldChoice,takeOff,cardGrid,close,$8f4b,land,$903f,$90c4
    .addr $939b,$96ad,$96cd,$9709,$970e,$970f,$973c,$973c
    .addr $973d,$9784,$9851,$9870,$988c,$991e,$a1af,$a1b4
    .addr $a2a9,$a2ae,$a2e9,$a2f7,$a32a,$a3bb
@wait:
    rtl
.assert * = $0188eb, error, "menu dispatch length"

inputSound:
    lda $47
    bmi confirm
    lda $48
    bpl silent
    lda a:$61
    lsr
    bcc cancel
    lda #2
    bra play
cancel:
    lda #3
    bra play
confirm:
    lda #2
play:
    jsl $0485b6
silent:
    rtl

fieldChoice:
    stz $110b
    lda $47
    asl
    bcc close
    jsl fixArrow
    lda $01bc
    and #15
    cmp #1
    beq limited
    lda #0
    xba
    lda choice
    tax
    lda f:choices,x
    bmi changePage
    cmp #2
    beq cards
open:
    jsl pushGroup
    rtl
cards:
    jsl hasCards
    lda #2
    bcs open
    rtl
changePage:
    lda #1
    sta state
    sta layout
    lda #7
    sta page
    rtl
close:
    jsl clearText
    jsl sendText
    stz layout
    stz state
    stz page
    stz step
    stz $0d69
    stz choice
    stz $0d63
    stz $0d6a
    lda #1
    sta $26
    rtl
limited:
    lda choice
    beq checkAction
    cmp #1
    bne last
    jsl hasCards
    bcc blocked
    lda #2
    bra openLimited
last:
    lda #3
openLimited:
    jsl pushGroup
blocked:
    rtl
checkAction:
    jsl available
    bcc refuse
    lda #$80
    jsl $0485b6
    lda #5
    sta layout
    lda #1
    sta state
    rtl
refuse:
    lda #11
    jsl $0485b6
    rtl
hasCards:
    lda itemCount
    bne stocked
    lda #37
    jsl pushGroup
    clc
    rtl
stocked:
    sec
    rtl
choices:
    .byte 0,1,$80,2,3
available:
    lda $0d88
    bne :+
    jsl $0395fc
    rtl
:   clc
    rtl
.assert * = $0189c7, error, "field menu size changed"


; See animate_flight in engine/flight.c. During takeoff the first
; nine pixels use the walking pose, followed by the hovering pose.
takeOff:
    lda step
    jsr .loword(dispatch)
    .addr prepareLift,pauseLift,firstLift,pauseLift,secondLift,pauseLift,hover
prepareLift:
    lda #$e0
    sta $2132
    lda #$82
    sta $01bc
    rep #$20
    lda $01a4
    sta $0d5c
    sec
    sbc #24
    sta $5b
    lda $01a2
    sta $0d5a
    sep #$20
    inc step
    inc $0d8a
    lda $0d8a
    cmp #16
    bcc :+
    lda #15
    sta $0d8a
:   rtl
hoverPose:
    lda #0
    xba
    lda $0d59
    asl
    clc
    adc $0d59
    tax
    lda $0183bd,x
    sta $01e3
    rtl
pauseLift:
    lda #16
waitAltitude:
    sta $10
    inc $59
    lda $59
    cmp $10
    bcc :+
    inc step
    stz $59
:   rtl
firstLift:
    rep #$20
    lda $5b
    clc
    adc #16
    sta $00
    dec $0d5c
    lda $0d5c
    cmp $00
    sep #$20
    bcs :+
    jsl hoverPose
    inc step
    inc step
:   rtl
secondLift:
    lda $4f
    lsr
    bcc @moving
    rep #$20
    dec $0d5c
    dec $0d5c
    lda $0d5c
    cmp $5b
    bcs @moving
    stz $5b
    sep #$20
    inc step
@moving:
    sep #$20
    rtl
hover:
    lda #$a1
    sta $01bc
    lda #2
    sta $0d55
    sta $0d57
    stz $0d5e
    lda #13
    jsl $0485b6
    jmp .loword(close)

; The support card grid has eight rows per column.
cardGrid:
    lda step
    jsr .loword(dispatch)
    .addr openCards,selectCard,cardAction,startHeroChoice,chooseCardHero,chooseHandCard
    .addr confirmDiscard,returnToActions,dismissCardWarning,runCardEffect,resumeTarget
openCards:
    inc step
    lda #1
    sta state
    stz choice
cardWait:
    rtl
selectCard:
    jsl inputSound
    lda $47
    bpl @cancel
    lda $07af
    bpl @confirm
    jsl canChoose
    bcc cardWait
@confirm:
    jsl fixArrow
    lda #4
    jsl pushGroup
    inc step
    stz state
    rtl
@cancel:
    lda $48
    bpl @move
    lda $07af
    bmi @done
    jsl $018f71
    stz $0d63
    stz $0d00
    jsl $01be5c
@done:
    rtl
@move:
    and #$0c
    beq cardCursor
    lda choice
    sta $0c3f
    lda #7
    sta $00
    jsl $009c67
    lda #0
    xba
    lda $0d63
    asl
    asl
    asl
    clc
    adc choice
    asl
    tax
    phx
    jsl $01c5ac
    plx
    txa
    sta $04
    pha
    lda #0
    xba
    pla
    tay
    lda $0100,y
    sta $0d7c
    stz $0724
    stz $0733
    sta $0d01
    jsl clearDescription
    lda #$90
    sta $0d75
    lda a:$61
    bne @battle
    ldy #$0e80
    bra @position
@battle:
    ldy #$1000
@position:
    sty $0d7a
    ldy #$228
    sty $10
    sty $22
    lda #45
    sta $00
    jsl $009cd8
    jsl $01cacb
    rtl
cardCursor:
    lda a:$61
    beq :+
    lda #$99
    bra :++
:   lda #$92
:   sta $0d00
    stz $0d04
    ldy #$b030
    sty $0d02
    rtl
    .byte 8,16,24
canChoose:
    lda $0d7c
    cmp #23
    beq @no
    cmp #24
    beq @no
    cmp #26
    beq @no
    cmp #22
    beq @no
    cmp #33
    bcc @yes
    cmp #40
    bcc @no
@yes:
    sec
    rtl
@no:
    clc
    rtl
cardAction:
    jsl battleCardLocks
    lda $47
    bmi :+
    jmp .loword(cancelAction)
:   jsl $01ba01
    lda choice
    beq useSelected
    jsl $018bc1
    lda $0101,x
    and #4
    bne cardWarning
    lda #6
    sta step
    lda #7
    jsl pushGroup
    rtl
.assert * = $018bc1, error, "card selection length"

.segment "WINDOWS"
.org $01b55a
width = $00
height = $01
dest = $02
column = $10
row = $11
transparent = $07b4

.macro tile id
    rep #$20
    .a16
    lda #id
    sta text,x
    .a8
.endmacro
.macro nextColumn
    inx
    inx
    sep #$20
    inc column
.endmacro
.macro nextRow
    .a16
    lda dest
    clc
    adc #64
    sta dest
    ldx dest
    sep #$20
    .a8
.endmacro
.macro edge left, middle, right
    .local test, finish
    rep #$20
    ldx dest
    .a16
    lda #left
    sta text,x
    .a8
    nextColumn
test:
    lda column
    inc
    cmp width
    beq finish
    tile middle
    nextColumn
    bra test
finish:
    tile right
.endmacro
frame:
    stz column
    stz row
    edge $2832,$2833,$2834
    nextRow
sides:
    stz column
    inc row
    lda row
    inc
    cmp height
    beq bottom
    tile $2835
    nextColumn
inside:
    lda transparent
    bne :+
    tile $2801
:   sep #$20
    inx
    inx
    inc column
    lda column
    inc
    cmp width
    bne inside
    tile $2836
    nextRow
    bra sides
bottom:
    tile $283b
    nextColumn
:   lda column
    inc
    cmp width
    beq :+
    tile $283c
    nextColumn
    bra :-
:   tile $283d
    sep #$20
    stz transparent
    rtl

clearText:
    lda page
    cmp #$1d
    beq cleared
    lda a:$61
    cmp #1
    beq battleText
    rep #$20
    .a16
    ldx #$07fe
wholePage:
    lda #0
:   sta text,x
    dex
    dex
    bpl :-
    sep #$20
    .a8
cleared:
    rtl
battleText:
    jsl clearBottom
    rep #$20
    bra wholePage
clearBottom:
    rep #$20
    .a16
    ldx #$07fe
    lda #$3d40
:   sta text,x
    dex
    dex
    cpx #$0580
    bcs :-
    sep #$20
    .a8
    rtl
    stx $0e
    jsl clearBottom
    rep #$20
    .a16
    lda #0
:   sta text,x
    dex
    dex
    cpx $0e
    bcs :-
    sep #$20
    .a8
    rtl

.macro reserveTransfer
    jsl $008711
    jsl $008724
.endmacro
.macro transfer vram, source, size
    sep #$20
    lda #$80
    sta queue,x
    rep #$20
    .a16
    lda #vram
    sta queue+1,x
    lda #source
    sta queue+3,x
    lda #size
    sta queue+6,x
    sep #$20
    .a8
    lda #$7e
    sta queue+5,x
.endmacro
.macro clearMap address, size
    rep #$20
    .a16
    ldx #size-2
    lda #$ff
:   sta address,x
    dex
    dex
    bpl :-
    sep #$20
    .a8
    rtl
.endmacro
    ldx #0
    bra textTransfer
sendText:
    lda page
    cmp #$1d
    beq skipTransfer
    reserveTransfer
textTransfer:
    transfer $2c00,$3000,$800
skipTransfer:
    rtl
clearFaces:
    clearMap portraits,$800
    reserveTransfer
    transfer $6800,$4000,$800
    stz $0d74
    rtl
    clearMap $7e8000,$1000
    reserveTransfer
    transfer $6000,$8000,$1000
    rtl
.assert * = $01b72b, error, "window selection moved"

draw:
    lda #0
    xba
    lda page
    cmp #41
    beq done
    rep #$20
    asl
    asl
    tax
    lda $02e0f2,x
    bmi variable
    sta width
    inx
    inx
    lda $02e0f2,x
    sta dest
    sep #$20
    jsl frame
    rtl
variable:
    rep #$20
    inx
    inx
    lda $02e0f2,x
    sta dest
    sep #$20
    lda page
    cmp #2
    beq order
    cmp #3
    beq order
    cmp #11
    beq inventory
    cmp #20
    beq roster
    rtl
order:
    lda #9
party:
    sta width
    lda partySize
rowCount:
    asl
    inc
    inc
    sta height
    jsl frame
done:
    rtl
inventory:
    lda #10
    sta width
    lda $0d63
    beq firstPage
    cmp #1
    beq secondPage
    lda itemCount
    sec
    sbc #24
    bcs full
partial:
    adc #8
visible:
    sta $01b3
    bra rowCount
firstPage:
    lda itemCount
    cmp #8
    bcc visible
full:
    lda #8
    bra visible
secondPage:
    lda itemCount
    sec
    sbc #16
    bcs full
    adc #8
    bra visible
roster:
    lda #18
    jmp .loword(party)
    lda #28
    sta width
    lda $0ea0
    jmp .loword(rowCount)
.assert * = $01b7c4, error, "variable window size changed"

.segment "MENU_STACK"
.org $01bd84
; Select one of the five hand cards. In battle, stop at the first
; unavailable card. $00 is the caller's tile offset for the first arrow.
.scope HandCursor
select:
    lda #23
    sta page
    lda #$80
    sta $0d6a
    stz $03
    lda a:$61
    beq @field
    ldy #0
@count:
    lda $0140,y
    bmi @ready
    inc $03
    rep #$20
    tya
    clc
    adc #6
    tay
    sep #$20
    cpy #30
    bcc @count
@ready:
    lda $03
    bra @size
@field:
    lda #5
@size:
    sta $0d64
    jsr .loword(position)
    lda $48
    and #3
    beq @blink
    jsr .loword(erase)
    jsl $01b67a
    jsr $ba2a
    lda #0
    xba
    lda page
    tay
    lda choice
    sta $1100,y
    jsr .loword(position)
    bra @draw
@blink:
    lda $51
    and #7
    bne @done
    phx
    jsl $01b67a
    plx
    lda $51
    and #8
    bne @alternate
@draw:
    jsr .loword(first)
    bra @done
@alternate:
    jsr .loword(second)
@done:
    stz $0d6a
    rtl

; Layout 2 uses the field tiles. Other layouts use the battle palette.
.macro arrow battleTile, fieldTile
    lda layout
    cmp #2
    beq :+
    rep #$20
    lda #battleTile
    bra :++
:   rep #$20
    lda #fieldTile
:   sta text,x
.endmacro
erase:
    arrow $3d40, $2401
    inx
    inx
    sep #$20
    rts
first:
    arrow $2d10, $2929
    sep #$20
    rts
second:
    arrow $2d11, $292a
    sep #$20
    rts
position:
    lda #0
    xba
    lda choice
    rep #$20
    asl
    asl
    asl
    clc
    adc $00
    tax
    sep #$20
    rts
restore:
    rep #$20
    lda page
    and #$ff
    tay
    sep #$20
    lda $1100,y
    and #$7f
    sta choice
    rtl
.assert * = $01be70, error, "hand cursor length"
.endscope
; Each group occupies a 16-byte slot. Only window IDs are copied.
pushGroup:
    pha
    lda #2
    sta $02
    lda #0
    xba
    pla
    rep #$20
    .a16
    asl
    sta $00
    lda #$e322
    clc
    adc $00
    sta $00
    lda [$00]
    sta $00
    sep #$20
    .a8
    ldx depth
    ldy #0
    lda [$00],y
    inc
    sta $03
    stz $04
    iny
:   lda [$00],y
    sta windows,x
    inx
    iny
    cpy $03
    bcc :-
    stz $0d67
    stz choice
    rtl
popGroup:
    jsl clearText
    rep #$20
    .a16
    lda depth
    sec
    sbc #16
    tax
    stz depth
    lda #0
    sep #$20
    .a8
    lda windows,x
    bmi empty
    tay
    lda #0
    sta $1100,y
empty:
    ldy #16
    lda #$ff
:   sta windows,x
    inx
    dey
    bpl :-
refresh:
    stz $0d67
    stz queue
    phx
    phy
    ldx #0
    lda #0
    xba
:   lda windows,x
    bmi finished
    tay
    lda $1100,y
    ora #$80
    sta $1100,y
    rep #$20
    .a16
    txa
    clc
    adc #16
    tax
    sep #$20
    .a8
    bra :-
finished:
    ply
    plx
    rtl
dropGroups:
    dec
    sta $00
:   jsl drop
    dec $00
    bpl :-
    stz depth
    stz depth+1
    jsl clearText
    jmp .loword(refresh)
drop:
    phx
    rep #$20
    .a16
    lda depth
    sec
    sbc #16
    sta depth
    tax
    ldy #0
    lda #$ffff
:   sta windows,x
    inx
    inx
    iny
    cpy #8
    bcc :-
    sep #$20
    .a8
    plx
    rtl

; Dispatch through a table of local addresses following the caller's JSR.
dispatch:
    sep #$30
    asl
    tay
    iny
    pla
    sta $2a
    pla
    sta $2b
    lda #1
    sta $2c
    lda [$2a],y
    sta $2d
    iny
    lda [$2a],y
    sta $2e
    rep #$10
    jmp ($002d)
    .repeat 12, i
        .word i*$80
    .endrepeat
    .repeat 9, i
        .word i*4
    .endrepeat
.assert * = $01bf8b, error, "menu stack size changed"

.segment "CARD_ACTIONS"
.org $018bd1
.a8
.i16
selectedCard = $0d7c
cardEffect = $073b
bagPage = $0d63
cardFlags = $0101

; A locked card shares the warning window with protected discards.
useSelected:
    jsl $018bc1
    lda cardFlags,x
    and #1
    bne cardWarning
    lda cardFlags,x
    and #$10
    bne handTarget
    lda cardFlags,x
    and #8
    bne heroTarget
    lda selectedCard
    cmp #22
    beq :++
    cmp #23
    beq :+
    lda #$80
    sta cardEffect
    rtl
:   jmp .loword(openRadar)
:   jmp .loword(flightCard)
cardWarning:
    lda #15
    jsl pushGroup
    lda #8
    sta step
    rtl
handTarget:
    lda a:$61
    beq @checkGroup
    lda $0100,x
    cmp #15
    bne @checkGroup
    jmp .loword(activateCard)
@checkGroup:
    lda cardFlags,x
    and #2
    beq @selectHand
    inc cardEffect
    lda $0100,x
    cmp #25
    beq @choose
    jsl $01f22f
    lda cardEffect
    bne @choose
    jsl $01f1a4
    rtl
@choose:
    stz cardEffect
@selectHand:
    lda #5
    jsl pushGroup
    lda #5
    bra setTarget
heroTarget:
    lda cardFlags,x
    and #2
    beq @single
    inc cardEffect
    jsl $01f202
    lda cardEffect
    bne @choose
    jsl $01f1a4
    rtl
@choose:
    stz cardEffect
@single:
    lda selectedCard
    cmp #9
    beq launch
chooseHero:
    lda #6
    jsl pushGroup
    lda #3
setTarget:
    sta step
    sta state
    rtl
launch:
    lda a:$2f
    and #3
    bne chooseHero
    lda #27
    sta selectedCard
    lda #$80
    sta cardEffect
    rtl
cancelAction:
    lda $48
    bpl :+
    stz $0d6a
resumeList:
    jsl popGroup
    lda #1
    sta step
    sta state
:   rtl
openRadar:
    jsl $01b61e
    jsl $01b67a
    lda #$80
    sta cardEffect
    rtl
flightCard:
    lda $01e7
    and #2
    beq :+
:   lda $01a0
    cmp #3
    bne @clear
    lda #11
    jsl $0485b6
    rtl
@clear:
    ldx #62
    lda #$ff
:   sta windows,x
    dex
    dex
    bpl :-
    stz depth
    stz depth+1
    jsl $01b61e
    lda #16
    jsl pushGroup
    lda #9
    sta step
    sta state
    rtl
markSelection:
    lda $1100,y
    ora #$80
    sta $1100,y
    rts
restoreCursor:
    lda $01bc
    and #15
    cmp #1
    beq :+
    ldy #0
    bra :++
:   ldy #10
:   jmp .loword(markSelection)

startHeroChoice:
    lda #20
    sta page
    inc step
    rtl
chooseCardHero:
    lda selectedCard
    cmp #14
    beq activateCard
    jsl inputSound
    lda $47
    bpl checkTargetCancel
activateCard:
    lda #$80
    sta cardEffect
    stz state
    rtl
checkTargetCancel:
    lda $48
    bpl moveHeroChoice
leaveTarget:
    jsl resetQueue
    lda #7
    sta step
targetIdle:
    rtl
moveHeroChoice:
    and #12
    beq targetIdle
    lda page
    pha
    lda #21
    sta page
    jsl $01b72b
    pla
    sta page
    jsl $01aad3
    jsl $01a3e3
    ; Refresh the fighter panel after switching the recovery target.
    ldy $0c20
    sty $22
    rep #$20
    sep #$20
    ldx #$0132
    ldy $22
    lda $0b00,y
    and #$20
    bne @status
    lda $0b18,y
    and #8
    beq @stats
    ldy #$2916
    bra @icon
@status:
    ldy #$2532
@icon:
    rep #$20
    tya
    sta text,x
@stats:
    rep #$20
    ldx #$012c
    stx $20
    jsl $01bf8b
    ldx #$01ec
    stx $20
    jsl $01bfa9
    rep #$20
    ldx #$022c
    lda #$248f
    sta text,x
    ldx #$022e
    stx $20
    jsl $01bfeb
    ldx #$02ac
    stx $20
    jsl $01bffb
    rep #$20
    lda #$248f
    sta text,x
    inx
    inx
    stx $20
    jsl $01c01f
    ldx #$032c
    stx $20
    jsl $01c02f
    sep #$20
    phx
    ldy $22
    phy
    ldx #$01b4
    jsl $01c0ce
    ply
    sty $22
    plx
    ldy $22
    lda #0
    xba
    lda $0b1c,y
    asl
    tax
    lda a:$61
    beq @field
    lda $0b01,y
    sta $0d05
    ldy #$e020
    sty $0d06
    lda #$c1
    sta $0d75
    sta $0d04
    ldy #$1080
    sty $0d7a
    rtl
@field:
    rep #$20
    lda #$00b4
    sta $20
    tya
    .repeat 4
        lsr
    .endrepeat
    tax
    sep #$20
    jsl $01c75b
    rtl
chooseHandCard:
    ldy #$00d2
    sty $00
    jsl $01bd84
    lda selectedCard
    cmp #15
    beq @use
    cmp #13
    beq @use
    cmp #25
    beq @use
    jsl inputSound
    lda $47
    bpl @cancel
@use:
    jmp .loword(activateCard)
@cancel:
    lda $48
    bpl :+
    jmp .loword(leaveTarget)
:   rtl

; Yes removes the card and its wish record. Move back one slot,
; crossing to the preceding page when the removed card was row zero.
confirmDiscard:
    lda $47
    bpl keepCard
    lda choice
    bne keepCard
    jsl $01c5f4
    jsl $01c639
    lda $07af
    bpl @checkCount
    jmp .loword(exitCardMenu)
@checkCount:
    lda itemCount
    bne @remaining
    jsl $01b61e
    rep #$20
    lda windows
    pha
    sep #$20
    jsl $008996
    rep #$20
    pla
    sta windows
    sep #$20
    stz $0d67
    stz $0d00
    stz step
    rtl
@remaining:
    ldy #48
    sty depth
    lda #$ff
    sta windows+48
    dec $110b
    bpl @resume
    lda bagPage
    bne @previousPage
    stz $110b
    bra @resume
@previousPage:
    lda #7
    sta $110b
    dec bagPage
@resume:
    jmp .loword(resumeList)
keepCard:
    inc state
    jmp .loword(leaveTarget)
returnToActions:
    jsr .loword(restoreCursor)
    jsl popGroup
    lda #2
    sta step
    stz state
    stz $0d6a
    jsl $01c715
    rtl
dismissCardWarning:
    jmp .loword(returnToActions)
exitCardMenu:
    stz $0d00
    lda a:$61
    bne :+
    jmp $894a
:   stz bagPage
    stz $110b
    lda #3
    jmp $9539
clearDescription:
    jsl resetQueue
    lda #$c0
    sta $071b
    lda #7
    sta $0725
    lda #5
    sta $00
    ldx #$0598
    stx $20
@line:
    ldx $20
    lda #16
    jsl $01bc67
    rep #$20
    lda $20
    clc
    adc #64
    sta $20
    sep #$20
    dec $00
    bpl @line
    rtl
runCardEffect:
    lda #$80
    sta cardEffect
    rtl
resumeTarget:
    stz $0d6a
    jsl popGroup
    lda #0
    xba
    lda selectedCard
    rep #$20
    tax
    sep #$20
    lda $01c584,x
    and #2
    beq @single
    lda #2
    bra @select
@single:
    lda $01c584,x
    and #$10
    beq @hero
    lda #5
    bne @select
@hero:
    lda #3
@select:
    sta step
    lda #$80
    sta $0d69
    rtl
.assert * = $018f4b, error, "card action length"

.segment "FIELD_SETTINGS"
.org $018f4b
settings:
    lda $47
    bpl back
    jsl fixArrow
    lda #0
    xba
    lda choice
    tax
    lda f:groups,x
    beq hand
    jsl pushGroup
    stz $0d63
    rtl
hand:
    lda #6
    sta layout
    sta state
    rtl
back:
    jsl popGroup
    stz state
    stz step
    rtl
groups:
    .byte 0,8,9,10,11

; Landing lowers the party from 24 pixels above the map in two stages.
land:
    lda step
    jsr .loword(dispatch)
    .addr startLanding, slow, descend, fast, touchDown, fast, landed
slow:
    dec $0d8a
    bne :+
    lda #1
    sta $0d8a
:   lda #16
    bra animate
fast:
    lda #2
animate:
    jmp .loword(waitAltitude)
startLanding:
    lda #$e0
    sta $2132
    lda #$82
    sta $01bc
    rep #$20
    .a16
    lda $01a4
    sta $5b
    sec
    sbc #24
    sta $0d5c
    lda $01a2
    sta $0d5a
    sep #$20
    .a8
    jsl hoverPose
    inc $01e3
    inc $01e3
    inc step
    rtl
descend:
    lda $4f
    lsr
    bcc waitLanding
    rep #$20
    .a16
    lda $5b
    sec
    sbc #8
    sta $00
    inc $0d5c
    lda $0d5c
    cmp $00
    sep #$20
    .a8
    bcc waitLanding
    inc step
    inc step
    lda #0
    xba
    lda $0d59
    asl
    tax
    lda $0183a8,x
    sta $01e3
waitLanding:
    rtl
touchDown:
    lda $4f
    lsr
    bcc waitTouch
    rep #$20
    inc $0d5c
    sep #$20
    lda $0d5c
    cmp $5b
    bne waitTouch
    inc step
    stz $5b
waitTouch:
    rtl
landed:
    lda #$80
    sta $01bc
    lda #1
    sta $0d55
    sta $0d57
    stz $0d5e
    lda $01e7
    and #$fb
    sta $01e7
    jsl $018092
    jmp .loword(close)

; Each of the five cards occupies six bytes in the live hand.
viewHand:
    lda step
    jsr .loword(dispatch)
    .addr backs, reveal, finishHand
backs:
    lda #7
    sta page
    ldx #0
    lda #$40
:   sta $0140,x
    .repeat 6
        inx
    .endrepeat
    cpx #30
    bcc :-
    ldy #2*(23*32+10)
    sty $0141
    jsl $01c163
    inc step
    stz $0d69
    lda #16
    sta $59
    jsl sendText
    rtl
reveal:
    jsl resetQueue
    dec $59
    bpl hold
    lda #0
    xba
    lda $0d69
    asl
    sta $00
    asl
    clc
    adc $00
    tax
    cpx #25
    bcc turnOver
    inc step
    stz $0d69
    stz state
    rtl
turnOver:
    stz $0140,x
    jsl $01c18a
    lda #16
    sta $59
    jsl sendText
    inc $0d69
hold:
    rtl
finishHand:
    lda $47
    bpl :+
    jmp .loword(close)
:   ldy #$30
    sty depth
    jmp $96bf
.assert * = $0190c4, error, "field hand size changed"

.segment "FIELD_SAVE"
.org $0196cd
    lda step
    jsr .loword(dispatch)
    .addr confirmSave, selectSlot, saved
confirmSave:
    lda $47
    bpl $0196bf
    lda choice
    bne $0196bf
    jsl fixArrow
    inc step
    lda #43
    jsl pushGroup
waitSaved:
    rtl
selectSlot:
    lda $47
    bpl $0196bf
    jsl $03e556
    inc step
    lda #13
    jsl pushGroup
    rtl
saved:
    lda $47
    bpl waitSaved
    jmp .loword(close)
    jsl popGroup
    rtl
    rtl
.assert * = $01970f, error, "save choice size changed"

; Restricted command list. A support card still needs a non-empty bag.
shortMenu:
    lda $47
    asl
    bcs @choose
    jmp .loword(close)
@choose:
    jsl fixArrow
    lda #0
    xba
    lda choice
    tax
    lda f:shortGroups,x
    cmp #2
    beq @cards
@open:
    jsl pushGroup
    rtl
@cards:
    jsl hasCards
    lda #2
    bcs @open
    rtl
shortGroups:
    .byte 0,1,2,3
    rtl

; Start a reading only when a Scouter is equipped and scans are allowed.
tryScan:
    lda $01ae
    bpl battleCommands
    lda $01d6
    and #$40
    bne battleCommands
    jsl $01e615
    lda #1
    sta state
@done:
    rtl

; Replace the current group with the appropriate battle command list.
battleCommands:
    stz step
    jsl popGroup
    stz state
    lda $01d6
    and #$40
    bne @limited
    lda $0c35
    and #$20
    beq @normal
    lda $0c42
    bne @normal
    lda #$40
    sta $0c42
    lda #40
    bra @open
@normal:
    lda #19
@open:
    jsl pushGroup
    rtl
@limited:
    lda #48
    bra @open

battleChoice:
    lda $0ea3
    cmp #$51
    bne @sound
    lda choice
    cmp #1
    beq @check
@sound:
    jsl inputSound
@check:
    lda $0c3e
    bpl $0197a1
    lda #22
    sta layout
@done:
    rtl
.assert * = $0197a1, error, "battle command dispatch size changed"

.segment "BATTLE_LOCKS"
.org $01a3db
.a8
.i16
resetQueue:
    lda #1
    sta $51
    stz queue
    rtl
selectedHero:
    lda #0
    xba
    lda choice
    rep #$20
    .a16
    .repeat 5
        asl
    .endrepeat
    sta $0c20
    sep #$20
    .a8
    rtl
.scope Transition
enterFlight:
    lda step
    jsr $bf44
    .word $89db,$8a22,$8a34,$8a22,$8a55,$8a22,.loword(flying)
flying:
    lda #$c1
    sta $01bc
    lda #2
    sta $0d55
    sta $0d57
    stz $0d5e
    stz $1669
    stz step
    stz $0d69
    rtl
land:
    lda step
    jsr $bf44
    .word $8fa8,$8f95,$8fd6,$8fa3,$9007,$8fa3,.loword(walking)
walking:
    lda #$80
    sta $01bc
    lda #1
    sta $0d55
    sta $0d57
    stz $0d5e
    jsl $018092
    stz step
    stz $0d69
    stz $1669
    rtl
.endscope
.assert * = $01a456, error, "menu transition length"

.segment "BATTLE_LOCKS"
.org $01a456
battleCardLocks:
    lda a:$0061
    lsr
    bcc @done
    lda $0c35
    bpl @yajirobe
    pha
    lda #7
    jsl ::lockCopies
    pla
@yajirobe:
    and #$40
    beq @vegeta
    lda #18
    jsl ::lockCopies
@vegeta:
    lda $0c35
    and #4
    beq @tail
    lda #19
    jsl ::lockCopies
@tail:
    lda #1
    jsl $03f021
    bcc @done
    lda #20
    jsl ::lockCopies
@done:
    rtl

; Dispatch one window per update. A group ends at $ff and the
; following group starts at the next 16-byte boundary.
.segment "FIELD_LABELS"
.org $01a48f
redrawGroup:
    sep #$20
    jsl resetQueue
    ldx depth
    lda windows,x
    cmp #$ff
    beq nextGroup
    sta page
    inx
    stx depth
    jsl drawPage
    lda page
    cmp #40
    beq :+
    jsl restoreArrow
:   rtl
nextGroup:
    rep #$20
    .a16
    lda depth
    and #$fff0
    clc
    adc #16
    sta depth
    sep #$20
    .a8
    ldx depth
    lda windows,x
    cmp #$ff
    bne :+
    lda #$80
    sta $0d67
    lda #0
    xba
    lda page
    tax
    lda f:windowInput,x
    sta layout
    jsl sendText
:   rtl
drawPage:
    jsl draw
    lda page
    jsr $bf44
    .word .loword(walking),.loword(submenu),.loword(orderNames),$a616,.loword(confirmOrder),.loword(speed),.loword(saveQuestion),.loword(savedMessage)
    .word $a679,$a681,.loword(flying),.loword(bagList),.loword(bagRestore),.loword(bagDescription),.loword(bagAction),$a77b
    .word $a808,$a976,$a999,$a9d0,$aa18,$aab8,$aaf9,$ab17
    .word $ab22,$ab47,$ab4f,$abb0,$abd1,$abdc,$abdc,$abdc
    .word $abdd,$abf2,$ace5,$acee,$acf2,$acf6,$ad30,$aded
    .word $ae52,$af26,$af27,$b088,$b0a0,$b0d0,$b0e7,$b11d
    .word $b158,$b1a4,$b1fa,$b205,$b263,$b264,$b289,$b28f
    .word $b294,$b2a2,$b2b8,$b2c2,$b333,$b334,$b333,$b335
    .word $b348,$b351,$b35d,$b434,$b453,$b474,$b47d,$b488
    .word $b497,$b4b1,$b4b9,$b4c8,$b4db,$b4e3,$b4fd,$b505
.assert * = $01a595, error, "window handler count"

walking:
    lda $01bc
    and #15
    cmp #1
    bne :+
    jsl clearText
    lda #10
    sta page
    sta windows
    jsl draw
    jsl restoreArrow
    jmp .loword(flying)
:   stz $00
    jsl $009c67
    rtl
submenu:
    lda #1
label:
    sta $00
    jsl $009c67
    stz choice
    rtl
orderNames:
    rep #$20
    .a16
    lda #9*32-1
    ldy #$3800
    ldx #$0b00
    mvn #$00,#$7e
    sep #$20
    .a8
    lda #0
    pha
    plb
    lda #1
    sta state
    lda partySize
    dec
    sta $20
    ldy #$0108
    sty $14
    ldx #0
:   ldy $14
    sty $00
    lda $0b1c,x
    sta $03
    phx
    jsl $01bc09
    plx
    rep #$20
    .a16
    lda $14
    clc
    adc #$80
    sta $14
    txa
    clc
    adc #32
    tax
    sep #$20
    .a8
    dec $20
    bpl :-
    rtl
orderNumbers:
    ldx #$012a
    ldy #$2481
    lda partySize
    dec
    sta $00
:   rep #$20
    .a16
    tya
    sta text,x
    iny
    txa
    clc
    adc #$80
    tax
    sep #$20
    .a8
    dec $00
    bpl :-
    lda #2
    sta page
    rtl
confirmOrder:
    ldx #$05e4
    lda #30
question:
    sta $03
    jsl $01bc0b
    ldx #$0672
    stx $10
    lda #3
    sta $00
    stz $0f
    jsl $009cde
    stz choice
    rtl
speed:
    lda #$80
    sta $0d6a
    lda #4
    jsl label
    lda $01d0
    sta choice
    rtl
saveQuestion:
    ldx #$05e4
    lda #31
    jmp .loword(question)
savedMessage:
    lda #6
    jmp .loword(label)
    inc state
    jsl $039ae8
    rtl
    inc state
    stz $07ad
    jsl $039fd7
    rtl
flying:
    lda #2
    jmp .loword(label)
.assert * = $01a691, error, "field label size changed"
; $01:A691. See draw_inventory_list in engine/support.c.
.scope Inventory
current = $0d63
list:
    lda current
    pha
    stz current
    jsl draw
    jsl $01c4b9
    lda itemCount
    cmp #9
    bcc :+
    jsl down
:   pla
    beq ready
    pha
    lda #1
    sta current
    jsl draw
    jsl $01c4b9
    jsl up
    lda itemCount
    cmp #17
    bcc :+
    jsl down
:   pla
    cmp #1
    beq ready
    sta current
    jsl draw
    jsl $01c4b9
    jsl up
    bra finish
ready:
    sta current
finish:
    lda step
    bne :+
    inc state
:   rtl
up:
    ldx #2*(2*32+4)
    ldy #$2926
    sty $10
    bra putArrow
down:
    ldx #2*(19*32+4)
    ldy #$2913
    sty $10
putArrow:
    rep #$20
    lda $10
    sta text,x
    sep #$20
    inc state
    rtl
restore:
    lda #11
    sta page
    jsl draw
    jsl list
    lda savedChoices+11
    and #$7f
    sta choice
    jsl fixArrow
    rtl
description:
    lda #7
    sta $00
    jsl $009c67
    ldy #$0128
    sty $10
    jsl name
    lda #0
    xba
    lda #11
    sta page
    tay
    lda savedChoices,y
    sta choice
    jsl $018af4
    rtl
name:
    lda #42
    sta $00
    stz $0f
    jsl $009cde
    rtl
action:
    lda $0d7c
    cmp #29
    bne :+
    stz choice
:   stz state
    lda $0d69
    bmi :+
    ldy #$b030
    sty $0d02
:   stz $0d69
    lda #8
    sta $00
    jsl $009c67
    rtl
.assert * = $01a77b, error, "inventory pages length"
.endscope
bagList = Inventory::list
bagRestore = Inventory::restore
bagDescription = Inventory::description
bagAction = Inventory::action

.segment "MENU_ARROWS"
.org $01b7c4
horizontal = $0d6a
choicesOnPage = $0d64
savedChoices = $1100
arrows:
    lda page
    cmp #40
    bne axis
    lda $48
    and #3
    beq axis
    and #2
    beq down
    lda #8
    bra translate
down:
    lda #4
translate:
    sta a:$00
    lda $48
    ora a:$00
    sta $48
axis:
    lda page
    cmp #15
    beq $01b781
    cmp #23
    beq $01b781
    lda horizontal
    bpl vertical
    lda #3
    bra mask
vertical:
    lda #12
mask:
    sta $0c
    lda $48
    and $0c
    beq navigate
    lda #1
    sta $00
    jsl arrowTile
navigate:
    jsr $ba2a
    lda page
    cmp #2
    bne remember
    lda #0
    xba
    lda choice
    asl
    tax
    rep #$20
    lda $01bf61,x
    lsr
    lsr
    tay
    sep #$20
    lda $0b00,y
    bpl navigate
remember:
    jsl storeArrow
    lda $47
    bmi pressed
    lda $48
    and $0c
    bne pressed
    lda $51
    and #7
    bne quiet
    lda $51
    and #8
    bne pressed
    lda horizontal
    bpl :+
    lda #$29
    bra show
:   lda #$27
    bra show
pressed:
    lda horizontal
    bpl :+
    lda #$2a
    bra show
:   lda #$28
show:
    sta $00
    jsl arrowTile
    jsl sendText
quiet:
    rtl
storeArrow:
    lda #0
    xba
    lda page
    tay
    lda choice
    sta savedChoices,y
    rtl

; Page 40 also places a marker on the selected enemy.
enemyMarker:
    lda page
    cmp #40
    beq :+
    rtl
:   lda #0
    xba
    lda choice
    sta $10
    lda $48
    and #12
    beq :+
    lda $0d65
    jsl markerPosition
    rep #$20
    .a16
    lda #0
    sta text,x
    sep #$20
    .a8
:   lda choice
    sta $0d65
    lda $10
    jsl markerPosition
    rep #$20
    .a16
    lda $51
    and #8
    beq :+
    lda #$2970
    bra :++
:   lda #$2971
:   sta text,x
    sep #$20
    .a8
    rtl
markerPosition:
    xba
    lda #0
    xba
    asl
    tax
    rep #$20
    lda f:positions,x
    tax
    sep #$20
    rtl
positions:
    .word $028c,$02d4,$031e,$02e8,$02b2
    stz $0ea5
    lda $0ea0
    cmp #2
    beq two
    cmp #3
    beq three
    cmp #4
    beq four
    rtl
two:
    lda $0e20
    bne offset4
    beq offset3
three:
    lda $0e20
    bne offset2
    beq offset1
four:
    inc $0ea5
offset4:
    inc $0ea5
offset3:
    inc $0ea5
offset2:
    inc $0ea5
offset1:
    inc $0ea5
    rtl

; $02:E232 records contain a count followed by a word offset in bytes.
arrowTile:
    lda #0
    xba
    lda page
    cmp #51
    beq checkCount
    asl
    clc
    adc page
    tax
    lda $02e232,x
    bmi countRows
setCount:
    sta choicesOnPage
checkCount:
    beq noArrow
    lda choice
    sta $10

    inx
    phx
    lda #0
    xba
    lda $10
    asl
    tax
    lda horizontal
    bpl :+
    rep #$20
    lda $01bf79,x
    bra :++
:   rep #$20
    lda $01bf61,x
:   sta $04
    plx
    .a16
    lda $02e232,x
    clc
    adc $04
    tax
    lda #0
    sep #$20
    .a8
    lda $00
    sta text,x
    cmp #1
    beq :+
    lda #$29
    bne :++
:   lda #$28
:   sta text+1,x
noArrow:
    rtl
countRows:
    lda page
    cmp #2
    beq members
    cmp #11
    beq items
    cmp #20
    beq members
    cmp #38
    beq groupRows
    cmp #40
    beq enemies
    cmp #19
    beq moves
    cmp #45
    beq moves
    bra setCount
members:
    lda partySize
    bra setCount
items:
    lda $01b3
    jmp .loword(setCount)
groupRows:
    lda #0
    xba
    lda $0d63
    phx
    tax
    lda f:ends,x
    sta $0f
    plx
    lda partySize
    cmp $0f
    bcs fullGroup
    stz $0e
    lda partySize
    cmp #4
    bcc remainder
    cmp #7
    bcc :+
    lda #6
    bra :++
:   lda #3
:   sta $0e
remainder:
    lda partySize
    sec
    sbc $0e
    and #3
    jmp .loword(setCount)
fullGroup:
    lda #3
    jmp .loword(setCount)
enemies:
    lda $0ea0
    jmp .loword(setCount)
moves:
    lda $0c34
    jmp .loword(setCount)
ends:
    .byte 3,6,9
restoreArrow:
    lda #0
    xba
    lda page
    tay
    lda savedChoices,y
    bpl restored
    and #$7f
    sta savedChoices,y
    sta choice
    lda page
    cmp #23
    beq restored
fixArrow:
    lda #$27
    sta $00
    jsl arrowTile
restored:
    rtl
    .word $0206,$0186,$0106
.macro movementSound directions
    lda $48
    and #directions
    beq :+
    lda #1
    jsl $0485b6
:   rtl
.endmacro
    movementSound 12
    movementSound 3
.assert * = $01ba2a, error, "menu arrow size changed"

; Horizontal and vertical pages share wrapping. The bag and the
; three-column party list can also scroll to the next group.
.scope Navigation
group = $0d63
move:
    lda horizontal
    bmi across
    jsl $01ba10
    lda page
    cmp #40
    bne vertical
    jmp .loword(enemy)
vertical:
    lda $48
    lsr
    lsr
    lsr
    bcc tryUp
nextChoice:
    inc choice
    lda choice
    cmp choicesOnPage
    bcc within
    stz choice
    lda page
    cmp #11
    beq nextBagPage
    cmp #38
    beq nextParty
done:
    rts
within:
    lda page
    cmp #38
    bne done
    jmp .loword(checkNext)
nextParty:
    jmp .loword(nextPartyPage)
tryUp:
    lsr
    bcc done
retreat:
    dec choice
    bpl previous
    lda choicesOnPage
    dec
    bpl :+
    lda #0
:   sta choice
    lda page
    cmp #11
    beq previousBagPage
    cmp #38
    bne done
    jmp .loword(previousPartyPage)
previous:
    lda page
    cmp #38
    bne done
    jmp .loword(checkPrevious)
across:
    jsl $01ba1d
    lda $48
    lsr
    bcs nextChoice
    lsr
    bcs retreat
    rts

nextBagPage:
    lda #0
    xba
    lda group
    tax
    lda $018b74,x
    cmp itemCount
    bcs last
    inc group
    lda group
    cmp #3
    bcc refreshBag
    lda #3
    sta group
last:
    lda choicesOnPage
    dec
    bpl :+
    lda #0
:   sta choice
refreshBag:
    jsl $01a4eb
    rts

previousBagPage:
    lda group
    beq first
    dec group
    lda #8
    sta choice
    bra redraw
first:
    stz choice
redraw:
    jsl $01a4eb
    dec choice
    bpl :+
    stz choice
:   rts
.assert * = $01baf1, error, "bag navigation length"

nextPartyPage:
    lda choicesOnPage
    cmp #3
    bcs :++
    lda choicesOnPage
    dec
    bpl :+
    lda #0
:   sta choice
:   lda #0
    xba
    lda group
    tax
    lda f:ends,x
    cmp partySize
    beq endParty
    bcs checkNext
    inc group
    lda group
    cmp #3
    bcc checkNext
    lda #2
    sta group
endParty:
    lda choicesOnPage
    dec
    bpl :+
    lda #0
:   sta choice
checkNext:
    jsl $019abe
    lda $0b00,y
    beq skipPrevious
    lda $0b1c,y
    cmp #12
    beq skipPrevious
    lda $0b01,y
    cmp #$4a
    beq skipPrevious
    lda $0b18,y
    bpl $01baf0
    ; Find the page containing the final fighter.
    lda partySize
    dec
    sta $0e
    stz $0f
    ldy $0e
    sty $4204
    lda #3
    sta $4206
    .repeat 8
        nop
    .endrepeat
    ldy $4214
    sty $0e
    lda group
    cmp $0e
    bcc skipNext
    lda choicesOnPage
    dec
    sta $0f
    lda choice
    cmp $0f
    bcs skipPrevious
skipNext:
    jmp .loword(nextChoice)
ends:
    .byte 3,6,9
previousPartyPage:
    lda #2
    sta choice
    dec group
    bpl checkPrevious
    stz group
    stz choice
checkPrevious:
    jsl $019abe
    lda $0b18,y
    bpl stop
    ldy choice
    beq skipNext
skipPrevious:
    jmp .loword(retreat)
stop:
    rts
.assert * = $01bba6, error, "party navigation length"

; Enemy records are displayed in column order. Skip fallen targets.
enemy:
    jsl findEnemy
    lda $0e00,y
    bne direction
    inc choice
    bra enemy
direction:
    lda $48
    lsr
    lsr
    lsr
    bcc enemyUp
enemyDown:
    inc choice
    lda choice
    cmp choicesOnPage
    bcc :+
    stz choice
:   jsl findEnemy
    lda $0e00,y
    and #$40
    beq enemyDown
    rts
enemyUp:
    lsr
    bcc enemyDone
enemyBack:
    dec choice
    lda choice
    bpl :++
    lda choicesOnPage
    dec
    bpl :+
    lda #0
:   sta choice
:   jsl findEnemy
    lda $0e00,y
    and #$40
    beq enemyBack
enemyDone:
    rts
findEnemy:
    lda #0
    xba
    lda choice
    tax
    lda f:offsets,x
    tay
    rtl
offsets:
    .byte $60,$20,$00,$40,$80
.assert * = $01bc09, error, "enemy navigation length"
.endscope

; Write a length-prefixed name. The two tables contain low words of
; bank $02 pointers. A voiced kana draws its accent in the row above.
.scope MenuName
party:
    ldx $00
    stz $04
    lda #2
    sta $02
    rep #$20
    asl $03
    ldy $03
    lda #$ab66
    sta $00
    lda [$00],y
    sta $00
    sep #$20
write:
    ldy #0
    lda [$00],y
    sta $04
    iny
@next:
    lda [$00],y
    cmp #$a0
    bcc :+
    jsl accent
:   sta text,x
    iny
    inx
    lda #$24
    sta text,x
    inx
    dec $04
    bne @next
    rtl
enemy:
    lda $0e1c,y
    sta $03
    stz $04
    lda #2
    sta $02
    rep #$20
    asl $03
    ldy $03
    lda #$ace8
    sta $00
    lda [$00],y
    sta $00
    sep #$20
    jsl write
    rtl
erase:
    sta $0e
    lda #1
    sta $10
    lda #$24
    sta $11
    stz $0f
    ldy #0
    rep #$20
    lda $10
@blank:
    sta text,x
    inx
    inx
    iny
    cpy $0e
    bcc @blank
    sep #$20
    rtl
accent:
    cmp #$b9
    bcs @second
    sec
    sbc #$97
    bra @voiced
@second:
    cmp #$d2
    bcs @third
    sec
    sbc #$70
@voiced:
    sta $12
    lda #$40
    bra @mark
@third:
    cmp #$d7
    bcs @fourth
    sec
    sbc #$b5
    bra @half
@fourth:
    cmp #$e8
    bcs @done
    sec
    sbc #$7a
@half:
    sta $12
    lda #$41
@mark:
    sta $10
    lda #$24
    sta $11
    rep #$20
    phx
    txa
    sec
    sbc #64
    tax
    lda $10
    sta text,x
    plx
    sep #$20
    lda $12
@done:
    rtl
.assert * = $01bccd, error, "menu name drawing length"
.endscope

.segment "SAVE_WINDOWS"
.org $01b333
    rtl
    rtl
speedWindow:
    lda #63
    sta page
    lda #21
    sta layout
    lda #68
    sta $00
    jsl $009c67
    rtl
slotList:
    lda #69
    sta $00
    jsl $009c67
    rtl
loadQuestion:
    ldx #$0124
    lda #40
    sta $03
    jsl $01bc0b
    rtl
firstSlot:
    ldy #$01b4
    sty $10
    lda #70
    jsl slotBadge
    stz choice
    ldx #$01d8
preview:
    stx $20
    jsl headings
    lda #$30
    jsl advanceColumn
    lda #0
    xba
    lda choice
    tax
    lda f:slotBits,x
    sta $1a
    lda $7e4e20
    and $1a
    beq :+
    jmp .loword(damaged)
:   jsl $03e655          ; battery signature
    bcc previewDone
    lda $0d8d
    bne :+
:   ldy #0
member:
    sty $22
    lda $0b00,y
    cmp #$c0
    bne nextMember
    ldx $20
    ldy $22
    lda $0b1c,y
    sta $03
    jsl $01bc0b          ; name
    lda #16
    jsl advanceColumn
    jsl $01bfa9          ; HP
    lda #10
    jsl advanceColumn
    jsl $01bffb          ; Ki
    lda #8
    jsl advanceColumn
    jsl $01c02f          ; BP
    lda #$5e
    jsl advanceColumn
nextMember:
    ldy $22
    jsl $008af1
    cpy #3*32
    bcc member
previewDone:
    rtl
slotBits:
    .byte 1,2,4
advanceColumn:
    xba
    lda #0
    xba
    rep #$20
    .a16
    clc
    adc $20
    sta $20
    sep #$20
    .a8
    rtl
headings:
    phx
    lda #23
    sta $03
    jsl $01bc0b
    plx
    rep #$20
    .a16
    txa
    clc
    adc #18
    tax
    sep #$20
    .a8
    lda #28
    sta $03
    jsl $01bc0b
    rtl
damaged:
    lda #0
    xba
    lda choice
    asl
    tax
    rep #$20
    .a16
    lda f:damageRows,x
    tax
    sep #$20
    .a8
    lda #43
    sta $03
    jsl $01bc0b
    rtl
damageRows:
    .word $0290,$0450,$0610
secondSlot:
    ldy #$0374
    sty $10
    lda #71
    jsl slotBadge
    lda #1
    sta choice
    ldx #$0398
    jmp .loword(preview)
slotBadge:
    sta $00
    stz $0f
    jsl $009cd8
    rtl
thirdSlot:
    ldy #$0534
    sty $10
    lda #72
    jsl slotBadge
    lda #2
    sta choice
    ldx #$0558
    jsl preview
    lda #0
    sta $7e4e20
    sta choice
    rtl
loadConfirm:
    lda #73
    sta $00
    jsl $009c67
    rtl
.assert * = $01b47d, error, "save windows size changed"

; The final pages share the battle label printer at $01:ACE7.
.scope ExtraWindows
notice:
    ldy #$0128
    jsl $0089ac
    inc state
    rtl
indoors:
    lda layout
    cmp #2
    beq :+
    stz state
:   lda #74
    jmp $ace7
prompt:
    inc state
    lda $01e7
    and #2
    beq :+
    ldy #$012d
    jsl $0089ac
    rtl
:   ldy #$0154
    jsl $0089ac
    rtl
choices:
    inc state
    lda #75
    jmp $ace7
command:
    jsl $01abf2
    lda #25
    sta layout
    lda #73
    sta page
    rtl
confirm:
    ldx #$05d8
    lda #41
    sta $03
    jsl $01bc0b
    stz state
    lda #76
    jmp $ace7
cancel:
    stz state
    lda #77
    jmp $ace7
number:
    ldx #$0110
    lda #42
    sta $03
    jsl $01bc0b
    lda $01e4
    sta $00
    stz $03
    ldx #$012c
    jsl $01bf98
    rtl
advanceLabel:
    inc state
    lda #78
    jmp $ace7
last:
    lda #79
    jmp $ace7
.endscope
.assert * = $01b50a, error, "window input table moved"

; $01:A48F selects the input handler of the last window drawn.
; Entries use the same window order as drawPage.
windowInput:
    .byte  0, 4, 8, 8, 8, 9,10,10, 3, 3
    .byte  0, 2, 2, 2, 2, 7, 7, 7, 7, 7
    .byte  2, 2, 2, 2, 0, 2, 2, 2,11,12
    .byte 12,13,16,17,17,18,19,20,21,21
    .byte 21,21,17,21, 2,21,21, 2,21,21
    .byte 21, 2, 2,21,21,17,23,23,23, 0
    .byte  0, 0, 0,21,10, 0, 0, 0, 0, 0
    .byte 24,13,26,25,25,27,21, 0,29, 0
.assert * = $01b55a, error, "window input count"

.endscope

; $00:97FD requests the field commands. $00:982C chooses the walking
; layout from the environment and building flags before the first draw.
.scope OpenFieldMenu
.segment "OPEN_FIELD_MENU"
.org $009730
.a8
.i16
    jsl $00b340
    rtl
idle:
    rtl
fieldFrame:
    sep #$20
    jsl $0083cc
    jsl $008471
    lda #0
    xba
    lda $25
    asl
    tax
    jmp (.loword(actions),x)
actions:
    .addr walk,update,message,fadeFrame,$fcd8,eventFrame,flightFrame,sceneFrame
    .addr specialFrame,finishScene,$9ae3,$9aec,$9af5,$9afa,$9aff,$9b08
walk:
    jsl idle
    jsl $018401
    jsl $018481
    bcs @update
    jsl $03953e
    bcc @update
    jsl $03967e
    bcc @update
    jsl $0182e3
    jsl $06ed69
@update:
    jsl $018000
    jsl $06ebc1
    jsl $039158
    jsl $0394a7
    jsl $03994c
    jsl $06ec76
    jsl $03f163
    lda $1648
    bpl @outside
    lda $0716
    and #$c0
    bne @outside
    jsl $03b588
    lda #5
    sta $25
@outside:
    lda $01a1
    bmi @finish
    lda $01bc
    lsr
    bcs @advance
    lda $44
    and #15
    beq @finish
@advance:
    rep #$20
    .a16
    inc $166c
    lda $166c
    cmp #2048
    sep #$20
    .a8
    bcc @finish
    ldy #2048
    sty $166c
@finish:
    jsl $02d1f6
    jmp openCommands
beginMessage:
    lda #$a1
    sta $0716
    lda #2
    sta $24
    sta $27
    lda #3
    sta $25
    lda #4
    sta $26
    rtl
.assert * = $0097fd, error, "field frame length"
openCommands:
    lda $25
    bne @done
    lda $47
    and #$80
    beq @done
    stz $0d96
    stz $0d97
    lda #15
    sta $25
    sta $27
    lda #0
    sta $0d62
    sta $0d63
    lda #1
    jsl $01c116
    lda #2
    jsl $0485b6
    jsl $01c535
@done:
    rtl
.assert * = $00982c, error, "field menu layout"
    jsl $008996
    lda $01e7
    bmi @limited
    and #2
    bne @limited
    lda $01a1
    bpl @outdoors
@limited:
    lda #71
    bra @store
@outdoors:
    lda #0
@store:
    sta $7e4800
    stz $0d67
    stz $0d60
    rtl
.assert * = $00984f, error, "field command update"
update:
    jsl drawActors
    jsl $01822b
    jsl $039158
    jsl $0394a7
    jsl $03994c
    lda $1648
    bpl :+
    lda #5
    sta $25
:   lda #0
    xba
    lda $26
    asl
    tax
    jmp (.loword(states),x)
states:
    .addr commands, close
commands:
    lda $07af
    bpl @normal
    jsl $03a3a8
    bra @status
@normal:
    jsl $01881f
@status:
    lda $01d6
    and #$40
    beq @refresh
    lda $0d66
    pha
    lda #77
    sta $0d66
    jsl $01a4eb
    pla
    sta $0d66
@refresh:
    lda $0800
    bmi @done
    jsl $01c987
    lda $0d67
    bpl @done
    lda $0d74
    bpl @done
    jsl $01b6bf
@done:
    rtl
close:
    lda #$e0
    sta $2132
    jsl $01b6ac
    jsl $01b6bf
    stz $25
    stz $26
    stz $0d00
    stz $0d04
    jsl $01c116
    rtl

; Eight screen actors. The field can share a palette slot across the
; group, whereas battles select each actor's palette independently.
.assert * = $0098d5, error, "screen actors"
drawActors:
    ldx #0
@actor:
    lda $0d00,x
    bpl @next
    phx
    lda $0d01,x
    sta $04
    lda $61
    bne @own
    lda $0d86
    bmi @own
    lda $0d85
    asl
    bra @palette
@own:
    lda $0d00,x
@palette:
    and #15
    sta $03
    jsl selectPalette
    inc $0715
    plx
    jsl drawActor
@next:
    .repeat 4
        inx
    .endrepeat
    cpx #8*4
    bcc @actor
    rtl
.assert * = $00990f, error, "message menu"
message:
    lda #0
    xba
    lda $26
    asl
    tax
    jmp (.loword(options),x)
options:
    .addr active, close
active:
    lda $0ea1
    bpl :+
    jsl $01f91f
:   jsl battleInterruption
    lda $0d89
    bmi @text
    jsl $01881f
    bra @actors
@text:
    jsl $01cbe0
@actors:
    jsl drawActors
    lda $0800
    bmi @done
    jsl $01c987
    lda $0d67
    bpl @done
    lda $0d74
    bpl @done
    jsl $01b6bf
@done:
    rtl
.assert * = $009955, error, "message menu length"

; $25 selects the field action. During a fade $61 chooses which
; background and actors must continue updating underneath it.
fadeFrame:
    lda #0
    xba
    lda $61
    and #3
    asl
    tax
    jmp (.loword(fadeActions),x)
fadeActions:
    .addr fieldFade, battleFade, waitFade, menuFade
fieldFade:
    stz $48
    stz $44
    jsl drawActors
    jsl $018000
    jsl $039158
    jsl $0394a7
    jsl $03994c
    jsl $06ebc1
    lda $1648
    bpl @travel
    jsl $03b588
    lda $01d8
    cmp #63
    bne @travel
    lda #$80
    jsl $0485b6
    rtl
@travel:
    lda $0716
    bmi @done
    lda $0d5f
    cmp #7
    beq @done
    jsl $008d0d
@done:
    rtl
battleFade:
    jsl drawActors
    lda $0ea1
    bmi @draw
    lda $0d66
    cmp #32
    beq @done
@draw:
    jsl $01f91f
@done:
    rtl
waitFade:
    rtl
menuFade:
    jsl $018000
    jsl $00982c
    rtl

eventFrame:
    lda $61
    cmp #1
    beq :+
    jsl $06ebc1
:   lda $0ea1
    bpl :+
    jsl $01f91f
:   jsl drawActors
    jsl $01822b
    jsl $039158
    jsl $0394a7
    jsl $03994c
    jsl $01cbe0
    lda $07af
    bpl @story
    jsl $03a3a8
    bra @draw
@story:
    jsl $03ac2b
@draw:
    jsl $01c987
    lda $0d74
    bpl @done
    lda $0800
    bmi @done
    jsl $01b6bf
@done:
    rtl
flightFrame:
    jsl $018401
    jsl $018481
    bcs @draw
    lda $01bc
    and #16
    bne @draw
    jsl $0182e3
    jsl $06ed69
@draw:
    jsl $018000
    jsl $03f5f6
    rtl

; Install a long call in RAM, paired with the setup list at $93EE.
sceneFrame:
    ldx #4
:   lda f:callFrame,x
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
:   lda f:frameAddresses,x
    sta $1224,y
    inx
    iny
    cpy #3
    bcc :-
    jsl $001223
    rtl
callFrame:
    jsl $04a074
    rtl
frameAddresses:
    .faraddr $04a074,$04a32d,$04a70a,$04a854,$04a95e,$04a967
    .faraddr $04ab7f,$04b102,$04b3e4,$04ba1c,$04bc51,$04be83
    .faraddr $04bfc7,$04923a,$04923a,$04c217,$04c73d,$04cb0b
    .faraddr $04ce90,$04923a,$04d468,$04d58b,$04923a,$04923a
    .faraddr $04923a,$04d75b,$1af989
.assert * = $009ac8, error, "scene frame table length"
specialFrame:
    jsl $04d8dd
    rtl
finishScene:
    jsl $04aea1
    cmp #$ff
    bne :+
    lda #$80
    sta $24
    lda $62
    and #3
    sta $62
    stz $420c
:   rtl
    jsl idle
    jsl $02f0bc
    rtl
    jsl idle
    jsl $02f463
    rtl
    jsl $04869e
    rtl
    jsl active
    rtl
    jsl idle
    jsl $03e8aa
    rtl
    jsl $01822b
    jsl $06ebc1
    jsl $039158
    jsl $0394a7
    jsl $03994c
    jsl $01c7ce
    rtl

; Queue an indexed tile strip in the shared transfer buffer.
.scope Transfers
strip:
    lda #0
    sta $08
    xba
    lda $03
    asl
    tay
    rep #$20
    lda [$00],y
    sta $04
    sep #$20
    lda $02
    sta $06
    jsl $008711
    jsl $008724
    ldy #0
    lda #$80
    sta $0800,x
    lda [$04],y
    sta $0806,x
    stz $0807,x
    sta $07
    iny
    lda [$04],y
    sta $0801,x
    iny
    lda [$04],y
    sta $0802,x
    iny
    lda #$80
    sta $0803,x
    lda #8
    sta $0804,x
    stz $0805,x
    ldx #0
:   lda [$04],y
    sta $0880,x
    inx
    iny
    cpx $07
    bcc :-
    rtl

; Bit 7 selects column mode. The other bits count words.
line:
    jsl $008711
    jsl $008724
    lda $02
    and #$80
    bpl :+
    lda #1
:   ora #$80
    sta $0800,x
    rep #$20
    .a16
    lda $00
    sta $0801,x
    lda #$0980
    clc
    adc $0713
    sta $0803,x
    stz $0805,x
    stz $0807,x
    sep #$20
    .a8
    lda $02
    and #127
    asl
    sta $0806,x
    clc
    adc $0713
    sta $0713
    lda #0
    adc $0714
    sta $0714
    rtl

; The rectangle header stores width and height minus one.
rectangle:
    ldy #0
    lda [$00],y
    sta $05
    iny
    lda [$00],y
    sta $06
    sta $08
    iny
    lda $05
    sta $07
    lda #0
    sta $09
    lda #10
    sta $0a
@row:
    jsl $008711
    jsl $008724
    lda #$80
    sta $0800,x
    rep #$20
    lda $03
    sta $0801,x
    lda $09
    sta $0803,x
    sep #$20
    stz $0805,x
    lda $05
    inc
    asl
    sta $0806,x
    stz $0807,x
@cell:
    lda [$00],y
    sta $0b
    iny
    lda [$00],y
    sta $0c
    iny
    phy
    ldy $0711
    lda $0b
    sta $0a00,y
    iny
    lda $0c
    sta $0a00,y
    iny
    sty $0711
    ply
    dec $07
    bpl @cell
    sep #$20
    lda $05
    sta $07
    lda $03
    clc
    adc #32
    sta $03
    lda $04
    adc #0
    sta $04
    lda $05
    inc
    asl
    clc
    adc $09
    sta $09
    lda $0a
    adc #0
    sta $0a
    dec $08
    bpl @row
    rtl
clearPage:
    ldy #$2c00
    sty $2116
    ldy #$03fe
    lda #$80
    sta $2115
    rep #$20
    .a16
    lda #0
:   sta $2118
    dey
    bpl :-
    sep #$20
    .a8
    rtl
.assert * = $009c67, error, "tile queue length"
.endscope

.scope TileLabels
draw:
    jsr .loword(lookup)
    jsl render
    rtl
lookup:
    asl $00
    stz $01
    rep #$20
    .a16
    lda #$da16
    clc
    adc $00
    sta $03
    sep #$20
    .a8
    lda #2
    sta $02
    sta $05
    ldy #0
    rep #$20
    lda [$03],y
    sta $00
    sep #$20
    rts

; The first word holds two dimension bytes, the second a destination.
render:
    ldy #0
    rep #$20
    lda [$00],y
    sta $05
    sta $07
    iny
    iny
    lda [$00],y
    sta $03
    iny
    iny
    sep #$20
@row:
    ldx $03
@tile:
    lda [$00],y
    cmp #$a0
    bcc :+
    jsl $01bc88
:   sta $7e3000,x
    inx
    iny
    lda #$24
    sta $7e3000,x
    inx
    dec $07
    bpl @tile
    lda $05
    sta $07
    rep #$20
    .a16
    lda $03
    clc
    adc #128
    sta $03
    sep #$20
    .a8
    dec $08
    bpl @row
    rtl

; Place the selected label at the caller's destination, using either
; embedded attributes or the caller's palette offset.
withAttributes:
    lda #$80
    sta $20
    bmi place
withPalette:
    stz $20
place:
    jsr .loword(lookup)
    ldy #0
    rep #$20
    lda [$00],y
    sta $05
    sta $07
    .repeat 4
        iny
    .endrepeat
    sep #$20
@row:
    ldx $10
@tile:
    lda [$00],y
    sta $7e3000,x
    inx
    iny
    lda $20
    bpl @palette
    lda [$00],y
    iny
    bra @store
@palette:
    lda #$24
    clc
    adc $0f
@store:
    sta $7e3000,x
    inx
    dec $07
    bpl @tile
    lda $05
    sta $07
    rep #$20
    .a16
    lda $10
    clc
    adc #64
    sta $10
    sep #$20
    .a8
    dec $08
    bpl @row
    rtl

; A second layout format stores exact dimensions and uses $ff to
; leave an existing cell untouched.
overlay:
    asl $00
    stz $01
    rep #$20
    .a16
    lda #$a597
    clc
    adc $00
    sta $03
    sep #$20
    .a8
    lda #2
    sta $02
    sta $05
    ldy #0
    rep #$20
    lda [$03],y
    sta $00
    sep #$20
    ldy #0
    rep #$20
    lda [$00],y
    sta $05
    sta $07
    iny
    iny
    sep #$20
    dec $05
    dec $06
    dec $07
    dec $08
@row:
    ldx $10
@tile:
    lda [$00],y
    iny
    cmp #$ff
    bne @write
    inx
    bra @next
@write:
    ora $0e
    sta $7e4000,x
    inx
    lda #$20
    ora $0f
    sta $7e4000,x
@next:
    inx
    dec $07
    bpl @tile
    lda $05
    sta $07
    rep #$20
    .a16
    lda $10
    clc
    adc #64
    sta $10
    sep #$20
    .a8
    dec $08
    bpl @row
    rtl
.assert * = $009d97, error, "label rendering length"
.endscope

.segment "ACTOR_PALETTES"
.org $01c885
copyPalette:
    lda #9
    sta $02
    ldy #0
    lda #0
    xba
    lda $03
    and #$fe
    rep #$20
.a16
    .repeat 4
        asl
    .endrepeat
    tax
@color:
    lda [$00],y
    sta $0300,x
    iny
    iny
    inx
    inx
    cpy #32
    bcc @color
    sep #$20
.a8
    rtl

.macro actorColors table
    lda #2
    sta $02
    lda #0
    xba
    lda $04
    rep #$20
.a16
    asl
    tay
    lda #table
    sta $00
    lda [$00],y
    sta $00
    sep #$20
.a8
    jsl copyPalette
    rtl
.endmacro
fighter:
    actorColors $a284
alternate:
    actorColors $a284
elder:
    actorColors $a356
.delmacro actorColors
ball:
    lda #0
    xba
    lda $04
    asl
    tay
    lda #2
    sta $02
    rep #$20
.a16
    lda #$a398
    sta $00
    lda [$00],y
    sta $00
    sep #$20
.a8
    jsl copyPalette
    rtl
.assert * = $01c91f, error, "screen pose"
drawActor:
    jsr .loword(poseIndex)
    rep #$20
.a16
    lda [$00],y
    sta $00
    sep #$20
.a8
    lda $0d02,x
    dec
    sta $0a
    lda $0d03,x
    sta $0c
    lda $0d00,x
    and #1
    sta $10
    stz $12
    jsl $0085f5
    rtl
poseIndex:
    lda #2
    sta $02
    rep #$20
.a16
    lda #$a264
    sta $00
    txa
    lsr
    lsr
    tay
    sep #$20
.a8
    lda $0d40,y
    asl
    tay
    rts
selectPalette:
    lda $0d00,x
    asl
    asl
    bcc :+
    jml fighter
:   asl
    bcc :+
    jml alternate
:   asl
    bcc :+
    jml elder
:   jml ball
    rtl
freeSlot:
    ldx #0
@check:
    lda $0d00,x
    bpl @found
    .repeat 4
        inx
    .endrepeat
    bra @check
@found:
    rtl
.assert * = $01c987, error, "screen palette length"
.endscope

; Portrait graphics are stored as pairs. The selection bit chooses the
; left or right half of both tile rows after decompression.
.scope PortraitUpload
.a8
.i16
request = $0d75
source = $0d77
destination = $00
face = $12
side = $03
queue:
    lda request
    bpl @done
    lda #0
    xba
    lda request
    and #15
    tay
    asl
    asl
    tax
    lda $0d01,x
    sta face
    stz face+1
    rep #$20
    .a16
    asl
    clc
    adc face
    tax
    lda $0d7a
    sta destination
    and #$0ff0
    sep #$20
    .a8
    and #$80
    beq @even
    lda #1
@even:
    sta $10
    xba
    clc
    adc $10
    sta $0d40,y
    lda request
    asl
    asl
    bcc @next
    jmp .loword(actor)
@next:
    asl
    bcc @other
    jmp .loword(actor)
@other:
    asl
    bcc @support
    jmp .loword(secondary)
@support:
    jmp .loword(tertiary)
@done:
    rtl

; Each directory holds three-byte stream addresses followed by a
; packed side table. Callers supply X = face * 3.
.macro lookupFaceStream streams, sides
    rep #$20
    .a16
    lda f:streams,x
    sta source
    sep #$20
    .a8
    lda f:streams+2,x
    sta source+2
    rep #$20
    .a16
    lda face
    lsr
    lsr
    lsr
    tax
    lda f:sides,x
.endmacro
secondary:
    lookupFaceStream $02a4ef, $02a58f
    bra selectHalf
actor:
    lookupFaceStream $02a3b4, $02a57c
selectHalf:
    sta $10
    lda face
    and #7
    tax
    sep #$20
    .a8
    lda f:$039b9b,x
    sta $14
    lda $10
    and $14
    beq @left
    lda #1
@left:
    sta side
    jmp .loword(unpack)
tertiary:
    lookupFaceStream $02a552, $02a595
    bra selectHalf

    sep #$20
    .a8
unpack:
    stz $0800
    stz $0808
    jsl decompress
    ldx #0
    lda side
    beq @left
    ldy #$9100
    bra @top
@left:
    ldy #$9000
@top:
    sty source
    jsl queueHalf
    jsl $008711
    rep #$20
    .a16
    lda source
    clc
    adc #$200
    sta source
    lda destination
    clc
    adc #$100
    sta destination
    sep #$20
    .a8
    jsl queueHalf
    stz request
    rtl
decompress:
    ldy source
    sty $83
    lda source+2
    sta $85
    jsl $00c559
    jsl $00c68c
    rtl
queueHalf:
    lda #$80
    sta $0800,x
    rep #$20
    .a16
    lda destination
    sta $0801,x
    lda source
    sta $0803,x
    lda #$100
    sta $0806,x
    sep #$20
    .a8
    lda #$7e
    sta $0805,x
    rtl
.assert * = $01cacb, error, "portrait upload size changed"
.endscope

; Price badge at the current tile offset. See draw_card_price.
.scope CardPrice
.a8
.i16
draw:
    lda #0
    xba
    lda $0d7c
    tax
    cmp #15
    bne @catalog
    jsl $018bc1
    lda f:$7e2ba1,x
    bra digits
@catalog:
    lda f:$01cb8b,x
    cmp #255
    bne digits
    ldy $22
    sty $10
    lda #$2f
    sta $00
    jsl $009cd8
    rtl

digits:
    sta $00
    stz $01
    stz $03
    stz $04
    jsl $06e9f7
    jsl $06ea7d
    lda $0d6e
    and #15
    bne @hundreds
    inc $22
    inc $22
    bra @tens
@hundreds:
    sta $00
    ldy #$356c
    sty $03
    jsl putDigit
@tens:
    lda $0d6d
    and #15
    sta $00
    bne @nonzero
    lda $0d6e
    and #15
    bne @zero
    inc $22
    inc $22
    bra @ones
@zero:
    ldy #$3562
    sty $03
    bra @write
@nonzero:
    ldy #$3563
    sty $03
@write:
    jsl putDigit
@ones:
    lda $0d6c
    and #15
    sta $00
    bne @positive
    ldy #$3562
    sty $03
    bra putDigit
@positive:
    ldy #$3563
    sty $03
putDigit:
    stz $01
    rep #$20
    .a16
    lda a:$0022
    pha
    lda $00
    clc
    adc $03
    sta $00
    ldx $22
    sta f:$7e3000,x
    lda $22
    clc
    adc #64
    tax
    lda $00
    clc
    adc #16
    jsl lowerHalf
    sta f:$7e3000,x
    pla
    inc
    inc
    sta a:$0022
    sep #$20
    .a8
    rtl
.assert * = $01cb8b, error, "price drawing size changed"
; The 40 prices separating these routines come from support.c.
.org $01cbb3
lowerHalf:
    rep #$20
    .a16
    sta $10
    and #$ff
    cmp #$72
    beq @round
    cmp #$79
    beq @round
    cmp #$7b
    bne @ordinary
    lda $10
    and #$ff00
    ora #$806b
    rtl
@ordinary:
    lda $10
    rtl
@round:
    lda $10
    and #$ff00
    ora #$8062
    rtl
.assert * = $01cbde, error, "price digit size changed"
.endscope
