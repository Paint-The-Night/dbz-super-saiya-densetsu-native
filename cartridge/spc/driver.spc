; SPC700 driver shared by both sound banks. Addresses here refer to
; sound RAM. The C packer supplies the tables at $1489 and $1920.
; Direct-page operands are unmarked. ! forces a 16-bit address.
; Bank parameters are directory (page), effects and reserved.

instruments = directory + 1
levels = (directory + 2) * 256
velocity = levels + 8
effects_hi = effects + 1
protected1 = reserved + 1
protected2 = reserved + 2
protected3 = reserved + 3
protected4 = reserved + 4
idleLo = <idleOrder
idleHi = >idleOrder
orderLo = $1920 - 2
orderHi = orderLo + 1
; Doubling the control byte wraps in the eight-bit accumulator.
handlerLo = commands - $c0
handlerHi = handlerLo + 1
lengthBase = lengths - $60
skipBase = lengthBase - $80
panCurve = $1489
nextPan = panCurve + 1
echoTaps = $149e
registerBase = $14be - 1
shadowBase = $14c8 - 1
frequencyLo = $14d2
frequencyHi = frequencyLo + 1
nextFrequencyLo = frequencyLo + 2
nextFrequencyHi = frequencyHi + 2

control = $00f1
dspAddress = $00f2
dspData = $00f3
port0 = $00f4
port1 = $00f5
port2 = $00f6
port3 = $00f7
timerPeriod = $00fa
timerCount = $00fd
duration = $0200
gate = $0201
velocityLevel = $0220
instrument = $0221
tuningLo = $0240
tuningHi = $0241
returnLo = $0260
returnHi = $0261
patternLo = $0280
patternHi = $0281
envelopeLength = $02d0
envelopeDelay = $02d1
envelopeDirection = $02f0
envelopeRange = $02f1
vibratoPhase = $0310
vibratoRate = $0311
vibratoDelay = $0330
vibratoRamp = $0331
vibratoStep = $0350
tremoloPhase = $0370
tremoloRate = $0371
tremoloDelay = $0390
voiceTranspose = $03b0
volume = $03d1
panLo = $0430
panHi = $0431
panTarget = $0470
polarity = $0471
pitchLo = $0490
pitchHi = $0491
slideLo = $04b0
slideHi = $04b1
slideTarget = $04d0
detune = $04d1
remaining = $04f0
sounding = $04f1
repeats = $0510
volumeTicks = $0530
panTicks = $0531
slideTicks = $0550
slideDelay = $0551
vibratoAge = $0570
vibratoAmount = $0571
tremoloAge = $0590
tremoloAmount = $0591
gateOverride = $05c0
trackBase = $05e0
effectMask = $05e1
loopCount = $05e2
fadeState = $0602
fadeClock = $0604
effectId = $0605
adjustmentLo = $060d
adjustmentHi = $060e
rawPitchLo = $060f
rawPitchHi = $0610
effectPitchLo = $061f
effectPitchHi = $0620
mono = $062f
masterLeft = $0630
masterRight = $0631
balance = $0632
savedVolume = $0633
activeKeys = $0634
phraseIndex = $0635
selection = $0636
deferred = $0637
streamLo = $30
streamHi = $31
orderPtr = $50
orderRepeat = $52
track = $54
keyOnMask = $55
keyOffMask = $56
voiceBit = $57
dspFlags = $58
noiseMask = $59
echoMask = $5a
echoWait = $5c
echoDelay = $5d
feedback = $5e
effectNoiseMask = $5f
transposeAll = $60
fraction = $61
tempo = $63
tempoTicks = $64
masterVolume = $69
fadeTicks = $6a
fadeTarget = $6b
fadeDelta = $6c
dirtyVolume = $6e
percussionBase = $6f
echoLeft = $70
echoRight = $72
echoTicks = $78
musicNoiseMask = $7c
effectRate = $7d
panStepLo = $0450
panStepHi = $0451
volumeStepLo = $03f0
volumeStepHi = $03f1
mutedVoices = $1a
fastForward = $1b
fadeRate = $0603
elapsedTicks = $7e
effectClock = $7f
effectStreamLo = $0040
effectStreamHi = $0041
vibratoTarget = $0351

.org $0800

; Power on. Clear working RAM, then initialize both groups of eight voices.
initialize:
    clrp
    mov x, #$cf
    mov sp, x
    mov a, #$00
    mov y, #$00
clearVoicePages:
    mov !$0200+y, a
    mov !$0300+y, a
    mov !$0400+y, a
    mov !$0500+y, a
    mov !$0600+y, a
    mov !$0700+y, a
    dec y
    bne clearVoicePages
    mov a, #$00
    mov x, #$00
clearDirectPage:
    mov (x)+, a
    cmp x, #$e0
    bne clearDirectPage
    mov a, #$00
    mov !trackBase, a
    mov !effectMask, a
    mov !fadeState, a
    mov !deferred, a
    mov y, #$07
resetEffects:
    mov !effectId+y, a
    dec y
    bpl resetEffects
    mov a, #$29
    mov effectRate, a
    mov a, #$01
    mov x, #$1e
resetDurations:
    mov !remaining+x, a
    dec x
    dec x
    bpl resetDurations
    mov a, #$0a
    mov !fadeRate, a
    mov a, #$40
    mov !balance, a
    mov x, #$1e
centerVoices:
    mov a, #$0a
    mov !panHi+x, a
    mov a, #$00
    mov !panLo+x, a
    dec x
    dec x
    bpl centerVoices
    mov a, #$00
    call !setEchoDelay
    set1 dspFlags.5
    mov a, #$60
    mov y, #$0c
    call !writeDSP
    mov y, #$1c
    call !writeDSP
    mov a, #directory
    mov y, #$5d
    call !writeDSP
    mov a, #$f0
    mov !control, a
    mov a, #$10
    mov !timerPeriod, a
    mov tempo, a
    mov a, #$01
    mov !control, a
    mov $7b, #$01
    mov $00, #$01

; Service the host and flush the DSP shadow registers in hardware order.
poll:
    call !effectCommand
    mov a, fastForward
    bne runNotes
    mov y, #$0a
flushNext:
    cmp y, #$05
    beq checkEchoDelay
    bcs writeShadow
    cmp echoWait, echoDelay
    bne skipShadow
checkEchoDelay:
    bbs echoWait.7, skipShadow
writeShadow:
    mov a, !registerBase+y
    mov !dspAddress, a
    mov a, !shadowBase+y
    mov x, a
    mov a, (x)
    mov !dspData, a
skipShadow:
    dbnz y, flushNext
    mov keyOnMask, y
    mov keyOffMask, y
    mov a, $18
    eor a, $19
    lsr a
    lsr a
    notc
    ror $18
    ror $19

; Accumulate elapsed timer ticks independently for the two voice groups.
waitTimer:
    mov y, !timerCount
    beq waitTimer
    push y
    mov elapsedTicks, y
    mov a, #$20
    mul ya
    clrc
    adc a, $53
    mov $53, a
    bcc tickSequence
    cmp echoWait, echoDelay
    beq tickSequence
    inc echoWait
tickSequence:
    mov a, tempo
    pop y
    mul ya
    clrc
    adc a, fraction
    mov fraction, a
    bcc tickEffects
runNotes:
    mov a, #$00
    mov !trackBase, a
    call !processCommand
    mov x, #$00
    call !exchangePort
    bra poll
