; Rev 1 credits, Vegeta challenge and return to Earth.
; See src/engine/ending.c and src/field_ending.c for the portable scenes.
.segment "BANK_ZERO_TAIL"
.org $b013
.a8
.i16
.scope Ending
timer = $73
leadX = $75
guestX = $77
pass = $79
cast = $82
text = $7b
letterTime = $7d
captionState = $7f
shipPose = $75
shipY = $77
stars = $0800

.macro endingDma channel, bank, source, length, dest
    lda #1
    sta channel
    lda #$18
    sta channel+1
    ldx #source
    lda #bank
    stx channel+2
    sta channel+4
    ldx #length
    stx channel+5
    ldx #dest
    stx $2116
.endmacro
.macro endingArt bank, source, dest
    ldx #source
    lda #bank
    jsr Title::unpack
    ldx #dest
    jsr Title::uploadTitle
.endmacro
.macro endingPose id, group
    lda #id
    sta $7f0000
    lda #group
    sta $7f0001
    jsl $05be12
.endmacro

credits:
    phb
    phk
    plb
    stz $81
    jsr resetScene
    jsr loadCast
    ldx #$df39
    lda #0
    jsr Title::unpack
    endingDma $4340,$7e,$9900,$700,$2480
    jsr Title::transfer
    lda #1
    jsr $b9e0
    stz $80
    lda #$82
    sta $1303
    jsl $04844a
    ldx #0
    stx timer
    stx $89
    stx leadX
    stx pass
    stx guestX
    ldx #224
    stx $3d
    ldx #328
    stx $41
    ldx #$bd87
    jsr startCaption
    lda #8
    sta $2140
@loop:
    jsr nextFrame
    lda #$80
    bit cast
    beq @ordinary
    cpx #8000
    bcs @actors
    bra @scroll
@ordinary:
    cpx #7936
    bcc @scroll
    rep #$20
    inc $3b
    inc $3f
@scroll:
    rep #$20
    inc $3b
    inc $3b
    inc $3f
    sep #$20
@actors:
    cpx #128
    bcc @hide
    jsr leaders
    jsr guest
    jsr challenger
    jsr staff
@hide:
    jsl hideSprites
    ldx timer
    cpx #3840
    bcc @caption
    cpx #7680
    bcc @update
@caption:
    jsr caption
@update:
    jsr fade
    jsr mosaic
    bra @loop
nextFrame:
    jsr Title::vblank
    jsl forceBlank
    jsr uploadSprites
    ldy #$3c00
    jsr uploadPage
    jsr $ab00
    jsl $00828f
    jsl $048514
    ldx timer
    inx
    stx timer
    rts

; Goku and Gohan slow to a stop, then either fly on or turn to Vegeta.
leaders:
    ldx timer
    cpx #8000
    bcs @depart
    rep #$20
    .a16
    lda #112
    sec
    sbc leadX
    jsr step
    lda leadX
    cmp #112
    beq @draw
    clc
    adc $00
    sta leadX
    bra @draw
@done:
    sep #$20
    .a8
    rts
@depart:
    lda #$80
    bit cast
    beq @accelerate
    ldx #gohanHover
    jsr gohan
    ldx #gokuHover
    jmp goku
@accelerate:
    rep #$20
    .a16
    lda leadX
    sec
    sbc #112
    jsr step
    lda leadX
    cmp #256
    bcs @done
    clc
    adc $00
    sta leadX
@draw:
    sep #$20
    .a8
    ldx #gohanFlight
    jsr gohan
    ldx #gokuFlight
goku:
    stx $00
    lda #0
    sta $02
    lda #1
    bit cast
    beq @done
    lda #2
    sta $03
    lda #16
    jsr bob
    lsr
    dec
    clc
    adc #64
    sta $0a
    stz $0b
    ldx leadX
    stx $0c
    jsl $00849c
@done:
    rts
gohan:
    stx $00
    lda #0
    sta $02
    lda #2
    bit cast
    beq @done
    lda #4
    sta $03
    lda #0
    jsr bob
    dec
    dec
    clc
    adc #80
    sta $0a
    stz $0b
    rep #$20
    .a16
    lda leadX
    sec
    sbc #8
    sta $0c
    sep #$20
    .a8
    jsl $00849c
@done:
    rts

