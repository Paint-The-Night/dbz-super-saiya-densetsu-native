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
    jmp $f7f9
@outside:
    jmp $fb07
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
    jmp $fb42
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
