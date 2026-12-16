; Walker contact uses X as a byte offset into the current resident list.
; See find_walker_contact and decode_walker_event in the portable engine.
.segment "WALKER_EVENT"
.org $03f06f
.a8
.i16
resetGokuForm:
    lda #0
    jsl findActivePath
    bcs @done
    lda $0b01,y
    cmp #58
    bne @done
    lda $0c36
    bpl @reset
@done:
    rtl
@reset:
    stz $0c37
    lda #57
    sta $0b01,y
    rtl

clearPartyEffects:
    ldy #0
@next:
    rep #$20
    .a16
    lda #0
    sta $0b18,y
    sta $0b12,y
    sep #$20
    .a8
    jsl $008af1
    cpy #9*32
    bcc @next
    rtl
checkWalkerEvent:
    lda $01a1
    bpl @outside
@blocked:
    rtl
@outside:
    lda $01bc
    lsr
    bcs @blocked
    lda #0
    xba
    lda $1181,x
    sec
    sbc #48
    asl
    tax
    lda f:walkerEvents,x
    inx
    cmp #$ff
    beq @enabled
    cmp #$fe
    beq @disabled
    phx
    jsl $03aeac
    lda $0170,x
    plx
    and $11
    beq @enabled
@disabled:
    rtl
@enabled:
    lda f:walkerEvents,x
    pha
    lda $1648
    bmi @busy
    pla
    jmp $f7de
@busy:
    pla
    rtl
walkerEvents:
.assert * = $03f0e9, error, "walker event size changed"
