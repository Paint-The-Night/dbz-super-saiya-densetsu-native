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
    jsl $01f871
    jsl graphics
    ldx #0
    stx $20
    ldy #0
@front:
    lda flags,y
    and #active
    beq @next
    phy
    jsl $01f983
    ldx $20
    jsl $01fb2a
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
    jsl $01fbbc
    stz $0242
    stz $0243
@ready:
    jsl $01fa1a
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
    jsl $01fa86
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
.endscope