tickEffects:
    mov a, effectRate
    mov y, elapsedTicks
    mul ya
    clrc
    adc a, effectClock
    mov effectClock, a
    bcc updateFade
    mov a, #$10
    mov !trackBase, a
    mov a, masterVolume
    push a
    mov masterVolume, #$e6
    call !processCommand
    pop a
    mov masterVolume, a
    call !effectCommand
    call !pitchControl
    jmp !poll
updateFade:
    mov a, !fadeState
    beq checkQuery
    mov a, !fadeRate
    mov y, elapsedTicks
    mul ya
    clrc
    adc a, !fadeClock
    mov !fadeClock, a
    bcc checkQuery
    call !stepFade
checkQuery:
    mov a, !port0
    cmp a, #$f0
    bcc scanVoiceGroups
    call !hostQuery
scanVoiceGroups:
    mov x, #$00
    mov !trackBase, x
firstMask:
    mov voiceBit, #$01
; Rev 1 branches to the very next instruction here. Keep both paths.
checkTrack:
    mov a, streamHi+x
    beq nextTrack
nextTrack:
    inc x
    inc x
    asl voiceBit
    bne checkTrack
    mov a, #$10
    mov !trackBase, a
    cmp x, #$20
    bne firstMask
    mov a, #$00
    mov !trackBase, a
    jmp !poll

; Read until two port samples agree. Return the previous acknowledgement.
exchangePort:
    mov a, $7b
    bne checkBootFlag
acknowledge:
    mov a, $04+x
    mov !port0+x, a
samplePort:
    mov a, !port0+x
    cmp a, !port0+x
    bne samplePort
    mov $00+x, a
    ret
checkBootFlag:
    cmp x, #$00
    bne acknowledge
    mov a, !port0
    beq reportState
    mov $7b, #$00
    bra acknowledge
reportState:
    mov a, $04
    mov !port0, a
    mov a, #$80
    mov $00, a
portDone:
    ret

; Prepare a voice. Preserve channels temporarily claimed by an effect.
keyOn:
    cmp y, #$ca
    bcc checkTie
    call !setInstrument
    mov y, #$a4
checkTie:
    cmp y, #$c8
    bcs portDone
    mov a, mutedVoices
    and a, voiceBit
    bne portDone
    mov a, y
    and a, #$7f
    clrc
    adc a, transposeAll
    clrc
    adc a, !voiceTranspose+x
    mov !pitchHi+x, a
    mov a, !detune+x
    mov !pitchLo+x, a
    mov a, !vibratoRamp+x
    lsr a
    mov a, #$00
    ror a
    mov !vibratoPhase+x, a
    mov a, #$00
    mov !vibratoAge+x, a
    mov !$0100+x, a
    mov !tremoloPhase+x, a
    mov !tremoloAge+x, a
    push a
    mov a, !trackBase
    bne allowKey
    mov a, voiceBit
    and a, !effectMask
    beq allowKey
    pop a
    bra checkPitchEnvelope
allowKey:
    pop a
    or dirtyVolume, voiceBit
    or keyOnMask, voiceBit
    mov a, voiceBit
    or a, !activeKeys
    mov !activeKeys, a
checkPitchEnvelope:
    mov a, !envelopeLength+x
    mov !slideTicks+x, a
    beq pushPitch
    mov a, !envelopeDelay+x
    mov !slideDelay+x, a
    mov a, !envelopeDirection+x
    bne raisePitch
    mov a, !pitchHi+x
    setc
    sbc a, !envelopeRange+x
    mov !pitchHi+x, a
raisePitch:
    mov a, !envelopeRange+x
    clrc
    adc a, !pitchHi+x
    call !applyFineTune
pushPitch:
    call !loadPitch

; Interpolate the pitch table, shift for octave, then apply the sample tuning.
convertPitch:
    mov y, #$00
    call !readCoarsePitch
    setc
    sbc a, #$34
    bcs choosePair
    call !readCoarsePitch
    setc
    sbc a, #$13
    bcs scalePitch
    dec y
    asl a
choosePair:
    cmp x, #$10
    bpl adjustEffectPitch
    addw ya, $10
    movw $10, ya
    bra scalePitch
adjustEffectPitch:
    addw ya, $1c
    movw $1c, ya
scalePitch:
    push x
    call !readCoarsePitch
    asl a
    mov y, #$00
    mov x, #$18
    div ya, x
    mov x, a
    mov a, !frequencyHi+y
    mov $15, a
    mov a, !frequencyLo+y
    mov $14, a
    mov a, !nextFrequencyHi+y
    push a
    mov a, !nextFrequencyLo+y
    pop y
    subw ya, $14
    push a
    mov a, track
    cmp a, #$10
    pop a
    bpl effectFraction
    mov y, $10
    bra interpolateOctave
effectFraction:
    mov y, $1c
interpolateOctave:
    mul ya
    mov a, y
    mov y, #$00
    addw ya, $14
    mov $15, y
    asl a
    rol $15
    mov $14, a
    bra checkOctave
downOctave:
    lsr $15
    ror a
    inc x
checkOctave:
    cmp x, #$06
    bne downOctave
    mov $14, a
    pop x
    mov a, !tuningLo+x
    mov y, $15
    mul ya
    movw $16, ya
    mov a, !tuningLo+x
    mov y, $14
    mul ya
    push y
    mov a, !tuningHi+x
    mov y, $14
    mul ya
    addw ya, $16
    movw $16, ya
    mov a, !tuningHi+x
    mov y, $15
    mul ya
    mov y, a
    pop a
    addw ya, $16
    movw $16, ya
    mov !rawPitchLo+x, a
    mov a, y
    mov !rawPitchHi+x, a
    mov a, x
    xcn a
    lsr a
    or a, #$02
    mov y, a
    and a, #$70
    mov a, $16
    call !writeVoice
    inc y
    mov a, $17
    call !writeVoice
    ret
readCoarsePitch:
    cmp x, #$10
    bpl readEffectPitch
    mov a, $11
    ret
readEffectPitch:
    mov a, $1d
    ret

; Only the current owner may write a voice register. Global writes enter at writeDSP.
writeVoice:
    push a
    mov a, voiceBit
    and a, mutedVoices
    bne blockedVoice
    mov a, !trackBase
    bne writeSelected
    mov a, voiceBit
    and a, !effectMask
    bne blockedVoice
writeSelected:
    pop a
writeDSP:
    mov !dspAddress, y
    mov !dspData, a
    ret
blockedVoice:
    pop a
    ret

; Read a little-endian pointer and advance to the next order.
readOrder:
    mov y, #$00
    mov a, [orderPtr]+y
    incw orderPtr
    push a
    mov a, [orderPtr]+y
    incw orderPtr
    mov y, a
    pop a
    ret
uploadBank:
    call !receive
    mov $08, a
    mov $7b, #$01
    push a
    mov a, #directory
    mov y, #$5d
    call !writeDSP
    pop a

; Reset the eight sequence counters and select a new order list.
selectOrder:
    push a
    mov y, #$0e
resetTicks:
    mov a, #$01
    mov !remaining+y, a
    dec a
    mov !sounding+y, a
    dec y
    dec y
    bpl resetTicks
    pop a
    mov y, a
    and a, #$40
    mov !deferred, a
    mov a, y
    and a, #$3f
    mov $04, a
    mov !selection, a
    cmp a, #$80
    bne lookupOrder
    mov a, #idleLo
    mov y, #idleHi
    bra beginOrder
lookupOrder:
    asl a
    mov x, a
    mov a, !orderHi+x
    mov y, a
    mov a, !orderLo+x
