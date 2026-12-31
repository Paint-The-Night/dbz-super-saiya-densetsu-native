.segment "NAMEK_SCENES"
.org $03ba71
.a8
.i16
setBattleRules:
    lda #$20
    sta $0ea2
    lda #$40
    sta $0c41
    rtl

; Event 18 sends the same sprite across the map twice. Both scenery
; slots move on each step, even when the second slot is unoccupied.
.scope DiagonalPass
phase = $1669
timer = $164c
sprite = $16b1
dispatch:
    lda phase
    and #$7f
    jsr $8000
    .addr first, moveSprites, second, moveSprites, finish
first:
    lda #$80
    sta phase
    ldy #736
    sty sprite+4
    ldy #288
    sty sprite+2
start:
    lda #$d6
    sta sprite
    inc phase
    lda #66
    sta timer
    lda #16
    jsl $0485b6
    rtl
moveSprites:
    rep #$20
    .repeat 2, slot
        lda sprite+2+6*slot
        clc
        adc #4
        sta sprite+2+6*slot
        lda sprite+4+6*slot
        clc
        adc #4
        sta sprite+4+6*slot
    .endrepeat
    sep #$20
    dec timer
    bpl @done
    inc phase
    stz sprite
@done:
    rtl
second:
    ldy #256
    sty sprite+2
    ldy #768
    sty sprite+4
    jmp .loword(start)
finish:
    lda #3
    sta $0d59
    lda #8
    sta $01e3
    stz phase
    rtl
.assert * = $03bb08, error, "Diagonal pass size changed"
.endscope

.org $03bb08
; Add Cargo in the first vacant record. The guest travels with the
; group without increasing the regular party count. See STORY_ADD_GUEST.
.scope Cargo
addGuest:
    ldy #0
@find:
    lda $0b00,y
    bpl @found
    jsl $008af1
    cpy #$100
    bcc @find
@found:
    jsl initialize
    lda #$e9
    sta $1671
    stz $1677
    stz $1674
    stz $1676
    lda $0d59
    cmp #1
    bne @other
    lda #104
    sta $1673
    lda #88
    bra @place
@other:
    lda #116
    sta $1673
    lda #100
@place:
    sta $1675
    rtl
initialize:
    lda #$c0
    sta $0b00,y
    lda #1
    sta $0b0e,y
    lda #12
    sta $0b1c,y
    lda #84
    sta $0b01,y
    lda #0
    sta $0b02,y
    rep #$20
    lda #51
    sta $0b03,y
    sta $0b0a,y
    lda #6
    sta $0b05,y
    sta $0b0c,y
    lda #0
    sta $0b07,y
    sta $0b0f,y
    sep #$20
    lda #0
    sta $0b09,y
    sta $0b11,y
    rtl
.assert * = $03bb87, error, "Cargo routines changed size"
.endscope

offerRescueCard:
    lda $1669
    and #$7f
    jsr $8000
    .word .loword(@open), .loword(@input)
@open:
    stz $0d62
    lda #$3b
    sta $0d66
    jsl $01a4eb
    jsl $01b67a
    lda #$81
    sta $1669
    rtl
@input:
    lda $47
    bmi @offer
    lda $48
    and #15
    beq @blink
    jsl cardCursorOffset
    jsl moveCardCursor
    jsl firstCardOnPage
    clc
    adc $0d62
    sta $0c3f
    jsl $03a710
    stz a:$004f
@blink:
    jsl cardCursorOffset
    jsl $01d206
    rtl
@offer:
    lda #0
    xba
    lda $0c3f
    asl
    tay
    lda $0100,y
    cmp #5              ; HP and Ki cards
    bcc @accept
    cmp #8              ; full recovery
    beq @accept
    cmp #14             ; Shenron
    beq @accept
    cmp #15             ; Porunga
    beq @accept
    lda #2
    jsl $0485b6
    rtl
@accept:
    lda #3
    jsl $0485b6
    lda #0
    sta $0100,y
    sta $0101,y
    jsl $01c639
    stz $1669
    rtl

; Event 21 changes every occupied walker of kind 40 into kind 39.
; The two high bits retain occupancy and the walker's display state.
; See apply_story_actor in the portable engine.
.scope Walkers
records = $1180
kind = $10
standUp:
    ldy #0
@next:
    lda records,y
    bpl @skip
    and #$3f
    cmp #40
    bne @skip
    lda records,y
    and #$c0
    ora #39
    sta records,y