; Each supporting fighter has a 512-frame window. A missing fighter
; still occupies that interval in the roll.
guest:
    lda pass
    cmp #6
    bcs @skip
    rep #$20
    .a16
    lda timer
    cmp #512
    bcs @active
@done:
    sep #$20
    .a8
@skip:
    rts
@active:
    .a16
    and #511
    bne @move
    sep #$20
    .a8
    ldx pass
    lda guestPoses,x
    inx
    stx pass
    sta $7f0000
    lda #2
    sta $7f0001
    jsl $05be12
    ldx #$031f
    jsr palette
    ldx #0
    stx guestX
    rts
@move:
    .a16
    cmp #112
    bcs @leave
    lda #128
    sec
    sbc guestX
    jsr step
    lda guestX
    cmp #128
    beq @draw
    clc
    adc $00
    sta guestX
    bra @draw
@leave:
    lda guestX
    sec
    sbc #128
    jsr step
    lda guestX
    cmp #256
    bcs @return
    clc
    adc $00
    sta guestX
@draw:
    sep #$20
    .a8
    ldx pass
    lda guestMasks,x
    bit cast
    beq @return
    ldx #$6000
    lda #$7f
    stx $00
    sta $02
    stz $03
    lda #0
    jsr bob
    sec
    sbc #2
    clc
    adc #112
    sta $0a
    stz $0b
    ldx guestX
    stx $0c
    jsl $00849c
@return:
    sep #$20
    rts
guestMasks:
    .byte 2,4,8,16,32,64
guestPoses:
    .byte 1,10,12,11,13,0

challenger:
    lda #$80
    bit cast
    beq @done
    ldx timer
    cpx #8064
    bcc @done
    bne :+
    lda #$80
    sta $2140
:   cpx #8160
    bne :+
    ldx #$bec7
    jsr startCaption
:   bcs @pose
    txa
    lsr
    bcs @pose
    rep #$20
    inc $33
    inc $3b
    inc $3f
    sep #$20
@pose:
    ldx #vegeta
    lda #0
    stx $00
    sta $02
    lda #0
    ldx timer
    cpx #10304
    bcc @draw
    bne :+
    lda #24
    sta $2141
:   lda #2
    cpx #10400
    bcs @draw
    txa
    asl
    and #4
@draw:
    clc
    adc #70
    sta $03
    jsr bob
    lsr
    dec
    clc
    adc #72
    sta $0a
    stz $0b
    ldx #256
    stx $0c
    jsl $00849c
@done:
    rts

startCaption:
    stx text
    ldx $63
    stx letterTime
    stz captionState
    rts
staff:
    ldx timer
    cpx #7680
    bcc @pages
    bne @done
    lda #3
    sta captionState
    bra @done
@pages:
    cpx #3840
    bcc @done
    bne @select
    ldx #$f0a0
    lda #10
    stx $83
    sta $85
    jsl $00c559
@select:
    rep #$20
    .a16
    lda timer
    tax
    and #255
    bne @done
    txa
    sec
    sbc #3840
    sta $00
    lsr
    clc
    adc $00
    clc
    adc #$9000
    tax
    phb
    lda #8
    sta $00
    ldy #$3548
    lda #47
@row:
    pha
    mvn $7e0000,$7e0000
    tya
    clc
    adc #16
    tay
    pla
    dec $00
    bne @row
    plb
@done:
    sep #$20
    .a8
    rts
step:
    .a16
    lsr
    lsr
    inc
    sta $00
    lda timer
    and #3
    clc
    adc $00
    lsr
    lsr
    sta $00
    rts
bob:
    .a8
    sep #$10
    clc
    adc timer
    asl
    bpl :+
    lda #0
:   tax
    lda f:$0481fe,x
    .repeat 6
        lsr
    .endrepeat
    rep #$10
    rts
.assert * = $b340, error, "credit scene length"