beginOrder:
    movw orderPtr, ya
    mov $0c, #$02
    mov a, #$00
    mov !fadeState, a
    mov musicNoiseMask, a
    mov !phraseIndex, a
    mov a, #$40
    mov !balance, a
silenceVoices:
    mov a, mutedVoices
    or a, !effectMask
    eor a, #$ff
    tset1 !$0056
    ret
resetChannels:
    mov x, #$00
    mov voiceBit, #$01
resetChannel:
    mov a, #$ff
    mov !volume+x, a
    mov a, #$0a
    call !setPan
    mov !instrument+x, a
    mov !detune+x, a
    mov !voiceTranspose+x, a
    mov !envelopeLength+x, a
    mov !gateOverride+x, a
    mov !vibratoAmount+x, a
    mov !tremoloAmount+x, a
    inc x
    inc x
    asl voiceBit
    bne resetChannel
    mov fadeTicks, a
    mov echoTicks, a
    mov tempoTicks, a
    mov transposeAll, a
    mov orderRepeat, a
    mov percussionBase, a
    mov masterVolume, #$c0
    mov tempo, #$20
    mov a, #$20
    mov !masterRight, a
    mov a, #$00
    mov !masterLeft, a
    ret

; Handle host commands before advancing the active phrase.
processCommand:
    mov a, !trackBase
    beq checkDeferredStart
    jmp !processSequence
checkDeferredStart:
    mov a, !deferred
    beq readCommand
    mov a, #$02
    mov !fadeState, a
    mov a, !savedVolume
    beq readCommand
    mov a, #$00
    mov !deferred, a
    jmp !fadeIn
readCommand:
    mov y, $08
    mov a, $00
    mov $08, a
    bne checkTransfer
    jmp !processSequence
checkTransfer:
    cmp a, #$ff
    bne checkPause
    jmp !uploadBank
checkPause:
    cmp a, #$81
    bne checkResume
    mov a, masterVolume
    mov !savedVolume, a
    mov a, #$02
    mov !fadeState, a
    jmp !silenceVoices
checkResume:
    cmp a, #$82
    bne checkFadeOut
    mov a, !fadeState
    beq processSequence
    mov a, !savedVolume
    mov masterVolume, a
    mov a, #$00
    mov fadeTicks, a
    mov !fadeState, a
    bra processSequence
checkFadeOut:
    cmp a, #$84
    bne checkMono
    mov a, !fadeState
    bne continueAfterFade
    jmp !fadeOut
continueAfterFade:
    bra processSequence
checkMono:
    cmp a, #$87
    bne checkStereo
    mov a, #$01
    mov !mono, a
    bra processSequence
checkStereo:
    cmp a, #$86
    bne checkBalance
    mov a, #$00
    mov !mono, a
    bra processSequence
checkBalance:
    cmp a, #$88
    bne checkFade
    call !setBalance
    bra processSequence
checkFade:
    cmp a, #$83
    bne checkRestore
    mov a, !fadeState
    bne checkFadeState
    jmp !fadeOut
checkFadeState:
    cmp a, #$02
    bne continueAfterPause
    jmp !silenceVoices
continueAfterPause:
    bra processSequence
checkRestore:
    cmp a, #$85
    bne checkStatus
    mov a, !fadeState
    cmp a, #$01
    beq restoreVolume
    cmp a, #$02
    bne continueAfterRestore
restoreVolume:
    jmp !fadeIn
continueAfterRestore:
    bra processSequence
checkStatus:
    cmp a, #$f0
    bcc checkSelection
    call !hostQuery
    bra processSequence
checkSelection:
    cmp y, $00
    beq processSequence
    jmp !selectOrder
processSequence:
    mov a, $0c
    bne waitStart
    jmp !scheduleVoices
waitStart:
    dec $0c
    beq nextPhrase
    jmp !resetChannels
nextPhrase:
    call !readOrder
    bne loadPhrase
    mov y, a
    bne testMute
    mov a, #$80
    mov $04, a
    mov !port0, a
    mov a, #$f1
    mov orderPtr, a
    mov a, #$18
    mov $51, a
    call !readOrder
    push a
    mov a, #$80
    mov !phraseIndex, a
    pop a
    bra loadPhrase
    jmp !selectOrder
testMute:
    cmp a, #$80
    beq setMute
    cmp a, #$81
    bne repeatOrder
    mov a, #$00
setMute:
    mov fastForward, a
    bra nextPhrase
repeatOrder:
    dec orderRepeat
    bpl orderTarget
    mov orderRepeat, a
    push a
    mov a, !phraseIndex
    inc a
    mov !phraseIndex, a
    pop a
orderTarget:
    call !readOrder
    mov x, orderRepeat
    beq nextPhrase
    movw orderPtr, ya
    bra nextPhrase

; Install eight stream pointers and prime the per-channel timers.
loadPhrase:
    movw $16, ya
    mov y, #$0f
copyPointers:
    mov a, [$16]+y
    mov !$0030+y, a
    dec y
    bpl copyPointers
    mov x, !trackBase
    mov voiceBit, #$01
primeTrack:
    mov a, streamHi+x
    beq checkTrackIndex
    mov a, !instrument+x
    bne checkTrackIndex
    mov a, #$00
    call !setInstrument
checkTrackIndex:
    cmp x, #$0a
    bpl nextPrime
    mov a, #$00
    mov !repeats+x, a
    mov !volumeTicks+x, a
    mov !panTicks+x, a
    inc a
    mov !remaining+x, a
nextPrime:
    inc x
    inc x
    asl voiceBit
    bne primeTrack
scheduleVoices:
    mov dirtyVolume, #$00
    mov x, !trackBase
    mov voiceBit, #$01

; X indexes pairs of bytes. The second group of streams starts at offset 16.
scheduleTrack:
    mov track, x
    mov a, streamHi+x
    bne countDown
    jmp !advanceTrack
countDown:
    push a
    mov a, !remaining+x
    dec a
    mov !remaining+x, a
    pop a
    bne sustain
fetchEvent:
    call !readEvent
    bne parseEvent
    mov a, !trackBase
    beq phraseEnd
    call !effectEnd
    bra advanceTrack
phraseEnd:
    mov a, !repeats+x
    bne returnFromPattern
    jmp !nextPhrase
returnFromPattern:
    call !returnPattern
    push a
    mov a, !repeats+x
    dec a
    mov !repeats+x, a
    pop a
    bne fetchEvent
    mov a, !returnLo+x
    mov streamLo+x, a
    mov a, !returnHi+x
    mov streamHi+x, a
    bra fetchEvent
parseEvent:
    bmi testCommand
    mov !duration+x, a
    call !readEvent
    bmi testCommand
    push a
    xcn a
    and a, #$07
    mov y, a
    mov a, !levels+y
    mov !gate+x, a
    pop a
    and a, #$0f
    mov y, a
    mov a, !velocity+y
    mov !velocityLevel+x, a
    call !readEvent
testCommand:
    cmp a, #$e0
    bcc testGate
    call !dispatch
    bra fetchEvent
testGate:
    mov a, !gateOverride+x
    or a, fastForward
    bne setDuration
    mov a, y
    call !keyOn
setDuration:
    mov a, !duration+x
    mov !remaining+x, a
    mov y, a
    mov a, !gate+x
    mul ya
    mov a, y
    bne setGate
    inc a
setGate:
    mov !sounding+x, a
    bra updateSlide
