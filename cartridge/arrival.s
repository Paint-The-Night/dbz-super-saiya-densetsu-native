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