; The second ending starts after the challenge battle.
homecoming:
    phb
    phk
    plb
    lda #1
    sta $81
    jsr resetScene
    jsr shipLayers
    endingArt 9,$83fa,$3000
    endingArt 9,$aa7a,$5000
    endingArt 19,$ae64,0
    endingArt 0,$eb76,$1000
    endingArt 15,$c8cf,$1100
    rep #$20
    .a16
    phb
    ldx #$f740
    ldy #$0300
    lda #31
    pha
    mvn $110000,0
    pla
    ldx #$e481
    mvn $130000,0
    ldx #$b007
    ldy #$0342
    lda #5
    mvn 0,0
    plb
    sep #$20
    .a8
    ldx #$d5d4
    lda #10
    ldy #$de84
    jsr sky
    ldx $0282
    stx $0298
    ldx #109
    stx $39
    lda #$80
    sta $1303
    jsl $04844a
    lda #14
    sta $2140
    ldx #$bfc9
    jsr startCaption
    ldx #128
    stx timer
    ldx #0
    stx shipPose
    ldx #96
    stx shipY
shipFrame:
    jsr Title::vblank
    jsl forceBlank
    jsr uploadSprites
    endingDma $4370,$7e,$3000,$800,$7400
    jsr $ae64
    jsr $ab00
    ldx timer
    inx
    stx timer
    cpx #1008
    bne @island
    ldx #30
:   jsl firstRandom
    sta stars,x
    jsl firstRandom
    sta stars+1,x
    dex
    dex
    bpl :-
    stz display
    lda #$e0
    sta $67
    lda #$14
    sta $212c
    sta $212e
    lda #3
    sta $2125
    ldx #96
    stx shipY
    ldx #$fff4
    stx $39
    ldx #$c010
    jsr startCaption
    jmp @draw
@island:
    cpx #1776
    bne @earth
    jsr resetScene
    lda #$15
    sta $212c
    ldy #$e40d
    lda #4
    ldx #$e784
    jsr island
    ldx #$7f33
    stx $0200
    lda #5
    sta $210b
    ldx #13
    stx shipY
    bra @draw
@earth:
    cpx #1904
    bne @show
    jsr resetScene
    ldx #$d3b7
    lda #10
    ldy #$de04
    jsr sky
    ldx #$fffc
    stx shipY
    ldx #$fffd
    stx $39
    ldx #0
    stx $37
    lda #3
    sta $210b
    lda #16
    sta $420c
    ldx #$c052
    jsr startCaption
@draw:
    jsr Title::vblank
@show:
    jsl $00828f
    jsr ship
    jsl hideSprites
    ldx timer
    cpx #656
    bcc @captions
    cpx #1008
    bcs @flight
    ldy $39
    cpy #$ffe4
    beq @rise
    cpx #704
    bcs :+
    txa
    lsr
    bcs :+
    iny
    iny
:   dey
    sty $39
    bra @captions
@rise:
    ldy shipY
    cpy #$fffc
    beq @captions
    dey
    dey
    sty shipY
    bra @captions
@flight:
    cpx #1776
    bcs @land
    ldy $37
    dey
    dey
    sty $37
    ldy timer
    phy
    stz timer+1
    jsr DefeatScene::streaks
    ply
    sty timer
    bra @captions
@land:
    cpx #1904
    bcc @captions
    cpx #2128
    bcs @captions
    ldy shipY
    cpy #98
    beq @lower
    iny
    sty shipY
    bra @captions
@lower:
    ldy $39
    cpy #109
    beq @park
    iny
    sty $39
    bra @captions
@park:
    ldy #96
    sty shipY
@captions:
    cpx #1776
    bcc @print
    cpx #1904
    bcc @fade
@print:
    jsr caption
@fade:
    jsr fade
    jmp shipFrame

ship:
    ldx timer
    cpx #1776
    bcc @gear
    cpx #1904
    bcs @gear
    txa
    ldx shipY
    and #3
    bne :+
    inx
    stx shipY
:   stx $0a
    ldx #$fcc1
    lda #0
    stx $00
    sta $02
    stz $03
    ldx #72
    stx $0c
    jsl $00849c
    rts
@gear:
    cpx #512
    bcc @place
    txa
    and #31
    bne @place
    cpx #720
    bcs @lift
    lda shipPose
    cmp #4
    beq @place
    bra @advance
@lift:
    cpx #1968
    bcs @lower
    lda shipPose
    cmp #8
    beq @place
@advance:
    inc
    inc
    sta shipPose
    bra @place
@lower:
    cpx #2416
    bcs @park
    lda shipPose
    cmp #4
    beq @place
    bra @retreat
@park:
    lda shipPose
    beq @place
@retreat:
    dec
    dec
    sta shipPose