@skip:
    jsl $008b07
    iny
    cpy #$70
    bcc @next
    rtl

dismissPair:
    lda #39
dismissKind:
    sta kind
    ldy #0
@next:
    lda records,y
    bpl @skip
    and #$3f
    cmp kind
    bne @skip
    lda #0
    sta records,y
@skip:
    jsl $008b07
    iny
    cpy #$70
    bcc @next
    rtl

findKind:
    sta kind
    ldy #0
@next:
    lda records,y
    bpl @skip
    and #$3f
    cmp kind
    bne @skip
    rtl
@skip:
    jsl $008b07
    iny
    cpy #$70
    bcc @next
    rtl

dismissSelected:
    lda $164f
    jmp .loword(dismissKind)
.assert * = $03bc75, error, "Walker routines changed size"
.endscope

; Insert Tsumuri and Maima ahead of Cargo. The guest record is
; preserved in WRAM while the two fixed-stat fighters are created.
; See STORY_RECRUIT_PAIR in engine/party.c.
.scope RecruitPair
party = $0b00
savedGuest = $2980
slot = $20
count = $01bb
recruit:
    ldx #0
@find:
    lda party,x
    cmp #$c0
    bcc @insert
    lda party+28,x
    cmp #12
    beq @insert
    jsl $008afc
    cpx #9*32
    bcc @find
    bra @done
@insert:
    stx slot
    rep #$20
    ldy #savedGuest
    lda slot
    clc
    adc #party
    tax
    lda #31
    mvn #$00,#$7e
    sep #$20
    lda #0
    pha
    plb
    ldy slot
    lda #35
    sta party+1,y
    lda #9
    sta party+28,y
    jsl loadStats
    jsl $008af1
    lda #36
    sta party+1,y
    lda #10
    sta party+28,y
    jsl loadStats
    jsl $008af1
    rep #$20
    tya
    adc #party
    tay
    ldx #savedGuest
    lda #31
    mvn #$7e,#$00
    sep #$20
    lda #0
    pha
    plb
    inc count
    inc count
@done:
    jsl $03f08d
    rtl

; Each fighter in the catalog has a 14-byte entry. The two swaps and
; NOP let the hardware multiplier finish computing the table offset.
loadStats:
    lda party+1,y
    sta $4202
    lda #14
    sta $4203
    xba
    xba
    nop
    ldx $4216
    rep #$20
    lda $02b216,x
    sta party+10,y
    sta party+3,y
    lda $02b21b,x
    sta party+12,y
    sta party+5,y
    lda $02b218,x
    sta party+7,y
    lda #0
    sta party+15,y
    sep #$20
    sta party+17,y
    lda $02b21a,x
    sta party+9,y
    lda $02b21e,x
    sta party+14,y
    lda $02b21d,x
    sta party+23,y
    lda $02b215,x
    sta party+2,y
    lda $02b214,x
    sta party+27,y
    lda #$c0
    sta party,y
    rtl
.assert * = $03bd54, error, "Recruitment routines changed size"
.endscope

; The four sparks in the field burst use two animation clocks.
; See begin_burst and tick_burst in engine/scenes.c.
.org $03bd54
.scope FieldSparks
phase = $1669
age = $1649
first = $1678
dispatch:
    lda phase
    and #$7f
    jsr $8000
    .addr start, animate
start:
    ldy #344
    sty first+2
    ldy #884
    sty first+4
    ldy #344
    sty first+9
    ldy #904
    sty first+11
    ldy #328
    sty first+16
    ldy #890
    sty first+18
    ldy #324
    sty first+23
    ldy #902
    sty first+25
    lda #$81
    sta phase
    stz age
    lda #$b5
    .repeat 4, i
        sta first+7*i
    .endrepeat
    rtl
animate:
    ldy #$8030
    sty $a8
    lda $4f
    lsr
    and #3
    ora #$80
    sta first+6
    sta first+27
    lda age
    lsr
    and #3
    ora #$80
    sta first+13
    sta first+20
    lda $164b
    cmp #$48
    beq @silent
    jsl sound
@silent:
    inc age
    lda age
    cmp #128
    bcc @done
    .repeat 4, i
        stz first+7*i
    .endrepeat
    stz age
    stz phase
    stz $1084
@done:
    rtl
sound:
    lda $4f
    and #7
    bne @done
    lda #14
    jsl $0485b6
@done:
    rtl
.assert * = $03bdff, error, "Field burst size changed"
.endscope
