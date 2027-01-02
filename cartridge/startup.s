; Japanese Rev 1, bank $00. Native entry points use an 8-bit accumulator
; and 16-bit indices after startup. External addresses are still in ROM.
.setcpu "65816"
.smart
.segment "CODE"
.org $8000

scene = $24
interrupts = $28
display = $29
seed1 = $2f
seed2 = $31
nmiBusy = $57

reset:
    sei
    cld
    clc
    xce
    sep #$20
    lda #0
    xba
    lda #0
    sta $4200
    jsl forceBlank
    rep #$10
    ldx #$0fff
    txs
    rep #$20
    ldx #$1ffe
    lda #0
@clearLow:
    sta $00,x
    dex
    dex
    bpl @clearLow
    sep #$20
    rep #$20
    ldx #$01de
    lda #0
@clearBuffers:
    sta $7e3800,x
    sta $7e29a0,x
    sta $7e3a00,x
    sta $7e2b00,x
    dex
    dex
    bpl @clearBuffers
    sep #$20
    stz $00
    stz $01
    ldy #$2000
    sty $02
    ldy #$5000
    sty $2116
    jsl fillVram
    lda #2
    sta $01d0
    stz $0d59
    stz $121f
    jsl dealHand
    lda #$87
    sta scene
    jsr resetHardware
    ldy #$70
    sty $01aa
    sty $01ac
    lda #7
    sta $073a
    ldy #$8000
    sty $0738
    ldy #$80ff
    sty $1610
    sty $1620
    sty $1630
    lda #$80
    sta $1303
    jsl $04844a
    jsl $03e70e
    jsr $9d97
    pha
    jsr resetHardware
    pla
    cmp #$ff
    bne main
    lda #$8e
    sta scene
    bra main

main:
    jsl disableNmi
    jsl forceBlank
    lda #3
    sta $25
    jsr writeScroll
    stz $55
    jsl hideSprites
    stz $0800
    jsl $008b28
    jsl enableNmi
@wait:
    jsl firstRandom
    jsl secondRandom
    jsl secondRandom
    lda scene
    bpl @wait
    jsl disableNmi
@vblank:
    lda $4212
    and #$80
    beq @vblank
    bne main

.macro saveContext
    rep #$20
    pha
    phx
    phy
    phd
    phb
.endmacro
.macro restoreContext
    plb
    pld
    ply
    plx
    pla
    sep #$20
    plp
    rti
.endmacro

nmi:
    php
    bit $4210
    saveContext
    lda #0
    pha
    pld
    sep #$20
    pha
    plb
    jsl showDisplay
    lda $25
    cmp #4
    bne @check
    lda $b3
    sta $212c
    lda $ae
    sta $2101
@check:
    lda nmiBusy
    bne @nested
    inc nmiBusy
    jsl uploadFrame
    jsr writeScroll
    jsr readControllers
    lda $4210
    lda #0
    sta $55
    sta $56
    jsl $009736
    jsl hideSprites
    jsl $048514
    rep #$20
    inc $4f
    inc $51
    stz nmiBusy
    restoreContext
@nested:
    rep #$20
    restoreContext

irq:
    php
    saveContext
    sep #$20
    jsl $00fce2
    rep #$20
    restoreContext

resetHardware:
    lda #$8f
    sta $2100
    sta display
    stz $420b
    stz $420c
    lda #0
    xba
    lda #0
    .repeat 3, i
        sta $2101+i
    .endrepeat
    .repeat 8, i
        sta $2105+i
    .endrepeat
    ; Both bytes go to the same scroll or Mode 7 latch.
    .repeat 8, i
        sta $210d+i
        sta $210d+i
    .endrepeat
    lda #$80
    sta $2115
    lda #0
    sta $2116
    sta $2117
    sta $211a
    .repeat 6, i
        sta $211b+i
        sta $211b+i
    .endrepeat
    sta $2121
    .repeat 13, i
        sta $2123+i
    .endrepeat
    lda #$30
    sta $2130
    sta $2131
    lda #$e0
    sta $2132
    lda #0
    sta $2133
    sta $4200
    lda #$ff
    sta $4201
    lda #0
    .repeat 9, i
        sta $4202+i
    .endrepeat
    .repeat 4, i
        sta $2140+i
    .endrepeat
    lda $4210
    rts

enableNmi:
    lda #0
    xba
    lda interrupts
    ora #$81
    sta interrupts
    sta $4200
    rtl
