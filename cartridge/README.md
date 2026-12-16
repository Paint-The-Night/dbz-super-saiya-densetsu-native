# Japanese Rev 1 cartridge source map

[Build instructions](../README.md#partial-cartridge-rebuild)

All ranges are inclusive. The linker emits the five assembly sections
without gaps. The C builder writes fighter, move, formation,
growth, card, shop and training tables
and calculates the header checksum. It takes every remaining range from the validated
local cartridge. Only the following regions count toward reconstruction.

| SNES address | File offset | Bytes | Source |
| --- | --- | ---: | --- |
| $00:8000–83CB | 000000–0003CB | 972 | startup.s, reset, interrupts, randomness, input and DMA |
| $00:83CC–849B | 0003CC–00049B | 208 | display.s, fade and mosaic |
| $00:86A0–86C7 | 0006A0–0006C7 | 40 | display.s, sprite hiding and palette clear |
| $00:8887–88AD | 000887–0008AD | 39 | display.s, VRAM fill |
| $00:8AE5–8AF0 | 000AE5–000AF0 | 12 | Recruitment identities |
| $00:FFC0–FFFF | 007FC0–007FFF | 64 | startup.s, header and vectors, with four checksum bytes from build.c |
| $01:C236–C28D | 00C236–00C28D | 88 | hand.s, opening hand and card draw |
| $01:C28E–C2AD | 00C28E–00C2AD | 32 | standard_player_deck in src/engine/battle.c |
| $01:C584–C5AB | 00C584–00C5AB | 40 | Support card properties |
| $01:CB8B–CBB2 | 00CB8B–00CBB2 | 40 | Support card prices |
| $01:F7F2–F801 | 00F7F2–00F801 | 16 | Enemy power variation |
| $02:ABBE–ABC5 | 012BBE–012BC5 | 8 | Shared Goku and Gohan names |
| $02:B0D9–B203 | 0130D9–013203 | 299 | Card name pointers and length-prefixed text |
| $02:B214–B7D1 | 013214–0137D1 | 1,470 | Fighter stats and rewards |
| $02:B7D2–BF0A | 0137D2–013F0A | 1,849 | Technique pointers and lists |
| $02:BF0B–C13A | 013F0B–01413A | 560 | Five slots for each of 112 formations |
| $02:C13B–D1F5 | 01413B–0151F5 | 4,283 | Growth pointers and 387 level records |
| $03:850E–851A | 01850E–01851A | 13 | Experience level caps |
| $03:884B–8892 | 01884B–018892 | 72 | Ki costs |
| $03:8FB5–903C | 018FB5–01903C | 136 | Cycle pointers and 17 move cycles |
| $03:903D–90A5 | 01903D–0190A5 | 105 | Fighter cycle selections |
| $03:982F–994B | 01982F–01994B | 285 | Buildings, stock pointers and lists |
| $03:F04F–F06E | 01F04F–01F06E | 32 | Training sessions per story map |

The output contains 1,347 bytes of assembled code and local tables, 60
header and vector bytes, and 9,256 bytes produced by C. The same definitions drive the
portable engine. Host C functions such as draw_player_card
and next_random express the gameplay rules. Their cartridge counterparts
preserve the original instruction choices and addressing modes.

The C catalog in `src/engine/support.c` stores Japanese names as UTF-8.
The encoder handles the inventory alphabet, including the special A
in Scouter A. The cartridge builder packs the names and computes their
bank-local pointers. Goku and Gohan share text with the hero table.
Both frog items share a name record. The two Launch records have the
same text but occupy separate locations. Each shop points to one of
17 stock lists shared among 34 merchants.

The builder compares the complete result before opening an output file.
A mismatch reports the first differing file offset outside the checksum.
The CMake target stages the verified output before replacing the previous
build. A failed build may leave the previous successful image in place.

The cartridge test builds from plain and headered inputs, checks the
output hashes and refuses to overwrite the input. It replaces the first
instruction with a NOP to verify that an incorrect assembly fails even
when its length is correct. It also tests missing and extra section bytes.