@place:
    ldx #128
    stx $0c
    ldy shipPose
    ldx shipY
    sep #$20
    jsr @part
    ldx #127
    stx $0c
    ldy #12
    rep #$20
    .a16
    lda #231
    sec
    sbc $39
    tax
    sep #$20
    .a8
    cpx #160
    bcs @done
@part:
    stx $0a
    ldx shipParts,y
    lda #4
    stx $00
    sta $02
    stz $03
    jsl $00849c
@done:
    rts
shipParts:
    .word $ef91,$f093,$f195,$f293,$f395,$f487,$f4a1

endSign:
    jsl forceBlank
    ldx #0
    stx $55
    jsl hideSprites
    stz $420c
    stz $2105
    lda #17
    sta $212c
    stz $2126
    lda #255
    sta $2127
    stz $2123
    lda #$22
    sta $210b
    lda #$74
    sta $2107
    ldx #$7308
    stx $0200
    ldx #$7fff
    stx $0206
    lda #$83
    sta $2140
    endingPose 59,39
    endingDma $4340,$7f,0,$800,0
    jsr Title::transfer
    ldx #$039f
    jsr palette
    ldx #$6000
    lda #$7f
    stx $00
    sta $02
    lda #24
    sta $03
    ldx #119
    stx $0a
    ldx #128
    stx $0c
    jsl $00849c
    ldx #$f504
    lda #0
    stx $83
    sta $85
    jsl $00c559
    endingDma $4370,$7e,$9000,$800,$7400
    jsr $ae64
    ldx #0
    stx $39
    stx $37
    jsr Title::vblank
    jsr uploadSprites
    jsr $ae64
    jsr $ab00
    lda #80
:   jsr Title::vblank
    dec
    bne :-
    jsl $00828f
    lda #0
:   .repeat 5
        jsr Title::vblank
    .endrepeat
    sta $2100
    inc
    cmp #16
    bne :-
@hold:
    bra @hold
.assert * = $b702, error, "homecoming length"

; Load both flight and hovering poses and prepare the flash palette.
loadCast:
    stz $2105
    lda #$1d
    sta $212c
    sta $212e
    lda #2
    sta $210b
    lda #$54
    sta $210c
    lda #$3c
    sta $2107
    lda #$69
    sta $2109
    lda #$73
    sta $210a
    ldx #0
    jsl $05990f
    jsl $059a4a
    ldx $0280
    stx $0200
    endingPose 0,2
    endingDma $4340,$7f,0,$220,$1000
    jsr Title::transfer
    endingPose 0,0
    endingDma $4340,$7f,0,$2a0,$1200
    jsr Title::transfer
    ldx #$033f
    jsr palette
    endingPose 9,2
    endingDma $4340,$7f,0,$180,$1800
    jsr Title::transfer
    endingPose 9,0
    endingDma $4340,$7f,0,$180,$1a00
    jsr Title::transfer
    ldx #$035f
    jsr palette
    endingPose 15,0
    endingDma $4340,$7f,0,$180,$1c00
    jsr Title::transfer
    ldx #$037f
    jsr palette
    endingPose 75,0
    ldx #$039f
    jsr palette
    rep #$20
    .a16
    lda #$7fff
    ldx #30
:   sta $03a0,x
    dex
    dex
    bpl :-
    sep #$20
    .a8
    rts

resetScene:
    sep #$20
    rep #$10
    jsl $008282
    jsl forceBlank
    lda #$80
    sta display
    stz $420c
    stz $2101
    lda #$e0
    sta $67
    sta $2132
    stz $2130
    lda #$3f
    sta $2131
    ldx #$548
    stx $63
    ldx #$88
    stx $65
    ldx #0
    .repeat 4, i
        stx $35+4*i
        stx $33+4*i
    .endrepeat
    stx $55
    jsl hideSprites
    ldx #$8000
    lda #8
    jsr Title::unpack
    rep #$20
    .a16
    phb
    ldx #$a200
    ldy #$9900
    lda #1023
    mvn $7e0000,$7e0000
    ldx #$a320
    ldy #$98a0
    lda #15
    mvn $7e0000,$7e0000
    ldx #$afe1
    ldy #$0202
    lda #61
    mvn 0,0
    plb
    ldx #$7fe
    lda #$2001