disableNmi:
    lda #0
    xba
    lda interrupts
    and #$0e
    sta interrupts
    sta $4200
    rtl
showDisplay:
    lda display
    and #$7f
    sta display
    sta $2100
    rtl
forceBlank:
    lda display
    ora #$80
    sta display
    sta $2100
    rtl

; See next_random in src/engine/random.c.
.macro advance seed
    rep #$20
    lda seed
    asl
    asl
    clc
    adc seed
    clc
    adc #17
    sta seed
    sep #$20
    rtl
.endmacro
firstRandom:
    advance seed1
secondRandom:
    advance seed2
percent:
    jsl firstRandom
    lda seed1
    and #$7f
    cmp #101
    bcs percent
    rtl

readControllers:
    lda $4212
    lsr
    bcs readControllers
    rep #$20
    .repeat 2, i
        lda $4218+2*i
        sta $43+2*i
        tax
        eor $4b+2*i
        and $43+2*i
        sta $47+2*i
        stx $4b+2*i
    .endrepeat
    sep #$20
    rts

.macro scroll shadow, port
    lda shadow
    sta port
    lda shadow+1
    sta port
.endmacro
writeScroll:
    scroll $33, $210f
    scroll $35, $2110
    scroll $37, $210d
    scroll $39, $210e
    rts

.assert * = $8324, error, "startup size changed"
uploadFrame:
    lda $ba
    bmi @sprites
    stz $420c
@sprites:
    stz $2102
    stz $2103
    ldx #$0400
    stx $4310
    ldx #$0400
    stx $4312
    stz $4314
    ldx #$0220
    stx $4315
    lda #2
    sta $420b
    lda $0715
    beq @tiles
    ldy #$2200
    sty $4300
    stz $2121
    ldy #$0200
    sty $4302
    stz $4304
    ldy #$0200
    sty $4305
    lda #1
    sta $420b
    stz $0715
@tiles:
    ldx #0
@next:
    lda $0800,x
    bpl @done
    sta $2115
    stz $0800,x
    rep #$20
    lda $0801,x
    sta $2116
    lda #$1801
    sta $4320
    lda $0803,x
    sta $4322
    lda $0805,x
    sta $4324
    sep #$20
    lda $0807,x
    sta $4326
    lda #4
    sta $420b
    .repeat 8
        inx
    .endrepeat
    bra @next
@done:
    ldx #0
    stx $070f
    stx $0711
    stx $0713
    lda $62
    sta $420c
    rep #$20
    lda $a8
    sta $2102
    stz $a8
    sep #$20
    rtl
.assert * = $83cc, error, "frame upload size changed"

.include "display.s"
.include "title.s"
.include "ending.s"
.include "chase.s"
.include "graphics.s"

.segment "HEADER"
.org $ffc0
    .byte "SFX DRAGONBALLZ1     "
    .byte $20, $02         ; Slow LoROM with battery-backed RAM
    .byte 10, 3            ; 1 MiB cartridge and 8 KiB RAM
    .byte 0, $b2, 1        ; Japan, publisher, revision
    .word $ffff, 0         ; complement and checksum filled by the builder
    .repeat 5
        .word $ffff
    .endrepeat
    .word nmi, $ffff, irq
    .repeat 6
        .word $ffff
    .endrepeat
    .word reset, $ffff

.include "player.s"
.include "camera.s"
.include "effect_sprites.s"
.include "hand.s"
.include "battle_commands.s"
.include "enemy_setup.s"
.include "menu.s"
.include "status.s"
.include "radar.s"
.include "recovery.s"
.include "porunga.s"
.include "text.s"

.include "training.s"
.include "debug.s"
.include "ape.s"
.include "population.s"
.include "field_events.s"
.include "namek_scenes.s"
.include "walker_event.s"
.include "room_entry.s"
.include "raditz.s"
.include "techniques.s"
.include "reactions.s"
.include "battle_effects.s"
.include "chapters.s"
.include "sparring.s"
.include "battle_entry.s"
.include "arrival.s"
.include "ginyu.s"
.include "action_cast.s"
.include "save.s"
.include "card_offer.s"
.include "namek.s"
.include "flight_plane.s"
.include "sound.s"
.include "flight_scenes.s"
.include "scene_setup.s"
; Append to the packed segments opened by hand.s and sound.s.
.include "field_load.s"
