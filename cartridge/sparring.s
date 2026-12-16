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

.segment "LOAD_OPPONENT"
.org $03d633
loadOpponent:
    rep #$20
.a16
    lda $0e0f
    sta $10
    lda $0e14
    sta $14
    lda $0e16
    sta $16
    lda #31
    ldy #$0e00
    ldx #$2b00
    mvn #$7e, #$00
    sep #$20
.a8
    lda #0
    pha
    plb
    ldy $10
    sty $0e0f
    stz $0e11
    ldy $14
    sty $0e14
    lda $16
    sta $0e16
    lda #1
    sta $0e1c
    rtl

.segment "GOHAN_ROSTER"
.org $03eb23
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
