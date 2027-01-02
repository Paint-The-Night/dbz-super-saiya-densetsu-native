; $03:EA1E. Story map changes replace the party. Ordinary doorways do
; not call this routine. See enter_story_map and enter_training_chapter.
.segment "CHAPTER_PARTY"
.org $03ea1e
.a8
.i16
enterStoryMap:
    stz $01d9
    stz $1648
    stz $165f
    stz $01d4
    stz $0d59
    jsl storeTeam
    lda $01a0
    cmp #22
    beq :+
    jsl savePartyOrder
:   jsl clearActiveSlots
    jsl resetLocalFlags
    stz $01bb
    jsl resetTrainingSessions
    jsl clearPartyEffects
    lda $01a0
    jsr $8000
    .addr startEarthPair, trainPiccolo, startEarthPair, startGohan
    .addr skipMap4, prepareInvasionParty, skipMap6, trainGoku
    .addr landOnNamek, landOnNamek, skipMap10, returnToNamek
    .addr restoreNamekParty, restoreNamekParty, restoreNamekParty, restoreNamekParty
    .addr meetGinyuForce, resumeGinyuParty, boardCapsule, boardCapsule
    .addr boardCapsule, skipMap21, afterWishes, skipMap23
    .addr afterSecondForm, skipLaterMap, skipLaterMap, skipLaterMap
    .addr skipLaterMap, skipLaterMap, skipLaterMap, skipLaterMap

startEarthPair:
    ldx #$0100
    stx $10
    ldx #0
    jsl $03b203
    ldx #$0102
    stx $10
    ldx #32
    jsl $03b203
    lda #2
    sta $01bb
    rtl

healChapterHero:
    rep #$20
    lda $0b0a,y
    sta $0b03,y
    lda $0b0c,y
    sta $0b05,y
    sep #$20
    rtl

trainPiccolo:
    jsl clearFieldTeam
    lda #$c0
    sta f:$7e2800
    sta f:$7e2840
    ldy #0
    lda #2
    jsl loadSavedHero
    lda #1
    sta $01bb
    jsl healChapterHero
    stz $0b18
    stz $01b6
    lda #13
    sec
    sbc $0b02
    sta $164d
    lda #2
    sta $164c
    jsl $03c64a
    ; Mark dead companions by growth path for Piccolo's chapter.
    ldx #3*32
@next:
    lda f:$7e2800,x
    and #$40
    bne @alive
    lda f:$7e281c,x
    phx
    jsl $03aeac
    lda $0170,x
    ora $11
    sta $0170,x
    plx
@alive:
    jsl $008afc
    cpx #7*32
    bcc @next
    rtl
.assert * = $03eb23, error, "story map dispatch length"

startGohan:
    jsl $03effd
    ldx #$0501
    stx $10
    ldx #0
    jsl $03b203
    lda #1
    sta $01bb
    sta $0d59
    stz $01b6
    rep #$20
.a16
    lda f:$7e284a
    sta f:$7e2843
    lda f:$7e284c
    sta f:$7e2845
    sep #$20
.a8
    rtl

skipMap4:
    rtl
prepareInvasionParty:
    jsl clearFieldTeam
    ldx #0
    lda #3
    sta $10
@create:
    lda #9
    sta $11
    phx
    jsl $03b203
    plx
    inc $10
    jsl $008afc
    cpx #4*32
    bcc @create
    jsl storeTeam
    jsl clearFieldTeam
    lda #$c0
    sta f:$7e2800
    ldy #0
    sty $20
@member:
    lda #0
    xba
    ldx $20
    lda f:invasionOrder,x
    cmp #$ff
    beq @ready
    jsl loadSavedHero
    jsl healChapterHero
    jsl $008af1
    inc $20
    bra @member
@ready:
    lda #2
    sta $01bb
    lda #2
    sta $164c
    lda #7
    sec
    sbc f:$7e2842
    sta $164d
    jsl $03c64a
    lda #2
    sta $01e2
    sta $01d2
    lda #9
    sta $01d3
    ; Fall through to scheduleGoku.
.assert * = $03ebc9, error, "invasion party length"

; King's planet training time determines when Goku returns to Earth.
.segment "GOKU_ARRIVAL"
.org $03ebc9
.a8
.i16
scheduleGoku:
    lda $01b6
    cmp #16
    bcs @late
    lda $0174
    ora #2
    sta $0174
    bra @start
@late:
    cmp #18
    bcs :+
    lda #0
    bra @mark
:   cmp #20
    bcs :+
    lda #1
    bra @mark