:   sta $7e3000,x
    dex
    dex
    bpl :-
    sep #$20
    .a8
    ldx #$2000
    ldy #$1800
    jmp Title::uploadTitle
shipLayers:
    lda #9
    sta $2105
    lda #3
    sta $210b
    lda #2
    sta $210c
    lda #$70
    sta $2107
    lda #$74
    sta $2109
    lda #$15
    sta $212c
    rts

; A new guest's tiles take priority over the caption map for one frame.
uploadPage:
    lda #1
    sta $4370
    lda #$18
    sta $4371
    ldx #$800
    stx $4375
    ldx $89
    beq @text
    ldx #0
    stx $4372
    lda #$7f
    sta $4374
    ldx #0
    stx $2116
    stx $89
    jmp $ae64
@text:
    ldx #$3000
    stx $4372
    lda #$7e
    sta $4374
    sty $2116
    jmp $ae64
uploadSprites:
    stz $4360
    lda #4
    sta $4361
    ldx #0
    stx $55
    stx $2102
    ldx #544
    stx $4365
    ldx #$0400
    stx $4362
    lda #0
    sta $4364
    stz $4370
    lda #$22
    sta $4371
    ldx #$0200
    lda #0
    stx $4372
    sta $4374
    ldx #512
    stx $4375
    lda #0
    sta $2121
    lda #$c0
    sta $420b
    rts
island:
    phx
    pha
    rep #$20
    .a16
    ldx #$7fe
    lda #0
:   sta $7e9000,x
    dex
    dex
    bpl :-
    sep #$20
    .a8
    ldx #$9000
    lda #$7e
    stx $10
    sta $12
    lda #4
    sta $18
    pla
    jsl $048353
    plx
    jsr uploadSky
    ldx #0
    stx $39
    ldx #4
    stx $37
    ldx #104
    stx $3b
    lda #0
    pha
    clc
    adc #60
    sta $0d66
    lda #1
    sta $07b4
    jsl $01b72b
    stz $420c
    pla
    clc
    adc #3
    jsl $049259
    lda #16
    sta $420c
    rts
.assert * = $ba01, error, "ending setup length"

caption:
    ldx timer
    cpx #256
    bcc @return
    lda captionState
    beq @clock
    cmp #4
    bcs @clock
    rep #$20
    .a16
    lda $0206
    sec
    sbc #$421
    bmi :+
    sta $0206
:   sep #$20
    .a8
@clock:
    txa
    and #7
    bne @return
    lda captionState
    beq @read
    dec
    sta captionState
    bne @return
    rep #$20
    .a16
    lda $81
    and #255
    cmp #2
    beq @columns
    ldx #$500
    lda #1
:   sta $7e3000,x
    inx
    inx
    cpx #$800
    bcc :-
    bra @white
@columns:
    ldx #0
@row:
    ldy #15
    lda #1
:   sta $7e3000,x
    inx
    inx
    dey
    bpl :-
    txa
    clc
    adc #32
    tax
    cpx #$800
    bcc @row
@white:
    lda #$7fff
    sta $0206
    sep #$20
    .a8
@return:
    rts
@read:
    ldx text
    ldy letterTime
    lda a:$0000,x
    inx
    stx text
    cmp #255
    bne @glyph
    lda a:$0000,x
    beq @end
    cmp #255
    beq @page
    rep #$20
    .a16
    tya
    and #$ffc0
    clc
    adc $65
    sta letterTime
    sep #$20
    .a8
    rts
@page:
    ldy $63
    sty letterTime
    inx
    stx text
    lda #16
    sta captionState
    rts
@end:
    dex
    stx text
    lda #18
    sta captionState
    rts
; Voiced and semi-voiced syllables use an extra mark one row up.
@glyph:
    tyx
    cmp #$a0
    bcc @store
    cmp #$e8
    bcs @store
    phx
    sep #$10
    .i8
    ldx #$40
    stx $00
    ldx #$97
    cmp #$b9
    bcc @subtract
    ldx #$70
    cmp #$d2
    bcc @subtract
    ldx #$41
    stx $00
    ldx #$b5
    cmp #$d7
    bcc @subtract
    ldx #$7a
@subtract:
    stx $01
    sec
    sbc $01
    rep #$10
    .i16
    plx
    pha
    lda $00
    sta $7e2fc0,x
    lda #0
    sta $7e2fc1,x
    pla