sustain:
    mov a, fastForward
    bne advanceTrack
    call !timedRelease
updateSlide:
    call !lookAhead
advanceTrack:
    inc x
    inc x
    asl voiceBit
    beq stepTempo
    jmp !scheduleTrack

; Update shared tempo, echo and volume ramps once per tick.
stepTempo:
    mov a, tempoTicks
    beq stepEcho
    mov a, !masterLeft
    mov y, !masterRight
    addw ya, $62
    dbnz tempoTicks, saveMaster
    movw ya, tempoTicks
saveMaster:
    mov !masterLeft, a
    mov !masterRight, y
    call !scaleMaster
    movw $62, ya
stepEcho:
    mov a, echoTicks
    beq stepMaster
    movw ya, $74
    addw ya, echoLeft
    movw echoLeft, ya
    movw ya, $76
    addw ya, echoRight
    dbnz echoTicks, saveEchoRight
    movw ya, echoTicks
    movw echoLeft, ya
    mov y, $7a
saveEchoRight:
    movw echoRight, ya
stepMaster:
    mov a, !fadeState
    bne updateAll
    mov a, fadeTicks
    beq firstVoice
    movw ya, fadeDelta
    addw ya, $68
    dbnz fadeTicks, saveVolume
    movw ya, fadeTicks
saveVolume:
    movw $68, ya
updateAll:
    mov dirtyVolume, #$ff
firstVoice:
    mov x, !trackBase
    mov voiceBit, #$01
updateOne:
    mov a, streamHi+x
    beq advanceVoice
    call !stepVoice
advanceVoice:
    inc x
    inc x
    asl voiceBit
    bne updateOne
    ret

; Dispatch through a synthetic return address. The first argument is prefetched.
dispatch:
    asl a
    mov y, a
    mov a, !handlerHi+y
    push a
    mov a, !handlerLo+y
    push a
    mov a, y
    lsr a
    mov y, a
    mov a, !lengthBase+y
    beq result
readEvent:
    mov a, [streamLo+x]
advanceStream:
    inc streamLo+x
    bne result
    inc streamHi+x
result:
    mov y, a
    ret

; Instrument records contain four DSP bytes and a two-byte tuning factor.
setInstrument:
    mov !instrument+x, a
    mov y, a
    bpl resolvePatch
    setc
    sbc a, #$ca
    clrc
    adc a, percussionBase
resolvePatch:
    mov y, #$06
    mul ya
    movw $14, ya
    clrc
    adc $14, #$00
    adc $15, #instruments
    mov a, mutedVoices
    and a, voiceBit
    beq programPatch
    jmp !patchDone
programPatch:
    push x
    mov a, x
    and a, #$0f
    xcn a
    lsr a
    or a, #$04
    mov x, a
    mov y, #$00
    mov a, [$14]+y
    bpl samplePatch
    and a, #$1f
    and dspFlags, #$20
    tset1 !$0058
    mov a, !trackBase
    bne effectNoise
    or musicNoiseMask, voiceBit
    bra mergeNoise
effectNoise:
    or effectNoiseMask, voiceBit
mergeNoise:
    mov a, !effectMask
    eor a, #$ff
    and a, musicNoiseMask
    or a, effectNoiseMask
    mov noiseMask, a
    mov a, !trackBase
    bne noiseReady
    mov a, voiceBit
    and a, !effectMask
    bne tuningOnly
noiseReady:
    mov a, y
    bra writePatch
samplePatch:
    mov a, !trackBase
    bne clearEffectNoise
    mov a, voiceBit
    tclr1 !$007c
    bra updateNoise
clearEffectNoise:
    mov a, voiceBit
    tclr1 !$005f
updateNoise:
    mov a, !effectMask
    eor a, #$ff
    and a, musicNoiseMask
    or a, effectNoiseMask
    mov noiseMask, a
    mov a, !trackBase
    bne sendPatch
    mov a, voiceBit
    and a, !effectMask
    bne tuningOnly
sendPatch:
    mov a, [$14]+y
writePatch:
    mov !dspAddress, x
    mov !dspData, a
    inc x
    inc y
    cmp y, #$04
    bne sendPatch
setTuning:
    pop x
    mov a, [$14]+y
    mov !tuningHi+x, a
    inc y
    mov a, [$14]+y
    mov !tuningLo+x, a
patchDone:
    ret
tuningOnly:
    mov y, #$04
    bra setTuning

; Controller handlers. Each returns to the stream decoder.
setPan:
    mov !polarity+x, a
    and a, #$1f
    mov !panHi+x, a
    mov a, #$00
    mov !panLo+x, a
    ret
fadePan:
    mov !panTicks+x, a
    push a
    call !readEvent
    mov !panTarget+x, a
    setc
    sbc a, !panHi+x
    pop x
    call !divideDelta
    mov !panStepLo+x, a
    mov a, y
    mov !panStepHi+x, a
    ret
vibrato:
    mov !vibratoDelay+x, a
    call !readEvent
    mov !vibratoRate+x, a
    call !readEvent
vibratoDepth:
    mov !vibratoAmount+x, a
    mov !vibratoTarget+x, a
    mov a, #$00
    mov !vibratoRamp+x, a
    ret
vibratoAttack:
    mov !vibratoRamp+x, a
    push a
    mov y, #$00
    mov a, !vibratoAmount+x
    pop x
    div ya, x
    mov x, track
    mov !vibratoStep+x, a
    ret
setMaster:
    mov a, y
    mov !savedVolume, a
    mov a, !fadeState
    bne masterDone
    mov a, #$00
    movw $68, ya
masterDone:
    ret
fadeMaster:
    mov a, !fadeState
    bne skipArgument
    mov y, a
    mov fadeTicks, a
    call !readEvent
    mov fadeTarget, a
volumeSlope:
    setc
    sbc a, masterVolume
    mov x, fadeTicks
    call !divideDelta
    movw fadeDelta, ya
    ret
skipArgument:
    jmp !readEvent
setTempo:
    mov a, #$00
    mov !masterLeft, a
    mov !masterRight, y
    call !scaleMaster
    movw $62, ya
    ret
fadeTempo:
    mov tempoTicks, a
    call !readEvent
    mov $65, a
    setc
    sbc a, tempo
    mov x, tempoTicks
    call !divideDelta
    movw $66, ya
    ret
transpose:
    mov transposeAll, a
    ret
transposeVoice:
    mov !voiceTranspose+x, a
    ret
tremolo:
    mov !tremoloDelay+x, a
    call !readEvent
    mov !tremoloRate+x, a
    call !readEvent
stopTremolo:
    mov !tremoloAmount+x, a
    ret
downEnvelope:
    mov a, #$01
    bra startEnvelope
upEnvelope:
    mov a, #$00
startEnvelope:
    mov !envelopeDirection+x, a
    mov a, y
    mov !envelopeDelay+x, a
    call !readEvent
    mov !envelopeLength+x, a
    call !readEvent
    mov !envelopeRange+x, a
    ret
stopEnvelope:
    mov !envelopeLength+x, a
    ret
setVolume:
    mov !volume+x, a
    mov a, #$00
    mov !$03d0+x, a
    ret
fadeVolume:
    mov !volumeTicks+x, a
    push a
    call !readEvent
    mov !$0410+x, a
    setc
    sbc a, !volume+x
    pop x
    call !divideDelta
    mov !volumeStepLo+x, a
    mov a, y
    mov !volumeStepHi+x, a
    ret
fineTune:
    mov !detune+x, a
    ret
