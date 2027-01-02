; Host side of the SPC700 protocol. Port 0 carries driver commands,
; port 1 carries effects, and port 3 carries the parameter for $88.
.scope Sound
.segment "BANK04_START"
.org $04844a
.a8
.i16
stream = $73
streamBank = $75
crossedBank = $1300
option = $1302
bank = $1303
command = $1306
lastCommand = $1307
repeatDelay = $1308
queue = $1309
lastEffect = $1311
waiting = $1313
parameter = $1318
port = $2140
ready = $bbaa

refreshBank:
    php
    sep #$20
    lda bank
    bpl @done
    rep #$10
    phb
    lda #0
    pha
    plb
    lda bank
    and #$7f
    stz $1304
    stz $1305
    cmp #2
    beq @battle
    jsl loadField
    bra @loaded
@battle:
    jsl loadBattle
@loaded:
    lda bank
    and #$7f
    sta bank
    lda option
    bne @alternate
    lda #$86
    jsl request
    bra @restore
@alternate:
    lda #$87
    jsl request
@restore:
    plb
@done:
    plp
    rtl

.macro install address, number
    jsl restart
    ldx #address
    stx a:stream
    lda #number
    sta a:streamBank
    ldy #0
    sty crossedBank
    stz $4200
    jsl upload
    stz port
    stz port+1
    stz port+2
    stz port+3
    rtl
.endmacro
loadField:
    install $8000, $18
loadBattle:
    install $b8a4, $19

; Return the resident driver to the boot ROM if necessary.
restart:
    ldx #ready
    cpx port
    beq @finish
@blank:
    bit $4210
    bpl @blank
    lda #$80
    sta port
    sta port+1
@ack:
    cmp port
    bne @ack
@next:
    bit $4210
    bpl @next
    ldx #ready
@reset:
    lda #$ff
    sta port
    cpx port
    bne @reset
@finish:
    bit $4210
    bpl @finish
    rtl

; Identical requests need an intervening zero so the sound CPU
; can detect the second write. Commands and effects run independently.
dispatch:
    lda command
    beq effects
    cmp lastCommand
    bne @send
    inc repeatDelay
    lda repeatDelay
    cmp #2
    beq @zero
    cmp #4
    bne effects
@send:
    lda command
    sta port
    sta lastCommand
    cmp #$88
    beq @argument
@clear:
    stz command
    stz repeatDelay
    bra effects
@argument:
    lda parameter
    sta port+3
    bra @clear
@zero:
    lda #0
    sta port
    bra effects
effects:
    lda waiting
    bne @poll
    lda queue
    cmp lastEffect
    bne @send
    cmp #0
    beq @done
    lda #0
    sta port+1
    sta lastEffect
    inc waiting
    rtl
@send:
    sta port+1
    sta lastEffect
    inc waiting
    ldx #0
@shift:
    lda queue+1,x
    sta queue,x
    inx
    cpx #7
    bcc @shift
    stz queue,x
@done:
    rtl
@poll:
    lda lastEffect
    cmp port+1
    bne @timeout
@resume:
    stz waiting
    bra effects
@timeout:
    inc waiting
    lda waiting
    cmp #3
    bcs @resume
    rtl

request:
    php
    sep #$20
    sta command
    stz repeatDelay
    cmp #$88
    beq @argument
    plp
    rtl
@argument:
    xba
    sta parameter
    plp
    rtl

; Full queues discard the new request. A stop-all command accepted
; into a free slot also cancels the pending effects and their wait.
enqueue:
    php
    sep #$20
    rep #$10
    phx
    pha
    ldx #0
@find:
    lda queue,x
    beq @insert
    inx
    cpx #8
    bcc @find
    pla
    plx
    plp
    rtl
@insert:
    pla
    cmp #$80
    beq @reset
    sta queue,x
    plx
    plp
    rtl
@reset:
    ldx #0
@clear:
    stz queue,x
    inx
    cpx #8
    bcc @clear
    lda #$80
    sta queue
    stz waiting
    plx
    plp
    rtl

; The boot ROM echoes each byte counter. Write counter and data
; together with a 16-bit store. Each bank has one continuation
; marker before the final zero-length block transfers control.
upload:
    php
    rep #$30
    ldy #0
    lda #ready
@ready:
    cmp port
    bne @ready
    sep #$20
    lda #$cc
    bra @block
@first:
    lda [stream],y
    iny
    xba
    lda #0
    bra @write
@byte:
    xba
    lda [stream],y
    iny
    xba
@echo:
    cmp port
    bne @echo
    inc
@write:
    rep #$20
    sta port
    sep #$20
    dex
    bne @byte
@last:
    cmp port
    bne @last
@token:
    adc #3
    beq @token
@block:
    pha
    rep #$20
    lda [stream],y
    iny
    iny
    tax
    cpx #0
    bne @target
    lda crossedBank
    bne @target
    sep #$20
    inc crossedBank
    inc streamBank
    rep #$20
    ldy #$8000
    sty stream
    ldy #0
    lda [stream],y
    iny
    iny
    tax
@target:
    lda [stream],y
    iny
    iny
    sta port+2
    sep #$20
    cpx #1
    lda #0
    rol
    sta port+1
    ; Adding $7f sets overflow only for a nonempty block.
    adc #$7f
    pla
    sta port
@wait:
    cmp port
    bne @wait
    bvs @first
    plp
    rtl
.assert * = $048674, error, "sound driver size changed"
.endscope

; Return to the current map. Bit 3 selects the alternate sound bank.
; The room flag takes priority over the outdoor environment flags.
.segment "FIELD_RESOURCES"
.org $008d4e
.a8
.i16
.scope MapMusic
environment = $01e7
selectTheme:
    lda environment
    and #8
    bne @alternate
    lda #0
    bra @check
@alternate:
    lda #2
@check:
    cmp Sound::bank
    beq @room
    ora #$80
    sta Sound::bank
    jsl Sound::refreshBank
@room:
    lda $01a1
    bpl @outside
    lda environment
    lsr
    bcs @namekRoom
    lda #4
    bra @play
@namekRoom:
    lda #10
    bra @play
@outside:
    lda environment
    asl
    bcs @cave
    asl
    asl
    asl
    bcs @special
    asl
    bcs @otherBank
    asl
    asl
    bcs @kai
    asl
    bcs @namek
    lda #3
@play:
    jsl Sound::request
    rtl
@cave:
    lda #7
    bra @play
@kai:
    lda #9
    bra @play
@namek:
    lda #12
    bra @play
@otherBank:
    lda #6
    bra @play
@special:
    lda #5
    bra @play
.assert * = $008dac, error, "field music size changed"

.segment "BATTLE_DISPLAY"
.org $009037
; Inline portion of encounter setup. Event 64 takes precedence over
; the King Kai environment. All three themes use bank B.
battleTheme:
    lda #$82
    sta Sound::bank
    jsl Sound::refreshBank
    lda $1648
    bpl @location
    lda $01d8
    cmp #64
    bne @location
    lda #6
    bra @play
@location:
    lda environment
    and #2
    beq @ordinary
    lda #7
    bra @play
@ordinary:
    lda #1
@play:
    jsl Sound::request
.assert * = $009061, error, "battle music size changed"
.endscope