:   cmp #25
    bcs :+
    lda #2
    bra @mark
:   cmp #36
    bcs :+
    lda #3
    bra @mark
:   cmp #46
    bcs :+
    lda #4
    bra @mark
:   lda #5
@mark:
    jsl $039b7f
    lda $0170,x
    ora $11
    sta $0170,x
@start:
    lda #6
    sta $0171
    lda #$1e
    sta $0173
    lda #78
    jsl $03f7de
    rtl
.assert * = $03ec21, error, "arrival size changed"
invasionOrder:
    .byte 1,2,$ff
skipMap6:
    rtl
trainGoku:
    jsl clearFieldTeam
    lda #$c0
    sta f:$7e2800
    ldy #0
    lda #0
    jsl loadSavedHero
    lda #1
    sta $01bb
    jsl healChapterHero
    stz $0b18
    stz $01b6
    lda $0b02
    cmp #4
    bcs :+
    lda #7
    bra @train
:   lda #8
@train:
    sec
    sbc $0b02
    sta $164d
    stz $164c
    jsl $03c64a
    rtl
.assert * = $03ec63, error, "Goku training length"


; Check for a two-byte support card record. Carry is clear on a match.
.segment "FIND_CARD"
.org $01c6ae
findSupportCard:
    sta $00
    lda $01b2
    asl
    sta $02
    stz $03
    ldy #0
@next:
    lda $0100,y
    cmp $00
    beq @found
    iny
    iny
    cpy $02
    bcc @next
    rtl
@found:
    clc
    rtl
.assert * = $01c6cb, error, "inventory search size changed"

; A holds the growth path and Y the destination offset within the team.
.segment "LOAD_HERO"
.org $03e461
.macro copySavedHero destination, targetBank
    phy
    phx
    sty $02
    pha
    lda #0
    xba
    pla
    rep #$20
.a16
    .repeat 5
        asl
    .endrepeat
    sta $00
    lda #destination
    clc
    adc $02
    tay
    lda #$2800
    clc
    adc $00
    tax
    lda #31
    mvn #$7e,#targetBank
    sep #$20
.a8
    lda #0
    pha
    plb
    plx
    ply
    rtl
.endmacro

loadSavedHero:
    copySavedHero $0b00, $00
.assert * = $03e490, error, "hero transfer size changed"

; The Piccolo challenge starts with a separate copy in bank $7E.
loadSparringHero:
    copySavedHero $2b00, $7e
.assert * = $03e4bf, error, "opponent transfer size changed"

.segment "PARTY_ORDER"
.org $03e4bf
clearActiveSlots:
    ldy #0
@next:
    lda #0
    sta $0b00,y
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl

savePartyOrder:
    ldx #0
    ldy #0
@next:
    lda $0b00,y
    cmp #$c0
    bcc @skip
    lda $0b1c,y
    sta $0190,x
    inx
@skip:
    jsl $008af1
    cpy #9*32
    bcc @next
    lda #$ff
    sta $0190,x
    rtl

restorePartyOrder:
    stz $10
    ldx #0
    ldy #0
@next:
    lda $0190,x
    cmp #$ff
    beq @end
    jsl loadSavedHero
    inc $10
    inx
    jsl $008af1
    cpy #9*32
    bcc @next
@end:
    rtl
.assert * = $03e514, error, "party order size changed"

; Keep the party for reinforcements separate from the save slot order.
reserveOrder = $7e2aa0
saveReserveOrder:
    ldx #0
    ldy #0
@next:
    lda $0b00,y
    cmp #$c0
    bcc @skip
    lda $0b1c,y
    sta reserveOrder,x
    inx
@skip:
    jsl $008af1
    cpy #9*32
    bcc @next
    lda #$ff
    sta reserveOrder,x
    rtl

restoreReserveOrder:
    ldx #0
    ldy #0
@next:
    lda reserveOrder,x
    cmp #$ff
    beq @end
    jsl loadSavedHero
    inx
    jsl $008af1
    cpy #9*32
    bcc @next
@end:
    rtl
.assert * = $03e556, error, "reserve party order size changed"

; $03:EF29. See remove_fallen_heroes. Piccolo sparring keeps the
; original roster so that Gohan can continue training after defeat.
.segment "FALLEN_HEROES"
.org $03ef29
.a8
.i16
removeFallen:
    lda $1648
    bpl @begin
    lda $01d8
    cmp #4
    bne @begin
    rtl
@begin:
    ldy #0