callPattern:
    mov !patternLo+x, a
    call !readEvent
    mov !patternHi+x, a
    call !readEvent
    mov !repeats+x, a
    mov a, streamLo+x
    mov !returnLo+x, a
    mov a, streamHi+x
    mov !returnHi+x, a
returnPattern:
    mov a, !patternLo+x
    mov streamLo+x, a
    mov a, !patternHi+x
    mov streamHi+x, a
    ret
enableEcho:
    mov echoMask, a
    call !readEvent
    mov a, #$00
    movw echoLeft, ya
    call !readEvent
    mov a, #$00
    movw echoRight, ya
    clr1 dspFlags.5
    ret
fadeEcho:
    mov echoTicks, a
    call !readEvent
    mov $79, a
    setc
    sbc a, $71
    mov x, echoTicks
    call !divideDelta
    movw $74, ya
    call !readEvent
    mov $7a, a
    setc
    sbc a, $73
    mov x, echoTicks
    call !divideDelta
    movw $76, ya
    ret
disableEcho:
    movw echoLeft, ya
    movw echoRight, ya
    set1 dspFlags.5
    ret
configureEcho:
    call !setEchoDelay
    call !readEvent
    mov feedback, a
    call !readEvent
    mov y, #$08
    mul ya
    mov x, a
    mov y, #$0f
writeTap:
    mov a, !echoTaps+x
    call !writeDSP
    inc x
    mov a, y
    clrc
    adc a, #$10
    mov y, a
    bpl writeTap
    mov x, track
    ret

; Silence the echo path while the delay buffer changes size.
setEchoDelay:
    mov echoDelay, a
    mov y, #$7d
    mov !dspAddress, y
    mov a, !dspData
    cmp a, echoDelay
    beq setEchoBuffer
    and a, #$0f
    eor a, #$ff
    bbc echoWait.7, updateEcho
    clrc
    adc a, echoWait
updateEcho:
    mov echoWait, a
    mov y, #$04
clearEcho:
    mov a, !registerBase+y
    mov !dspAddress, a
    mov a, #$00
    mov !dspData, a
    dbnz y, clearEcho
    mov a, dspFlags
    or a, #$20
    mov y, #$6c
    call !writeDSP
    mov a, echoDelay
    mov y, #$7d
    call !writeDSP
setEchoBuffer:
    asl a
    asl a
    asl a
    eor a, #$ff
    setc
    adc a, #$e0
    mov y, #$6d
    jmp !writeDSP
setPercussion:
    cmp x, #$10
    bpl percussionDone
    mov percussionBase, a
percussionDone:
    ret
signalHost:
    mov !port3, a
    call !advanceStream
    ret
overrideGate:
    inc a
    mov !gateOverride+x, a
    ret
startFastForward:
    inc a
setFastForward:
    mov fastForward, a
    jmp !silenceVoices

; An immediately following slide changes the target of the current event.
lookAhead:
    mov a, !slideTicks+x
    bne slideDone
    mov a, [streamLo+x]
    cmp a, #$f9
    bne slideDone
    call !advanceStream
    call !readEvent
slideParameters:
    mov !slideDelay+x, a
    call !readEvent
    mov !slideTicks+x, a
    call !readEvent
    clrc
    adc a, transposeAll
    adc a, !voiceTranspose+x
applyFineTune:
    and a, #$7f
    mov !slideTarget+x, a
    setc
    sbc a, !pitchHi+x
    push a
    mov a, !slideTicks+x
    mov y, a
    pop a
    push y
    pop x
    call !divideDelta
    mov !slideLo+x, a
    mov a, y
    mov !slideHi+x, a
slideDone:
    ret
loadPitch:
    cmp x, #$10
    bpl loadEffectPitch
    mov a, !pitchHi+x
    mov $11, a
    mov a, !pitchLo+x
    mov $10, a
    ret
loadEffectPitch:
    mov a, !pitchHi+x
    mov $1d, a
    mov a, !pitchLo+x
    mov $1c, a
    ret

; Divide a signed difference by the number of ticks for an 8.8 increment.
divideDelta:
    notc
    ror $12
    bpl dividePositive
    eor a, #$ff
    inc a
dividePositive:
    mov y, #$00
    div ya, x
    push a
    mov a, #$00
    div ya, x
    pop y
    mov x, track
signedDelta:
    bbc $12.7, divideDone
    movw $14, ya
    movw ya, $0e
    subw ya, $14
divideDone:
    ret

; Handlers for control codes $e0 through $fe, followed by operand counts.
commands:
    .word setInstrument
    .word setPan
    .word fadePan
    .word vibrato
    .word vibratoDepth
    .word setMaster
    .word fadeMaster
    .word setTempo
    .word fadeTempo
    .word transpose
    .word transposeVoice
    .word tremolo
    .word stopTremolo
    .word setVolume
    .word fadeVolume
    .word callPattern
    .word vibratoAttack
    .word downEnvelope
    .word upEnvelope
    .word stopEnvelope
    .word fineTune
    .word enableEcho
    .word disableEcho
    .word configureEcho
    .word fadeEcho
    .word slideParameters
    .word setPercussion
    .word signalHost
    .word overrideGate
    .word startFastForward
    .word setFastForward
lengths:
    .byte 1,1,2,3,0,1,2,1,2,1,1,3,0,1,2,3
    .byte 1,3,3,0,1,3,0,3,3,3,1,2,0,0,0
.assert * = $116c, error, "control dispatch layout"

; Tick one voice. Level changes mark it for a fresh stereo mix.
stepVoice:
    mov a, !volumeTicks+x
    beq stepTremolo
    mov a, #$d0
    mov y, #$03
    push a
    mov a, !volumeTicks+x
    dec a
    mov !volumeTicks+x, a
    pop a
    call !stepVolume
stepTremolo:
    push a
    mov a, !tremoloAmount+x
    mov y, a
    pop a
    beq fullVolume
    mov a, !tremoloDelay+x
    cmp a, !tremoloAge+x
    bne waitTremolo
    or dirtyVolume, voiceBit
    mov a, !tremoloPhase+x
    bpl addTremolo
    inc y
    bne addTremolo
    mov a, #$80
    bra recordTremolo
addTremolo:
    clrc
    adc a, !tremoloRate+x
recordTremolo:
    mov !tremoloPhase+x, a
    call !tremoloWave
    bra stepPan
waitTremolo:
    push a
    mov a, !tremoloAge+x
    inc a
    mov !tremoloAge+x, a
    pop a
fullVolume:
    mov a, #$ff
    call !voiceGain
stepPan:
    mov a, !panTicks+x
    beq checkPan
    mov a, #$30
    mov y, #$04
    push a
    mov a, !panTicks+x
    dec a
    mov !panTicks+x, a
    pop a
    call !stepVolume
checkPan:
    mov a, voiceBit
    and a, dirtyVolume
    beq mixDone
    mov a, !mono
    beq readPan
    mov y, #$0a
    mov a, #$00
    bra panPair
readPan:
    mov a, !panHi+x
    mov y, a
    mov a, !panLo+x
panPair:
    cmp x, #$10
    bpl effectPan
    movw $10, ya
    bra mixStereo
effectPan:
    movw $1c, ya

; Interpolate the pan curve once per side, then apply phase inversion.
mixStereo:
    mov a, x
    xcn a
    lsr a
    mov $12, a
mixSide:
    call !readCoarsePitch
    mov y, a
    mov a, !nextPan+y
    setc
    sbc a, !panCurve+y
    cmp x, #$10
    bpl rightFraction
    mov y, $10
    bra applyPan