@store:
    sta $7e3000,x
    inx
    lda #0
    sta $7e3000,x
    inx
    stx letterTime
    rts
.assert * = $baf9, error, "caption length"

fade:
    ldx timer
    lda $81
    bne @other
    cpx #16
    bcs @cast
@up:
    inc display
    rts
@cast:
    lda #$80
    bit cast
    bne @done
    cpx #8192
    bcc @done
    cpx #8207
    bcc @down
    jmp endSign
@down:
    dec display
@done:
    rts
@alternate:
    cpx #16
    bcc @up
    cpx #8192
    bcc @done
    cpx #8207
    bcc @down
    jmp returnToBattle
@other:
    cmp #1
    bne @alternate
    cpx #144
    bcc @up
    cpx #992
    bcc @done
    cpx #1007
    bcc @down
    cpx #1023
    bcc @up
    cpx #1760
    bcc @done
    cpx #1775
    bcc @down
    cpx #1791
    bcc @up
    cpx #1888
    bcc @done
    cpx #1903
    bcc @down
    cpx #1919
    bcc @up
    cpx #2912
    bcc @done
    cpx #2927
    bcc @down
    jmp endSign

mosaic:
    ldx timer
    cpx #11168
    bcc @done
    lda $80
    clc
    adc #4
    bcs returnToBattle
    sta $80
    ora #15
    sta $2106
    lda #13
    sta $212c
    stz $420c
    stz $2126
    lda #255
    sta $2127
@done:
    rts
; Discard the local subroutine return and resume the battle setup.
returnToBattle:
    pla
    pla
    lda #15
    sta display
    stz $2131
    stz $2106
    stz $420c
    stz $2126
    lda #255
    sta $2127
    stz $2123
    stz $2124
    stz $2125
    jsl forceBlank
    plb
    rtl
palette:
    .repeat 3, i
        lda $7f2800+i
        sta i
    .endrepeat
    ldy #31
:   lda [$00],y
    sta $00,x
    dex
    dey
    bpl :-
    rts
sky:
    stx $83
    sta $85
    phy
    jsl $00c559
    jsr priority
    lda #62
    sta $0d66
    lda #1
    sta $07b4
    jsl $01b72b
    lda #5
    jsl $049259
    lda #16
    sta $420c
    plx
uploadSky:
    phx
    endingDma $4370,$7e,$9000,$800,$7000
    jsr $ae64
    rep #$20
    .a16
    plx
    ldy #$0280
    lda #127
    phb
    mvn $080000,0
    plb
    lda $0280
    sta $0200
    sep #$20
    .a8
    rts
priority:
    rep #$20
    .a16
    ldx #$7fe
:   lda $7e9000,x
    ora #$1000
    sta $7e9000,x
    dex
    dex
    bpl :-
    sep #$20
    .a8
    rts
.assert * = $bc55, error, "ending helpers length"

; Descending tile IDs, right to left, beginning on the bottom row.
.macro endingRow first, count, right, height
    .repeat count, col
        .byte <(height),first-col,$31,<(right-8*col)
    .endrepeat
.endmacro
gokuHover:
    .byte 0
    endingRow $33,2,-3,25
    .repeat 6, row
        endingRow $31-3*row,3,5,17-8*row
    .endrepeat
    .byte $80
gokuFlight:
    .byte 0
    endingRow $10,7,15,1
    endingRow $09,8,23,-7
    endingRow $01,2,23,-15
    .byte $80
    ; An unused partial row follows the terminator. Its first Y is absent.
    .byte 2,$31,20
    endingRow $01,2,12,-16
    .byte $80
gohanHover:
    .byte 0
    .repeat 4, row
        endingRow $a7-2*row,2,0,8-8*row
    .endrepeat
    .byte $80
gohanFlight:
    .byte 0
    endingRow $8b,6,15,0
    endingRow $85,6,15,-8
    .byte $80
vegeta:
    .byte 0
    .repeat 6, row
        endingRow $cb-2*row,2,-3,16-8*row
    .endrepeat
    .byte $80
    .word 0,$7fff,$1fff,$1f3f
.assert * = $bd87, error, "ending layouts length"
.delmacro endingRow
.delmacro endingDma
.delmacro endingPose
.delmacro endingArt
.endscope
