; See initialize_enemies, roll_power and draw_enemy_card in engine/battle.c.
.segment "ENEMY_SETUP"
.org $01f4a2
.scope EnemySetup
.a8
.i16
flags = $0e00
kind = $0e01
position = $0e0f
count = $0ea0
group = $0ea3
stride = $20
active = $40
    jsl formation
    jsl stats
    jsl cards
    jsl opening
    jsl graphics
    ldx #0
    stx $20
    ldy #0
@front:
    lda flags,y
    and #active
    beq @next
    phy
    jsl shapePointer
    ldx $20
    jsl compose
    ply
@next:
    rep #$20
    lda $20
    clc
    adc #$100
    sta $20
    tya
    clc
    adc #stride
    tay
    sep #$20
    cpy #3*stride
    bcc @front
    ldy #3*stride
@back:
    lda flags,y
    and #active
    beq @advance
    lda kind,y
    sta $00
    rep #$20
    lda position,y
    sta $10
    sep #$20
    cpy #3*stride
    beq @left
    lda #$80
    sta $0e
    lda #12
    bra @draw
@left:
    lda #$40
    sta $0e
    lda #8
@draw:
    sta $0f
    phy
    jsl $009d2a
    ply
@advance:
    cpy #4*stride
    beq @finish
    ldy #4*stride
    bra @back
@finish:
    lda $01bc
    and #15
    bne @ready
    jsl frontShadows
    stz $0242
    stz $0243
@ready:
    jsl adjustOrigins
    rtl

.macro enemyTiles destination, source, length
    ldy #destination
    sty $2116
    ldy #$1801
    sty $4300
    ldy #source
    sty $4302
    lda #$7f
    sta $4304
    ldy #length
    sty $4305
    lda #1
    sta $420b
.endmacro
graphics:
    jsl baseTiles
    ldy #0
    sty $2116
    jsl $0090e6
    jsl baseTiles
    ldy #$5000
    sty $2116
    jsl $0090e6
    ldy #0
    jsl largeFighter
    bcc @normal
    sta $0d01
    ldy #$600
    sty $0d7a
    lda #$a0
    sta $0d75
    jsl $01c987
    lda $0d01
    sta $04
    lda #2
    sta $03
    jsl $01c8c8
    jsl $008324
    jmp .loword(positions)
@normal:
    ldx #0
    ldy #0
@list:
    lda flags,y
    and #active
    beq @store
    lda kind,y
@store:
    sta f:$7f0000,x
    inx
    jsl $008af1
    cmp #5*stride
    bcc @list
    jsl $05be54
    enemyTiles $0410,$0000,$0800
    enemyTiles $0800,$0800,$1000
    enemyTiles $5400,$1800,$1000
    jsl palettes
positions:
    ldy #0
@slot:
    tya
    .repeat 5
        lsr
    .endrepeat
    sta $10
    stz $11
    lda flags,y
    and #active
    beq @skip
    lda #0
    xba
    lda kind,y
    tax
    lda f:$01fca7,x
    asl
    tax
    phy
    lda $10
    sta $4202
    lda #18
    sta $4203
    xba
    xba
    nop
    ldy $4216
    sty $00
    ply
    txa
    clc
    adc $00
    tax
    rep #$20
    lda f:$01fc2d,x
    sta position,y
@skip:
    sep #$20
    jsl $008af1
    cpy #5*stride
    bcc @slot
    rtl
largeFighter:
    lda kind,y
    cmp #$10
    beq @yes
    cmp #$11
    beq @yes
    cmp #$4c
    beq @yes
    cmp #$4d
    beq @yes
    cmp #$4f
    beq @yes
    clc
    rtl
@yes:
    sec
    rtl
baseTiles:
    ldy #$eb84
    sty $83
    lda #8
    sta $85
    lda #$80
    sta $2115
    jsl $00c559
    jsl $00c68c
    rtl

formation:
    stz count
    lda group
    sta $4202
    lda #5
    sta $4203
    xba
    xba
    nop
    ldy $4216
    ldx $4216
    ldy #0
@slot:
    lda #0
    sta flags,y
    lda f:$02bf0b,x
    cmp #$ff
    beq @skip
    sta kind,y
    sta $0e1c,y
    lda #active
    sta flags,y
    inc count