rightFraction:
    mov y, $1c
applyPan:
    mul ya
    mov a, y
    call !readCoarsePitch
    mov y, a
    clrc
    adc a, !panCurve+y
    mov y, a
    mov a, !$0411+x
    mul ya
    mov a, !polarity+x
    asl a
    bbc $12.0, applyPhase
    asl a
applyPhase:
    mov a, y
    bcc writeSide
    eor a, #$ff
    inc a
writeSide:
    mov y, $12
    call !writeVoice
    mov y, #$14
    mov a, #$00
    cmp x, #$10
    bpl mirrorEffectPan
    subw ya, $10
    movw $10, ya
    bra nextSide
mirrorEffectPan:
    subw ya, $1c
    movw $1c, ya
nextSide:
    inc $12
    bbc $12.1, mixSide
mixDone:
    ret
stepVolume:
    or dirtyVolume, voiceBit
stepValue:
    movw $14, ya
    movw $16, ya
    push x
    pop y
    clrc
    bne accumulate
    adc $16, #$3f
    mov a, #$00
    mov [$14]+y, a
    inc y
    bra writeValue
accumulate:
    adc $16, #$20
    call !readValue
    inc y
readValue:
    mov a, [$14]+y
writeValue:
    adc a, [$16]+y
    mov [$14]+y, a
    ret

; Look ahead across pattern calls and repeats before releasing a tied voice.
timedRelease:
    mov a, !sounding+x
    beq clearPitchChange
    push a
    mov a, !sounding+x
    dec a
    mov !sounding+x, a
    pop a
    beq scanTie
    mov a, #$02
    cmp a, !remaining+x
    bne clearPitchChange
scanTie:
    mov a, !repeats+x
    mov $17, a
    mov a, streamLo+x
    mov y, streamHi+x
readAhead:
    movw $14, ya
    mov y, #$00
scanEvent:
    mov a, [$14]+y
    beq checkReturn
    bmi checkNextToken
skipTiming:
    inc y
    bmi releaseVoice
    mov a, [$14]+y
    bpl skipTiming
checkNextToken:
    cmp a, #$c8
    beq clearPitchChange
    cmp a, #$ef
    beq followCall
    cmp a, #$e0
    bcc releaseVoice
    push y
    mov y, a
    pop a
    adc a, !skipBase+y
    mov y, a
    bra scanEvent
checkReturn:
    mov a, $17
    beq releaseVoice
    dec $17
    bne resumePattern
    mov a, !returnHi+x
    push a
    mov a, !returnLo+x
    pop y
    bra readAhead
resumePattern:
    mov a, !patternHi+x
    push a
    mov a, !patternLo+x
    pop y
    bra readAhead
followCall:
    inc y
    mov a, [$14]+y
    push a
    inc y
    mov a, [$14]+y
    mov y, a
    pop a
    bra readAhead
releaseVoice:
    mov a, voiceBit
    eor a, #$ff
    and a, !activeKeys
    mov !activeKeys, a
    mov a, voiceBit
    mov y, #$5c
    call !writeVoice
clearPitchChange:
    cmp x, #$10
    bpl clearEffectChange
    clr1 $13.7
    bra slideStep
clearEffectChange:
    clr1 $2b.7
slideStep:
    mov a, !slideTicks+x
    beq updatePitch
    mov a, !slideDelay+x
    beq markPitchChange
    push a
    mov a, !slideDelay+x
    dec a
    mov !slideDelay+x, a
    pop a
    bra updatePitch
markPitchChange:
    cmp x, #$10
    bpl markSlide
    set1 $13.7
    bra markEffectSlide
markSlide:
    set1 $2b.7
markEffectSlide:
    mov a, #$90
    mov y, #$04
    push a
    mov a, !slideTicks+x
    dec a
    mov !slideTicks+x, a
    pop a
    call !stepValue
updatePitch:
    call !loadPitch
    mov a, !vibratoAmount+x
    beq checkPitchDirty
    mov a, !vibratoDelay+x
    cmp a, !vibratoAge+x
    bne waitVibrato
    mov a, !$0100+x
    cmp a, !vibratoRamp+x
    bne advanceVibrato
    mov a, !vibratoTarget+x
    bra savePhase
advanceVibrato:
    setp
    inc $00+x
    clrp
    mov y, a
    beq advancePhase
    mov a, !vibratoAmount+x
advancePhase:
    clrc
    adc a, !vibratoStep+x
savePhase:
    mov !vibratoAmount+x, a
    mov a, !vibratoPhase+x
    clrc
    adc a, !vibratoRate+x
    mov !vibratoPhase+x, a
vibratoWave:
    mov $12, a
    asl a
    asl a
    bcc absoluteWave
    eor a, #$ff
absoluteWave:
    mov y, a
    mov a, !vibratoAmount+x
    cmp a, #$f1
    bcc scaleWave
    and a, #$0f
    mul ya
    bra offsetPitch
scaleWave:
    mul ya
    mov a, y
    mov y, #$00
offsetPitch:
    call !applyDelta
renderPitch:
    jmp !convertPitch
waitVibrato:
    push a
    mov a, !vibratoAge+x
    inc a
    mov !vibratoAge+x, a
    pop a
checkPitchDirty:
    cmp x, #$10
    bpl checkEffectPitch
    bbs $13.7, renderPitch
    bra pitchDone
checkEffectPitch:
    bbs $2b.7, renderPitch
pitchDone:
    ret

; Interpolate between full sequencer ticks without advancing the stream.
interpolateVoice:
    cmp x, #$10
    bpl clearEffectFlags
    clr1 $13.7
    bra checkTremolo
clearEffectFlags:
    clr1 $2b.7
checkTremolo:
    mov a, !tremoloAmount+x
    beq fractionalPan
    mov a, !tremoloDelay+x
    cmp a, !tremoloAge+x
    bne fractionalPan
    call !fractionalTremolo
fractionalPan:
    mov a, !mono
    beq getPan
    mov y, #$0a
    mov a, #$00
    bra storePan
getPan:
    mov a, !panHi+x
    mov y, a
    mov a, !panLo+x
storePan:
    cmp x, #$10
    bpl storeEffectPan
    movw $10, ya
    bra interpolatePan
storeEffectPan:
    movw $1c, ya
interpolatePan:
    mov a, !panTicks+x
    beq checkVolumeDirty
    mov a, !panStepHi+x
    mov y, a
    mov a, !panStepLo+x
    call !setPitchDirty
checkVolumeDirty:
    cmp x, #$10
    bpl checkEffectVolume
    bbc $13.7, resetPitchDirty
    bra renderVolume
checkEffectVolume:
    bbc $2b.7, resetPitchDirty
renderVolume:
    call !mixStereo
resetPitchDirty:
    cmp x, #$10
    bpl resetEffectPitch
    clr1 $13.7
    bra loadBasePitch
resetEffectPitch:
    clr1 $2b.7
loadBasePitch:
    call !loadPitch
    mov a, !slideTicks+x
    beq checkVibrato
    mov a, !slideDelay+x
    bne checkVibrato
    mov a, !slideHi+x
    mov y, a
    mov a, !slideLo+x
    call !setPitchDirty
checkVibrato:
    mov a, !vibratoAmount+x
    bne checkDelay
    jmp !checkPitchDirty
checkDelay:
    mov a, !vibratoDelay+x
    cmp a, !vibratoAge+x
    beq interpolateVibrato
    jmp !checkPitchDirty
