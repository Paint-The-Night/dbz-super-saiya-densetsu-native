; The battle has two main actors ($1400 and $1440), plus two spare
; drawings used for guest appearances and multi-form techniques.
.a8
.i16
.scope Cast
actor = $20
action = $b7
left = $1420
right = $1460
guest = $1480
extra = $14a0
next = $ca8d
attacker = $b6b2
defender = $b6c0
refresh = $c07b

.segment "LARGE_SPRITES"
.org $05cf08
stageGohan:
    lda #9
    ldx #$1401
    bra stage
prepareTarget:
    lda $14e8
    cmp #2
    bne done
    lda action
    cmp #$60
    php
    ldx #$1401
    lda #35
    plp
    beq stage
    ldx #$1441
    lda #0
stage:
    sta guest
    ldy #1
@copy:
    lda $20,x
    sta guest,y
    inx
    iny
    cpy #8
    bcc @copy
    lda guest+2
    clc
    adc #8
    sta guest+2
    lda action
    cmp #$69
    bne :+
    bra @flip
:   cmp #$60
    bne @place
@flip:
    inc guest+3
@place:
    jsr .loword(placeGuest)
    ldy #right
    jsr refresh
done:
    lda #0
    jmp next

approach:
    jsr $d743
    bra follow
retreat:
    jsr $d6e2
follow:
    lda $14e8
    cmp #2
    bne guestReady
placeGuest:
    ldy #$ffe8
    lda action
    cmp #$60
    beq :+
    ldy #12
:   sty $00
    ldy actor
    lda $0021,y
    and #$7f
    cmp #3
    beq belowGuest
    rep #$20
    .a16
    lda $0024,y
    clc
    adc $00
    sta guest+4
    lda $0026,y
    sta guest+6
    sep #$20
    .a8
guestReady:
    rts
belowGuest:
    rep #$20
    .a16
    lda $0024,y
    sta guest+4
    lda $0026,y
    clc
    adc #12
    sta guest+6
    sep #$20
    .a8
    rts
resetSheet:
    stz $1434
    lda #0
    jmp next

; The first two bodies move out from center. Keep the other pair
; below the viewport until spreadFour brings them up to the same row.
splitFour:
    ldy actor
    lda $0020,y
    cmp extra
    beq @move
    ldx #0
@clone:
    lda $0020,y
    sta left,x
    sta right,x
    sta guest,x
    sta extra,x
    iny
    inx
    cpx #8
    bcc @clone
    stz guest+1
    stz extra+1
    ldy #256
    sty guest+6
    sty extra+6
@wait:
    rts
@move:
    dec left+4
    dec left+4
    inc right+4
    inc right+4
    lda right+4
    cmp #152
    bcs @copyRight
    ldx #$1400
    ldy #right
    jsr .loword(copyPose)
    lda left+1
    ora #$80
    sta guest+1
    bra @wait
@copyRight:
    ldx #$1440
    ldy #guest
    jsr .loword(copyPose)
    lda right+1
    ora #$80
    sta extra+1
    lda #0
    jmp next
copyPose:
    lda #5
    sta $04
@byte:
    lda $20,x
    sta $20,y
    inx
    iny
    dec $04
    bpl @byte
    rts
spreadFour:
    ldy left+6
    sty guest+6
    sty extra+6
    dec guest+4
    dec guest+4
    inc extra+4
    inc extra+4
    lda extra+4
    cmp #200
    bcc :+
    lda #0
    jmp next
:   rts
clearCopies:
    jsr $b0be
    jsr $b0f9
    lda #$80
    sta guest
    sta extra
    lda #0
    jmp next

spacePair:
    lda guest
    sta extra
    lda #$80
    sta guest+1
    sta extra+1
    ldy #128
    sty guest+4
    sty extra+4
    ldy #40
    sty guest+6
    ldy #144
    sty extra+6
    lda #0
    jmp next
stackPair:
    ldy actor
    rep #$20
    .a16
    lda $0024,y
    sta guest+4
    lda $0026,y
    sec
    sbc #64
    sta guest+6
    sep #$20
    .a8
    lda #$85
    sta guest+1
    lda #$80
    sta extra
    lda #0
    jmp next