@skip:
    inx
    rep #$20
    tya
    clc
    adc #stride
    tay
    sep #$20
    cpy #5*stride
    bcc @slot
    jsl $01b8de
    rtl

; Alternate entry fills the formation with five copies of one fighter.
cycleFighter:
    lda a:$43
    and #$10
    beq :+
:
    inc $0d31
    lda $0d31
    cmp #83
    bcc :+
    stz $0d31
:
    lda $0d31
    .repeat 5, slot
        sta kind + slot*stride
    .endrepeat
    lda #5
    sta count
    lda #active
    .repeat 5, slot
        sta flags + slot*stride
    .endrepeat
    rtl

stats:
    lda count
    lsr
    bcc @even
    ldy #0
    bra loadSlot
@even:
    ldy #stride
loadSlot:
    lda flags,y
    bne @load
    jmp .loword(nextEnemy)
@load:
    lda kind,y
    sta $4202
    lda #14
    sta $4203
    xba
    xba
    nop
    ldx $4216
    rep #$20
    lda f:$02b216,x
    sta $0e0a,y
    sta $0e03,y
    lda f:$02b21b,x
    sta $0e0c,y
    sta $0e05,y
    sep #$20
    lda f:$02b21e,x
    sta $0e0e,y
    lda f:$02b21d,x
    sta $0e17,y
    lda f:$02b215,x
    sta $0e02,y
    lda f:$02b214,x
    sta $0e1b,y
    phx
    phy
    rep #$20
    lda f:$02b218,x
    sta $00
    sep #$20
    lda f:$02b21a,x
    sta $02
    jsl $06e969
    ply
    lda #0
    sta $04
    xba
    lda $03
    and #7
    asl
    tax
    rep #$20
    lda f:$01f7f2,x
    sta $12
    sep #$20
    plx
    jsl firstRandom
    lda seed1
    lsr
    bcc @add
    rep #$20
    lda f:$02b218,x
    sec
    sbc $03
    sbc $12
    sta $0e07,y
    sep #$20
    lda f:$02b21a,x
    sbc #0
    sta $0e09,y
    bra nextEnemy
@add:
    rep #$20
    lda f:$02b218,x
    sec
    sbc $03
    clc
    adc $12
    sta $0e07,y
    sep #$20
    lda f:$02b21a,x
    adc #0
    sta $0e09,y
nextEnemy:
    rep #$20
    tya
    clc
    adc #stride
    tay
    sep #$20
    cpy #5*stride
    bcs @done
    jmp .loword(loadSlot)
@done:
    rtl
.assert * = $01f7f2, error, "enemy setup size changed"

.segment "ENEMY_DEAL"
.org $01f802
cards:
    lda $0d9b
    bpl @draw
    lda #$40
    sta $0d9b
    rtl
@draw:
    stz $01
    ldy #0
@slot:
    phy
    rep #$20
    tya
    .repeat 5
        asl
    .endrepeat
    tay
    sep #$20
    lda kind,y
    phy
    jsl $0594a1
    ply
    lda $02
    sta $0e16,y
    rep #$20
    lda $00
    sta $0e14,y
    sep #$20
    ply
    iny
    cpy #5
    bcc @slot
    rtl
.assert * = $01f83d, error, "enemy deal size changed"

.segment "ENEMY_DISPLAY"
.org $01f871

; roll_opening in engine/battle.c compares low words before high bytes.
opening:
    lda $0ea2
    and #$3f
    sta $0ea2
    lda $01ae
    bmi @done
    lda a:seed1
    and #31
    cmp #31
    bne @power
    lda $0ea2
    ora #$40
    sta $0ea2
@done:
    rtl
@power:
    jsl BattleCommands::allyAverage
    jsl BattleCommands::enemyAverage
    lda $0ea2
    and #$20
    bne @donePower
    rep #$20
    lda a:$65
    sec
    sbc a:$69
    lda a:$63
    sbc a:$67
    bcs @split
    lda #10
    bra @roll