@save:
    lda $0b00,y
    bpl @next
    and #$40
    bne @next
    lda #0
    sta $0b18,y
    sta $0b19,y
    sta $0b12,y
    sta $0b13,y
    jsl storeHero
@next:
    jsl $008af1
    cpy #9*32
    bcc @save
    jsl clearSurvivors
    stz $10
    ldx #0
    ldy #0
@scan:
    lda $0b00,x
    bpl @keep
    and #$40
    bne @keep
    inc $10
    bra @advance
@keep:
    jsl copySurvivor
    jsl $008af1
@advance:
    jsl $008afc
    cpx #9*32
    bcc @scan
    lda $01bb
    sec
    sbc $10
    sta $01bb
    rep #$20
    lda #9*32-1
    ldy #$0b00
    ldx #$4d00
    mvn #$7e,#$00
    sep #$20
    lda #0
    pha
    plb
    rtl

copySurvivor:
    phx
    phy
    rep #$20
    tya
    clc
    adc #$4d00
    tay
    txa
    clc
    adc #$0b00
    tax
    lda #31
    mvn #$00,#$7e
    sep #$20
    ply
    plx
    lda #0
    pha
    plb
    rtl

.macro clearRoster base
    ldx #9*32-2
    rep #$20
    lda #0
:   sta f:base,x
    dex
    dex
    bpl :-
    sep #$20
    rtl
.endmacro
clearSurvivors:
    clearRoster $7e4d00
clearRosterBackup:
    clearRoster $7e29a0
clearDeparting:
    clearRoster $7e3a00
.delmacro clearRoster
.assert * = $03effd, error, "fallen hero routine length"

.segment "CLEAR_TEAMS"
.org $03effd
clearFieldTeam:
    ldy #9*32-2
    rep #$20
.a16
    lda #0
@next:
    sta $0b00,y
    dey
    dey
    bpl @next
    sep #$20
.a8
    rtl
clearEnemyTeam:
    ldy #5*32-2
    rep #$20
.a16
    lda #0
@next:
    sta $0e00,y
    dey
    dey
    bpl @next
    sep #$20
.a8
    rtl
.assert * = $03f021, error, "team clear size changed"

.segment "NAMEK_ARRIVAL"
.org $03ec63
landOnNamek:
    ldy #0
@findGoku:
    lda $0190,y
    beq @remove
    cmp #$ff
    beq @prepare
    iny
    bra @findGoku
@remove:
    lda $0191,y
    sta $0190,y
    cmp #$ff
    beq @prepare
    iny
    bra @remove
@prepare:
    stz $01d7
    lda #$80
    sta $01bc
    lda #1
    sta $0d59
    jsl clearFieldTeam
    jsl restorePartyOrder
    lda $10
    sta $01bb
    lda #23
    jsl findSupportCard
    bcs @members
    lda #1
    sta $0170
@members:
    ldy #0
@slot:
    lda $0b00,y
    cmp #$c0
    bcc @next
    lda $0b1c,y
    phy
    jsl $039b7f
    lda $0170,x
    ora $11
    sta $0170,x
    ply
@next:
    jsl $008af1
    cpy #5*32
    bcc @slot
    lda #$80
    sta $1648
    lda #18
    sta $01d8
    lda #1
    sta $164b
    sta $01e2
    sta $0d59
    sta $01d2
    lda #11
    sta $01d3
    rtl
.assert * = $03ece8, error, "Namek arrival size changed"
    .byte 1,3,4,5,6,$ff
skipMap10:
    rtl

.segment "CAPSULE_ARRIVAL"
.org $03ee2a
.a8
.i16
boardCapsule:
    stz $0c3e
    stz $01e2
    stz $01d2
    lda #13
    sta $01d3
    jsl clearFieldTeam
    lda #$c0
    sta f:$7e2800
    ldy #0
    tya
    jsl $03e461
    inc $01bb
    lda $0180
    beq @firstVisit
    lda $0170
    ora #2
    sta $0170
    bra @greeting
@firstVisit:
    lda #13
    sec
    sbc $0b02
    sta $164d
    stz $164c
    jsl $03c64a
@greeting:
    lda #80
    jsl $03f7de
    rtl
.assert * = $03ee73, error, "capsule arrival size changed"
skipMap21:
    rtl

.segment "NAMEK_RETURN"
.org $03ecef
.a8
.i16
returnToNamek:
    ldy #0
    sty $20