splitPair:
    ldy actor
    lda guest
    bpl @move
    ldx #0
@clone:
    lda $0020,y
    sta guest,x
    sta extra,x
    iny
    inx
    cpx #8
    bcc @clone
    lda guest+1
    ora #$80
    sta guest+1
    sta extra+1
    lda #126
    sta guest+4
    lda #130
    sta extra+4
    ldy #95
    sty guest+6
    sty extra+6
    rts
@move:
    lda guest+4
    cmp #80
    beq @fade
    dec
    dec
    sta guest+4
    lda extra+4
    inc
    inc
    sta extra+4
    rts
@fade:
    lda #$8f
    sta $0029,y
    sta guest+9
    sta extra+9
    lda #0
    jmp next
.assert * = $05d118, error, "guest actor size changed"

.segment "WAIT_MESSAGE"
.org $05d1e1
frog:
    lda action
    cmp #$4d
    bne @continue
    lda $15f1
    bmi @jump
@continue:
    lda #1
    jmp next
@jump:
    jmp $d4e7

friezaBeam:
    phy
    lda action
    cmp #$29
    bne checkMatch
    jsr attacker
    lda $0034,y
    cmp #25
    beq checkMatch
    cmp #27
    bra checkMatch
extendedBeam:
    phy
    lda action
    cmp #$55
    beq checkMatch
    cmp #$54
    beq checkSchool
    cmp #$53
    beq checkSchool
    cmp #$3c
    beq checkSchool
    cmp #$30
    beq checkSchool
    cmp #$28
    beq checkSchool
    cmp #$24
    bne checkMatch
checkSchool:
    jsr attacker
    lda $001b,y
    cmp #6
checkMatch:
    bne noBranch

    jsr defender
    lda $0020,y
    jsr $b582
    beq noBranch
    lda $0034,y
    beq takeBranch
    cmp #1
    beq takeBranch
    cmp #4
    beq takeBranch
    cmp #10
    beq takeBranch
    cmp #26
    beq takeBranch
    cmp #27
    bne noBranch
takeBranch:
    ply
    jmp $d4e7
noBranch:
    ply
    lda #1
    jmp next

releaseAttacker:
    jsr attacker
    lda #$80
    sta $14d7
    sta $0020,y
    ora $b8
    sta $b8
    lda #0
    jmp next
swapBodies:
    jsr defender
    lda $0020,y
    pha
    jsr attacker
    pla
    sta $0020,y
    lda $0021,y
    ora #$80
    sta $0021,y
    jsr refresh
; Fall through into bodyChange in ginyu.s.
.assert * = $05d28d, error, "special branches size changed"

.segment "BODY_CHANGE"
.org $05d306
boostAura:
    lda #2
    sta $05
    jsr $dbf3
    lda $01ef
    cmp #4
    bcc @show
    inc $04
    cmp #10
    bcc @show
    inc $04
    cmp #16
    bcc @show
    inc $04
@show:
    lda $04
    sta $1540
    jsr $f85e
    jsr $e073
    jmp $dc48

; Save the old portrait and choose the last eligible party member
; with the highest current HP. See copy_fighter in encounter.c.
copyHealthiest:
    jsr attacker
    lda $0001,y
    sta $003f,y
    ldx #0
    stx $00
    rep #$20
    .a16
@scan:
    lda $0b00,x
    and #$40
    beq @next
    lda $0b01,x
    and #$ff
    cmp #97              ; Dende
    beq @next
    cmp #84              ; Cargo
    beq @next
    lda $0b03,x
    cmp $00
    bcc @next
    sta $00
    stx $02
@next:
    txa
    clc
    adc #32
    tax
    cpx #9*32
    bcc @scan
    sep #$20
    .a8
    ldx $02
    lda $0b01,x
    sta $0001,y
    sta $0020,y
    rep #$20
    .a16
    lda $0b03,x
    sta $0003,y
    lda $0b0a,x
    sta $000a,y
    ; Subtract a truncated quarter of the 24-bit battle power.
    lda $0b07,x
    sta $10
    sta $14
    sep #$20
    .a8
    lda $0b09,x
    sta $16
    .repeat 2
        lsr
        ror $11
        ror $10
    .endrepeat
    sta $12
    rep #$20
    .a16
    lda $14
    sec
    sbc $10
    sta $0007,y
    sep #$20
    .a8
    lda $16
    sbc $12
    sta $0009,y
    lda $0021,y
    ora #$80
    sta $0021,y
    jsr refresh