@split:
    rep #$20
    lda a:$63
    sta $10
    sta $00
    lda a:$65
    sta $12
    sta $02
    lsr $12
    rol $10
    jsl comparePower
    bcc @divide
    lda #20
    jmp .loword(@roll)
@divide:
    lda #5
    sta $03
    sep #$20
    jsl $01c129
    stz $03
    rep #$20
    lda $00
    sta $10
    lda $02
    sta $12
    jsl comparePower
    bcc @weak
    lda #30
    bra @roll
@weak:
    lda #40
@roll:
    sep #$20
    sta $00
    jsl $0082c7
    cmp $00
    bcs @donePower
    lda $0ea2
    ora #$80
    sta $0ea2
@donePower:
    rtl
    rep #$20
comparePower:
    lda $12
    sec
    sbc a:$69
    lda $10
    sbc a:$67
    rtl

; The three central fighters use sprite lists in $7E:5000, one page each.
showSprites:
    sep #$20
    ldy #0
@slot:
    lda flags,y
    beq @next
    lda #$7e
    sta $02
    rep #$20
    tya
    asl
    asl
    asl
    clc
    adc #$5000
    sta $00
    sep #$20
    lda position,y
    sta $0c
    lda position+1,y
    sta $0a
    stz $03
    lda #0
    xba
    tya
    .repeat 5
        lsr
    .endrepeat
    tax
    inc
    asl
    sta $10
    lda f:tileBases,x
    sta $12
    cpy #0
    bne @draw
    jsl largeFighter
    bcs @draw
    inc $12
@draw:
    phy
    jsl $0085f5
    ply
@next:
    rep #$20
    tya
    clc
    adc #stride
    tay
    sep #$20
    cpy #3*stride
    bcc @slot
    jsl outerShadows
    rtl
tileBases:
    .byte $40,$80,$c0

shapePointer:
    lda kind,y
    asl
    sta $00
    stz $01
    lda #2
    sta $02
    rep #$20
    lda #$a597
    clc
    adc $00
    sta $00
    lda [$00]
    sta $00
    sep #$20
    rtl
composeLeader:
    jsl shapePointer
    ldx #0
    jsl compose
    rtl

; The two outside fighters are background tiles. Their shadows use OAM.
outerShadows:
    lda $01bc
    and #1
    bne @done
    ldy #3*stride
@slot:
    lda flags,y
    beq @next
    jsl largeFighter
    bcs @next
    lda #0
    xba
    lda kind,y
    tax
    lda f:$01fd10,x
    asl
    sta $00
    stz $01
    lda #2
    sta $02
    rep #$20
    lda #$aa94
    clc
    adc $00
    sta $00
    lda [$00]
    sta $00
    txa
    asl
    tax
    lda f:$01fd79,x
    sta $10
    sep #$20
    lda position+1,y
    clc
    adc $11
    sta $0a
    lda position,y
    clc
    adc $10
    sta $0c
    phy
    stz $03
    stz $10
    stz $12
    jsl $0085f5
    ply
@next:
    rep #$20
    tya
    clc
    adc #stride
    tay
    sep #$20
    cpy #5*stride
    bcc @slot
@done:
    rtl

adjustOrigins:
    ldy #0
@front:
    lda flags,y
    and #active
    beq @next
    lda #0
    xba
    lda kind,y
    asl
    tax
    rep #$20
    lda f:$01fd79,x
    sec
    sbc #$0200
    sta $10
    sep #$20
    lda position,y
    sec
    sbc $10
    sta position,y
    lda position+1,y
    sec
    sbc $11
    sta position+1,y
@next:
    jsl $008af1
    cpy #3*stride
    bcc @front
@outer:
    lda #0
    xba
    lda kind,y
    tax
    lda f:$01fca7,x
    asl
    sta $00
    stz $01
    rep #$20
    tya
    sec
    sbc #3*stride
    lsr
    clc
    adc $00
    tax
    lda f:$01fc87,x
    sta position,y
    tya
    clc
    adc #stride
    tay
    sep #$20
    cpy #5*stride
    bcc @outer
    rtl

palettes:
    ldx #30
    rep #$20
    lda #0
@clear:
    sta $0300,x
    dex
    dex
    bpl @clear
    sep #$20
    stz $10
    stz $11
