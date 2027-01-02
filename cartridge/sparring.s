; The first challenge copies Piccolo's saved hero record to a separate
; opponent slot. Later attempts update only that slot.
.segment "SPARRING"
.org $03ba3a
.a8
.i16
selectPiccolo:
    ldy #0
    lda #2
    jsl $03e490
    rtl

saveOpponent:
    rep #$20
.a16
    lda #31
    ldy #$2b00
    ldx #$0e00
    mvn #$00, #$7e
    sep #$20
.a8
    lda #0
    pha
    plb
    rtl

reviveTrainee:
    lda #$c0
    sta $0b00
    stz $0b18
    rep #$20
.a16
    lda $0b03
    bne @alive
    lda #6
    sta $0b03
@alive:
    sep #$20
.a8
    rtl

.segment "LOCAL_FLAGS"
.org $03ef1a
resetLocalFlags:
    ldx #0
    lda #0
@next:
    sta $0170,x
    inx
    cpx #16
    bcc @next
    rtl