reloadFighter:
    jsr $b11d
    lsr
    bcc @right
    jsl $1d8583
    bra @ready
@right:
    jsl $1d859b
@ready:
    lda #0
    jmp $dd51

enterApe:
    jsr attacker
    lda $0000,y
    ora #2
    sta $0000,y
    lda $0020,y
    jsr $b594
    bra changeForm
restoreApe:
    jsr defender
    lda $0000,y
    and #$fd
    sta $0000,y
    lda $0020,y
    jsr $b5aa
changeForm:
    sta $0020,y
    sta $05
    stz $04
    cpy #$1400
    beq :+
    inc $04
:   ; Continue into the portrait command in reactions.s.
.assert * = $05d408, error, "action form size changed"
.endscope

; The script byte selects a routine by index. Keep the order in
; action_commands.h, including unused slots and the two names for
; the same rising motion.
.segment "ACTION_HANDLERS"
.org $05cafa
    .word .loword(ScriptBranch::complete)       ;   0 END_SCENE
    .word .loword(PoseTimer::wait)              ;   1 WAIT
    .word .loword(PoseTimer::Travel::forward)   ;   2 PAN_IN
    .word .loword(ChangeAppearance::pose)       ;   3 POSE
    .word .loword(ChangeAppearance::ScriptPose::start);   4 PAIR
    .word .loword(ChangeAppearance::ScriptPose::wait);   5 WAIT_PAIR
    .word .loword(ScriptBranch::idle)           ;   6 IDLE
    .word .loword(PoseTimer::Travel::backward)  ;   7 PAN_OUT
    .word .loword(ChangeAppearance::ScriptPose::fourWays);   8 BY_GRADE
    .word .loword(PoseTimer::Travel::rise)      ;   9 JUMP_UP
    .word .loword(ChangeAppearance::ScriptPose::hide);  10 HIDE
    .word .loword(Reactions::kickCamera)        ;  11 SHIFT_LAYERS
    .word .loword(ActorPosition::position)      ;  12 POSITION
    .word .loword(ScriptCamera::xBySide)        ;  13 SIDE_X
    .word .loword(ScriptCamera::pan)            ;  14 CAMERA_MODE
    .word .loword(ScriptCamera::wait)           ;  15 WAIT_CAMERA
    .word .loword(ScriptCamera::actorFlag)      ;  16 FADE_ACTOR
    .word .loword(ScriptBranch::flags)          ;  17 BY_TERRAIN
    .word .loword(ActorPosition::setY)          ;  18 SET_Y
    .word .loword(ActorPosition::setX)          ;  19 SET_X
    .word .loword(ScriptCamera::signal)         ;  20 SIGNAL_ACTOR
    .word .loword(ScriptCamera::awaitSignal)    ;  21 WAIT_SIGNAL
    .word .loword(PoseTimer::Travel::riseForward);  22 RISE_IN
    .word .loword(PoseTimer::Travel::riseBack)  ;  23 RISE_OUT
    .word .loword(ScriptCamera::range)          ;  24 CAMERA_RANGE
    .word .loword(PoseTimer::Travel::fall)      ;  25 FALL
    .word .loword(ScriptCamera::turn)           ;  26 TURN_ACTOR
    .word .loword(ActionEffects::flyer)         ;  27 SCENE_CUE
    .word .loword(ActionEffects::impact)        ;  28 IMPACT
    .word .loword(PoseTimer::Travel::groundForward);  29 RETURN_IN
    .word .loword(PoseTimer::Travel::groundBack);  30 RETURN_OUT
    .word .loword(ScriptCamera::yByScene)       ;  31 HEIGHT
    .word .loword(ScriptCamera::spin)           ;  32 SPIN_ACTOR
    .word .loword(ActionEffects::largeSpark)    ;  33 BIG_SPARK
    .word .loword(ActionEffects::spark)         ;  34 SPARK
    .word .loword(ActionEffects::burst)         ;  35 BURST
    .word .loword(ActionEffects::waitFirst)     ;  36 WAIT_EFFECT
    .word .loword(PoseTimer::Travel::riseBackFast);  37 HOP_UP
    .word .loword(PoseTimer::Travel::fallBackFast);  38 HOP_DOWN
    .word .loword(ActionEffects::start)         ;  39 BACKDROP
    .word .loword(ActionEffects::repeat)        ;  40 START_EFFECT
    .word .loword(ActionEffects::clear)         ;  41 CLEAR_EFFECT
    .word .loword(ActionEffects::fragment)      ;  42 PLAY_EFFECT
    .word .loword(ActionEffects::layers)        ;  43 LAYERS
    .word .loword(ActionEffects::display)       ;  44 DISPLAY_REGISTER
    .word .loword(Focus::start)                 ;  45 FOCUS
    .word .loword(ChangeAppearance::ScriptPose::fiveWays);  46 BY_RESULT
    .word .loword(PoseTimer::Travel::sway)      ;  47 SWAY_ACTOR
    .word .loword(PoseTimer::Travel::tremble)   ;  48 TREMBLE
    .word .loword(ChangeAppearance::ScriptPose::fighterPose);  49 POSE_FOR_FIGHTER
    .word .loword(ActionEffects::reset)         ;  50 FLASH
    .word .loword(PoseTimer::hold)              ;  51 HOLD_POSE
    .word .loword(ActionEffects::load)          ;  52 LOAD_EFFECT
    .word .loword(ActionSound::play)            ;  53 SOUND
    .word .loword(ScriptBranch::attacker)       ;  54 IF_ATTACKER
    .word .loword(ScriptBranch::skip)           ;  55 SKIP
    .word .loword(ScriptBranch::setParameter)   ;  56 SET_PASS
    .word .loword(ScriptBranch::bonus)          ;  57 IF_BONUS
    .word .loword(ScriptBranch::relative)       ;  58 JUMP
    .word .loword(ChangeAppearance::ScriptPose::sheetPose);  59 POSE_FOR_SHEET
    .word .loword(ScriptBranch::action)         ;  60 IF_ACTION
    .word .loword(Cast::copyHealthiest)         ;  61 COPY_HEALTHIEST
    .word .loword(Cast::boostAura)              ;  62 BOOST_AURA
    .word .loword(ActionEffects::effect_transfer);  63 SCROLL
    .word .loword(ActionEffects::play)          ;  64 SHOW
    .word .loword(PoseTimer::Travel::fallBackHalf);  65 FALL_SHALLOW
    .word .loword(ActorPosition::center)        ;  66 CENTER
    .word .loword(ScriptCamera::reset)          ;  67 RESET_EFFECT_TIMERS
    .word .loword(ChangeAppearance::fighter)    ;  68 FORM
    .word .loword(PoseTimer::Travel::riseRight) ;  69 RISE_DIAGONAL_ALT
    .word .loword(Cast::reloadFighter)          ;  70 RELOAD_FIGHTER
    .word .loword(Cast::swapBodies)             ;  71 SWAP_BODIES
    .word .loword(ActorPosition::centerY)       ;  72 CENTER_Y
    .word .loword(Cast::releaseAttacker)        ;  73 RELEASE_ATTACKER
    .word .loword(Cast::extendedBeam)           ;  74 IF_EXTENDED_BEAM
    .word .loword(Cast::friezaBeam)             ;  75 IF_FRIEZA_2_OR_4
    .word .loword(ScriptBranch::loop)           ;  76 LOOP
    .word .loword(Cast::frog)                   ;  77 IF_FROG
    .word .loword(changePortrait)               ;  78 PORTRAIT
    .word .loword(ScriptMessage::show)          ;  79 MESSAGE
    .word .loword(Cast::splitPair)              ;  80 SPLIT_PAIR
    .word .loword(Cast::stackPair)              ;  81 STACK_PAIR
    .word .loword(PoseTimer::Travel::reflectForward);  82 PAIR_ADVANCE
    .word .loword(ChangeAppearance::overlay)    ;  83 GUEST_POSE
    .word .loword(Cast::spacePair)              ;  84 SPACE_COPIES
    .word .loword(PoseTimer::Travel::reflectBack);  85 PAIR_RETREAT
    .word .loword(Cast::splitFour)              ;  86 SPLIT_FOUR
    .word .loword(Cast::spreadFour)             ;  87 SPREAD_COPIES
    .word .loword(Cast::clearCopies)            ;  88 CLEAR_COPIES
    .word .loword(Cast::prepareTarget)          ;  89 PREPARE_TARGET
    .word .loword(Cast::approach)               ;  90 APPROACH_TARGET
    .word .loword(Cast::retreat)                ;  91 RETREAT_TARGET
    .word .loword(Cast::resetSheet)             ;  92 RESET_FIRST_SHEET
    .word .loword(PoseTimer::Travel::fallForward);  93 FALL_IN
    .word .loword(PoseTimer::Travel::fallBack)  ;  94 FALL_OUT
    .word .loword(waitForMessage)               ;  95 WAIT_MESSAGE
    .word .loword(PoseTimer::Travel::liftGuest) ;  96 JUMP_WITH_GUEST
    .word .loword(ScriptBranch::scene)          ;  97 IF_SCENE
    .word .loword(ScriptBranch::fallen)         ;  98 MORE_ALLIES
    .word .loword(Cast::stageGohan)             ;  99 STAGE_GOHAN
    .word .loword(ScriptBranch::card)           ; 100 IF_ATTACK_NINE
    .word .loword(ScriptMessage::level)         ; 101 LEVEL_MESSAGE
    .word .loword(ScriptBranch::identity)       ; 102 IF_APE
    .word .loword(Cast::restoreApe)             ; 103 RESTORE_APE_FORM
    .word .loword(Cast::enterApe)               ; 104 ENTER_APE_FORM
    .word .loword(ActionEffects::waitSecond)    ; 105 WAIT_SECOND_EFFECT
    .word .loword(LargeSprite::load)            ; 106 LOAD_APE
    .word .loword(LargeSprite::waitReady)       ; 107 WAIT_APE
    .word .loword(LargeSprite::exit)            ; 108 EXIT_APE
    .word .loword(LargeSprite::setPose)         ; 109 APE_POSE
    .word .loword(LargeSprite::saveEffect)      ; 110 SAVE_EFFECT
    .word .loword(LargeSprite::restoreEffect)   ; 111 RESTORE_EFFECT
    .word .loword(LargeSprite::place)           ; 112 PLACE_APE
    .word .loword(LargeSprite::riseToZero)      ; 113 RISE_APE
    .word .loword(LargeSprite::hold)            ; 114 HOLD_APE
    .word .loword(LargeSprite::forward)         ; 115 APE_FORWARD
    .word .loword(LargeSprite::back)            ; 116 APE_BACK
    .word .loword(LargeSprite::setVariant)      ; 117 APE_VARIANT
    .word .loword(LargeSprite::reset)           ; 118 RESET_APE
    .word .loword(LargeSprite::riseToHeight)    ; 119 LIFT_APE
    .word .loword(LargeSprite::raiseFour)       ; 120 LIFT_APE_BACK
    .word .loword(ScriptBranch::score)          ; 121 CHECK_SCORE
    .word .loword(Charge::tick)                 ; 122 CHARGE
    .word .loword(Charge::checkKi)              ; 123 CHECK_KI
    .word .loword(PoseTimer::Travel::riseRightFixed); 124 RISE_RIGHT
    .word .loword(PoseTimer::Travel::riseLeft)  ; 125 RISE_LEFT
    .word .loword(PoseTimer::Travel::fallLeft)  ; 126 FALL_LEFT
    .word .loword(PoseTimer::Travel::right)     ; 127 CROSS_ARC
    .word .loword(PoseTimer::Travel::riseRight) ; 128 RISE_DIAGONAL
    .word .loword(PoseTimer::Travel::advanceRight); 129 ADVANCE_RIGHT
    .word .loword(Charge::setFlags)             ; 130 SCENE_FLAGS
    .word .loword(ScriptBranch::target)         ; 131 IF_TARGET_FLAG_40
    .word .loword(ScriptBranch::exchange)       ; 132 IF_EFFECT_FLAG_10
.assert * = $05cc04, error, "action directory size changed"