interpolateVibrato:
    mov y, fraction
    mov a, !vibratoRate+x
    mul ya
    mov a, y
    clrc
    adc a, !vibratoPhase+x
    jmp !vibratoWave
setPitchDirty:
    cmp x, #$10
    bpl dirtyEffect
    set1 $13.7
    bra interpolate
dirtyEffect:
    set1 $2b.7
interpolate:
    mov $12, y
    call !signedDelta
    push y
    mov y, fraction
    mul ya
    mov $14, y
    mov $15, #$00
    mov y, fraction
    pop a
    mul ya
    addw ya, $14
applyDelta:
    call !signedDelta
    cmp x, #$10
    bpl addEffectDelta
    addw ya, $10
    movw $10, ya
    bra deltaDone
addEffectDelta:
    addw ya, $1c
    movw $1c, ya
deltaDone:
    ret
fractionalTremolo:
    cmp x, #$10
    bpl dirtyEffectVolume
    set1 $13.7
    bra nextTremolo
dirtyEffectVolume:
    set1 $2b.7
nextTremolo:
    mov y, fraction
    mov a, !tremoloRate+x
    mul ya
    mov a, y
    clrc
    adc a, !tremoloPhase+x
tremoloWave:
    asl a
    bcc tremoloMagnitude
    eor a, #$ff
tremoloMagnitude:
    push a
    mov a, !tremoloAmount+x
    mov y, a
    pop a
    mul ya
    mov a, y
    eor a, #$ff
voiceGain:
    mov y, masterVolume
    mul ya
    mov a, !velocityLevel+x
    mul ya
    mov a, !volume+x
    mul ya
    mov a, y
    mul ya
    mov a, y
    mov !$0411+x, a
    ret
.assert * = panCurve, error, "voice program size"

.org $14ec

; Host upload protocol. $cc selects single bytes and $dd selects triples.
receive:
    mov a, #$aa
    mov !port0, a
    mov a, #$bb
    mov !port1, a
waitMode:
    mov a, !port0
    cmp a, #$dd
    beq tripleHeader
    cmp a, #$cc
    bne waitMode
    bra singleHeader
waitSingle:
    mov y, !port0
    bne waitSingle
readSingle:
    cmp y, !port0
    bne singleRetry
    mov a, !port1
    mov !port0, y
    mov [$14]+y, a
    inc y
    bne readSingle
    inc $15
    bra readSingle
singleRetry:
    bpl readSingle
    cmp y, !port0
    bpl readSingle
singleHeader:
    mov y, #$00
singleDelay:
    dec y
    bne singleDelay
    mov a, !port2
    mov y, !port3
    movw $14, ya
    mov y, !port0
    mov a, !port1
    mov !port0, y
    bne waitSingle
    mov x, #$31
    mov !control, x
    ret
waitTriple:
    mov y, !port0
    bne waitTriple
readTriple:
    cmp y, !port0
    bne tripleRetry
    mov !port0, y
    mov a, !port1
    mov [$14]+y, a
    inc y
    bne readSecond
    inc $15
readSecond:
    mov a, !port2
    mov [$14]+y, a
    inc y
    bne readThird
    inc $15
readThird:
    mov a, !port3
    mov [$14]+y, a
    inc y
    bne nextTriple
    inc $15
nextTriple:
    bra readTriple
tripleRetry:
    bpl readTriple
    cmp y, !port0
    bpl readTriple
tripleHeader:
    mov y, #$00
tripleDelay:
    dec y
    bne tripleDelay
    mov a, !port2
    mov y, !port3
    movw $14, ya
    mov y, !port0
    mov a, !port1
    mov !port0, y
    bne waitTriple
    mov x, #$31
    mov !control, x
    ret

; Port 1 starts or cancels sound effects.
effectCommand:
    mov a, $01
    mov $09, a
    mov x, #$01
    call !exchangePort
    mov a, $01
    mov $05, a
    bmi stopEffects
    beq commandDone
    cmp a, $09
    beq commandDone
    bra playEffect
commandDone:
    ret

; Restore a released DSP voice to the underlying channel.
stopEffects:
    mov x, voiceBit
    push x
    and a, #$7f
    mov $14, a
    mov x, #$07
    mov voiceBit, #$80
scanStops:
    mov a, !effectMask
    and a, voiceBit
    beq nextStop
    mov a, $14
    beq stopVoice
    cmp a, !effectId+x
    bne nextStop
stopVoice:
    mov a, !effectMask
    eor a, voiceBit
    mov !effectMask, a
    mov a, #$5c
    mov !dspAddress, a
    mov a, voiceBit
    mov !dspData, a
    mov a, #$5c
    mov !dspAddress, a
    mov a, #$00
    mov !dspData, a
    mov a, voiceBit
    or a, keyOffMask
    mov keyOffMask, a
    mov a, voiceBit
    tclr1 !$005f
    mov a, !effectMask
    eor a, #$ff
    and a, musicNoiseMask
    or a, effectNoiseMask
    mov noiseMask, a
    push x
    mov a, x
    asl a
    mov x, a
    mov a, #$00
    mov !effectStreamLo+x, a
    mov !effectStreamHi+x, a
    mov !loopCount+x, a
    mov !$03e1+x, a
    mov !$03e0+x, a
    mov !$0540+x, a
    mov !$0501+x, a
    inc a
    mov !$0500+x, a
    mov a, !instrument+x
    call !setInstrument
    pop x
nextStop:
    lsr voiceBit
    dec x
    bpl scanStops
    pop a
    mov voiceBit, a
stopDone:
    ret

; Find a free voice for each stream in the request. Honor the reserved mask.
playEffect:
    call !stopEffects
    mov a, $0c
    cmp a, #$02
    beq stopDone
    mov a, $01
    dec a
    asl a
    mov y, a
    mov a, !effects+y
    mov $1e, a
    mov a, !effects_hi+y
    mov $1f, a
    mov y, #$00
    mov x, #$07
    mov $14, #$08
findVoice:
    mov a, !effectMask
    and a, !masks+x
    bne nextCandidate
    mov a, !masks+x
    and a, !reserved
    beq claimVoice
nextCandidate:
    dec x
    dbnz $14, findVoice
    bra startDone
claimVoice:
    mov a, !effectMask
    or a, !masks+x
    mov !effectMask, a
    mov a, $01
    mov !effectId+x, a
    push x
    mov a, x
    asl a
    mov x, a
    mov a, #$00
    mov !vibratoAmount+x, a
    mov !vibratoTarget+x, a
    mov !vibratoRamp+x, a
    mov !tremoloAmount+x, a
    mov !polarity+x, a
    mov !$0581+x, a
    mov !$0361+x, a
    mov !$0341+x, a
    mov !$05a1+x, a
    mov !$0481+x, a
    mov !$03c0+x, a
    mov !$0231+x, a
    mov !$04e1+x, a
    mov !$02e0+x, a
    mov !$05d0+x, a
    mov !$0540+x, a
    mov !$03e1+x, a
    mov !$03e0+x, a
    mov !$0541+x, a
    mov !$0440+x, a
    mov a, #$0a
    mov !$0441+x, a
    mov a, [$1e]+y
    mov $40+x, a
    inc y
    mov a, [$1e]+y
    mov $41+x, a
    inc y
    pop x
    mov a, [$1e]+y
    bne findVoice
startDone:
    ret