@slot:
    lda #0
    xba
    lda $10
    asl
    asl
    tax
    lda f:$7f2802,x
    sta $02
    rep #$20
    lda f:$7f2800,x
    sta $00
    lda $10
    asl
    tax
    sep #$20
    inc $10
    lda $10
    cmp #6
    bcc @copy
    inc $0715
    rtl
@copy:
    rep #$20
    lda f:colorOffsets,x
    tax
    ldy #0
@color:
    lda [$00],y
    sta $0200,x
    iny
    iny
    inx
    inx
    cpy #32
    bcc @color
    sep #$20
    bra @slot
colorOffsets:
    .word $120,$140,$160,$40,$60

shadowRow:
    sta $10
    asl
    sta $00
    stz $01
    rep #$20
    lda #$ab20
    clc
    adc $00
    sta $03
    sep #$20
    lda #2
    sta $02
    sta $05
    ldy #0
    rep #$20
    lda [$03],y
    sta $00
    sep #$20
    lda $10
    clc
    adc #4
    asl
    sta $05
    stz $06
@tile:
    rep #$20
    lda [$00],y
    sta f:$7e4000,x
    iny
    iny
    inx
    inx
    cpy $05
    bcc @tile
    sep #$20
    rtl

; compose_enemy in engine/battle.c skips transparent cells ($ff).
.macro centerAxis dimension, result
    lda #0
    xba
    lda dimension
    lsr
    tax
    lda f:negativeOffsets,x
    sta result
    dec dimension
.endmacro
compose:
    ldy #0
    lda #0
    sta f:$7e5000,x
    inx
    rep #$20
    lda [$00],y
    sta $03
    sta $05
    iny
    iny
    sep #$20
    phx
    centerAxis $04,$08
    centerAxis $03,$07
    plx
@tile:
    lda $08
    sta f:$7e5000,x
    lda [$00],y
    cmp #$ff
    beq @skip
    sta f:$7e5001,x
    lda #$30
    sta f:$7e5002,x
    lda $07
    sta f:$7e5003,x
    inx
    inx
    inx
    inx
@skip:
    iny
    lda $07
    clc
    adc #8
    sta $07
    dec $03
    bpl @tile
    lda $05
    sta $03
    phx
    centerAxis $03,$07
    plx
    lda $08
    clc
    adc #8
    sta $08
    dec $04
    bpl @tile
    lda #$80
    sta f:$7e5000,x
    rtl
negativeOffsets:
    .repeat 9, distance
        .byte .lobyte(-8*distance)
    .endrepeat

frontShadows:
    ldy #0
@slot:
    lda flags,y
    and #active
    beq @next
    jsl largeFighter
    bcs @next
    lda #0
    xba
    lda kind,y
    tax
    lda f:$01fd10,x
    pha
    clc
    adc #4
    and #$fe
    sta $02
    stz $03
    sep #$20
    jsl $01fc00
    lda $00
    sec
    sbc $02
    tax
    sep #$20
    pla
    phy
    jsl shadowRow
    ply
@next:
    jsl $008af1
    cpy #3*stride
    bcc @slot
    rtl
.assert * = $01fc00, error, "enemy display size changed"
.endscope

; Save and restore active fighters by growth path, even after a reorder.
; See save_party_power and restore_party_power in engine/party.c.
.segment "PARTY_POWER"
.org $01fe4b
.scope PartyPower
.macro transferPower saving
    ldy #0
@slot:
    lda $0b00,y
    cmp #$c0
    bcc @next
    lda #0
    xba
    lda $0b1c,y
    sta $00
    asl
    clc
    adc $00
    tax
    rep #$20
    .if saving
        lda $0b07,y
        sta f:$7e4c00,x
        sep #$20
        lda $0b09,y
        sta f:$7e4c02,x
    .else
        lda f:$7e4c00,x
        sta $0b07,y
        sep #$20
        lda f:$7e4c02,x
        sta $0b09,y
    .endif
@next:
    jsl $008af1
    cpy #9*32
    bcc @slot
    rtl
.endmacro
save:
    transferPower 1
restore:
    transferPower 0
.assert * = $01feb1, error, "party power size changed"
.endscope