@member:
    lda #0
    xba
    ldx $20
    lda f:pathsOnNamek,x
    cmp #$ff
    beq @names
    sta $10
    lda #0
    xba
    lda $10
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tax
    sep #$20
    lda f:$7e2800,x
    cmp #$c0
    bcc @skip
    lda $10
    jsl $03e461
    lda $10
    cmp #12
    beq @skip
    inc $01bb
    jsl $008af1
@skip:
    inc $20
    bra @member
@names:
    lda #$52
    sta $1640
    sta $1642
    lda #$80
    sta $1641
    sta $1643
    .repeat 2, ally
        lda f:$7e2920+32*ally
        cmp #$c0
        bcc :+
        lda $0173
        ora #(2 << ally)
        sta $0173
        lda #1
        sta $0170
        lda #35+ally
        sta $1640+2*ally
        lda #$80
        sta $1641+2*ally
:
    .endrepeat
    lda #$80
    sta $1648
    lda #28
    sta $01d8
    jmp $ecd4
pathsOnNamek:
    .byte 1,3,4,5,6,11,12,$ff

restoreNamekParty:
    jsl returnToNamek
    stz $1648
    rtl
.assert * = $03ed9c, error, "Namek return size changed"

; Restore Gohan's party and schedule Goku's arrival after gravity training.
.segment "GINYU_ARRIVAL"
.org $03ed9c
.a8
.i16
meetGinyuForce:
    lda #15
    sta $121f
    lda #7
    sta a:$0024
    lda #1
    sta $01e2
    sta $01d2
    lda #17
    sta $01d3
restoreGinyuParty:
    ldy #0
    sty $20
@member:
    lda #0
    xba
    ldx $20
    lda f:ginyuPaths,x
    cmp #$ff
    beq @schedule
    sta $00
    lda #0
    xba
    lda $00
    rep #$20
    .repeat 5
        asl
    .endrepeat
    tax
    sep #$20
    lda f:$7e2800,x
    bpl @skip
    lda $00
    jsl $03e461
    inc $01bb
@skip:
    jsl $008af1
    inc $20
    bra @member
@schedule:
    lda #$b8
    sta $0173
    lda f:$7e2802
    cmp #34
    bcc @first
    cmp #36
    bcs @third
    lda #2
    bra @mark
@first:
    lda #1
    bra @mark
@third:
    lda #4
@mark:
    sta $11
    lda $0172
    ora $11
    sta $0172
    lda #33
@remove:
    pha
    jsl $01c69b
    pla
    inc
    cmp #41
    bcc @remove
    rtl
ginyuPaths:
    .byte 1,3,4,5,6,7,$ff
resumeGinyuParty:
    jmp .loword(restoreGinyuParty)
.assert * = $03ee2a, error, "Ginyu arrival size changed"

; Return from Nail's duel and record the missing fighters before landing.
.segment "PORUNGA_RETURN"
.org $03ee74
.a8
.i16
afterWishes:
    jsl $03e4f4
    lda $10
    sta $01bb
    stz $0172
    jsl $03f08d
    stz $00
    stz $01
    ldx #3*32
@member:
    lda f:$7e2800,x
    cmp #$c0
    bcs @next
    lda f:$7e281c,x
    phx
    ldx $00
    sta f:$7e29a0,x
    plx
    inc $00
@next:
    jsl $008afc
    cpx #8*32
    bcc @member
    ldx $00
    lda #$ff
    sta f:$7e29a0,x
    stz $01b0
    lda $0183
    lsr
    bcc @default
    lda #$2e
    bra @land
@default:
    lda #$0e
@land:
    sta $0173
    lda #$80
    sta $1648
    lda #53
    sta $01d8
    lda #19
    sta $01d3
    lda #1
    sta $01d2
    sta $01e2
    lda #1
    sta $0d59
    rtl
.assert * = $03eee1, error, "Porunga return size changed"
skipMap23:
    rtl

; The battle party resumes its saved order after Frieza's second form.
.segment "NAMEK_REGROUP"
.org $03eee2
.a8
.i16
afterSecondForm:
    lda #59
    sta $01d8
    lda #$80
    sta $1648
    lda #20
    sta $01d3
    lda #1
    sta $01d2
    sta $01e2
    jsl restoreMarchingOrder
    lda #$c0
    sta $0172
    rtl
restoreMarchingOrder:
    stz $01bb
    jsl $03e4f4
    ldx #0
@member:
    lda $0190,x
    bmi @done
    inx
    inc $01bb
    bra @member
@done:
    rtl
.assert * = $03ef19, error, "Namek regroup size changed"
skipLaterMap:
    rtl