; End of an effect stream. Release, jump or repeat.
effectEnd:
    call !readEvent
    push x
    asl a
    mov x, a
    jmp [!effectHandlers+x]
effectHandlers:
    .word finishEffect
    .word jumpEffect
    .word loopEffect
finishEffect:
    pop x
releaseEffect:
    push x
    mov a, voiceBit
    mov y, #$5c
    call !writeDSP
    eor a, !effectMask
    mov !effectMask, a
    mov a, #$00
    mov streamLo+x, a
    mov streamHi+x, a
    inc a
    mov !remaining+x, a
    mov a, voiceBit
    tclr1 !$005f
    mov a, !effectMask
    eor a, #$ff
    and a, musicNoiseMask
    or a, effectNoiseMask
    mov noiseMask, a
    mov a, x
    and a, #$0f
    mov x, a
    mov a, !instrument+x
    call !setInstrument
    mov a, x
    lsr a
    mov x, a
    mov a, !effectId+x
    mov $06, a
    mov x, #$02
    call !exchangePort
    pop x
    ret
loopEffect:
    pop x
    call !readEvent
    mov $14, a
    call !readEvent
    mov $15, a
    call !readEvent
    dec a
    mov $16, a
    beq releaseEffect
    mov a, !loopCount+x
    beq initLoop
    dec a
    mov !loopCount+x, a
    beq releaseEffect
repeatEffect:
    mov a, $14
    mov streamLo+x, a
    mov a, $15
    mov streamHi+x, a
    bra setStream
initLoop:
    mov a, $16
    mov !loopCount+x, a
    bra repeatEffect
jumpEffect:
    pop x
    call !readEvent
    push a
    call !readEvent
    mov streamHi+x, a
    pop a
    mov streamLo+x, a
setStream:
    mov a, #$00
    mov !sounding+x, a
    inc a
    mov !remaining+x, a
streamDone:
    ret

; Save the current master level and begin a host-directed fade.
fadeOut:
    mov a, !fadeState
    bne streamDone
    mov a, #$01
    mov !fadeState, a
    dec a
    mov fadeTarget, a
    mov a, masterVolume
    mov !savedVolume, a
    mov a, !port3
    bne fadeOutTicks
    mov a, #$20
fadeOutTicks:
    mov fadeTicks, a
    mov a, fadeTarget
    jmp !volumeSlope
fadeIn:
    mov a, !fadeState
    dec a
    beq restoreCommand
    mov a, #$00
    mov masterVolume, a
restoreCommand:
    mov a, !selection
    mov $04, a
    mov a, #$03
    mov !fadeState, a
    mov a, !savedVolume
    mov fadeTarget, a
    mov a, !port3
    bne fadeInTicks
    mov a, #$20
fadeInTicks:
    mov fadeTicks, a
    mov a, fadeTarget
    jmp !volumeSlope
stepFade:
    mov a, fadeTicks
    beq fadeDone
    movw ya, fadeDelta
    addw ya, $68
    dbnz fadeTicks, saveFade
    mov a, !fadeState
    inc a
    cmp a, #$04
    bne saveFadeState
    mov a, #$00
    mov !fadeState, a
    bra endFade
saveFadeState:
    mov !fadeState, a
    mov a, #$80
    mov $04, a
    mov x, #$00
    call !exchangePort
endFade:
    movw ya, fadeTicks
saveFade:
    movw $68, ya
fadeDone:
    ret

; Port 2 adjusts pitch on eligible effect voices only.
pitchControl:
    mov x, #$02
    call !exchangePort
    mov a, $02
    beq fadeDone
    mov voiceBit, #$01
    mov x, #$00
pitchChannel:
    mov a, voiceBit
    and a, !effectMask
    bne pitchFilter
    jmp !nextPitch
pitchFilter:
    mov a, !effectId+x
    cmp a, !protected1
    beq pitchAdjust
    cmp a, !protected2
    beq pitchAdjust
    cmp a, !protected3
    beq pitchAdjust
    cmp a, !protected4
    bra nextPitch
pitchAdjust:
    push x
    mov a, x
    asl a
    mov x, a
    mov a, #$00
    mov !adjustmentLo, a
    mov a, $02
    bmi pitchDown
    lsr a
    ror !adjustmentLo
    lsr a
    ror !adjustmentLo
    lsr a
    ror !adjustmentLo
    mov !adjustmentHi, a
    clrc
    mov a, !effectPitchLo+x
    adc a, !adjustmentLo
    mov !adjustmentLo, a
    mov a, !effectPitchHi+x
    adc a, !adjustmentHi
    mov !adjustmentHi, a
    bra writePitch
pitchDown:
    eor a, #$ff
    inc a
    lsr a
    ror !adjustmentLo
    lsr a
    ror !adjustmentLo
    lsr a
    ror !adjustmentLo
    mov !adjustmentHi, a
    setc
    mov a, !effectPitchLo+x
    sbc a, !adjustmentLo
    mov !adjustmentLo, a
    mov a, !effectPitchHi+x
    sbc a, !adjustmentHi
    mov !adjustmentHi, a
writePitch:
    mov a, x
    asl a
    asl a
    asl a
    mov x, a
    or a, #$02
    mov !dspAddress, a
    mov a, !adjustmentLo
    mov !dspData, a
    mov a, x
    or a, #$03
    mov !dspAddress, a
    mov a, !adjustmentHi
    mov !dspData, a
    pop x
nextPitch:
    inc x
    asl voiceBit
    beq controlDone
    jmp !pitchChannel
controlDone:
    ret

; Scale both master outputs by the balance parameter, with 64 as unity.
scaleMaster:
    push y
    mov y, a
    mov a, !balance
    mul ya
    movw $1e, ya
    mov y, #$06
scaleLeft:
    lsr $1f
    ror $1e
    dbnz y, scaleLeft
    mov a, $1e
    pop y
    push a
    mov a, !balance
    mul ya
    movw $1e, ya
    mov y, #$06
scaleRight:
    lsr $1f
    ror $1e
    dbnz y, scaleRight
    mov y, $1e
    pop a
    ret
setBalance:
    push a
    push y
    mov a, !port3
    bne saveBalance
    mov a, #$40
saveBalance:
    mov !balance, a
    mov a, !masterLeft
    mov y, !masterRight
    call !scaleMaster
    movw $62, ya
    pop y
    pop a
    ret

; Reply on port 3 with channel volume, master volume, active keys or phrase index.
hostQuery:
    mov a, !port0
    mov !port0, a
    and a, #$0f
    cmp a, #$08
    beq reportVolume
    cmp a, #$09
    beq reportKeys
    cmp a, #$0a
    beq reportPhrase
    push x
    asl a
    mov x, a
    mov a, !volume+x
    pop x
    mov !port3, a
    ret
reportVolume:
    mov a, masterVolume
    mov !port3, a
    ret
reportKeys:
    mov a, !activeKeys
    mov !port3, a
    ret
reportPhrase:
    mov a, !phraseIndex
    mov !port3, a
    ret

masks:
    .byte 1,2,4,8,16,32,64,128
; Internal quiet state for all eight channels. No pitched events.
idleOrder:
    .word idlePhrase, $ff, idleOrder, 0
idlePhrase:
    .repeat 8
        .word idleStream
    .endrepeat
idleStream:
    .byte $fa,1, $e7,20, $ed,0, $ea,4, $e1,12, $e0,0
    .byte 96,$55
    .repeat 8
        .byte $c9
    .endrepeat
    .byte 0
.assert * = $1920, error, "effect program size"
