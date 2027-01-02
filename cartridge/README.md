# Japanese Rev 1 cartridge source map

[Build instructions](../README.md#cartridge-rebuild)

All ranges are inclusive. The linker emits the assembly sections
without gaps. The C builder writes fighter, move, formation,
growth, card, shop and training tables, story events, graphics, landscapes and sound banks
and calculates the header checksum. Every byte comes from source.
The optional reference image is available only to the verifier.

| Contribution | Bytes |
| --- | ---: |
| 65816 and SPC700 assembly, including embedded tables | 149,523 |
| Header and vectors | 60 |
| Calculated checksum and complement | 4 |
| C tables, graphics and sound | 849,840 |
| Bank fill | 49,149 |
| **Total** | **1,048,576** |

| SNES address | File offset | Bytes | Source |
| --- | --- | ---: | --- |
| $00:8000–83CB | 000000–0003CB | 972 | startup.s, reset, interrupts, randomness, input and DMA |
| $00:83CC–849B | 0003CC–00049B | 208 | display.s, fade and mosaic |
| $00:849C–869F | 00049C–00069F | 516 | display.s, world and screen sprite writers, camera coordinates and size masks |
| $00:86A0–86C7 | 0006A0–0006C7 | 40 | display.s, sprite hiding and palette clear |
| $00:86C8–877D | 0006C8–00077D | 182 | display.s, shared palette slot, multiplication, transfer queue and tile writes |
| $00:877E–8886 | 00077E–000886 | 265 | display.s, choose field and player art and load sprite sheets |
| $00:8887–88AD | 000887–0008AD | 39 | display.s, VRAM fill |
| $00:88AE–8907 | 0008AE–000907 | 90 | display.s, palette lookup and transfer |
| $00:8908–8920 | 000908–000920 | 25 | status.s, load the two shared portrait palettes |
| $00:8921–8995 | 000921–000995 | 117 | status.s, field and actor palettes |
| $00:8996–89AB | 000996–0009AB | 22 | hand.s, clear the menu command buffer |
| $00:89AC–89B7 | 0009AC–0009B7 | 12 | hand.s, queue a dialogue script |
| $00:89B8–8AE4 | 0009B8–000AE4 | 301 | hand.s, level and recovery gains, fixed stats and recruitment identity |
| $00:8AE5–8AF0 | 000AE5–000AF0 | 12 | Recruitment identities |
| $00:8AF1–8B14 | 000AF1–000B14 | 36 | hand.s, advance through fighter and card records |
| $00:8B15–8D4D | 000B15–000D4D | 569 | field_load.s, scene dispatch, field entry, ship decks and room map lookup |
| $00:8D4E–8DAB | 000D4E–000DAB | 94 | sound.s, field and room music selection |
| $00:8DAC–8DE3 | 000DAC–000DE3 | 56 | field_load.s, upload the nine party portraits |
| $00:8DE4–8DF5 | 000DE4–000DF5 | 18 | Portrait VRAM word addresses by party slot |
| $00:8DF6–8E75 | 000DF6–000E75 | 128 | field_load.s, standing poses, map graphics and layout headers |
| $00:8E76–8FB5 | 000E76–000FB5 | 320 | field_load.s, building entry and the transition to battle |
| $00:8FB6–8FBD | 000FB6–000FBD | 8 | hand.s, reset Grandpa’s card restriction |
| $00:8FBE–9036 | 000FBE–001036 | 121 | field_load.s, battle introduction and window setup |
| $00:9037–9060 | 001037–001060 | 42 | sound.s, battle music selection |
| $00:9061–9101 | 001061–001101 | 161 | field_load.s, alternate introduction, font loading and tile transfer |
| $00:9102–91BC | 001102–0011BC | 187 | field_load.s, restore menus and switch scenes |
| $00:91BD–9250 | 0011BD–001250 | 148 | field_load.s, reset round commands and Dende’s healing flag |
| $00:9251–9339 | 001251–001339 | 233 | field_load.s, building exits and camera position |
| $00:933A–93AB | 00133A–0013AB | 114 | field_load.s, map arrival and saved positions |
| $00:93AC–943E | 0013AC–00143E | 147 | field_load.s, scene dispatch and 27 destinations |
| $00:943F–94E6 | 00143F–0014E6 | 168 | field_load.s, special scenes, menu palette and layers |
| $00:94E7–9534 | 0014E7–001534 | 78 | field_load.s, clear extra party records except Cargo and reset window choices |
| $00:9535–9578 | 001535–001578 | 68 | training.s, game over and sparring exception |
| $00:9579–967D | 001579–00167D | 261 | training.s, message setup, training entry and scene layouts |
| $00:967E–96E6 | 00167E–0016E6 | 105 | field_events.s, training music transition, select the survivors and test Goku’s form |
| $00:96E7–9727 | 0016E7–001727 | 65 | field_events.s, check Vegeta’s flight role and start the final encounter |
| $00:9728–972F | 001728–00172F | 8 | Flight roles by growth path |
| $00:9730–97FC | 001730–0017FC | 205 | menu.s, field actions, walking updates and message entry |
| $00:97FD–984E | 0017FD–00184E | 82 | menu.s, open commands and choose the four or five rows on foot |
| $00:984F–98D4 | 00184F–0018D4 | 134 | menu.s, draw field and dispatch menu updates |
| $00:98D5–990E | 0018D5–00190E | 58 | menu.s, draw eight screen actors with shared or individual palettes |
| $00:990F–9954 | 00190F–001954 | 70 | menu.s, update messages and menu actors |
| $00:9955–9A3A | 001955–001A3A | 230 | menu.s, field, event and battle updates during fades |
| $00:9A3B–9B20 | 001A3B–001B20 | 230 | menu.s, 27 scene frame handlers and field actions |
| $00:9B21–9C66 | 001B21–001C66 | 326 | menu.s, queue strips, lines and rectangles |
| $00:9C67–9D96 | 001C67–001D96 | 304 | menu.s, label placement and transparent overlays |
| $00:9D97–A145 | 001D97–002145 | 943 | title.s, stars, rotation and logo perspective |
| $00:A146–A567 | 002146–002567 | 1,058 | title.s, title layers, timeout, recap loop and sine lookup |
| $00:A568–A955 | 002568–002955 | 1,006 | title.s, game-over animation, sprite list, zoom and star positions |
| $00:A956–AAE0 | 002956–002AE0 | 395 | title.s, title input, save detection, expanding strip and selection |
| $00:AAE1–AAF6 | 002AE1–002AF6 | 22 | Game Start and Continue lettering |
| $00:AAF7–AB2B | 002AF7–002B2B | 53 | title.s, scanline table and layer scroll |
| $00:AB2C–AC6A | 002B2C–002C6A | 319 | title.s, Mode 7 plane clear, sign upload and star projection |
| $00:AC6B–ADD2 | 002C6B–002DD2 | 360 | title.s, subtitle, shine, Dragon Ball fan, Goku spin and pan |
| $00:ADD3–AE69 | 002DD3–002E69 | 151 | title.s, blinking Start prompt and graphics transfers |
| $00:AE6A–AED2 | 002E6A–002ED2 | 105 | Three title credit lines, start prompt and blank prompt |
| $00:AED3–AF12 | 002ED3–002F12 | 64 | Dim and bright logo colors |
| $00:AF13–AF44 | 002F13–002F44 | 50 | Flying Nimbus and cloud palettes |
| $00:AF45–AF7E | 002F45–002F7E | 58 | Subtitle, spark and Dragon Ball palettes |
| $00:AF7F–AFDE | 002F7F–002FDE | 96 | Two copies of the recap palette cycle |
| $00:AFDF–B006 | 002FDF–003006 | 40 | Recap background, title text and selection arrow colors |
| $00:B007–B012 | 003007–003012 | 12 | Star and GAME OVER colors |
| $00:B013–B0ED | 003013–0030ED | 219 | ending.s, flight over Namek and credit frame updates |
| $00:B0EE–B242 | 0030EE–003242 | 341 | ending.s, Goku, Gohan and the five guest flybys |
| $00:B243–B33F | 003243–00333F | 253 | ending.s, Vegeta’s challenge, staff pages and flight motion |
| $00:B340–B603 | 003340–003603 | 708 | ending.s, flight home, star initialization and ship motion |
| $00:B604–B701 | 003604–003701 | 254 | ending.s, final sign, fade and hold |
| $00:B702–BA00 | 003702–003A00 | 767 | ending.s, cast graphics, shared scene initialization and transfers |
| $00:BA01–BAF8 | 003A01–003AF8 | 248 | ending.s, Japanese captions, line breaks and voicing marks |
| $00:BAF9–BBBD | 003AF9–003BBD | 197 | ending.s, scene fades, mosaic and battle return |
| $00:BBBE–BC54 | 003BBE–003C54 | 151 | ending.s, palette and sky transfers |
| $00:BC55–BD86 | 003C55–003D86 | 306 | ending.s, flight and hovering layouts and colors |
| $00:BD87–C089 | 003D87–004089 | 771 | Five ending passages, including Vegeta’s challenge |
| $00:C08A–C258 | 00408A–004258 | 463 | chase.s, Dodoria chase setup, scrolling, steering and attack selection |
| $00:C259–C26C | 004259–00426C | 20 | Dodoria chase attack patterns |
| $00:C26D–C3D2 | 00426D–0043D2 | 358 | chase.s, projectile motion, collision, hit counter and progress bar |
| $00:C3D3–C412 | 0043D3–004412 | 64 | Dodoria and party flight colors |
| $00:C413–C558 | 004413–004558 | 326 | Chase panel and three character poses |
| $00:C559–C68B | 004559–00468B | 307 | graphics.s, decompress to a buffer or stream to the WRAM port |
| $00:C68C–C781 | 00468C–004781 | 246 | graphics.s, interleave tile planes in either WRAM bank |
| $00:C782–C7D9 | 004782–0047D9 | 88 | graphics.s, decode four planes into Mode 7 color indices |
| $00:C7DA–D13A | 0047DA–00513A | 2,401 | 253 compressed title logo tiles |
| $00:D13B–D6BF | 00513B–0056BF | 1,413 | Goku and Gohan on the Flying Nimbus |
| $00:D6C0–DF38 | 0056C0–005F38 | 2,169 | Six cloud sizes |
| $00:DF39–E749 | 005F39–006749 | 2,065 | Two-bit title font, including 112 tiles shared with the ending |
| $00:E74A–EA08 | 00674A–006A08 | 703 | Shine, sparks and ten Dragon Balls |
| $00:EA09–EB75 | 006A09–006B75 | 365 | 36 compressed GAME OVER tiles |
| $00:EB76–EB96 | 006B76–006B96 | 33 | Six compressed star tiles |
| $00:EB97–EE96 | 006B97–006E96 | 768 | Logo layout |
| $00:EE97–EFE2 | 006E97–006FE2 | 332 | Flying Nimbus tile layout |
| $00:EFE3–F12F | 006FE3–00712F | 333 | Compressed light column layout |
| $00:F130–F503 | 007130–007503 | 980 | Two pages of recap lettering |
| $00:F504–F607 | 007504–007607 | 260 | END background layout |
| $00:F608–F772 | 007608–007772 | 363 | GAME OVER layout |
| $00:F773–F86E | 007773–00786E | 252 | Burst and star pointers and sprite poses |
| $00:F86F–FA12 | 00786F–007A12 | 420 | Title shine pointers and 27 poses |
| $00:FA13–FA62 | 007A13–007A62 | 80 | Ten Dragon Ball pointers and poses |
| $00:FA63–FA72 | 007A63–007A72 | 16 | Eight burst pose pointers, including two shared with the chase |
| $00:FA73–FAB6 | 007A73–007AB6 | 68 | Chase projectile pointers and poses |
| $00:FAB7–FCC0 | 007AB7–007CC0 | 522 | Five mirrored burst layouts |
| $00:FCC1–FCD2 | 007CC1–007CD2 | 18 | Distant ship above the island |
| $00:FCD3–FCE6 | 007CD3–007CE6 | 20 | graphics.s, four battle calls into bank $05 |
| $00:FCE7–FFBF | 007CE7–007FBF | 729 | $FF padding |
| $00:FFC0–FFFF | 007FC0–007FFF | 64 | startup.s, header and vectors, with four checksum bytes from build.c |
| $01:8000–839F | 008000–00839F | 928 | player.s, movement, altitude changes, poses, boost and shadow |
| $01:83A0–83CC | 0083A0–0083CC | 45 | Camera flags, player poses, boost effects and flight directions |
| $01:83CD–86D7 | 0083CD–0086D7 | 779 | player.s, direction, shadow height, collision probes, slopes and indoor triggers |
| $01:86D8–881C | 0086D8–00881C | 325 | Battle surface by landscape cell |
| $01:881D–8BC0 | 00881D–008BC0 | 932 | menu.s, field menu dispatch, command selection, takeoff and support card selection |
| $01:8BC1–8BD0 | 008BC1–008BD0 | 16 | hand.s, selected inventory offset |
| $01:8BD1–8D04 | 008BD1–008D04 | 308 | menu.s, support card use, eligibility, warnings, radar and flight |
| $01:8D05–8E41 | 008D05–008E41 | 317 | menu.s, hero and battle card targets, fighter display |
| $01:8E42–8F4A | 008E42–008F4A | 265 | menu.s, discard, restore selection and resume card effects |
| $01:8F4B–90C3 | 008F4B–0090C3 | 377 | menu.s, field settings, landing and five-card reveal |
| $01:90C4–9157 | 0090C4–009157 | 148 | status.s, draw party records in a three-by-three grid |
| $01:9158–9169 | 009158–009169 | 18 | Party figure positions |
| $01:916A–92E8 | 00916A–0092E8 | 383 | status.s, print values, mask portraits and mark fallen fighters |
| $01:92E9–92FA | 0092E9–0092FA | 18 | Party portrait positions |
| $01:92FB–939A | 0092FB–00939A | 160 | status.s, select a fighter and update the technique cost |
| $01:939B–93E7 | 00939B–0093E7 | 77 | hand.s, open the order menu and copy the party to temporary storage |
| $01:93E8–9454 | 0093E8–009454 | 109 | hand.s, select and confirm a new party order |
| $01:9455–9546 | 009455–009546 | 242 | hand.s, restart the list, undo the final pair or return to field and battle commands |
| $01:9547–95F7 | 009547–0095F7 | 177 | hand.s, stage one fighter and redraw names |
| $01:95F8–96AC | 0095F8–0096AC | 181 | hand.s, restore a fighter by growth path and clear unused slots while preserving Cargo |
| $01:96AD–96CC | 0096AD–0096CC | 32 | hand.s, set message speed or cancel |
| $01:96CD–970E | 0096CD–00970E | 66 | menu.s, save confirmation, slot selection and result |
| $01:970F–97A0 | 00970F–0097A0 | 146 | menu.s, restricted commands, Scouter check and battle command groups |
| $01:97A1–9801 | 0097A1–009801 | 97 | hand.s, hold for enemy status and check Frieza restrictions |
| $01:9802–988B | 009802–00988B | 138 | hand.s, battle commands, fight mode and submenu dispatch |
| $01:988C–991D | 00988C–00991D | 146 | hand.s, training fee, escape and five-card check |
| $01:991E–9A52 | 00991E–009A52 | 309 | hand.s, manual command dispatch, navigation, Goku and Dende prompts |
| $01:9A53–9AE5 | 009A53–009AE5 | 147 | hand.s, fighter panel and page to slot conversion |
| $01:9AE6–9C0B | 009AE6–009C0B | 294 | hand.s, undo a command, return its card and restore the fighter cursor |
| $01:9C0C–9CF1 | 009C0C–009CF1 | 230 | hand.s, choose a card, check school and techniques, find the first live target |
| $01:9CF2–9CFB | 009CF2–009CFB | 10 | Enemy record offsets in target order |
| $01:9CFC–9DBB | 009CFC–009DBB | 192 | hand.s, confirm or cancel a target and record the fighter and card |
| $01:9DBC–9DCB | 009DBC–009DCB | 16 | hand.s, resolve target column |
| $01:9DCC–9DF8 | 009DCC–009DF8 | 45 | hand.s, accept a target or reopen the previous group |
| $01:9DF9–9DFD | 009DF9–009DFD | 5 | Enemy slots in target order |
| $01:9DFE–9EAB | 009DFE–009EAB | 174 | hand.s, card slide, round confirmation, turn start and undo |
| $01:9EAC–9FBB | 009EAC–009FBB | 272 | hand.s, Ki checks, immediate moves, target selection and cancellation |
| $01:9FBC–A0D0 | 009FBC–00A0D0 | 277 | hand.s, Kaioken, Spirit Bomb charge and automatic targeting |
| $01:A0D1–A18D | 00A0D1–00A18D | 189 | hand.s, Dende’s level check, ally selection and once-per-round recovery |
| $01:A18E–A1B3 | 00A18E–00A1B3 | 38 | hand.s, cancel charge and slide card |
| $01:A1B4–A2AC | 00A1B4–00A2AC | 249 | hand.s, battle options, leader confirmation and restricted commands |
| $01:A2AD–A3DA | 00A2AD–00A3DA | 302 | hand.s, practice, quit confirmation, single-card turn and restricted options |
| $01:A3DB–A455 | 00A3DB–00A455 | 123 | menu.s, clear transfer queue, select fighter and switch between flight and walking |
| $01:A456–A48E | 00A456–00A48E | 57 | menu.s, check battle card restrictions |
| $01:A48F–A594 | 00A48F–00A594 | 262 | menu.s, advance the window stack and dispatch 80 drawing routines |
| $01:A595–A690 | 00A595–00A690 | 252 | menu.s, walking and flying labels, reorder lists, speed and save questions |
| $01:A691–A77A | 00A691–00A77A | 234 | menu.s, inventory pages, arrows, selection, description and card actions |
| $01:A77B–AA17 | 00A77B–00AA17 | 669 | status.s, party frame, speed, experience, school and technique list |
| $01:AA18–AB68 | 00AA18–00AB68 | 337 | hand.s, shared HP and Ki rows, recovery panels, card information and discard |
| $01:AB69–AB7D | 00AB69–00AB7D | 21 | hand.s, equip a Scouter |
| $01:AB7E–ABF1 | 00AB7E–00ABF1 | 116 | hand.s, card use and discard warnings and story messages |
| $01:ABF2–ACE4 | 00ABF2–00ACE4 | 243 | hand.s, battle summary, status icons, menu selection and page offsets |
| $01:ACE5–ACF5 | 00ACE5–00ACF5 | 17 | hand.s, battle command label selection |
| $01:ACF6–AD2F | 00ACF6–00AD2F | 58 | hand.s, battle opening announcement |
| $01:AD30–AE51 | 00AD30–00AE51 | 290 | hand.s, three fighter rows per page, arrows, portrait and details |
| $01:AE52–AF08 | 00AE52–00AF08 | 183 | hand.s, target names, HP and selected card |
| $01:AF09–AF1B | 00AF09–00AF1B | 19 | hand.s, advance to the next fighter record |
| $01:AF1C–AF25 | 00AF1C–00AF25 | 10 | Target list row offsets |
| $01:AF26 | 00AF26 | 1 | hand.s, frame-only window return |
| $01:AF27–AFC1 | 00AF27–00AFC1 | 155 | hand.s, enemy status and Scouter checks |
| $01:AFC2–AFCB | 00AFC2–00AFCB | 10 | Enemy status row offsets |
| $01:AFCC–B087 | 00AFCC–00B087 | 188 | hand.s, enemy HP gauge |
| $01:B088–B12F | 00B088–00B12F | 168 | hand.s, technique name, Ki cost, confirmation and targeting |
| $01:B130–B157 | 00B130–00B157 | 40 | hand.s, skip empty enemy positions |
| $01:B158–B178 | 00B158–00B178 | 33 | hand.s, selected technique during Body Change |
| $01:B179–B1A3 | 00B179–00B1A3 | 43 | status.s, switch technique lists during Body Change |
| $01:B1A4–B2C1 | 00B1A4–00B2C1 | 286 | card_offer.s, Spirit Bomb charge, spent wishes and restricted commands |
| $01:B2C2–B316 | 00B2C2–00B316 | 85 | card_offer.s, six card names and page arrows |
| $01:B317–B332 | 00B317–00B332 | 28 | card_offer.s, six card positions and page index |
| $01:B333–B47C | 00B333–00B47C | 330 | menu.s, speed and save windows, load prompt and three party previews |
| $01:B47D–B509 | 00B47D–00B509 | 141 | menu.s, notices, indoor commands, prompts and number display |
| $01:B50A–B559 | 00B50A–00B559 | 80 | menu.s, input handler for each window |
| $01:B55A–B7C3 | 00B55A–00B7C3 | 618 | menu.s, frame drawing, variable list heights, map clearing and transfers |
| $01:B7C4–BA29 | 00B7C4–00BA29 | 614 | menu.s, cursor animation, enemy markers and variable row counts |
| $01:BA2A–BC08 | 00BA2A–00BC08 | 479 | menu.s, direction handling, bag pages, party and enemy targeting |
| $01:BC09–BCCC | 00BC09–00BCCC | 196 | menu.s, menu and enemy names, kana accents and erasing text |
| $01:BCCD–BD31 | 00BCCD–00BD31 | 101 | status.s, blink and erase the grid cursor |
| $01:BD32–BD43 | 00BD32–00BD43 | 18 | Cursor positions in party order |
| $01:BD44–BD83 | 00BD44–00BD83 | 64 | status.s, wrap the row and column independently |
| $01:BD84–BE6F | 00BD84–00BE6F | 236 | menu.s, field and battle hand cursor, card count and selection memory |
| $01:BE70–BF8A | 00BE70–00BF8A | 283 | menu.s, stack of window groups, local dispatch and offsets |
| $01:BF8B–C128 | 00BF8B–00C128 | 414 | status.s, format stats, draw condition icons and school symbols, reset offsets |
| $01:C129–C162 | 00C129–00C162 | 58 | hand.s, unsigned 24-bit division |
| $01:C163–C235 | 00C163–00C235 | 211 | hand.s, player hand and shared card face drawing |
| $01:C236–C28D | 00C236–00C28D | 88 | hand.s, opening hand and card draw |
| $01:C28E–C2AD | 00C28E–00C2AD | 32 | standard_player_deck in src/engine/battle.c |
| $01:C2AE–C413 | 00C2AE–00C413 | 358 | hand.s, compact, refill and animate the five battle cards |
| $01:C414–C4B8 | 00C414–00C4B8 | 165 | hand.s, restore a selected card and weaken hand ranks |
| $01:C4B9–C534 | 00C4B9–00C534 | 124 | hand.s, three inventory pages and card name drawing |
| $01:C535–C583 | 00C535–00C583 | 79 | raditz.s, inventory permissions by encounter and menu |
| $01:C584–C5AB | 00C584–00C5AB | 40 | Support card properties |
| $01:C5AC–C638 | 00C5AC–00C638 | 141 | card_offer.s, card usage indicators and selected row removal |
| $01:C639–C6AD | 00C639–00C6AD | 117 | card_offer.s, add, remove and shift inventory slots and wish records |
| $01:C6AE–C6CA | 00C6AE–00C6CA | 29 | arrival.s, find a support card |
| $01:C6CB–C832 | 00C6CB–00C832 | 360 | status.s, load portrait tiles and colors and draw the four rows |
| $01:C833–C884 | 00C833–00C884 | 82 | Field portrait positions, tile origins and palette attributes |
| $01:C885–C986 | 00C885–00C986 | 258 | menu.s, copy palettes, dispatch portrait colors, draw a pose and find a free slot |
| $01:C987–CACA | 00C987–00CACA | 324 | menu.s, portrait directories, pair selection and tile transfers |
| $01:CACB–CB8A | 00CACB–00CB8A | 192 | menu.s, card prices, remaining wishes and story symbols |
| $01:CB8B–CBB2 | 00CB8B–00CBB2 | 40 | Support card prices |
| $01:CBB3–CBDD | 00CBB3–00CBDD | 43 | menu.s, flip shared lower halves of price digits |
| $01:CBDE–CC09 | 00CBDE–00CC09 | 44 | text.s, dispatch the message window by mode |
| $01:CC0A–CCB3 | 00CC0A–00CCB3 | 170 | text.s, open the window and select its text origin |
| $01:CCB4–CCC3 | 00CCB4–00CCC3 | 16 | Text origins by bank |
| $01:CCC4–CDB4 | 00CCC4–00CDB4 | 241 | text.s, dispatch the printer by speed and handle confirmation |
| $01:CDB5–CE6C | 00CDB5–00CE6C | 184 | text.s, page breaks, input, timed close and restart |
| $01:CE6D–D379 | 00CE6D–00D379 | 1,293 | text.s, print glyphs, expand variables and phrases, position portraits and update prompts |
| $01:D37A–D5D0 | 00D37A–00D5D0 | 599 | text.s, script cues, window selection, 52 action addresses, actions 0–7 and Yes/No input |
| $01:D5D1–D6F0 | 00D5D1–00D6F0 | 288 | text.s, balance, trade, receipts, service choice and support-card award |
| $01:D6F1–D7B4 | 00D6F1–00D7B4 | 196 | text.s, party HP and Ki recovery, fade waits and flash colors |
| $01:D7B5–D84E | 00D7B5–00D84E | 154 | text.s, battle and event requests, credit rewards and trade card removal |
| $01:D84F–D98C | 00D84F–00D98C | 318 | text.s, rescue and medical choices, switches, fusion and field transitions |
| $01:D98D–D9DF | 00D98D–00D9DF | 83 | text.s, ship recovery prompt and event 68 |
| $01:D9E0–DBDB | 00D9E0–00DBDB | 508 | text.s, searches, training, gravity, sound commands, party snapshot and flight |
| $01:DBDC–DC5F | 00DBDC–00DC5F | 132 | hand.s, support item dispatcher and 33 handler addresses |
| $01:DC60–DD58 | 00DC60–00DD58 | 249 | recovery.s, HP recovery and low-HP stat changes |
| $01:DD59–DE94 | 00DD59–00DE94 | 316 | recovery.s, consume card, resume field or battle, restore 50 or 25 HP and start full Ki recovery |
| $01:DE95–DECC | 00DE95–00DECC | 56 | recovery.s, Ki recovery |
| $01:DECD–DF02 | 00DECD–00DF02 | 54 | recovery.s, restore 10 Ki |
| $01:DF03–DFCB | 00DF03–00DFCB | 201 | hand.s, King Kai and Grand Elder cards |
| $01:DFCC–E01A | 00DFCC–00E01A | 79 | hand.s, choose an enemy and apply Grandpa Gohan’s card |
| $01:E01B–E065 | 00E01B–00E065 | 75 | recovery.s, combined HP and Ki updates |
| $01:E066–E0B6 | 00E066–00E0B6 | 81 | hand.s, apply Launch and reject duplicate use |
| $01:E0B7–E1D2 | 00E0B7–00E1D2 | 284 | hand.s, rank changes, technique suit and redraw |
| $01:E1D3–E2A4 | 00E1D3–00E2A4 | 210 | recovery.s, Shenron party recovery and level queue |
| $01:E2A5–E546 | 00E2A5–00E546 | 674 | porunga.s, wish menu, hand upgrade, level gain and shared BP addition |
| $01:E547–E5A1 | 00E547–00E5A1 | 91 | hand.s, advance and clamp battle power |
| $01:E5A2–E614 | 00E5A2–00E614 | 115 | porunga.s, halve enemy HP |
| $01:E615–E734 | 00E615–00E734 | 288 | hand.s, Scouter activation and BP counter |
| $01:E735–E768 | 00E735–00E768 | 52 | hand.s, select counter speed from target power |
| $01:E769–E77A | 00E769–00E77A | 18 | Battle power counter increments |
| $01:E77B–E88E | 00E77B–00E88E | 276 | hand.s, advance to the next enemy, finish or break the Scouter |
| $01:E88F–E917 | 00E88F–00E917 | 137 | hand.s, horizontal and vertical Scouter scroll setup |
| $01:E918–EA63 | 00E918–00EA63 | 332 | Two sets of Scouter offsets for 83 fighters |
| $01:EA64–EA9D | 00EA64–00EA9D | 58 | hand.s, select Yajirobe’s target |
| $01:EA9E–EB47 | 00EA9E–00EB47 | 170 | hand.s, temporary Vegeta recruitment and inventory update |
| $01:EB48–EB72 | 00EB48–00EB72 | 43 | hand.s, confirm or cancel Tail and Moon |
| $01:EB73–EBA0 | 00EB73–00EBA0 | 46 | hand.s, Bubbles activation and shared card prompt |
| $01:EBA1–EBE3 | 00EBA1–00EBE3 | 67 | field_events.s, consume Flight and begin event 72 |
| $01:EBE4–EC4B | 00EBE4–00EC4B | 104 | radar.s, open Dragon Radar and close the bag |
| $01:EC4C–EC50 | 00EC4C–00EC50 | 5 | hand.s, Frog card prompt |
| $01:EC51–EC9C | 00EC51–00EC9C | 76 | hand.s, Turtle attack and defense swap |
| $01:EC9D–ECA9 | 00EC9D–00ECA9 | 13 | raditz.s, activate the Gohan card |
| $01:ECAA–ECEC | 00ECAA–00ECEC | 67 | hand.s, story Launch message and confirmation |
| $01:ECED–ED2D | 00ECED–00ED2D | 65 | hand.s, Goku wild card |
| $01:ED2E–EDF3 | 00ED2E–00EDF3 | 198 | hand.s, Piccolo targeting, preview and enemy card replacement |
| $01:EDF4–F14F | 00EDF4–00F14F | 860 | hand.s, support card display callbacks, stat and rank previews, target offsets |
| $01:F150–F164 | 00F150–00F164 | 21 | hand.s, timed support card phases |
| $01:F165–F247 | 00F165–00F247 | 227 | recovery.s, check fighter and hand targets, show no-effect warning |
| $01:F248–F2FB | 00F248–00F2FB | 180 | recovery.s, Porunga cursor and spent wish checks |
| $01:F2FC–F2FE | 00F2FC–00F2FE | 3 | Porunga wish flags |
| $01:F2FF–F3B0 | 00F2FF–00F3B0 | 178 | hand.s, Scouter sights and animated meter |
| $01:F3B1–F3BC | 00F3B1–00F3BC | 12 | Four meter phases |
| $01:F3BD–F40F | 00F3BD–00F40F | 83 | hand.s, BP label and six decimal digits |
| $01:F410–F454 | 00F410–00F454 | 69 | hand.s, Scouter limits and overload |
| $01:F455–F46E | 00F455–00F46E | 26 | hand.s, subtract a fixed color from the battle sky |
| $01:F46F–F485 | 00F46F–00F485 | 23 | hand.s, alternating power counter sound |
| $01:F486–F4A1 | 00F486–00F4A1 | 28 | hand.s, lock matching inventory slots |
| $01:F4A2–F7F1 | 00F4A2–00F7F1 | 848 | enemy_setup.s, enemy graphics, positions, formations, stats and power variation |
| $01:F7F2–F801 | 00F7F2–00F801 | 16 | Enemy power variation |
| $01:F802–F83C | 00F802–00F83C | 59 | enemy_setup.s, deal or retain enemy cards |
| $01:F83D–F866 | 00F83D–00F866 | 42 | hand.s, reveal enemy cards |
| $01:F867–F870 | 00F867–00F870 | 10 | Enemy card positions |
| $01:F871–F91C | 00F871–00F91C | 172 | enemy_setup.s, opening advantage and power comparisons |
| $01:F91D–FA85 | 00F91D–00FA85 | 361 | enemy_setup.s, standing sprites, outer shadows and origin adjustment |
| $01:FA86–FBFF | 00FA86–00FBFF | 378 | enemy_setup.s, palette staging, sprite composition and front shadow rows |
| $01:FC00–FC22 | 00FC00–00FC22 | 35 | hand.s, locate the target in the tile map |
| $01:FC23–FC2C | 00FC23–00FC2C | 10 | Tile bases for three sprite and two background slots |
| $01:FC2D–FC86 | 00FC2D–00FC86 | 90 | Sprite and background positions |
| $01:FC87–FCA6 | 00FC87–00FCA6 | 32 | Foot positions for the two outer enemies |
| $01:FCA7–FD0F | 00FCA7–00FD0F | 105 | Fighter size classes |
| $01:FD10–FD78 | 00FD10–00FD78 | 105 | Standing shadow widths in tiles beyond the first four |
| $01:FD79–FE4A | 00FD79–00FE4A | 210 | Fighter anchors |
| $01:FE4B–FEB0 | 00FE4B–00FEB0 | 102 | enemy_setup.s, save and restore power by growth path |
| $01:FEB1–FFFF | 00FEB1–00FFFF | 335 | Unused bank tail filled with $FF |
| $02:8000–802D | 010000–01002D | 46 | Player pose list pointers |
| $02:802E–806B | 01002E–01006B | 62 | Scenery pose pointers |
| $02:806C–82FD | 01006C–0102FD | 658 | Walker lists and three player pose sets |
| $02:82FE–8301 | 0102FE–010301 | 4 | Entrance and shadow pose pointers |
| $02:8302–8583 | 010302–010583 | 642 | Sprite set lists, sheet transfers, slices and scene choices |
| $02:8584–85EB | 010584–0105EB | 104 | Shared sprite palette slots for 48 maps and 160 buildings |
| $02:8FC8–8FE1 | 010FC8–010FE1 | 26 | Six mirrored entrance sprite parts |
| Multiple ranges in $02 | scenery_addresses.inc | 1,216 | 26 shared scenery poses |
| Multiple ranges in $02 | pose_addresses.inc | 5,878 | 203 shared player, walker and screen poses |
| $02:9250–92C1 | 011250–0112C1 | 114 | cast.c, seven unreferenced sprite layouts |
| $02:9528–954B | 011528–01154B | 36 | cast.c, two walking frames |
| $02:9AE8–9AF9 | 011AE8–011AF9 | 18 | cast.c, one unreferenced sprite layout |
| $02:A264–A283 | 012264–012283 | 32 | Screen pose pointers |
| $02:A284–A596 | 012284–012596 | 787 | 152 palette pointers, 152 portrait pointers and three packed half selectors |
| $02:A597–AA93 | 012597–012A93 | 1,277 | 105 shape pointers and 26 standing layouts |
| $02:AA94–AB1F | 012A94–012B1F | 140 | Five shadow sprite lists and pointers |
| $02:AB20–AB65 | 012B20–012B65 | 70 | Five shadow tile rows and pointers |
| $02:AB66–ABBD | 012B66–012BBD | 88 | names.c, 44 pointers for the party and menu strings |
| $02:ABBE–ACE7 | 012BBE–012CE7 | 298 | names.c, shared hero names, stats, training, card and save text |
| $02:ACE8–AEA5 | 012CE8–012EA5 | 446 | 105 fighter pointers and remaining names |
| $02:AEA6–B0D8 | 012EA6–0130D8 | 563 | 69 technique and training pointers and names |
| $02:B0D9–B203 | 0130D9–013203 | 299 | Card name pointers and length-prefixed text |
| $02:B204–B213 | 013204–013213 | 16 | Label pointers and two pronouns |
| $02:B214–B7D1 | 013214–0137D1 | 1,470 | Fighter stats and rewards |
| $02:B7D2–BF0A | 0137D2–013F0A | 1,849 | Technique pointers and lists |
| $02:BF0B–C13A | 013F0B–01413A | 560 | Five slots for each of 112 formations |
| $02:C13B–D1F5 | 01413B–0151F5 | 4,283 | Growth pointers and 387 level records |
| $02:D1F6–D288 | 0151F6–015288 | 147 | field_events.s, encounter countdown, battle setup and fast flight pursuit |
| $02:D289–D313 | 015289–015313 | 139 | field_events.s, Frieza encounter selection on Namek |
| $02:D314–D33B | 015314–01533B | 40 | hand.s, Scouter lifetime |
| $02:D33C–D349 | 01533C–015349 | 14 | field_events.s, Bubbles counter |
| $02:D34A–D427 | 01534A–015427 | 222 | field_events.s, encounter groups, camera regions and pressure |
| $02:D428–D49B | 015428–01549B | 116 | field_events.s, suppress encounters by map, party and story progress |
| $02:D49C–D4A3 | 01549C–0154A3 | 8 | flight.c, pursuit counts for fast flight |
| $02:D4A4–D811 | 0154A4–015811 | 878 | Encounter regions, pressure, pointers and 25 encounter rows |
| $02:D812–D8A4 | 015812–0158A4 | 147 | field_events.s, store entry points and restore the outdoor view |
| $02:D8A5–D914 | 0158A5–015914 | 112 | training.s, group selection with 12 building IDs from C |
| $02:D915–D97C | 015915–01597C | 104 | Training opponents by building |
| $02:D97D–D9D8 | 01597D–0159D8 | 92 | training.s, room arrival positions |
| $02:D9D9–DA0D | 0159D9–015A0D | 53 | training.s, match the lead enemy against eight opponent IDs from C |
| $02:DA0E–DA15 | 015A0E–015A15 | 8 | ending.c, game-over scene selection on Namek |
| $02:DA16–DAB5 | 015A16–015AB5 | 160 | menus.c, 80 menu block pointers |
| $02:DAB6–DB02 | 015AB6–015B02 | 77 | Field commands, settings and flying options |
| $02:DB03–DB2E | 015B03–015B2E | 44 | Confirmation and message speed labels |
| $02:DB2F–DB50 | 015B2F–015B50 | 34 | Party size confirmation |
| $02:DB51–DB68 | 015B51–015B68 | 24 | Save completion message |
| $02:DB69–DBE2 | 015B69–015BE2 | 122 | Card usage, item actions, debug and sound test labels |
| $02:DBE3–DC2D | 015BE3–015C2D | 75 | Status dividers, headings and portrait mask |
| $02:DC2E–DC61 | 015C2E–015C61 | 52 | Right edge of status window |
| $02:DC62–DD51 | 015C62–015D51 | 240 | Card ranks, suits and frame |
| $02:DD52–DD6D | 015D52–015D6D | 28 | Blank card |
| $02:DD6E–DDA1 | 015D6E–015DA1 | 52 | Battle card back and palette attributes |
| $02:DDA2–DE15 | 015DA2–015E15 | 116 | Card and portrait clearing, Ki and BP labels, badge tile maps |
| $02:DE16–DE5D | 015E16–015E5D | 72 | Fallen fighter values and marker |
| $02:DE5E–DEB0 | 015E5E–015EB0 | 83 | Card use, discard and no-effect warnings |
| $02:DEB1–DEE5 | 015EB1–015EE5 | 53 | Battle, fight mode and menu labels |
| $02:DEE6–DF0B | 015EE6–015F0B | 38 | Card and column masks |
| $02:DF0C–DF6B | 015F0C–015F6B | 96 | Scouter sights and arrow tile maps |
| $02:DF6C–DFAE | 015F6C–015FAE | 67 | Three menu icons and second copy of no-effect warning |
| $02:DFAF–DFBE | 015FAF–015FBE | 16 | Battle labels with Run locked |
| $02:DFBF–DFCA | 015FBF–015FCA | 12 | Wild card suit symbol |
| $02:DFCB–DFEA | 015FCB–015FEA | 32 | Super Spirit Bomb announcement |
| $02:DFEB–E00C | 015FEB–01600C | 34 | Save slot labels |
| $02:E00D–E048 | 01600D–016048 | 60 | Three numbered save slot badges |
| $02:E049–E068 | 016049–016068 | 32 | Load confirmation and Yes/No options |
| $02:E069–E0F1 | 016069–0160F1 | 137 | Indoor and training commands, confirmation, low Ki and damaged data messages |
| $02:E0F2–E231 | 0160F2–016231 | 320 | 80 window records including dialogue frames 8 and 9 |
| $02:E232–E321 | 016232–016321 | 240 | Cursor counts and positions by window |
| $02:E322–E3FA | 016322–0163FA | 217 | 49 window group pointers and ordered window IDs |
| $02:E3FB–E41A | 0163FB–01641A | 32 | Room layout by scenery kind |
| $02:E41B–E44A | 01641B–01644A | 48 | Battle environment by map |
| $02:E44B–E4C7 | 01644B–0164C7 | 125 | Per-map scenery, layout and palette choices, and graphics pointers |
| $02:E4C8–E610 | 0164C8–016610 | 329 | Scenery pointers and lists |
| $02:E611–E612 | 016611–016612 | 2 | Unreferenced list containing scenery record 175 |
| $02:E613–EAAB | 016613–016AAB | 1,177 | Remaining lists and 231 scenery records |
| $02:EAAC–ED16 | 016AAC–016D16 | 619 | Outdoor character lists, records and visibility flags |
| $02:ED17–EE7F | 016D17–016E7F | 361 | Occupant pointers and first room lists |
| $02:EE80–EF4D | 016E80–016F4D | 206 | Remaining room lists, records and visibility flags |
| $02:EF4E–EFE0 | 016F4E–016FE0 | 147 | 15 foreground positions, 32 map pointers and shared site lists |
| $02:EFE1–F463 | 016FE1–017463 | 1,155 | debug.s, development menu, previews, party and inventory setup |
| $02:F464–FFFF | 017464–017FFF | 2,972 | $FF padding |
| $03:8000–80B9 | 018000–0180B9 | 186 | battle_commands.s, bank dispatch and average party power |
| $03:80BA–812C | 0180BA–01812C | 115 | battle_commands.s, escape thresholds and random draw |
| $03:812D–8242 | 01812D–018242 | 278 | battle_commands.s, manual and automatic command assignment, return support cards |
| $03:8243–82EC | 018243–0182EC | 170 | battle_commands.s, guest draw, Ki check and strongest available fighter |
| $03:82ED–841D | 0182ED–01841D | 305 | battle_commands.s, choose technique, school, attack and defense cards |
| $03:841E–850D | 01841E–01850D | 240 | battle_commands.s, experience thresholds, level increases, growth row and cap lookup |
| $03:850E–851A | 01850E–01851A | 13 | Experience level caps |
| $03:851B–85EF | 01851B–0185EF | 213 | battle_commands.s, scripted training, level row and path lookup |
| $03:85F0–867A | 0185F0–01867A | 139 | battle_commands.s, apply a transformation’s absolute stats |
| $03:867B–8682 | 01867B–018682 | 8 | build.c, transformation types by growth path |
| $03:8683–86EA | 018683–0186EA | 104 | reactions.s, apply Goku’s final form and reset Kaioken |
| $03:86EB–86F2 | 0186EB–0186F2 | 8 | build.c, unidentified list ending in $FF, no known reader |
| $03:86F3–8751 | 0186F3–018751 | 95 | techniques.s, technique names, hidden entries and status screen rows |
| $03:8752–884A | 018752–01884A | 249 | techniques.s, menu rows, Ki checks, move parameters and family lookup |
| $03:884B–8892 | 01884B–018892 | 72 | Ki costs |
| $03:8893–89F1 | 018893–0189F1 | 351 | techniques.s, select attack tiers and apply tactical choices |
| $03:89F2–8E7A | 0189F2–018E7A | 1,161 | techniques.s, 105 fighter strategies, tier choices and Ki checks |
| $03:8E7B–8FB4 | 018E7B–018FB4 | 314 | techniques.s, cycle affordable moves and prepare enemy commands |
| $03:8FB5–903C | 018FB5–01903C | 136 | Cycle pointers and 17 move cycles |
| $03:903D–90A5 | 01903D–0190A5 | 105 | Fighter cycle selections |
| $03:90A6–9157 | 0190A6–019157 | 178 | techniques.s, resolve hero and enemy orders and mark group attacks |
| $03:9158–91FB | 019158–0191FB | 164 | population.s, draw scenery with anchor or part clipping |
| $03:91FC–92AE | 0191FC–0192AE | 179 | population.s, load scenery, change or remove objects by story flag |
| $03:92AF–92CE | 0192AF–0192CE | 32 | 27 scenery change flags and five reserved zero bytes |
| $03:92CF–9335 | 0192CF–019335 | 103 | population.s, select map and building scenery lists |
| $03:9336–93F9 | 019336–0193F9 | 196 | population.s, load indoor residents and check visibility |
| $03:93FA–94A6 | 0193FA–0194A6 | 173 | population.s, load outdoor residents and starting poses |
| $03:94A7–953D | 0194A7–01953D | 151 | population.s, animate, mirror and draw residents |
| $03:953E–97C4 | 01953E–0197C4 | 647 | text.s, talk range, collisions, door and ladder contact, search radius |
| $03:97C5–982E | 0197C5–01982E | 106 | text.s, merchant lookup, stock copy and card attributes |
| $03:982F–994B | 01982F–01994B | 285 | Buildings, stock pointers and lists |
| $03:994C–9A27 | 01994C–019A27 | 220 | field_events.s, load and draw foreground sprites after residents |
| $03:9A28–9AA7 | 019A28–019AA7 | 128 | Walker collision bounds |
| $03:9AA8–9AE7 | 019AA8–019AE7 | 64 | Scenery collision bounds |
| $03:9AE8–9C21 | 019AE8–019C21 | 314 | text.s, speaker selection, story flag rules and counter reach |
| $03:9C22–9DF0 | 019C22–019DF0 | 463 | text.s, 96 speaker actions, gift setup, inventory and party checks |
| $03:9DF1–9FD6 | 019DF1–019FD6 | 486 | Speaker pointers and 39 reply trees |
| $03:9FD7–A24A | 019FD7–01A24A | 628 | text.s, search dialogue, rewards and traps |
| $03:A24B–A3A7 | 01A24B–01A3A7 | 349 | Search pointers and 28 reply trees |
| $03:A3A8–A6E0 | 01A3A8–01A6E0 | 825 | field_events.s, training menu, trainee selection, fees, payout and party restoration |
| $03:A6E1–AA91 | 01A6E1–01AA91 | 945 | card_offer.s, merchant dispatch, sale, purchase, receipts, repeat prompts and price display |
| $03:AA92–AB4C | 01AA92–01AB4C | 187 | card_offer.s, cursor movement and tile offset |
| $03:AB4D–AC0A | 01AB4D–01AC0A | 190 | chapters.s, full inventory prompt and discard menu |
| $03:AC0B–B587 | 01AC0B–01B587 | 2,429 | chapters.s, story command dispatcher and handlers, including scene requests |
| $03:B588–B6A1 | 01B588–01B6A1 | 282 | chapters.s, draw walkers and scenery and clear scene actors |
| $03:B6A2–B785 | 01B6A2–01B785 | 228 | chapters.s, scene dispatcher and 111 destinations |
| $03:B786–B968 | 01B786–01B968 | 483 | chapters.s, facing, dialogue frames, transitions, flight and party split |
| $03:B969–BA39 | 01B969–01BA39 | 209 | raditz.s, return position and portrait crossing |
| $03:BA3A–BA70 | 01BA3A–01BA70 | 55 | sparring.s, select and save Piccolo and revive Gohan |
| $03:BA71–BB07 | 01BA71–01BB07 | 151 | namek.s, battle rules and both diagonal passes |
| $03:BB08–BB86 | 01BB08–01BB86 | 127 | namek.s, place Cargo and initialize his guest record |
| $03:BB87–BC0D | 01BB87–01BC0D | 135 | namek.s, rescue card selection and consumption |
| $03:BC0E–BC74 | 01BC0E–01BC74 | 103 | namek.s, stand the pair up, find and dismiss walkers by kind |
| $03:BC75–BD53 | 01BC75–01BD53 | 223 | namek.s, save the guest, load the two recruits and restore the guest |
| $03:BD54–BDFE | 01BD54–01BDFE | 171 | namek.s, animate the four field sparks and play the effect cue |
| $03:BDFF–BE88 | 01BDFF–01BE88 | 138 | field_events.s, medical machine platform, fade and recovery |
| $03:BE89–BEB7 | 01BE89–01BEB7 | 47 | field_events.s, view capture, removal, window and flag helpers |
| $03:BEB8–BF57 | 01BEB8–01BF57 | 160 | field_events.s, track the last three switches and unlock the hidden passage |
| $03:BF58–C119 | 01BF58–01C119 | 450 | namek_scenes.s, room ascent, building changes, flight and landing |
| $03:C11A–C231 | 01C11A–01C231 | 280 | namek_scenes.s, group descent, flanking walkers and party snapshots |
| $03:C232–C369 | 01C232–01C369 | 312 | namek_scenes.s, Copy Man reveal, Dragon Ball dialogue and Nail’s duel |
| $03:C36A–C521 | 01C36A–01C521 | 440 | namek_scenes.s, camera shake, scattering pieces, guest dialogue and fusion |
| $03:C522–C5B9 | 01C522–01C5B9 | 152 | namek_scenes.s, revive companions and assign Piccolo’s power by level |
| $03:C5BA–C5D1 | 01C5BA–01C5D1 | 24 | Piccolo powers |
| $03:C5D2–C726 | 01C5D2–01C726 | 341 | field_events.s, Piccolo leads, training, return view and gathering allies |
| $03:C727–C855 | 01C727–01C855 | 303 | field_events.s, approach Frieza and start the reinforcement battle |
| $03:C856–C8F1 | 01C856–01C8F1 | 156 | field_events.s, mark Earth fighters, restore Goku and check training time |
| $03:C8F2–CA2C | 01C8F2–01CA2C | 315 | field_events.s, field damage, fallen hero messages and chest burst |
| $03:CA2D–CAE1 | 01CA2D–01CAE1 | 181 | field_events.s, select the Flight landing map, position and camera |
| $03:CAE2–CB80 | 01CAE2–01CB80 | 159 | field_events.s, color changes, temporary Earth fighters and party recall |
| $03:CB81–CBFE | 01CB81–01CBFE | 126 | field_events.s, recruitment check, burst animation and guest order |
| $03:CBFF–CC5B | 01CBFF–01CC5B | 93 | field_events.s, timed battle setup and round counter |
| $03:CC5C–CC5E | 01CC5C–01CC5E | 3 | dialogue.c, round limits for the three timed battles |
| $03:CC5F–CCD3 | 01CC5F–01CCD3 | 117 | field_events.s, Yamcha and Krillin checks, side battle and win count |
| $03:CCD4–CD2D | 01CCD4–01CD2D | 90 | field_events.s, training HP cutoff and gravity wins |
| $03:CD2E–CDB0 | 01CD2E–01CDB0 | 131 | field_events.s, gravity experience and level display |
| $03:CDB1–CDC4 | 01CDB1–01CDC4 | 20 | story_assets.c, gravity rewards |
| $03:CDC5–CDE6 | 01CDC5–01CDE6 | 34 | field_events.s, remaining gravity wins |
| $03:CDE7–CE24 | 01CDE7–01CE24 | 62 | field_events.s, ship door choice and room transition |
| $03:CE25–CF70 | 01CE25–01CF70 | 332 | field_events.s, survivor flags, panel, Ki trainee setup and chase damage |
| $03:CF71–CF8B | 01CF71–01CF8B | 27 | field_events.s, resume the parent event |
| $03:CF8C–CFFB | 01CF8C–01CFFB | 112 | field_events.s, party removal and Grand Elder training |
| $03:CFFC–D002 | 01CFFC–01D002 | 7 | party.c, Grand Elder fighter forms |
| $03:D003–D062 | 01D003–01D062 | 96 | field_events.s, field art, return camera and walker removal |
| $03:D063–D0C9 | 01D063–01D0C9 | 103 | field_events.s, freeze, clear and resume walkers |
| $03:D0CA–D143 | 01D0CA–01D143 | 122 | field_events.s, stage a pair, refresh the cast and trade Scouter cards |
| $03:D144–D1B3 | 01D144–01D1B3 | 112 | field_events.s, save, flash and restore the Grand Elder’s room palette |
| $03:D1B4–D248 | 01D1B4–01D248 | 149 | field_events.s, Piccolo fusion and reserve training |
| $03:D249–D24F | 01D249–01D24F | 7 | party.c, reserve fighter forms |
| $03:D250–D2CF | 01D250–01D2CF | 128 | field_events.s, remove Dragon Balls, save walkers, check inventory and restore power |
| $03:D2D0–D2F1 | 01D2D0–01D2F1 | 34 | field_events.s, reset Gohan’s form and transient party flags |
| $03:D2F2–D38A | 01D2F2–01D38A | 153 | field_events.s, map entry dispatch and invasion scene |
| $03:D38B–D3B8 | 01D38B–01D3B8 | 46 | field_events.s, set the four fighters’ poses at the invasion site |
| $03:D3B9–D4BE | 01D3B9–01D4BE | 262 | field_events.s, outdoor and indoor arrival events, flight card and flag lookup |
| $03:D4BF–D56A | 01D4BF–01D56A | 172 | battle_entry.s, story battle dispatch and 80 event destinations |
| $03:D56B–D628 | 01D56B–01D628 | 190 | battle_entry.s, opening battles and first-round positioning |
| $03:D629–D66D | 01D629–01D66D | 69 | battle_entry.s, sparring setup and opponent restoration with a fresh card |
| $03:D66E–D687 | 01D66E–01D687 | 26 | battle_entry.s, pair removal, field return and duration check |
| $03:D688–D82F | 01D688–01D82F | 424 | battle_entry.s, invasion stages, field camera and enemy waves |
| $03:D830–D92A | 01D830–01D92A | 251 | battle_entry.s, battle introductions, Goku’s duel counter, Nail and Ginyu |
| $03:D92B–DA68 | 01D92B–01DA68 | 318 | battle_entry.s, Frieza encounters, pursuit, transformations and aftermath |
| $03:DA69–DAA3 | 01DA69–01DAA3 | 59 | battle_entry.s, training messages and Piccolo’s duel counter |
| $03:DAA4–DCB1 | 01DAA4–01DCB1 | 526 | battle_entry.s, select battle introductions and message progression for 80 events |
| $03:DCB2–DD82 | 01DCB2–01DD82 | 209 | battle_entry.s, manual round dispatch and Raditz conversations |
| $03:DD83–E0A0 | 01DD83–01E0A0 | 798 | battle_entry.s, battle message dispatch and Goku’s timed arrival during the invasion |
| $03:E0A1–E14F | 01E0A1–01E14F | 175 | battle_entry.s, restore companions and record their base powers |
| $03:E150–E25B | 01E150–01E25B | 268 | battle_entry.s, interrupt the Frieza fight and save both teams |
| $03:E25C–E418 | 01E25C–01E418 | 445 | battle_entry.s, switch active teams, positions and opponents |
| $03:E419–E460 | 01E419–01E460 | 72 | save.s, store the party by character path |
| $03:E461–E48F | 01E461–01E48F | 47 | arrival.s, load a saved party member |
| $03:E490–E4BE | 01E490–01E4BE | 47 | arrival.s, copy a saved hero to the sparring opponent slot |
| $03:E4BF–E513 | 01E4BF–01E513 | 85 | arrival.s, clear active slots, save and restore marching order |
| $03:E514–E555 | 01E514–01E555 | 66 | arrival.s, store and restore the reserve party order |
| $03:E556–E80B | 01E556–01E80B | 694 | save.s, save, load, resume and check all three battery slots |
| $03:E80C–EA1D | 01E80C–01EA1D | 530 | save.s, title slot list, party grid, confirmation and resume |
| $03:EA1E–EB22 | 01EA1E–01EB22 | 261 | arrival.s, initialize a chapter, select one of 32 map entries and prepare Goku or Piccolo |
| $03:EB23–EB52 | 01EB23–01EB52 | 48 | arrival.s, start Gohan at level 5 and heal Piccolo |
| $03:EB53–EBC8 | 01EB53–01EBC8 | 118 | arrival.s, create the Earth reserves and restore Gohan and Piccolo |
| $03:EBC9–EC20 | 01EBC9–01EC20 | 88 | arrival.s, schedule Goku’s return and start event 78 |
| $03:EC21–EC62 | 01EC21–01EC62 | 66 | arrival.s, invasion party order and Goku’s training on King Kai’s planet |
| $03:EC63–ECEE | 01EC63–01ECEE | 140 | arrival.s, restore the Namek team and start event 18 |
| $03:ECEF–ED9B | 01ECEF–01ED9B | 173 | arrival.s, restore the party and prepare the Namek farewell |
| $03:ED9C–EE29 | 01ED9C–01EE29 | 142 | arrival.s, restore Gohan’s party, schedule Goku’s arrival and remove the Dragon Balls |
| $03:EE2A–EE73 | 01EE2A–01EE73 | 74 | arrival.s, restore Goku and start event 80 |
| $03:EE74–EEE1 | 01EE74–01EEE1 | 110 | arrival.s, restore the party after Porunga and start event 53 |
| $03:EEE2–EF19 | 01EEE2–01EF19 | 56 | arrival.s, restore marching order and start event 59 |
| $03:EF1A–EF28 | 01EF1A–01EF28 | 15 | sparring.s, clear chapter flags |
| $03:EF29–EFFC | 01EF29–01EFFC | 212 | arrival.s, save fallen allies, close their gaps and clear temporary teams |
| $03:EFFD–F020 | 01EFFD–01F020 | 36 | arrival.s, clear field and enemy teams |
| $03:F021–F04E | 01F021–01F04E | 46 | field_events.s, party lookup and training session reset |
| $03:F04F–F06E | 01F04F–01F06E | 32 | Training sessions per story map |
| $03:F06F–F0A6 | 01F06F–01F0A6 | 56 | walker_event.s, Goku form and party resets |
| $03:F0A7–F0E8 | 01F0A7–01F0E8 | 66 | walker_event.s, walker contact and story flags |
| $03:F0E9–F162 | 01F0E9–01F162 | 122 | 61 outdoor event pairs |
| $03:F163–F246 | 01F163–01F246 | 228 | field_events.s, map dispatch and Earth level check |
| $03:F247–F3A0 | 01F247–01F3A0 | 346 | field_events.s, trigger the invasion, check distance, restore the party and cue event 17 audio |
| $03:F3A1–F44A | 01F3A1–01F44A | 170 | field_events.s, Namek village, party and ship triggers |
| $03:F44B–F487 | 01F44B–01F487 | 61 | field_events.s, eastern cave tunnel trigger |
| $03:F488–F4AD | 01F488–01F4AD | 38 | field_events.s, start Nail’s farewell or reset the switch history |
| $03:F4AE–F560 | 01F4AE–01F560 | 179 | field_events.s, Ginyu Force pursuit and ship encounter |
| $03:F561–F582 | 01F561–01F582 | 34 | field_events.s, Goku reaches the battle on the island |
| $03:F583–F5F5 | 01F583–01F5F5 | 115 | field_events.s, trigger Nail’s encounter, the lift and the Grand Elder |
| $03:F5F6–F7A3 | 01F5F6–01F7A3 | 430 | field_events.s, boulder motion, collision, damage and recovery |
| $03:F7A4–F7F8 | 01F7A4–01F7F8 | 85 | room_entry.s, room events and outdoor dispatch |
| $03:F7F9–FB06 | 01F7F9–01FB06 | 782 | room_entry.s, resume outdoor scenes, position the companions and stage Nail’s duel |
| $03:FB07–FB41 | 01FB07–01FB41 | 59 | room_entry.s, check for Vegeta and Zarbon when returning to Namek |
| $03:FB42–FB8C | 01FB42–01FB8C | 75 | room_entry.s, select field art and center the player on return |
| $03:FB8D–FD63 | 01FB8D–01FD63 | 471 | room_entry.s, decide which scene to load after combat and party changes |
| $03:FD64–FE0D | 01FD64–01FE0D | 170 | ginyu.s, restore the party for the ship rematch |
| $03:FE0E–FE29 | 01FE0E–01FE29 | 28 | field_events.s, suspend the current event |
| $03:FE2A–FFFF | 01FE2A–01FFFF | 470 | $FF padding |
| $04:8000–81FD | 020000–0201FD | 510 | flight_plane.s, scroll transfers and Mode 7 rotation |
| $04:81FE–827D | 0201FE–02027D | 128 | impact.c, half-turn samples shared by flight, titles and ending |
| $04:827E–8449 | 02027E–020449 | 460 | flight_plane.s, tile runs, field backups, palette attributes and tile conversion |
| $04:844A–8673 | 02044A–020673 | 554 | sound.s, bank switching, command and effect queues, SPC700 upload |
| $04:8674–8A8E | 020674–020A8E | 1,051 | flight_scenes.s, load, position and display flight and impact graphics |
| $04:8A8F–8ABB | 020A8F–020ABB | 45 | Follow-up turn angles |
| $04:8ABC–8D16 | 020ABC–020D16 | 603 | flight_scenes.s, camera motion, banking and impact flash |
| $04:8D17–8D8C | 020D17–020D8C | 118 | flyers.c, zoom directories and stages from engine/impact.c |
| $04:8D8D–8FC1 | 020D8D–020FC1 | 565 | flight_scenes.s, backdrop pulse, split view and speed line animation |
| $04:8FC2–8FEE | 020FC2–020FEE | 45 | Speed line colors |
| $04:8FEF–90FC | 020FEF–0210FC | 270 | Flight drawing, layout and palette selections |
| $04:90FD–9112 | 0210FD–021112 | 22 | Impact sheet selections |
| $04:9113–9128 | 021113–021128 | 22 | Impact layout selections |
| $04:9129–913E | 021129–02113E | 22 | Impact color selections |
| $04:913F–9186 | 02113F–021186 | 72 | Flight drawing pointers |
| $04:9187–919E | 021187–02119E | 24 | Impact drawing and layout pointers |
| $04:919F–9225 | 02119F–021225 | 135 | Flight palette pointers |
| $04:9226–9234 | 021226–021234 | 15 | Impact palette pointers |
| $04:9235–9393 | 021235–021393 | 351 | scene_setup.s, scene selection and HDMA setup |
| $04:9394–9568 | 021394–021568 | 469 | scene_setup.s, scanline effects and layer settings |
| $04:9569–9743 | 021569–021743 | 475 | scene_setup.s, portrait reset, color fades, field backups and actor placement |
| $04:9744–97B0 | 021744–0217B0 | 109 | Chapter cast pointers, positions and poses |
| $04:97B1–97FB | 0217B1–0217FB | 75 | scene_setup.s, place the player |
| $04:97FC–9873 | 0217FC–021873 | 120 | story.c, twelve player positions and poses with pointers |
| $04:9874–98B5 | 021874–0218B5 | 66 | scene_setup.s, place the scenery |
| $04:98B6–9903 | 0218B6–021903 | 78 | Chapter scenery pointers and positions |
| $04:9904–9A0D | 021904–021A0D | 266 | scene_setup.s, initialize, skip and leave a scene |
| $04:9A0E–9A7D | 021A0E–021A7D | 112 | story.c, sound, next state, scene and map for 28 exits |
| $04:9A7E–9C31 | 021A7E–021C31 | 436 | scene_setup.s, text scrolling, display profiles and camera setup |
| $04:9C32–9CA8 | 021C32–021CA8 | 119 | story.c, map and camera positions with 27 pointers |
| $04:9CA9–9D4C | 021CA9–021D4C | 164 | scene_setup.s, sprite selection and foreground separation |
| $04:9D4D–9D8C | 021D4D–021D8C | 64 | launch.s, star colors and scene resource selection |
| $04:9D8D–9DAC | 021D8D–021DAC | 32 | Scene resource IDs |
| $04:9DAD–9FDB | 021DAD–021FDB | 559 | prologue.s, saved party lookup, graphics transfers and scene audio commands |
| $04:9FDC–A303 | 021FDC–022303 | 808 | prologue.s, Raditz arrival, narration, camera motion and departure |
| $04:A304–A45D | 022304–02245D | 346 | prologue.s, chase sequence with messages 71–73 |
| $04:A45E–A689 | 02245E–022689 | 556 | prologue.s, chapter movement, facing, foot animation and flight |
| $04:A68A–A81D | 02268A–02281D | 404 | prologue.s, two space pods and message 87 |
| $04:A81E–A914 | 02281E–022914 | 247 | prologue.s, takeoff sequence with messages 74–75 |
| $04:A915–A95D | 022915–02295D | 73 | prologue.s, scene transition and sound port handshake |
| $04:A95E–AA07 | 02295E–022A07 | 170 | launch.s, land the Namekian ship and resume the second page |
| $04:AA08–AA31 | 022A08–022A31 | 42 | launch.s, prepare the approach to Namek |
| $04:AA32–AB7E | 022A32–022B7E | 333 | saiyan_arrival.s, set up the descent, rocky field and flying sprites |
| $04:AB7F–AD47 | 022B7F–022D47 | 457 | saiyan_arrival.s, pod impact, emergence, dialogue 68 and zoom transition |
| $04:AD48–AEA0 | 022D48–022EA0 | 345 | saiyan_arrival.s, flight formation and narration 122 |
| $04:AEA1–AF15 | 022EA1–022F15 | 117 | saiyan_arrival.s, project the fighters, trim the horizon and load both cameras |
| $04:AF16–AF35 | 022F16–022F35 | 32 | Initial camera settings for Nappa and Vegeta |
| $04:AF36–AF8B | 022F36–022F8B | 86 | saiyan_arrival.s, compute both flight matrices |
| $04:AF8C–B04B | 022F8C–02304B | 192 | saiyan_arrival.s, rotate, zoom and move the split between the two views |
| $04:B04C–B095 | 02304C–023095 | 74 | saiyan_arrival.s, write scroll, matrix and pivot values for each view |
| $04:B096–B09D | 023096–02309D | 8 | Rocky field colors for the Saiyan landing |
| $04:B09E–B29A | 02309E–02329A | 509 | launch.s, Vegeta’s retreat, pod flight and King Kai’s response |
| $04:B29B–B3E3 | 02329B–0233E3 | 329 | wishes.s, load the dragon, scenery, palettes and dialogue frame |
| $04:B3E4–B537 | 0233E4–023537 | 340 | wishes.s, script 86, face animation, horns and Porunga’s glow |
| $04:B538–B557 | 023538–023557 | 32 | story.c, face pointers and Porunga horn and crown placements |
| $04:B558–B656 | 023558–023656 | 255 | wishes.s, darken the sky and load the light column |
| $04:B657–B6F2 | 023657–0236F2 | 156 | wishes.s, raise the beam and scroll the streaks |
| $04:B6F3–B755 | 0236F3–023755 | 99 | wishes.s, four flashes and sprite palette backup |
| $04:B756–B823 | 023756–023823 | 206 | wishes.s, restore the body and ground maps |
| $04:B824–B883 | 023824–023883 | 96 | wishes.s, brighten the dragon and resume the message |
| $04:B884–B905 | 023884–023905 | 130 | wishes.s, clear the column, dim the sky and cycle beam colors |
| $04:B906–BA1B | 023906–023A1B | 278 | launch.s, load ship and scenery tiles and prepare Namek colors |
| $04:BA1C–BABD | 023A1C–023ABD | 162 | launch.s, script 89 and the first ship's ascent |
| $04:BABE–BAD6 | 023ABE–023AD6 | 25 | launch.s, cruise through the two star layers |
| $04:BAD7–BAF8 | 023AD7–023AF8 | 34 | launch.s, brighten the background palette |
| $04:BAF9–BB24 | 023AF9–023B24 | 44 | launch.s, fade toward the star palette |
| $04:BB25–BB50 | 023B25–023B50 | 44 | launch.s, restore Namek colors |
| $04:BB51–BB70 | 023B51–023B70 | 32 | launch.s, shake the launch pad |
| $04:BB71–BC50 | 023B71–023C50 | 224 | namek_village.s, load the village and Frieza’s pod |
| $04:BC51–BD89 | 023C51–023D89 | 313 | namek_village.s, scripts 99 and 100 and battle transitions |
| $04:BD8A–BE3E | 023D8A–023E3E | 181 | namek_village.s, draw and hover the two pod sections and shade sprites |
| $04:BE3F–BFC6 | 023E3F–023FC6 | 392 | namek_village.s, Vegeta and Zarbon, script 205 and battle transition |
| $04:BFC7–C0A3 | 023FC7–0240A3 | 221 | force.s, prepare the field and load each member’s flight plane |
| $04:C0A4–C0D7 | 0240A4–0240D7 | 52 | story.c, five flight camera records and dispatch padding |
| $04:C0D8–C216 | 0240D8–024216 | 319 | force.s, load the Ginyu Force group pose |
| $04:C217–C30E | 024217–02430E | 248 | force.s, scene 15 dispatch, field dialogue and flight updates |
| $04:C30F–C452 | 02430F–024452 | 324 | force.s, individual camera paths for the five fighters |
| $04:C453–C4C7 | 024453–0244C7 | 117 | force.s, team reveal, script 105 and event 47 handoff |
| $04:C4C8–C582 | 0244C8–024582 | 187 | force.s, reflect the radial background and cycle highlights |
| $04:C583–C621 | 024583–024621 | 159 | force.s, place and draw the Dragon Balls |
| $04:C622–C677 | 024622–024677 | 86 | force.s, step the flight zoom and trigger the pass sound |
| $04:C678–C69C | 024678–02469C | 37 | story.c, Ginyu Force zoom directory and seven steps |
| $04:C69D–C714 | 02469D–024714 | 120 | force.s, name scripts 197–201, camera shake and release |
| $04:C715–C8AE | 024715–0248AE | 410 | launch.s, landing scene and transition to the field |
| $04:C8AF–C8D2 | 0248AF–0248D2 | 36 | launch.s, draw the capsule and position its shadow |
| $04:C8D3–C8F7 | 0248D3–0248F7 | 37 | Hatch and landing gear animation |
| $04:C8F8–C904 | 0248F8–024904 | 13 | launch.s, select a ship pose |
| $04:C905–C91D | 024905–02491D | 25 | launch.s, scroll the two sky layers during capsule flight |
| $04:C91E–C944 | 02491E–024944 | 39 | launch.s, blend the sky colors |
| $04:C945–CA52 | 024945–024A52 | 270 | launch.s, star movement and descent to the surface |
| $04:CA53–CB0A | 024A53–024B0A | 184 | recovery_ship.s, load exterior, ship corridor and chamber |
| $04:CB0B–CD1A | 024B0B–024D1A | 528 | recovery_ship.s, scripts 163–165 and scene transitions |
| $04:CD1B–CD90 | 024D1B–024D90 | 118 | recovery_ship.s, carry Goku through the corridor |
| $04:CD91–CD9A | 024D91–024D9A | 10 | story.c, recovery route and chamber lid stop |
| $04:CD9B–CDBE | 024D9B–024DBE | 36 | recovery_ship.s, tint the chamber palette |
| $04:CDBF–CE8F | 024DBF–024E8F | 209 | namek_wishes.s, load Porunga, landing and Vegeta scenes |
| $04:CE90–D20D | 024E90–02520D | 894 | namek_wishes.s, scripts 172–176 and wish selection |
| $04:D20E–D321 | 02520E–025321 | 276 | namek_wishes.s, draw the cast and restore the sky |
| $04:D322–D39A | 025322–02539A | 121 | namek_wishes.s, selection cursor, rewards and portrait |
| $04:D39B–D467 | 02539B–025467 | 205 | snake_way.s, load the road and clouds |
| $04:D468–D545 | 025468–025545 | 222 | snake_way.s, scroll both layers and fly past the narration |
| $04:D546–D708 | 025546–025708 | 451 | launch.s, prepare and run the capsule launch |
| $04:D709–D85A | 025709–02585A | 338 | recovery_ship.s, open the chamber and launch Goku |
| $04:D85B–D89C | 02585B–02589C | 66 | chapters.s, prepare the narration screen |
| $04:D89D–D936 | 02589D–025936 | 154 | chapters.s, narration and transition dispatch |
| $04:D937–D9F6 | 025937–0259F6 | 192 | 32 narration entries packed as five tables |
| $04:D9F7–DA57 | 0259F7–025A57 | 97 | chapters.s, choose the party for narration |
| $04:DA58–DE9E | 025A58–025E9E | 1,095 | Flight tile layouts |
| $04:DE9F–E2CE | 025E9F–0262CE | 1,072 | Shenron light column and shared scrolling streaks |
| $04:E2CF–E753 | 0262CF–026753 | 1,157 | Shenron and Porunga body and scenery maps |
| $04:E754–E83E | 026754–02683E | 235 | Snake Way road and cloud layouts |
| $04:E83F–EA63 | 02683F–026A63 | 549 | Ginyu Force and village background layouts |
| $04:EA64–EB4A | 026A64–026B4A | 231 | Frieza’s transformation, torso tilemap |
| $04:EB4B–EC64 | 026B4B–026C64 | 282 | Porunga light column with lightning |
| $04:EC65–EEA4 | 026C65–026EA4 | 576 | Eight dragon sprite poses including the island flash |
| $04:EEA5–EEE6 | 026EA5–026EE6 | 66 | story.c, centered 4 × 4 sprite layout |
| $04:EEE7–EF90 | 026EE7–026F90 | 170 | Namekian ship hull, 42 sprite pieces |
| $04:EF91–F486 | 026F91–027486 | 1,270 | Five Capsule Corp ship sprite layouts |
| $04:F487–F4A0 | 027487–0274A0 | 26 | Namekian ship shadow, six mirrored pieces |
| $04:F4A1–F4C2 | 0274A1–0274C2 | 34 | Launch shadow, eight mirrored pieces |
| $04:F4C3–F834 | 0274C3–027834 | 882 | Frieza’s hover pod and three Ginyu Force sprite layouts |
| $04:F835–FBEA | 027835–027BEA | 950 | Frieza’s transformation, sprite layouts |
| $04:FBEB–FFD2 | 027BEB–027FD2 | 1,000 | Speed lines, three layouts reflected into four quadrants |
| $04:FFD3–FFE4 | 027FD3–027FE4 | 18 | story.c, centered 2 × 2 sprite layout |
| $04:FFE5–FFFF | 027FE5–027FFF | 27 | Bank fill |
| $05:8000–8205 | 028000–028205 | 518 | reactions.s, configure the battle screen, plan both sides and save field state |
| $05:8206–8335 | 028206–028335 | 304 | reactions.s, update battle sprites and restore scroll registers for each frame |
| $05:8336–8402 | 028336–028402 | 205 | reactions.s, dispatch the 29 battle phases and initialize the round |
| $05:8403–849E | 028403–02849E | 156 | reactions.s, round announcements, group continuation and Vegeta’s first strike |
| $05:849F–84E4 | 02849F–0284E4 | 70 | reactions.s, temporarily move a hero to the enemy roster |
| $05:84E5–850E | 0284E5–02850E | 42 | raditz.s, queue the guest attack |
| $05:850F–855F | 02850F–02855F | 81 | reactions.s, stage Gohan and announce the transformation |
| $05:8560–8583 | 028560–028583 | 36 | reactions.s, switch both background pages for the next pair |
| $05:8584–8609 | 028584–028609 | 134 | reactions.s, check gravity training, held fighters, disabled turns and retreat |
| $05:860A–865C | 02860A–02865C | 83 | reactions.s, trigger fear or hidden power on Gohan’s turn |
| $05:865D–86BF | 02865D–0286BF | 99 | reactions.s, check both partners and replace an unavailable paired technique |
| $05:86C0–86DD | 0286C0–0286DD | 30 | reactions.s, queue the first strike message |
| $05:86DE–871C | 0286DE–02871C | 63 | reactions.s, set up both combatants and their poses |
| $05:871D–8729 | 02871D–028729 | 13 | reactions.s, clear the effect slots |
| $05:872A–8771 | 02872A–028771 | 72 | reactions.s, load graphics for the selected pair |
| $05:8772–87B7 | 028772–0287B7 | 70 | reactions.s, check the attacker and fallen allies for Super Saiyan |
| $05:87B8–8886 | 0287B8–028886 | 207 | reactions.s, dispatch the group 78 exit and special battle messages |
| $05:8887–88D2 | 028887–0288D2 | 76 | reactions.s, select technique animation and Spirit Bomb charge or release |
| $05:88D3–8B35 | 0288D3–028B35 | 611 | reactions.s, time the first strike, calculate impact, show results and share damage during the Raditz hold |
| $05:8B36–8B4C | 028B36–028B4C | 23 | reactions.s, skip reactions for group attacks |
| $05:8B4D–8DAD | 028B4D–028DAD | 609 | reactions.s, resolve follow-ups, counters, escape, Vegeta interception and special strikes |
| $05:8DAE–8DC3 | 028DAE–028DC3 | 22 | reactions.s, resume the attack or end the turn after Gohan’s message |
| $05:8DC4–90B2 | 028DC4–0290B2 | 751 | training.s, battle results, ship victory, card drops, experience and level display |
| $05:90B3–92A3 | 0290B3–0292A3 | 497 | training.s, resume turns, group 85 defeat scene and scripted damage exchange |
| $05:92A4–92C8 | 0292A4–0292C8 | 37 | reactions.s, dispatch the next scripted battle step |
| $05:92C9–92FA | 0292C9–0292FA | 50 | reactions.s, finish the transformation turn |
| $05:92FB–9365 | 0292FB–029365 | 107 | reactions.s, finish actor updates, count a session and apply the Ki award |
| $05:9366–936F | 029366–02936F | 10 | dialogue.c, five maximum Ki gains and five costs in percent |
| $05:9370–9390 | 029370–029390 | 33 | reactions.s, load the optional guest sprite |
| $05:9391–94A0 | 029391–0294A0 | 272 | reactions.s, prepare the battle text window, names and technique inserts |
| $05:94A1–9569 | 0294A1–029569 | 201 | reactions.s, draw enemy attack, defense and suit from the two random streams |
| $05:956A–95C8 | 02956A–0295C8 | 95 | reactions.s, step through fighter and pose previews |
| $05:95C9–95F5 | 0295C9–0295F5 | 45 | reactions.s, queue the attacker’s flight view |
| $05:95F6–9625 | 0295F6–029625 | 48 | reactions.s, select impact sound by attacker pose and frame parity |
| $05:9626–96D6 | 029626–0296D6 | 177 | reactions.s, draw sprite lists with byte-wrapped coordinates and update the size bits |
| $05:96D7–96EC | 0296D7–0296EC | 22 | reactions.s, advance to the next fighter slot |
| $05:96ED–9700 | 0296ED–029700 | 20 | reactions.s, decode graphics and transfer to VRAM |
| $05:9701–97C8 | 029701–0297C8 | 200 | reactions.s, reset battle state, record initial enemies and expire turn effects |
| $05:97C9–9885 | 0297C9–029885 | 189 | training.s, select field, game over, rematch or ending |
| $05:9886–9A73 | 029886–029A73 | 494 | training.s, scroll battle layers, select landscape and load palettes and pages |
| $05:9A74–9AFE | 029A74–029AFE | 139 | training.s, queue scene transfers and restore colors |
| $05:9AFF–9B90 | 029AFF–029B90 | 146 | training.s, select the actor, refresh the pose and choose a sprite renderer |
| $05:9B91–9C0A | 029B91–029C0A | 122 | training.s, align the drawing origin by pose and sheet |
| $05:9C0B–9C56 | 029C0B–029C56 | 76 | Melee pose directions and sheet distances |
| $05:9C57–9C80 | 029C57–029C80 | 42 | reactions.s, restore the acting side after counters |
| $05:9C81–9CAE | 029C81–029CAE | 46 | reactions.s, clear group mode after the last strike |
| $05:9CAF–9D8C | 029CAF–029D8C | 222 | reactions.s, pay Ki, expire Kaioken and write back both fighters |
| $05:9D8D–9D96 | 029D8D–029D96 | 10 | reactions.s, branch to the outcome check for fighter 83 |
| $05:9D97–9E2C | 029D97–029E2C | 150 | ginyu.s, resolve a knockout after Body Change |
| $05:9E2D–9EC0 | 029E2D–029EC0 | 148 | ginyu.s, swap a temporary opponent and scan eligible heroes |
| $05:9EC1–9F06 | 029EC1–029F06 | 70 | ginyu.s, force the duel exchange at 1 HP |
| $05:9F07–9FA7 | 029F07–029FA7 | 161 | reactions.s, choose action cost and check for a redraw |
| $05:9FA8–A029 | 029FA8–02A029 | 130 | reactions.s, check defeat, victory and training timeout |
| $05:A02A–A03D | 02A02A–02A03D | 20 | reactions.s, saturate spent points at seven |
| $05:A03E–A055 | 02A03E–02A055 | 24 | Action costs by rate and random sample |
| $05:A056–A135 | 02A056–02A135 | 224 | reactions.s, draw and plan a repeat action for either side |
| $05:A136–A15E | 02A136–02A15E | 41 | reactions.s, select regional or group-specific loss check |
| $05:A15F–A17E | 02A15F–02A17E | 32 | Field defeat rules |
| $05:A17F–A27D | 02A17F–02A27D | 255 | reactions.s, required fighters, committed commands and opponent checks |
| $05:A27E–A2BD | 02A27E–02A2BD | 64 | reactions.s, format damage and check disabling hits |
| $05:A2BE–A331 | 02A2BE–02A331 | 116 | ginyu.s, restore a prior exchange and check the duel, Frog and hit |
| $05:A332–A393 | 02A332–02A393 | 98 | ginyu.s, check quarter HP and select a substitute enemy |
| $05:A394–A3AD | 02A394–02A3AD | 26 | raditz.s, Special Beam Cannon during the hold |
| $05:A3AE–A434 | 02A3AE–02A434 | 135 | raditz.s, minimum grade and gravity training result messages |
| $05:A435–A580 | 02A435–02A580 | 332 | raditz.s, damage, knockout, HP thresholds and Great Ape reversion |
| $05:A581–A611 | 02A581–02A611 | 145 | raditz.s, technique messages and disabling effects |
| $05:A612–A657 | 02A612–02A657 | 70 | reactions.s, install Great Ape form and multiply battle power |
| $05:A658–A682 | 02A658–02A682 | 43 | reactions.s, group disable and substitution messages |
| $05:A683–A6B9 | 02A683–02A6B9 | 55 | ginyu.s, dispatch Body Change and Frog messages |
| $05:A6BA–A87A | 02A6BA–02A87A | 449 | ginyu.s, HP and Ki drains, power boosts, status changes and disable duration |
| $05:A87B–A8BC | 02A87B–02A8BC | 66 | reactions.s, apply Kaioken and Spirit Bomb charge effects |
| $05:A8BD–A97F | 02A8BD–02A97F | 195 | reactions.s, select hit messages, extend effects and roll durations |
| $05:A980–A9A9 | 02A980–02A9A9 | 42 | Disable durations, slot masks and Ki drain divisors |
| $05:A9AA–AA11 | 02A9AA–02AA11 | 104 | ginyu.s, remove a fighter and update the enemy count or ally defeat mask |
| $05:AA12–AA29 | 02AA12–02AA29 | 24 | ginyu.s, conditional message 93 |
| $05:AA2A–AA83 | 02AA2A–02AA83 | 90 | reactions.s, start or continue a group attack |
| $05:AA84–AB5F | 02AA84–02AB5F | 220 | reactions.s, select attack text and prepare Kaioken or Spirit Bomb |
| $05:AB60–AC02 | 02AB60–02AC02 | 163 | reactions.s, boost base power, format the factor and check defender HP |
| $05:AC03–AC25 | 02AC03–02AC25 | 35 | raditz.s, prepare Goku’s hold |
| $05:AC26–ACDD | 02AC26–02ACDD | 184 | reactions.s, check Gohan’s level, enemy power and party HP |
| $05:ACDE–AD8F | 02ACDE–02AD8F | 178 | reactions.s, Vegeta’s refusal, shield and priority check |
| $05:AD90–AD94 | 02AD90–02AD94 | 5 | reactions.s, five bytes of unknown purpose before the options |
| $05:AD95–AD9C | 02AD95–02AD9C | 8 | reactions.s, Vegeta’s choices by frame |
| $05:AD9D–ADC6 | 02AD9D–02ADC6 | 42 | reactions.s, load the actor and reuse a selected group target |
| $05:ADC7–AE94 | 02ADC7–02AE94 | 206 | reactions.s, resolve the target and load the active fighters |
| $05:AE95–AED6 | 02AE95–02AED6 | 66 | reactions.s, find a fighter by base identity on either side |
| $05:AED7–AF58 | 02AED7–02AF58 | 130 | Select gravity, guest, scripted and large-form animations |
| $05:AF59–B009 | 02AF59–02B009 | 177 | reactions.s, select a basic attack and apply overrides |
| $05:B00A–B044 | 02B00A–02B044 | 59 | Compute remaining gravity HP in tenths |
| $05:B045–B10F | 02B045–02B10F | 203 | reactions.s, stage both fighters and load their palettes |
| $05:B110–B130 | 02B110–02B130 | 33 | reactions.s, clear actor state and focus on attacker or defender |
| $05:B131–B19C | 02B131–02B19C | 108 | reactions.s, choose victory cards and apply encounter guarantees |
| $05:B19D–B20D | 02B19D–02B20D | 113 | reactions.s, mark techniques that target the whole party |
| $05:B20E–B2B8 | 02B20E–02B2B8 | 171 | reactions.s, compare initiative and resolve ties |
| $05:B2B9–B3EC | 02B2B9–02B3EC | 308 | reactions.s, select a strategy, body exchange fallback and random targets |
| $05:B3ED–B414 | 02B3ED–02B414 | 40 | Cumulative thresholds from the C targeting weights |
| $05:B415–B571 | 02B415–02B571 | 349 | reactions.s, compare HP, power and fighter identities |
| $05:B572–B593 | 02B572–02B593 | 34 | reactions.s, fighter type and school bonus eligibility |
| $05:B594–B5E2 | 02B594–02B5E2 | 79 | reactions.s, Great Ape forms and party restoration |
| $05:B5E3–B654 | 02B5E3–02B654 | 114 | reactions.s, hit score and accuracy retry |
| $05:B655–B6B1 | 02B655–02B6B1 | 93 | reactions.s, count eligible targets |
| $05:B6B2–B75F | 02B6B2–02B75F | 174 | reactions.s, select both fighters, apply the school bonus and compare power |
| $05:B760–B788 | 02B760–02B788 | 41 | reactions.s, count successive attacks against one target |
| $05:B789–B7AB | 02B789–02B7AB | 35 | reactions.s, attack and defense thresholds and rank conversion |
| $05:B7AC–B7FB | 02B7AC–02B7FB | 80 | reactions.s, roll the technique strength bonus |
| $05:B7FC–B9D2 | 02B7FC–02B9D2 | 471 | reactions.s, scale attack and resistance, divide, grade and cap damage |
| $05:B9D3–BA03 | 02B9D3–02BA03 | 49 | raditz.s, adjust impact against Raditz |
| $05:BA04–BA8A | 02BA04–02BA8A | 135 | reactions.s, roll for a dash punch using both fighters’ effective power |
| $05:BA8B–BB68 | 02BA8B–02BB68 | 222 | reactions.s, decide whether the attacker strikes again and select accuracy |
| $05:BB69–BBAE | 02BB69–02BBAE | 70 | reactions.s, choose attack strength and apply bonuses |
| $05:BBAF–BBBB | 02BBAF–02BBBB | 13 | reactions.s, look up the basic move |
| $05:BBBC–BBF0 | 02BBBC–02BBF0 | 53 | reactions.s, apply technique and status penalties to defense |
| $05:BBF1–BC5A | 02BBF1–02BC5A | 106 | reactions.s, decide whether the defender counters and exchange sides |
| $05:BC5B–BD3A | 02BC5B–02BD3A | 224 | reactions.s, select and test the acting fighter’s retreat rule |
| $05:BD3B–BDAE | 02BD3B–02BDAE | 116 | reactions.s, find the next target and return the attacker |
| $05:BDAF–BE11 | 02BDAF–02BE11 | 99 | reactions.s, apply minimum hit grades and subtract 24-bit damage |
| $05:BE12–BECA | 02BE12–02BECA | 185 | reactions.s, prepare single fighters, formations and sheet selection |
| $05:BECB–BF2B | 02BECB–02BF2B | 97 | reactions.s, queue a fighter tile transfer |
| $05:BF2C–C028 | 02BF2C–02C028 | 253 | reactions.s, expand sprite positions, tile indices and orientation flags |
| $05:C029–C07A | 02C029–02C07A | 82 | reactions.s, load direct and multi-strip drawings |
| $05:C07B–C0EC | 02C07B–02C0EC | 114 | reactions.s, load fighter sheet and palette, saving colours for flash recovery |
| $05:C0ED–C1BB | 02C0ED–02C1BB | 207 | reactions.s, alternate fighter flashes with saved colours every four frames |
| $05:C1BC–C1C7 | 02C1BC–02C1C7 | 12 | Red, yellow and white highlights and outline colours from melee.c |
| $05:C1C8–C1ED | 02C1C8–02C1ED | 38 | reactions.s, select a fighter flash |
| $05:C1EE–C272 | 02C1EE–02C272 | 133 | reactions.s, apply a fade to a pending sprite transfer |
| $05:C273–C292 | 02C273–02C292 | 32 | Fade-in masks, including the extra opening step |
| $05:C293–C2B2 | 02C293–02C2B2 | 32 | Fade-out masks, including the extra opening step |
| $05:C2B3–C2E1 | 02C2B3–02C2E1 | 47 | reactions.s, advance the timed effect |
| $05:C2E2–C41E | 02C2E2–02C41E | 317 | reactions.s, place and scale fighter shadows |
| $05:C41F–C44F | 02C41F–02C44F | 49 | reactions.s, resume play after scripted fights |
| $05:C450–C45E | 02C450–02C45E | 15 | Scripted exit states from progression.c |
| $05:C45F–C467 | 02C45F–02C467 | 9 | reactions.s, dispatch the form change |
| $05:C468–C6C6 | 02C468–02C6C6 | 607 | reactions.s, dispatch story scenes and set up the fighters and guest |
| $05:C6C7–C781 | 02C6C7–02C781 | 187 | reactions.s, Vegeta and Zarbon action and dialogue sequence |
| $05:C782–C892 | 02C782–02C892 | 273 | reactions.s, Nappa attacks up to four party members |
| $05:C893–C89F | 02C893–02C89F | 13 | reactions.s, Piccolo scene dispatch |
| $05:C8A0–C91C | 02C8A0–02C91C | 125 | reactions.s, advance the recovery level queue |
| $05:C91D–C939 | 02C91D–02C939 | 29 | training.s, find first occupied selection |
| $05:C93A–C95A | 02C93A–02C95A | 33 | training.s, fetch next level threshold |
| $05:C95B–C98E | 02C95B–02C98E | 52 | training.s, solo exercise setup |
| $05:C98F–CA0F | 02C98F–02CA0F | 129 | training.s, start an action and clear effects |
| $05:CA10–CAF9 | 02CA10–02CAF9 | 234 | training.s, update actors, select attacker or defender scripts and dispatch commands |
| $05:CAFA–CC03 | 02CAFA–02CC03 | 266 | action_cast.s, 133 action command pointers |
| $05:CC04–CC91 | 02CC04–02CC91 | 142 | training.s, set flags, check Ki, count presses and trigger aura changes |
| $05:CC92–CF07 | 02CC92–02CF07 | 630 | ape.s, load, place, move and release large battle sprites, save and restore effects |
| $05:CF08–D117 | 02CF08–02D117 | 528 | action_cast.s, guest fighters and two- and four-body attacks |
| $05:D118–D1D5 | 02D118–02D1D5 | 190 | reactions.s, level messages, Ki gain and cost calculations |
| $05:D1D6–D1E0 | 02D1D6–02D1E0 | 11 | reactions.s, wait for the battle message to finish |
| $05:D1E1–D28C | 02D1E1–02D28C | 172 | action_cast.s, Frog, extended beam branches and Body Change setup |
| $05:D28D–D305 | 02D28D–02D305 | 121 | ginyu.s, exchange combatants during Body Change |
| $05:D306–D407 | 02D306–02D407 | 258 | action_cast.s, aura levels, Copy Man, portrait reload and Great Ape changes |
| $05:D408–D43C | 02D408–02D43C | 53 | reactions.s, change a battle portrait without replacing the fighter |
| $05:D43D–D530 | 02D43D–02D530 | 244 | reactions.s, actor script branches, jumps and completion bits |
| $05:D531–D571 | 02D531–02D571 | 65 | reactions.s, time pose changes and waits |
| $05:D572–D7CD | 02D572–02D7CD | 604 | reactions.s, actor movement, ground limits, sway and tremble |
| $05:D7CE–D801 | 02D7CE–02D801 | 52 | reactions.s, update fighter appearance, overlay and pose |
| $05:D802–D8DA | 02D802–02D8DA | 217 | reactions.s, conditional poses, grade branches and actor visibility |
| $05:D8DB–D90C | 02D8DB–02D90C | 50 | reactions.s, scroll the two layers after a kick |
| $05:D90D–D96F | 02D90D–02D96F | 99 | reactions.s, set actor coordinates and center the pose |
| $05:D970–DA8C | 02D970–02DA8C | 285 | reactions.s, side positioning, camera control, synchronization, flips and spin |
| $05:DA8D–DCDD | 02DA8D–02DCDD | 593 | reactions.s, impact views, sparks and terrain effects |
| $05:DCDE–DD28 | 02DCDE–02DD28 | 75 | reactions.s, play a sound or release the last looping battle effect |
| $05:DD29–DD50 | 02DD29–02DD50 | 40 | reactions.s, focus the view relative to the attacker |
| $05:DD51–DD68 | 02DD51–02DD68 | 24 | reactions.s, advance the action script and reset its timer |
| $05:DD69–DDF3 | 02DD69–02DDF3 | 139 | reactions.s, fractional coordinate updates and paired power check |
| $05:DDF4–DE62 | 02DDF4–02DE62 | 111 | reactions.s, resolve fighter-specific effects |
| $05:DE63–DEA0 | 02DE63–02DEA0 | 62 | melee.c and build.c, three effect families with fallback choices |
| $05:DEA1–DEB1 | 02DEA1–02DEB1 | 17 | reactions.s, convert a variant to an effect number |
| $05:DEB2–DEC2 | 02DEB2–02DEC2 | 17 | melee.c, attack effect IDs |
| $05:DEC3–DFC1 | 02DEC3–02DFC1 | 255 | reactions.s, paired poses, contact positions and strike sound |
| $05:DFC2–DFE2 | 02DFC2–02DFE2 | 33 | Contact offset set for each fighter sheet |
| $05:DFE3–E017 | 02DFE3–02E017 | 53 | reactions.s, check both actors for completion and scale movement speed |
| $05:E018–E0B0 | 02E018–02E0B0 | 153 | battle_effects.s, select a graphics sheet, decompress it and queue its VRAM transfer |
| $05:E0B1–E101 | 02E0B1–02E101 | 81 | Pointers to 27 shared effect sheets |
| $05:E102–E25F | 02E102–02E25F | 350 | battle_effects.s, active frame dispatch, 156 handler slots and layer assignment |
| $05:E260–E2BC | 02E260–02E2BC | 93 | battle_effects.s, initialize two smoke slots and cycle the central cloud |
| $05:E2BD–E341 | 02E2BD–02E341 | 133 | battle_effects.s, place shards and pulse the second sprite |
| $05:E342–E38D | 02E342–02E38D | 76 | battle_effects.s, grow the secondary energy ball and hold the final pose |
| $05:E38E–E445 | 02E38E–02E445 | 184 | battle_effects.s, scatter seven cliff chips using signed speeds |
| $05:E446–E564 | 02E446–02E564 | 287 | battle_effects.s, collide two balls and split them twice around a central ball |
| $05:E565–E61A | 02E565–02E61A | 182 | battle_effects.s, blink and bounce an orb, then handle the arcing wave |
| $05:E61B–E6D5 | 02E61B–02E6D5 | 187 | battle_effects.s, scroll two debris groups and pulse a secondary ball |
| $05:E6D6–E7FE | 02E6D6–02E7FE | 297 | battle_effects.s, build and scroll the vertical beam in either direction |
| $05:E7FF–E87E | 02E7FF–02E87E | 128 | battle_effects.s, scene clock and high priority charge sprites |
| $05:E87F–E97A | 02E87F–02E97A | 252 | battle_effects.s, descending, rising and paired shards |
| $05:E97B–EA51 | 02E97B–02EA51 | 215 | battle_effects.s, secondary pulse, alternating shard and two diagonal shard paths |
| $05:EA52–EB30 | 02EA52–02EB30 | 223 | battle_effects.s, tile runs, compressed maps and alternating lightning |
| $05:EB31–EC60 | 02EB31–02EC60 | 304 | battle_effects.s, two weaving shots with independent horizontal and vertical acceleration |
| $05:EC61–ED45 | 02EC61–02ED45 | 229 | battle_effects.s, four diagonal passes and a single delayed shot |
| $05:ED46–EE5D | 02ED46–02EE5D | 280 | battle_effects.s, charge cycles, secondary beam sprite and fighter-specific origins |
| $05:EE5E–EED3 | 02EE5E–02EED3 | 118 | battle_effects.s, lift a charged ball and raise a ball from below the screen |
| $05:EED4–EFFF | 02EED4–02EFFF | 300 | battle_effects.s, pulse, throw and grow energy balls and cycle burst sprites |
| $05:F000–F069 | 02F000–02F069 | 106 | battle_effects.s, upload the next graphics page for a radial backdrop |
| $05:F06A–F118 | 02F06A–02F118 | 175 | battle_effects.s, horizontal and falling projectile movement |
| $05:F119–F3A9 | 02F119–02F3A9 | 657 | battle_effects.s, flash band, stationary beams, scrolling projectiles, trail uploads and lane offsets |
| $05:F3AA–F82A | 02F3AA–02F82A | 1,153 | battle_effects.s, cliffs, landing effects, trailing and centered auras, glow strips and backdrop selection |
| $05:F82B–F885 | 02F82B–02F885 | 91 | battle_effects.s, load a backdrop and reset the layer scroll |
| $05:F886–F8A0 | 02F886–02F8A0 | 27 | Nine battle backdrop pointers |
| $05:F8A1–F9AF | 02F8A1–02F9AF | 271 | battle_effects.s, expand symmetric rows, queue, mirror and clear the tilemap |
| $05:F9B0–FA50 | 02F9B0–02FA50 | 161 | battle_palettes.s, select layer colors and apply flashes |
| $05:FA51–FB88 | 02FA51–02FB88 | 312 | battle_palettes.s, 156 palette handler addresses |
| $05:FB89–FD9E | 02FB89–02FD9E | 534 | battle_palettes.s, select and animate fighter and effect palettes |
| $05:FD9F–FF32 | 02FD9F–02FF32 | 404 | battle_palettes.s, load and scroll effect layers |
| $05:FF33–FFF8 | 02FF33–02FFF8 | 198 | battle_palettes.s, position paired sprites and load their colors |
| $05:FFF9–FFFF | 02FFF9–02FFFF | 7 | $FF padding |
| $06:8000–D108 | 030000–035108 | 20,745 | Message bank 2 directory and 301 texts |
| $06:D109–E034 | 035109–036034 | 3,884 | 83 event pointers, 1,389 commands and 16 paths |
| $06:E035–E574 | 036035–036574 | 1,344 | Outdoor surfaces with blank row ends |
| $06:E575–E834 | 036575–036834 | 704 | Room surfaces with blank row ends |
| $06:E835–E968 | 036835–036968 | 308 | reactions.s, restore field ratings, refill the hand and remove fallen heroes |
| $06:E969–EAD3 | 036969–036AD3 | 363 | reactions.s, convert 24-bit amounts to packed decimal and glyphs |
| $06:EAD4–EBC0 | 036AD4–036BC0 | 237 | display.s, select battle palette and tile map |
| $06:EBC1–EC11 | 036BC1–036C11 | 81 | camera.s, water palette cycle and pointers |
| $06:EC12–ED68 | 036C12–036D68 | 343 | camera.s, load exits, apply story variants, test doors and map boundaries |
| $06:ED69–F1ED | 036D69–0371ED | 1,157 | camera.s, camera tracking, row and column transfers, tile lookup and initial view |
| $06:F1EE–F875 | 0371EE–037875 | 1,672 | Page and layout pointers, dimensions and page grids |
| $06:F876–F935 | 037876–037935 | 192 | Outdoor and room palette pointers |
| $06:F936–F944 | 037936–037944 | 15 | Five additional room palette pointers |
| $06:F945–F98C | 037945–03798C | 72 | Field palette pointers |
| $06:F98D–FA2C | 03798D–037A2C | 160 | Outdoor return map by building |
| $06:FA2D–FABA | 037A2D–037ABA | 142 | Exit pointers and lists |
| $06:FABB–FADA | 037ABB–037ADA | 32 | Three exits without a map directory entry |
| $06:FADB–FBBC | 037ADB–037BBC | 226 | Exit lists |
| $06:FBBD–FBBE | 037BBD–037BBE | 2 | Extra exit list terminator |
| $06:FBBF–FD5E | 037BBF–037D5E | 416 | Exit lists and 32 story starts |
| $06:FD5F–FFFF | 037D5F–037FFF | 673 | $FF padding |
| $07:8000–8F15 | 038000–038F15 | 3,862 | 368 field scripts, pointers and special text origins |
| $07:8F16–D79D | 038F16–03D79D | 18,568 | Message directories and 490 texts |
| $07:D79E–D79F | 03D79E–03D79F | 2 | Two unassigned bytes after the last menu message |
| $07:ED63–FFFF | 03ED63–03FFFF | 4,765 | $FF padding |
| $08:8000–8D17 | 040000–040D17 | 3,352 | 384 compressed text and interface tiles |
| $08:8D18–8D4B | 040D18–040D4B | 52 | $FF padding |
| $08:8D4C–BF1E | 040D4C–043F1E | 12,755 | 432 compressed Earth tiles |
| $08:BF1F–BF1F | 043F1F–043F1F | 1 | $FF alignment byte |
| $08:BF20–CB6F | 043F20–044B6F | 3,152 | 217 compressed room tiles |
| $08:CB70–D922 | 044B70–045922 | 3,507 | 179 Porunga and Namek tiles |
| $08:D923–DBFF | 045923–045BFF | 733 | $FF padding |
| $08:DC00–DCFF | 045C00–045CFF | 256 | Field palette scheme 22 |
| $08:DD00–DD43 | 045D00–045D43 | 68 | $FF padding |
| $08:DD44–DD83 | 045D44–045D83 | 64 | Text and card palettes |
| $08:DD84–DE03 | 045D84–045E03 | 128 | Launch sky colors |
| $08:DE04–DE83 | 045E04–045E83 | 128 | Island launch sky, buildings and shoreline palettes |
| $08:DE84–DF03 | 045E84–045F03 | 128 | Namek sky colors |
| $08:DF04–DF83 | 045F04–045F83 | 128 | Scene directory palette 3 |
| $08:DF84–E003 | 045F84–046003 | 128 | Sky palettes |
| $08:E004–E083 | 046004–046083 | 128 | King Kai’s battle palette |
| $08:E084–E683 | 046084–046683 | 1,536 | Reserved page and five additional color pages |
| $08:E684–E783 | 046684–046783 | 256 | Summoning beam and two highlight variants |
| $08:E784–E883 | 046784–046883 | 256 | Shenron and island colors |
| $08:E884–E983 | 046884–046983 | 256 | Porunga and Namek colors |
| $08:E984–E9C3 | 046984–0469C3 | 64 | Burter and Jeice palettes |
| $08:E9C4–EA83 | 0469C4–046A83 | 192 | Zarbon and Dodoria colors |
| $08:EA84–EB83 | 046A84–046B83 | 256 | Frieza’s torso palette |
| $08:EB84–EC00 | 046B84–046C00 | 125 | Nine formation tiles including three shadow pieces |
| $08:EC01–ECFF | 046C01–046CFF | 255 | $FF padding |
| $08:ED00–ED7F | 046D00–046D7F | 128 | Bright explosion colors |
| $08:ED80–EDFF | 046D80–046DFF | 128 | Great Ape body and arm palettes for Vegeta and Gohan |
| $08:EE00–F9FF | 046E00–0479FF | 3,072 | Twelve effect palette pages including blank rows, blue radial cycle and gold gradients |
| $08:FA00–FFFF | 047A00–047FFF | 1,536 | Room atlas with trailing tile strips |
| $09:8000–83F9 | 048000–0483F9 | 1,018 | 78 compressed summoning tiles |
| $09:83FA–AA79 | 0483FA–04AA79 | 9,856 | 439 compressed scenery tiles |
| $09:AA7A–B7B5 | 04AA7A–04B7B5 | 3,388 | 160 Shenron and island tiles |
| $09:B7B6–C6CC | 04B7B6–04C6CC | 3,863 | 201 village scene tiles |
| $09:C6CD–CC59 | 04C6CD–04CC59 | 1,421 | Frieza’s transformation, 87 torso tiles |
| $09:CC5A–D1FF | 04CC5A–04D1FF | 1,446 | $FF padding |
| $09:D200–E5FF | 04D200–04E5FF | 5,120 | 20 palette pages with 78 shared actor palettes, 41 additional color rows and 41 blank or backdrop-only rows |
| $09:E600–EFA6 | 04E600–04EFA6 | 2,471 | Three portrait pairs |
| $09:EFA7–EFAF | 04EFA7–04EFAF | 9 | $FF padding |
| $09:EFB0–FFFF | 04EFB0–04FFFF | 4,176 | Outdoor atlas with trailing tile strips |
| $0A:8000–81DC | 050000–0501DC | 477 | Shoreline, left |
| $0A:81DD–839B | 0501DD–05039B | 447 | Shoreline, right |
| $0A:839C–84FB | 05039C–0504FB | 352 | Upper sky |
| $0A:84FC–86D9 | 0504FC–0506D9 | 478 | Gravity room upper east page |
| $0A:86DA–890D | 0506DA–05090D | 564 | Sky, left |
| $0A:890E–8B16 | 05090E–050B16 | 521 | Sky, right |
| $0A:8B17–8FBF | 050B17–050FBF | 1,193 | Namek hills, two sky layouts |
| $0A:8FC0–937B | 050FC0–05137B | 956 | Namek rocky terrain, two foregrounds |
| $0A:937C–9801 | 05137C–051801 | 1,158 | Namek rocky terrain, two sky layouts |
| $0A:9802–9A35 | 051802–051A35 | 564 | Gravity room floor layout |
| $0A:9A36–9D07 | 051A36–051D07 | 722 | King Kai’s house and lawn, two foregrounds |
| $0A:9D08–A095 | 051D08–052095 | 910 | Gravity room lower sky pair |
| $0A:A096–A1F7 | 052096–0521F7 | 354 | Islands, left |
| $0A:A1F8–A350 | 0521F8–052350 | 345 | Islands, right |
| $0A:A351–A742 | 052351–052742 | 1,010 | Namek sea, two sky layouts |
| $0A:A743–AAD7 | 052743–052AD7 | 917 | Additional sky pair |
| $0A:AAD8–AC12 | 052AD8–052C12 | 315 | Shared interior sky |
| $0A:AC13–AF76 | 052C13–052F76 | 868 | Tile grid |
| $0A:AF77–B0F8 | 052F77–0530F8 | 386 | Shared interior foreground |
| $0A:B0F9–B45C | 0530F9–05345C | 868 | Repeated tile grid |
| $0A:B45D–BACC | 05345D–053ACC | 1,648 | Paired scenery layouts |
| $0A:BACD–BE96 | 053ACD–053E96 | 970 | Two copies of a shared page |
| $0A:BE97–C35E | 053E97–05435E | 1,224 | Lower layout pair |
| $0A:C35F–C71A | 05435F–05471A | 956 | Earth plains, two foregrounds |
| $0A:C71B–CB62 | 05471B–054B62 | 1,096 | Earth plains, two sky layouts |
| $0A:CB63–CDE0 | 054B63–054DE0 | 638 | Alternate foreground pair |
| $0A:CDE1–D00A | 054DE1–05500A | 554 | Coastal sky, left |
| $0A:D00B–D1F0 | 05500B–0551F0 | 486 | Coastal sky, right |
| $0A:D1F1–D1FF | 0551F1–0551FF | 15 | Alignment fill |
| $0A:D200–D3B6 | 055200–0553B6 | 439 | Launch sky layout |
| $0A:D3B7–D9B6 | 0553B7–0559B6 | 1,536 | Scenery layouts 1–3 used by $02:E489 |
| $0A:D9B7–DAE5 | 0559B7–055AE5 | 303 | Namek village sky layout |
| $0A:DAE6–DC4C | 055AE6–055C4C | 359 | Earth standing battle layout |
| $0A:DC4D–DDC3 | 055C4D–055DC3 | 375 | Namek standing battle layout |
| $0A:DDC4–E09D | 055DC4–05609D | 730 | Cave standing battle layout |
| $0A:E09E–E1CF | 05609E–0561CF | 306 | King Kai’s standing battle layout |
| $0A:E1D0–E3D6 | 0561D0–0563D6 | 519 | Compressed sky map |
| $0A:E3D7–E3FF | 0563D7–0563FF | 41 | Alignment fill |
| $0A:E400–ECE8 | 056400–056CE8 | 2,281 | Japanese subtitle and blank tile |
| $0A:ECE9–F09F | 056CE9–05709F | 951 | Alignment fill |
| $0A:F0A0–F602 | 0570A0–057602 | 1,379 | Fifteen compressed credit pages |
| $0A:F603–F60F | 057603–05760F | 13 | Alignment fill |
| $0A:F610–F88A | 057610–05788A | 635 | 31 Dodoria and party tiles |
| $0A:F88B–FFFF | 05788B–057FFF | 1,909 | $FF padding |
| $0B:8000–FFFF | 058000–05FFFF | 32,768 | 64 outdoor pages |
| $0C:8000–C3FF | 060000–0643FF | 17,408 | 21 outdoor and 13 indoor pages |
| $0C:C400–C5FF | 064400–0645FF | 512 | Room page without a layout reference |
| $0C:C600–C9FF | 064600–0649FF | 1,024 | Two indoor pages |
| Multiple ranges in $0C | landscape.c | 2,304 | Seven room and ten outdoor color schemes plus four water palettes for Earth and Namek |
| Multiple ranges in $0C | build.c | 2,048 | Unused palette rows filled with $00 or $FF |
| $0C:DB00–E152 | 065B00–066152 | 1,619 | 136 four-bit smoke tiles |
| $0C:E153–E193 | 066153–066193 | 65 | $FF padding |
| $0C:E194–E49F | 066194–06649F | 780 | 92 energy effect tiles |
| $0C:E4A0–E6D3 | 0664A0–0666D3 | 564 | 64 four-bit orb tiles |
| $0C:E6D4–EBE5 | 0666D4–066BE5 | 1,298 | 103 four-bit shard tiles |
| $0C:EBE6–EF08 | 066BE6–066F08 | 803 | Dragon Radar, 36 compressed four-bit tiles |
| $0C:EF09–EF0F | 066F09–066F0F | 7 | $FF padding |
| $0C:EF10–F099 | 066F10–067099 | 394 | 33 four-bit streak tiles |
| $0C:F09A–F232 | 06709A–067232 | 409 | $FF padding |
| $0C:F233–F821 | 067233–067821 | 1,519 | Gravity room, 114 compressed tiles |
| $0C:F822–FA62 | 067822–067A62 | 577 | Gravity room layout |
| $0C:FA63–FA7F | 067A63–067A7F | 29 | $FF padding |
| $0C:FA80–FAFF | 067A80–067AFF | 128 | Gravity room palette and empty rows |
| $0C:FB00–FFFF | 067B00–067FFF | 1,280 | $FF padding |
| $0D:81A0–81BF | 0681A0–0681BF | 32 | Bubbles palette from fighter_colors |
| $0D:8200–8268 | 068200–068268 | 105 | Base identities and school bonus flags |
| $0D:8269–829D | 068269–06829D | 53 | Action rates for 105 fighter records |
| $0D:829E–836F | 06829E–06836F | 210 | Card rules by fighter |
| $0D:8370–83D8 | 068370–0683D8 | 105 | Targeting choices |
| $0D:83D9–8441 | 0683D9–068441 | 105 | Paired retreat rules by fighter |
| $0D:FFAF–FFFF | 06FFAF–06FFFF | 81 | $FF padding |
| $0E:8000–867B | 070000–07067B | 1,660 | 157 two-bit tiles for the travelling Kamehameha |
| $0E:867C–867D | 07067C–07067D | 2 | $FF padding |
| $0E:867E–91EF | 07067E–0711EF | 2,930 | Four Great Ape sheets, 316 two-bit body and arm tiles |
| $0E:91F0–997C | 0711F0–07197C | 1,933 | 238 two-bit explosion tiles |
| $0E:997D–A1EF | 07197D–0721EF | 2,163 | 187 two-bit Ki training aura tiles |
| $0E:A1F0–A6EA | 0721F0–0726EA | 1,275 | 110 two-bit combat effect tiles, including the rush aura |
| $0E:A6EB–B1E2 | 0726EB–0731E2 | 2,808 | 374 two-bit radial background tiles |
| $0E:B1E3–BA2B | 0731E3–073A2B | 2,121 | 192 two-bit swirl tiles |
| $0E:BA2C–BAC2 | 073A2C–073AC2 | 151 | 28 diagonal speed-line tiles |
| $0E:BAC3–C57B | 073AC3–07457B | 2,745 | 288 spray and debris tiles |
| $0E:C57C–D7B4 | 07457C–0757B4 | 4,665 | 441 two-bit tiles for approaching projectiles |
| $0E:D7B5–DDC5 | 0757B5–075DC5 | 1,553 | 136 cliff base tiles |
| $0E:DDC6–E4F1 | 075DC6–0764F1 | 1,836 | 188 rock and fragment tiles |
| $0E:E4F2–EE44 | 0764F2–076E44 | 2,387 | 246 two-bit technique tiles including the Kamehameha beam |
| $0E:EE45–F79D | 076E45–07779D | 2,393 | 235 two-bit spiral beam, lightning and impact tiles |
| $0E:F79E–FBB5 | 07779E–077BB5 | 1,048 | Gravity room floor tiles, alignment and 32 colors |
| $0E:FBB6–FFFF | 077BB6–077FFF | 1,098 | $FF padding |
| $0F:8000–9F51 | 078000–079F51 | 8,018 | Field sheets 0–5 |
| $0F:9F52–9F58 | 079F52–079F58 | 7 | $FF padding |
| $0F:9F59–A22C | 079F59–07A22C | 724 | Field sheets 6–7 |
| $0F:A22D–A240 | 07A22D–07A240 | 20 | $FF padding |
| $0F:A241–B5C1 | 07A241–07B5C1 | 4,993 | Field sheets 8–17 |
| $0F:B5C2–B5D4 | 07B5C2–07B5D4 | 19 | $FF padding |
| $0F:B5D5–C8C9 | 07B5D5–07C8C9 | 4,853 | Field sheets 18–28 |
| $0F:C8CA–C8CE | 07C8CA–07C8CE | 5 | $FF padding |
| $0F:C8CF–D72E | 07C8CF–07D72E | 3,680 | Field sheets 29–37 |
| $0F:D72F–D72F | 07D72F–07D72F | 1 | $FF padding |
| $0F:D730–EC78 | 07D730–07EC78 | 5,449 | Great Ape faces, two four-bit sheets with 80 shared tiles |
| $0F:EC79–ED99 | 07EC79–07ED99 | 289 | 16 four-bit fragment tiles |
| $0F:ED9A–F81F | 07ED9A–07F81F | 2,694 | 239 two-bit beam and impact tiles |
| $0F:F820–F9C5 | 07F820–07F9C5 | 422 | 44 two-bit narrow beam and lightning tiles |
| $0F:F9C6–FFFF | 07F9C6–07FFFF | 1,594 | $FF padding |
| $10:8000–81EC | 080000–0801EC | 493 | battle_scroll.s, parallax scrolling, camera limits and shake |
| $10:81ED–827C | 0801ED–08027C | 144 | Eight layouts for timed effects and shadows from landing.c |
| $10:827D–82BC | 08027D–0802BC | 64 | Four effect colors and blank entries |
| $10:82BD–83BC | 0802BD–0803BC | 256 | Four follow-up speed-line gradients and their dim phases |
| $10:83BD–843C | 0803BD–08043C | 128 | Red, violet, green and blue radial palette cycles |
| $10:843D–85BC | 08043D–0805BC | 384 | Four diamond gradients with three brightness levels each |
| $10:85BD–87BC | 0805BD–0807BC | 512 | Eight burst gradients and highlight palettes |
| $10:87BD–87DC | 0807BD–0807DC | 32 | Dust cloud palettes |
| $10:87DD–87FC | 0807DD–0807FC | 32 | Namek spray palettes |
| $10:87FD–881C | 0807FD–08081C | 32 | Earth spray palettes |
| $10:881D–883C | 08081D–08083C | 32 | Four gold spark palettes |
| $10:883D–88BC | 08083D–0808BC | 128 | Four Ki aura palette cycles |
| $10:88BD–89FC | 0808BD–0809FC | 320 | Violet gradients, pulse colors and rotating accents |
| $10:89FD–8A5C | 0809FD–080A5C | 96 | Gold, blue and violet rush palette cycles |
| $10:8A5D–8A7C | 080A5D–080A7C | 32 | Cliff base colors and empty slots |
| $10:8A7D–8A9C | 080A7D–080A9C | 32 | Earth rock palette |
| $10:8A9D–8ABC | 080A9D–080ABC | 32 | Namek rock palette |
| $10:8ABD–8ADC | 080ABD–080ADC | 32 | Gray and gold effect palettes |
| $10:8ADD–8C38 | 080ADD–080C38 | 348 | Row pointers for nine mirrored combat effects |
| $10:8C39–8CEF | 080C39–080CEF | 183 | Shared blank row and four round effects |
| $10:8CF0–8D3B | 080CF0–080D3B | 76 | Four rush aura rows and the repeating trail column |
| $10:8D3C–8ED3 | 080D3C–080ED3 | 408 | Four Ki training auras and one other combat effect |
| $10:8ED4–91B4 | 080ED4–0811B4 | 737 | Dust and water spray frame directories and half-rows, sharing the first frame |
| $10:91B5–92B0 | 0811B5–0812B0 | 252 | Cliff face, 21 tiles across by 12 rows |
| $10:92B1–93EC | 0812B1–0813EC | 316 | Sprite layouts for eleven boulders and four smaller chips |
| $10:93ED–93FA | 0813ED–0813FA | 14 | Seven explosion layout pointers |
| $10:93FB–94E2 | 0813FB–0814E2 | 232 | Small explosion rows |
| $10:94E3–9692 | 0814E3–081692 | 432 | Medium explosion rows |
| $10:9693–9824 | 081693–081824 | 402 | Large explosion layout |
| $10:9825–9A38 | 081825–081A38 | 532 | Wide explosion layout |
| $10:9A39–9A90 | 081A39–081A90 | 88 | Small energy ball rows |
| $10:9A91–9B68 | 081A91–081B68 | 216 | Large energy ball rows |
| $10:9B69–9CF6 | 081B69–081CF6 | 398 | Explosion rays layout |
| $10:F25D–F294 | 08725D–087294 | 56 | Unreferenced pair of compressed sprite tiles |
| $10:FD4D–FFFF | 087D4D–087FFF | 691 | $FF padding |
| $11:8000–BFFF | 088000–08BFFF | 16,384 | $FF padding |
| $11:C000–CC44 | 08C000–08CC44 | 3,141 | 256 shoreline tiles |
| $11:CC45–D690 | 08CC45–08D690 | 2,636 | 243 sky tiles |
| $11:D691–DB47 | 08D691–08DB47 | 1,207 | 115 tiles for King Kai’s house and lawn |
| $11:DB48–E3FF | 08DB48–08E3FF | 2,232 | $FF padding |
| $11:E400–E43F | 08E400–08E43F | 64 | Shoreline colors |
| $11:E440–E47F | 08E440–08E47F | 64 | Namek island colors |
| $11:E480–E4BF | 08E480–08E4BF | 64 | King Kai’s lawn colors |
| $11:E4C0–E63F | 08E4C0–08E63F | 384 | Indoor battle palettes |
| $11:E640–E67F | 08E640–08E67F | 64 | Cloud colors |
| $11:E680–E83F | 08E680–08E83F | 448 | Indoor battle palettes |
| $11:E840–E87F | 08E840–08E87F | 64 | Earth plains colors |
| $11:E880–E8BF | 08E880–08E8BF | 64 | Coastal sky colors |
| $11:E8C0–E8FF | 08E8C0–08E8FF | 64 | Indoor battle palettes |
| $11:E900–E93F | 08E900–08E93F | 64 | King Kai’s sky colors |
| $11:E940–E97F | 08E940–08E97F | 64 | Island colors |
| $11:E980–E9FF | 08E980–08E9FF | 128 | $FF padding |
| $11:EA00–FFFF | 08EA00–08FFFF | 5,632 | Field palette schemes 0–21 |
| $12:8000–FCF7 | 090000–097CF7 | 31,992 | 24 flight drawings including nine alignment bytes |
| $12:FCF8–FF79 | 097CF8–097F79 | 642 | Flight palettes 0–20 |
| $12:FF7A–FFFF | 097F7A–097FFF | 134 | $FF padding |
| $13:8000–A0D3 | 098000–09A0D3 | 8,404 | Three impact sheets with 360 tiles |
| $13:A0D4–A3C1 | 09A0D4–09A3C1 | 750 | Flight palettes 21–44, including the shared final color |
| $13:A3C2–A45D | 09A3C2–09A45D | 156 | Five impact palettes after the shared word |
| $13:A45E–AE63 | 09A45E–09AE63 | 2,566 | Five impact layouts including three alignment bytes |
| $13:AE64–B98D | 09AE64–09B98D | 2,858 | 169 capsule ship tiles |
| $13:B98E–BF9F | 09B98E–09BF9F | 1,554 | 83 dragon sprite tiles |
| $13:BFA0–C87C | 09BFA0–09C87C | 2,269 | Ginyu Force group pose, 105 sprite tiles |
| $13:C87D–D1B9 | 09C87D–09D1B9 | 2,365 | Frieza and hover pod tiles |
| $13:D1BA–E460 | 09D1BA–09E460 | 4,775 | Frieza’s transformation, 374 sprite tiles |
| $13:E461–E4A0 | 09E461–09E4A0 | 64 | Ship sprite colors |
| $13:E4A1–E4E0 | 09E4A1–09E4E0 | 64 | Dragon sprite colors |
| $13:E4E1–E4E1 | 09E4E1–09E4E1 | 1 | Sprite palette alignment |
| $13:E4E2–E541 | 09E4E2–09E541 | 96 | Guldo, Recoome and Captain Ginyu palettes |
| $13:E542–E561 | 09E542–09E561 | 32 | Frieza and hover pod colors |
| $13:E562–E581 | 09E562–09E581 | 32 | Transformation sprite palette |
| $13:E582–E5A1 | 09E582–09E5A1 | 32 | Star colors
| $13:E5A2–E7BC | 09E5A2–09E7BC | 539 | 27 star tiles |
| $13:E7BD–E929 | 09E7BD–09E929 | 365 | shared star chart for the pods and capsule launch |
| $13:E92A–E9C8 | 09E92A–09E9C8 | 159 | Snake Way and cloud tiles |
| $13:E9C9–EA48 | 09E9C9–09EA48 | 128 | Snake Way palettes |
| $13:EA49–EB46 | 09EA49–09EB46 | 254 | 56 speed-line tiles |
| $13:EB47–EB9E | 09EB47–09EB9E | 88 | launch.s, draw a scene sprite group at its anchor |
| $13:EB9F–EBA6 | 09EB9F–09EBA6 | 8 | Island launch shadow position |
| $13:EBA7–EBBE | 09EBA7–09EBBE | 24 | Group pose pointers and positions |
| $13:EBBF–EBC6 | 09EBBF–09EBC6 | 8 | Island flash position and layout pointer |
| $13:EBC7–EC6E | 09EBC7–09EC6E | 168 | Transformation sprite directory, 21 groups |
| $13:EC6F–ECA6 | 09EC6F–09ECA6 | 56 | Capsule hull and shadow positions, including the shifted hatch pose |
| $13:ECA7–ED66 | 09ECA7–09ED66 | 192 | Speed-line pointers, centers and palette selections |
| $13:ED67–ED7E | 09ED67–09ED7E | 24 | Landing shadow and both Namekian ship positions |
| $13:ED7F–ED86 | 09ED7F–09ED86 | 8 | Four-tile sprite position and layout pointer |
| $13:ED87–FFFF | 09ED87–09FFFF | 4,729 | $FF padding |
| $14:FFD1–FFFF | 0A7FD1–0A7FFF | 47 | $FF padding |
| $15:8060–8125 | 0A8060–0A8125 | 198 | 33 pairs of pointers to fighter sheets and layouts |
| $15:FFA9–FFFF | 0AFFA9–0AFFFF | 87 | $FF padding |
| $16:8000–8727 | 0B0000–0B0727 | 1,832 | Two portrait pairs |
| $16:8728–8729 | 0B0728–0B0729 | 2 | $FF padding |
| $16:872A–FF46 | 0B072A–0B7F46 | 30,749 | 34 portrait pairs |
| $16:FF47–FFFF | 0B7F47–0B7FFF | 185 | $FF padding |
| $17:8000–86AB | 0B8000–0B86AB | 1,708 | Projectile head and trail directories, 11 scrolling patterns, two stationary beams and 22 vertical beam tiles |
| $17:86AC–87FA | 0B86AC–0B87FA | 335 | Follow-up speed lines, 22 rows of sky tiles |
| $17:87FB–8AE9 | 0B87FB–0B8AE9 | 751 | Radial background layout |
| $17:8AEA–8C2E | 0B8AEA–0B8C2E | 325 | Repeating column bands |
| $17:8C2F–8D3D | 0B8C2F–0B8D3D | 271 | Horizontal bands |
| $17:8D3E–9032 | 0B8D3E–0B9032 | 757 | Off-center burst |
| $17:9033–91D3 | 0B9033–0B91D3 | 417 | Diagonal speed-line layout, 22 rows |
| $17:91D4–92ED | 0B91D4–0B92ED | 282 | Diagonal gradient band |
| $17:92EE–969B | 0B92EE–0B969B | 942 | Mirrored color rings and partial final row |
| $17:969C–BA58 | 0B969C–0BBA58 | 9,149 | Battle effect maps $30–50, including three compressed screens and three shared stages |
| $17:BA59–C178 | 0BBA59–0BC178 | 1,824 | Seven sprite layouts, four Great Ape tile maps and the face palette |
| $17:D6D6–D717 | 0BD6D6–0BD717 | 66 | Unreferenced pair of compressed sprite tiles |
| $17:FFF7–FFFF | 0BFFF7–0BFFFF | 9 | $FF padding |
| $18:8000–80D7 | 0C0000–0C00D7 | 216 | Bank A instruments, noise presets, levels and driver transfer header |
| $18:80D8–8D60 | 0C00D8–0C0D60 | 3,209 | driver.spc, bank A voice scheduler, DSP writes and controllers |
| $18:8D61–8D76 | 0C0D61–0C0D76 | 22 | Bank A pan curve |
| $18:8D77–8DA9 | 0C0D77–0C0DA9 | 51 | Bank A echo filters (first tap shared with pan) and DSP update pairs |
| $18:8DAA–8DC3 | 0C0DAA–0C0DC3 | 26 | Bank A note frequencies |
| $18:8DC4–91F7 | 0C0DC4–0C11F7 | 1,076 | driver.spc, bank A host transfer, effects, fades and status replies |
| $18:91F8–9213 | 0C11F8–0C1213 | 28 | Bank A song index |
| $18:9214–9237 | 0C1214–0C1237 | 36 | Bank A sound command index |
| $18:9238–923C | 0C1238–0C123C | 5 | Bank A command index trailer |
| $18:923D–C392 | 0C123D–0C4392 | 12,630 | Bank A song orders, phrases and channel scores |
| $18:C393–C63F | 0C4393–0C463F | 685 | Bank A sound effects and cue directory |
| $18:C640–$19:B8A3 | 0C4640–0CB8A3 | 29,284 | Bank A directory, sample data and transfer framing |
| $19:B8A4–B97B | 0CB8A4–0CB97B | 216 | Bank B instruments, noise presets, levels and driver transfer header |
| $19:B97C–C604 | 0CB97C–0CC604 | 3,209 | driver.spc, bank B voice scheduler, DSP writes and controllers |
| $19:C605–C61A | 0CC605–0CC61A | 22 | Bank B pan curve |
| $19:C61B–C64D | 0CC61B–0CC64D | 51 | Bank B echo filters and DSP update pairs |
| $19:C64E–C667 | 0CC64E–0CC667 | 26 | Bank B note frequencies |
| $19:C668–CA9B | 0CC668–0CCA9B | 1,076 | driver.spc, bank B host transfer, effects, fades and status replies |
| $19:CA9C–CAAB | 0CCA9C–0CCAAB | 16 | Bank B song index |
| $19:CAAC–CB0F | 0CCAAC–0CCB0F | 100 | Bank B sound command index |
| $19:CB10–CB14 | 0CCB10–0CCB14 | 5 | Bank B command index trailer |
| $19:CB15–F3F3 | 0CCB15–0CF3F3 | 10,463 | Bank B song orders, phrases and channel scores |
| $19:F3F4–FBA5 | 0CF3F4–0CFBA5 | 1,970 | Bank B sound effects and cue directory |
| $19:FBA6–$1A:F119 | 0CFBA6–0D7119 | 30,068 | Bank B directory, sample data and transfer framing |
| $1A:F11A–F35E | 0D711A–0D735E | 581 | radar.s, controls, zoom palettes and projection |
| $1A:F35F–F376 | 0D735F–0D7376 | 24 | Dragon Radar, visible radius by row |
| $1A:F377–F37D | 0D7377–0D737D | 7 | Extra radar widths and zoom shifts |
| $1A:F37E–F5C5 | 0D737E–0D75C5 | 584 | radar.s, blink, sprite placement, site selection and inventory check |
| $1A:F5C6–F8B9 | 0D75C6–0D78B9 | 756 | Dragon Radar, location lists, map indices, layouts and palettes |
| $1A:F8BA–F980 | 0D78BA–0D7980 | 199 | transformation.s, Frieza scene setup |
| $1A:F981–F988 | 0D7981–0D7988 | 8 | Transformation backdrop |
| $1A:F989–FA88 | 0D7989–0D7A88 | 256 | transformation.s, fades, growth, poses and foot placement |
| $1A:FA89–FB6D | 0D7A89–0D7B6D | 229 | Transformation poses, sound cues, sprite groups and foot cycle |
| $1A:FB6E–FB88 | 0D7B6E–0D7B88 | 27 | transformation.s, dispatch the chamber flash |
| $1A:FB89–FB98 | 0D7B89–0D7B98 | 16 | Transformation palette cycle handlers |
| $1A:FB99–FBB7 | 0D7B99–0D7BB7 | 31 | transformation.s, normal and white palette updates |
| $1A:FBB8–FFFF | 0D7BB8–0D7FFF | 1,096 | $FF padding |
| $1B:8000–881B | 0D8000–0D881B | 2,076 | Directory and 40 battle sprite layouts from effect_poses.inc |
| $1B:FFFC–FFFF | 0DFFFC–0DFFFF | 4 | $FF padding |
| $1C:8000–806B | 0E0000–0E006B | 108 | reactions.s, set battle scroll, clear offsets and format amounts |
| $1C:806C–8135 | 0E006C–0E0135 | 202 | reactions.s, multiply 24-bit power by a 16-bit factor |
| $1C:8136–8190 | 0E0136–0E0190 | 91 | reactions.s, divide two 40-bit numbers |
| $1C:81D1–8BBD | 0E01D1–0E0BBD | 2,541 | 847 drawing pointers across 31 sheets |
| $1C:ED85–EDCF | 0E6D85–0E6DCF | 75 | art.c, three standalone sprite tiles |
| $1C:FFEC–FFFF | 0E7FEC–0E7FFF | 20 | $FF padding |
| $1D:8000–813A | 0E8000–0E813A | 315 | battle_windows.s, scanline split, fonts and window layout |
| $1D:813B–82B2 | 0E813B–0E82B2 | 376 | Row pointers, destinations, message frame and shared status tiles |
| $1D:82B3–8444 | 0E82B3–0E8444 | 402 | battle_windows.s, update panels, draw cards and place school icons |
| $1D:8445–8452 | 0E8445–0E8452 | 14 | School icon tiles and palettes |
| $1D:8453–85F0 | 0E8453–0E85F0 | 414 | battle_windows.s, HP, Ki, power, enemy health bar and portraits |
| $1D:85F1–8758 | 0E85F1–0E8758 | 360 | All 15 battle landscape records |
| $1D:8759–875E | 0E8759–0E875E | 6 | Additional sky pointers |
| $1D:875F–8967 | 0E875F–0E8967 | 521 | effect_sprites.s, draw effect slots, spawn smoke and update cliff debris |
| $1D:8968–89D0 | 0E8968–0E89D0 | 105 | Cliff debris layouts and velocities |
| $1D:89D1–89F7 | 0E89D1–0E89F7 | 39 | effect_sprites.s, place rocks and start their timers |
| $1D:89F8–8A0C | 0E89F8–0E8A0C | 21 | Cliff debris release delays |
| $1D:8A0D–8A76 | 0E8A0D–0E8A76 | 106 | Initial rock positions and visibility |
| $1D:8A77–8A84 | 0E8A77–0E8A84 | 14 | effect_sprites.s, select the acting fighter |
| $1D:8A85–8ABC | 0E8A85–0E8ABC | 56 | hand.s, stage and remove support cards during combat |
| $1D:8ABD–8B45 | 0E8ABD–0E8B45 | 137 | battle_windows.s, Bubbles movement and pose cycle |
| $1D:8B46–8BDB | 0E8B46–0E8BDB | 150 | hand.s, deal Yajirobe’s card and check initiative |
| $1D:8BDC–8BFB | 0E8BDC–0E8BFB | 32 | Yajirobe’s temporary battle record |
| $1D:8BFC–8C32 | 0E8BFC–0E8C32 | 55 | ginyu.s, restore both fighter records and schools |
| $1D:8C33–8C66 | 0E8C33–0E8C66 | 52 | reactions.s, credit the original formation member’s experience |
| $1D:8C67–8CCF | 0E8C67–0E8CCF | 105 | Fighter to flight drawing and palette selection |
| $1D:8CD0–8D6F | 0E8CD0–0E8D6F | 160 | Five rank distributions |
| $1D:8D70–8D7F | 0E8D70–0E8D7F | 16 | Suit distribution |
| $1D:8D80–8DF3 | 0E8D80–0E8DF3 | 116 | Tile upload descriptors for battle scenes |
| $1D:8DF4–8E39 | 0E8DF4–0E8E39 | 70 | Basic attack conditions, paired announcement lines and padding |
| $1D:8E3A–8E7A | 0E8E3A–0E8E7A | 65 | Technique announcement lines |
| $1D:8E7B–8FAA | 0E8E7B–0E8FAA | 304 | Power boost factors by level and rank |
| $1D:8FAB–8FEB | 0E8FAB–0E8FEB | 65 | combat.c, move flags including contact and minimum damage grade |
| $1D:8FEC–908B | 0E8FEC–0E908B | 160 | Eight sets of ten contact positions |
| $1D:908C–9182 | 0E908C–0E9182 | 247 | Five attack scripts and pointers |
| $1D:9183–92B1 | 0E9183–0E92B1 | 303 | Five guard scripts with contact cues and pointers |
| $1D:92B2–934D | 0E92B2–0E934D | 156 | Graphics sheet selection by effect ID |
| $1D:934E–950D | 0E934E–0E950D | 448 | Two support card weights and IDs per encounter group |
| $1D:950E–9521 | 0E950E–0E9521 | 20 | Gohan headbutt record after twelve bytes shared with card drops |
| $1D:9522–9531 | 0E9522–0E9531 | 16 | Initial position and pose for Bubbles |
| $1D:9532–9567 | 0E9532–0E9567 | 54 | Indoor map choices and landscape remap (final entry overlaps the first attack pattern) |
| $1D:9568–95A7 | 0E9568–0E95A7 | 64 | Attack patterns by level and rank |
| $1D:95A8–95A8 | 0E95A8–0E95A8 | 1 | Byte preceding the basic action list |
| $1D:95A9–95CC | 0E95A9–0E95CC | 36 | Basic attack actions |
| $1D:95CD–95EC | 0E95CD–0E95EC | 32 | Effect colors by fighter sheet |
| $1D:FC8B–FFFF | 0EFC8B–0EFFFF | 885 | $FF padding |
| $1E:8000–8023 | 0F0000–0F0023 | 36 | melee.c, attacker pointers for actions 0–17 |
| $1E:8024–8025 | 0F0024–0F0025 | 2 | melee.c, action $12 shares its rush with $6E |
| $1E:8026–8029 | 0F0026–0F0029 | 4 | melee.c, attacker pointers for actions 19–20 |
| $1E:802A–803D | 0F002A–0F003D | 20 | battle_scenes.c, attacker pointers for actions $15–1E |
| $1E:803E–805D | 0F003E–0F005D | 32 | techniques.c, attacker pointers for actions $1F–2E |
| $1E:805E–80BF | 0F005E–0F00BF | 98 | special_moves.c, attacker pointers for actions $2F–5F |
| $1E:80C0–80CF | 0F00C0–0F00CF | 16 | battle_scenes.c, attacker pointers for actions $60–67 |
| $1E:80D0–80D1 | 0F00D0–0F00D1 | 2 | Super Saiyan attacker script pointer |
| $1E:80D2–80D9 | 0F00D2–0F00D9 | 8 | battle_scenes.c, attacker pointers for actions $69–6C |
| $1E:80DA–80DF | 0F00DA–0F00DF | 6 | melee.c, attacker pointers for actions $6D–6F |
| $1E:80E0–80F7 | 0F00E0–0F00F7 | 24 | Attacker pointers for actions $70–7B |
| $1E:80F8–80F9 | 0F00F8–0F00F9 | 2 | Ki exercise attacker script pointer |
| $1E:80FA–811D | 0F00FA–0F011D | 36 | melee.c, defender pointers for actions 0–17 |
| $1E:811E–811F | 0F011E–0F011F | 2 | melee.c, defender pointer for action $12 |
| $1E:8120–8123 | 0F0120–0F0123 | 4 | melee.c, defender pointers for actions 19–20 |
| $1E:8124–8137 | 0F0124–0F0137 | 20 | battle_scenes.c, defender pointers for actions $15–1E |
| $1E:8138–8157 | 0F0138–0F0157 | 32 | techniques.c, defender pointers for actions $1F–2E |
| $1E:8158–81B9 | 0F0158–0F01B9 | 98 | special_moves.c, defender pointers for actions $2F–5F |
| $1E:81BA–81C9 | 0F01BA–0F01C9 | 16 | battle_scenes.c, defender pointers for actions $60–67 |
| $1E:81CA–81CB | 0F01CA–0F01CB | 2 | Super Saiyan defender script pointer |
| $1E:81CC–81D3 | 0F01CC–0F01D3 | 8 | battle_scenes.c, defender pointers for actions $69–6C |
| $1E:81D4–81D9 | 0F01D4–0F01D9 | 6 | melee.c, defender pointers for actions $6D–6F |
| $1E:81DA–81F1 | 0F01DA–0F01F1 | 24 | Defender pointers for actions $70–7B |
| $1E:81F2–81F3 | 0F01F2–0F01F3 | 2 | Ki exercise defender script pointer |
| $1E:81F4–81F6 | 0F01F4–0F01F6 | 3 | techniques.c, shared 20-tick wait for action $1F |
| $1E:81F7–821C | 0F01F7–0F021C | 38 | melee.c, shared dodge and short indoor jump |
| $1E:821D–823F | 0F021D–0F023F | 35 | melee.c, first recoil script |
| $1E:8240–8265 | 0F0240–0F0265 | 38 | melee.c, indoor recoil script |
| $1E:8266–82F7 | 0F0266–0F02F7 | 146 | techniques.c, projectile dodge and shared flight paths |
| $1E:82F8–856F | 0F02F8–0F056F | 632 | techniques.c, three explosion sizes, smoke, target reactions and return to Frieza’s form change |
| $1E:8570–8C7B | 0F0570–0F0C7B | 1,804 | melee.c, paired attacks, guards, chases, charges, kicks and punches |
| $1E:8C7C–8CBD | 0F0C7C–0F0CBD | 66 | melee.c, two windups that join the rush at $8CCE |
| $1E:8CBE–8D25 | 0F0CBE–0F0D25 | 104 | melee.c, rush shared by $12 and $6E |
| $1E:8D26–8DF7 | 0F0D26–0F0DF7 | 210 | melee.c, shared rush reactions for actions $12, $40 and $47 |
| $1E:8DF8–8F31 | 0F0DF8–0F0F31 | 314 | battle_scenes.c, actions $15–19 and $1E including the paired recoil, jumps and Great Ape exit |
| $1E:8F32–8FDD | 0F0F32–0F0FDD | 172 | melee.c, Great Ape punch and target reactions |
| $1E:8FDE–9068 | 0F0FDE–0F1068 | 139 | melee.c, Great Ape defending against a rush |
| $1E:9069–9132 | 0F1069–0F1132 | 202 | melee.c, two Great Apes fighting |
| $1E:9133–9169 | 0F1133–0F1169 | 55 | techniques.c, Shōgekiha cast |
| $1E:916A–933A | 0F116A–0F133A | 465 | techniques.c, projectile, beam and Great Ape reactions |
| $1E:933B–93EC | 0F133B–0F13EC | 178 | techniques.c, shared projectile cast and Great Ape variant |
| $1E:93ED–95AF | 0F13ED–0F15AF | 451 | techniques.c, rapid-fire casting and projectile passes |
| $1E:95B0–97EA | 0F15B0–0F17EA | 571 | techniques.c, rapid-fire target reactions and Great Ape branches |
| $1E:97EB–9881 | 0F17EB–0F1881 | 151 | techniques.c, Solar Flare and target responses |
| $1E:9882–996C | 0F1882–0F196C | 235 | techniques.c, three Kamehameha entrances and release |
| $1E:996D–99F7 | 0F196D–0F19F7 | 139 | techniques.c, action $28 beam and backdrop sequence |
| $1E:99F8–9D02 | 0F19F8–0F1D02 | 779 | techniques.c, actions $27 and $29, fighter and sheet selection and alternate casts |
| $1E:9D03–9E80 | 0F1D03–0F1E80 | 382 | techniques.c, Zarbon and Frieza form changes, including the idle target |
| $1E:9E81–9F11 | 0F1E81–0F1F11 | 145 | techniques.c, action $2C charge, second pass and defender branches |
| $1E:9F12–A0F1 | 0F1F12–0F20F1 | 480 | special_moves.c, paired rush and Great Ape reactions |
| $1E:A0F2–A377 | 0F20F2–0F2377 | 646 | special_moves.c, Gohan, Krillin and Tien casts and reactions |
| $1E:A378–A605 | 0F2378–0F2605 | 654 | special_moves.c, four-way split and guided shots |
| $1E:A606–A878 | 0F2606–0F2878 | 627 | special_moves.c, paralysis and Psycho Attack |
| $1E:A879–ABE5 | 0F2879–0F2BE5 | 877 | special_moves.c, shared blasts, Vegeta and Gohan transformations |
| $1E:ABE6–AC32 | 0F2BE6–0F2C32 | 77 | battle_scenes.c, Dodoria’s cast and scene branches |
| $1E:AC33–ACF4 | 0F2C33–0F2CF4 | 194 | special_moves.c, Guldo and supporting enemy actions |
| $1E:ACF5–AD72 | 0F2CF5–0F2D72 | 126 | techniques.c, action $45, Sofuto entrance and shared finish with Nappa |
| $1E:AD73–B00A | 0F2D73–0F300A | 664 | special_moves.c, Recoome, Burter and Jeice, power-up and projectile casts |
| $1E:B00B–B228 | 0F300B–0F3228 | 542 | special_moves.c, Body Change, frog interruption and target response |
| $1E:B229–B3D1 | 0F3229–0F33D1 | 425 | special_moves.c, Frieza casts and alternate shock entrance |
| $1E:B3D2–B5E2 | 0F33D2–0F35E2 | 529 | special_moves.c, Kaioken, beam and Spirit Bomb variants |
| $1E:B5E3–B874 | 0F35E3–0F3874 | 658 | special_moves.c, four shots, alternate releases, Copy Man and Yamcha |
| $1E:B875–BC2E | 0F3875–0F3C2E | 954 | battle_scenes.c, Yajirobe, Nail, Vegeta, training, Dende’s rescue and Piccolo’s power-up |
| $1E:BC2F–BCF1 | 0F3C2F–0F3CF1 | 195 | build.c and melee.c, Super Saiyan dialogue, staging, sound and portrait cuts |
| $1E:BCF2–BEB7 | 0F3CF2–0F3EB7 | 454 | battle_scenes.c, Dende, Nappa’s last attack, Nail’s portrait and revival |
| $1E:BEB8–BF2F | 0F3EB8–0F3F2F | 120 | build.c, Ki exercise camera, instructions, charge and result branches |
| $1E:BF30–C0C5 | 0F3F30–0F40C5 | 406 | Six training motions with paired finishes, generated from training_motion.c |
| $1E:C0C6–CB05 | 0F40C6–0F4B05 | 2,624 | Battle effect maps $51–64 and their map pointers |
| $1E:CB06–CCA9 | 0F4B06–0F4CA9 | 420 | 105 palette pointers and sheet indices |
| $1E:CCAA–CCAD | 0F4CAA–0F4CAD | 4 | Bubbles palette pointer and sheet index |
| $1E:CD6E–CD8D | 0F4D6E–0F4D8D | 32 | Spare sprite palette |
| $1E:FF68–FFFF | 0F7F68–0F7FFF | 152 | $FF padding |
| $1F:F25A–F29B | 0FF25A–0FF29B | 66 | art.c, two standalone sprite tiles |
| $1F:F2DE–F31C | 0FF2DE–0FF31C | 63 | art.c, three standalone sprite tiles |
| $1F:FF1C–FFFF | 0FFF1C–0FFFFF | 228 | $FF padding |
| Multiple banks | offset_addresses.inc | 1,640 | 820 layout links including directory boundaries |
| Multiple banks | offset_addresses.inc | 31,631 | 636 lists of relative tile positions and one empty list |
| Multiple banks | sprite_addresses.inc | 1,888 | 59 fighter palettes, with Bubbles listed separately |
| Multiple banks | sprite_addresses.inc | 5,146 | 488 terminated lists of tile block pointers |
| Multiple banks | sprite_addresses.inc | 235,139 | 964 compressed blocks containing 9,889 fighter tiles, including Goku’s flight and recap turn |

The builder reports the number of bytes emitted by the assembler and C
packers, plus header, checksum and fill bytes. The [rebuild summary](../README.md#cartridge-rebuild)
explains how to verify the image with or without a comparison ROM. Host C functions
such as draw_player_card and next_random express the gameplay rules.
Their cartridge counterparts preserve the original instruction choices
and addressing modes.

### Battle actions

The two 125-entry tables and their action scripts at $1E:8000–C0C5
now rebuild from C. Each action selects a script for the attacker
and one for the target. They can share code and wait for signals
from one another. The dispatcher at $05:CA90 indexes a table of 133
routine addresses. The assembler now resolves them from labels in
the battle code. The dispatcher, table and handlers through $05:DD68
rebuild from source. Portable playback is tracked separately.

### Training motions

Edit the pose, movement and timing sequences in
[`src/engine/training_motion.c`](../src/engine/training_motion.c).
The selector at $05:AED7 samples gravity’s HP before damage. At 70%
or higher it uses actions $70–73. From 40% up to 70% it uses $74–77.
Below 40% it uses $78–7B. Bit one of the first random stream chooses
a pair without advancing the stream. Gravity takes the odd action.
The later accuracy sample determines whether the hit connects.

Each pair of actions shares an opening. Grades zero and one select the
strain finish for even actions. Grades two and three select the release.
Odd actions reverse those choices. The builder computes the branch
distances and writes both participants’ pointers to the same script.

`graphics_equivalence` compares the actor after each update with the
original dispatcher at $05:CA90 for all twelve actions, both sides and
four grades. The portable King Kai scene plays all six of Goku’s
grade-three jumps and selected $71, $75, $79 and $7B replies.
`gravity_lesson_equivalence` checks every frame of eight exchanges
through the return to the menu, including hits and misses for both
$75 and $79. The six lower-HP branches also check both random streams before
the reply and the next card deal after skipping the animations.

### Title and ending artwork

`title.c` packs the same 36 letter tiles and 28 by 15 layout that
`field_opening.c` samples during the GAME OVER zoom. Each group of
eight tile numbers precedes eight attributes in the compressed map.
The END sign uses the shared eight-row layout in `src/end_sign.inc`.
The inset in the middle of the lettering is drawn separately by the
portable player. The title sparkle uses offsets from the same animation
in `src/title_spark.inc`, including the two identical poses before
the final flash.

### Sound processor

Both banks assemble the same [SPC700 program](spc/driver.spc). The two
copies differ at twelve bytes. The sample directory page, effect index and
reserved voice mask determine those differences. The [translator](spc/assemble.py)
converts the instruction forms used here into ca65 expressions, preserving
labels and checking branch distances. CMake runs it before linking.

The driver uses sound RAM addresses. The first section starts at $0800,
and the second starts at $14EC. The C packer supplies the intervening
pan, echo, DSP and frequency tables and the indexes starting at $1920.
The two linked sections occupy 3,209 and 1,076 bytes per bank. Neither
the translator nor the cartridge construction function reads a ROM.

### Instrument banks

The [cartridge sound routines](sound.s) select the upload at $18:8000
or $19:B8A4 and wait for the boot ROM to echo each transfer counter.
The sound CPU receives commands on port 0 and effects on port 1. The
cartridge holds one command and up to eight effects. Repeating an
effect requires sending zero first. An accepted stop-all request
clears pending effects. This is the 65816 side of the protocol.
The portable player renders scores directly in C. It does not run the
SPC700 firmware or simulate these port handshakes.

The [audio builder](audio.c) emits 59,784 bytes from the same
[PCM recordings](../src/engine/waveforms.inc) used by the standalone
sample player. Each bank provides 14 sampled instruments and 16 noise
settings. Ten sounds are shared in full. Slot B5 ends 30 blocks before
the end of A6, so 17 recordings cover all 28 slots.

The two upload streams put their directories at sound RAM $4E00 and
$4C00 respectively. Start and loop pointers address the contiguous
sample buffer in sound RAM. The cartridge splits that buffer at a
LoROM bank boundary, even within a sample block. Both transfers end
with a zero count and entry address $0800.

The [music packer](audio.c) writes 23,137 bytes of song indexes and
scores. It computes the sound RAM address of every phrase and every
active channel from the event lengths. There are 99 distinct phrases
across 22 tracks. Each phrase has eight channel slots, with a zero
address for an unused slot. Across all phrases 686 slots carry music.
The [music test](../tests/test_music.c) checks every active voice
against the duration of its lead channel.

In the [song order](../src/engine/music.c), Play selects a phrase by
number. Repeat gives the number of jumps and the destination step.
The sound driver decrements the counter before testing its sign, so
255 repeats indefinitely. Track B08 plays the opening three times
and later loops its last phrase. The C renderer advances the tempo
counter at 500 Hz, keeping fractional ticks between output buffers.
The cartridge build also supplies both pan and pitch tables (96 bytes)
and effect indexes (136 bytes).

The builder also emits 2,655 bytes from the [effect scores](../src/engine/effects.c).
Bank A has 18 commands. Bank B has 50, including five silent commands
(19, 23, 25, 26, 40). Commands 35 and 36 share a score, as do 38 and 39.
Commands 25 and 26 point to the same reserved list. The first slot in
command 21 is silent, with a part playing on the second voice.
This leaves 43 distinct playable battle scores. Bank B stores some
parts out of cue order and includes an unreferenced phrase after cue 12.
The builder recalculates each pointer and resolves loops by event index.

The [sequencer test](../tests/test_effects.c) walks all 94 referenced parts.
It checks note spacing and velocity changes in cue 1 and verifies that
bank B cue 49 repeats the final note without replaying the opening slide.
Timing is in driver ticks. The [effect renderer](../src/engine/effect_audio.c)
plays cues 1 and 2 in both banks and cue 3 in bank A at 32 kHz,
with one centered voice. The driver scales each note by its velocity
and track volume before squaring the level and applying pan. It interpolates
the note scale, applies the bank tuning and wraps pitch to 14 bits.
It uses Gaussian interpolation with the coefficients from
[LakeSnes](../third_party/lakesnes/LICENSE.txt).

The sample test compares the first 243 frames of the four movement and
confirmation variants and 1,024 frames of the rescue cue with voice 7 of the original sound driver after 100 ms of idle
time. These frames cover the attack and initial sustain. The renderer
uses 75 ticks per second and a one-tick release window. The original
driver schedules changes around other work, so later note boundaries
and release timing can differ. The isolated effect tests omit music and echo.

The [melee player](../src/engine/melee.c) starts impact sounds three
frames before the corresponding combination flashes. The cartridge
routine at $05:95F6 reads the attacker's preceding pose. Poses 6, 7 and
15 select command 28, while 12, 13 and 16 select command 29. Other
poses use the low bit of $4F. The C player derives that phase from the
first frame of the follow-up replay. Other battle start times may
reverse the alternating sounds. Command 28 ends with a descending
slide on instrument 9. Command 29 also plays during Shōgekiha.

To reproduce the timing test, use the [attack overrides](../docs/portable.md#timing-of-a-single-attack)
on actions 0, 1, 3, 4, 5, 7, 8, 13, 14, 15, 19 and 20 in that order.
Clear the flight flag for 15 and 20. Test grades 0, 2, 4 and a miss,
each on offense then defense. Record commands 4, 28 and 29 at $2141
over the first 178 frames of each shot, padding shorter shots with
silence. The 96 shots contain 336 starts. The field test hashes one
byte per frame, with zero for silence. The pursuit test repeats this for
actions 2, 6, 9, 10, 11 and 12, changing the flight flag for the ground
variants 6, 10 and 12. Compare grades 0 through 4 then a miss, on
offense then defense. Include the first 310 frames of each melee shot
and pad with silence once it ends. These 72 replays send 552 commands
including the noise loop (14) and its stop ($8E).

On a missed body charge the rush begins at frame 92 relative to the
shot. A dodge starts at 196 on offense or 197 on defense. The rush
ends at 211. The [mixer](../src/engine/effect_audio.c) keeps the
unplayed part of the dodge when it removes the rush. A guarded
double strike also overlaps, with the impact at 283 and the stop
at 304 on offense or 303 on defense. The timing assumes 60 Hz.
The portable noise phase and note envelopes remain approximate.

For the cliff comparison use actions 1, 4, 6, 10 and 12 at grade 4
with the flight flag clear. Count from the first blank frame after
the melee. The screen is blank for frames 0–26 and 124–154. Command
$80 clears effects at frame 27. The pitch slide (17) starts at 28
and the first crash (31) at 80. At the cliff another $80 and 31
arrive at frames 160 and 175. Both arrive a frame earlier when
Kaiwareman attacks Goku with action 10 or 12. Other fighters and
backgrounds still need comparisons.

The Shōgekiha replay in `tests/technique.inputs` sends battle commands
7, $87, 8 and 29 on frames 4576, 4729, 4731 and 4732. The player stops
the charge at the second command and mixes the two impact scores one
video frame apart. They use percussion starting at instrument 11.
The three voices share a noise generator. The initial noise phase, note
envelopes and fade timing are approximations. The battle audio hashes
in the tests cover the portable mix, and the frame checks cover cue timing.

For Kamehameha, replay `tests/follow-up.inputs` and select move 5 at
$05:AA84 on frame 4340. The original driver receives commands 46 and
$AE at frames 4685 and 4751, then 49 and $B1 at 4754 and 4915.
The two high-bit commands stop the corresponding score. The damaging
hit starts command 30 at frame 4942. The C player selects the move
through the menu and checks all five changes relative to the attack.

The orb and beam use instrument 9. The player reads pitch slides from
the score and mixes a second voice of noise into the beam. The impact
sustains the last noise preset through two ties and fades over 192 ticks.
The renderer approximates this battle’s tempo at 70 ticks per second.
The sample test compares the first 1,024 frames of the orb against the
isolated original driver. Later slides and noise timing can differ.

For the rapid-fire attack, omit frame 4062 from `tests/disable.inputs`.
Command 21 plays on frames 4545, 4586, 4627 and 4668. On a damaging
hit, command 18 plays during frames 4762–4880, 4885–4913, 4961–4990
and 5038–5065. Command 30 starts the explosion on frame 5075.
The late stop for command 18 leaves the explosion playing. A grade-zero
defense uses command 20 on frames 4912, 4994 and 5076. A miss uses
command 4 on frame 5040. The field tests check these branches relative
to the first frame of sky. The mono player replaces the previous effect
when the next one starts, so overlapping sounds can end early.

The unmodified `tests/disable.inputs` replay triggers Taiyōken.
Command 24 starts on frame 4556, one frame before the rays appear.
The sample hashes for these effects check the C renderer for regressions.

The [encoder](../src/engine/samples.c) tests all four BRR predictors
against each group of 16 PCM values. It chooses the largest exact
power-of-two scale whose residuals fit signed four-bit integers,
preferring the lower filter number on ties. One quiet tail in slot 13
has several equally valid encodings. The source specifies those
choices and the low bits discarded by the DSP at range zero.

The [sample test](../tests/test_samples.c) plays each bank in slot
order. It compares the first pass with the PCM source, then repeats
each loop three times while preserving predictor history. The SHA-256
reference covers 117,488 signed 16-bit values in little-endian order
from the LakeSnes DSP decoder using the original transfer data.

### Gameplay routines

The [merchant dispatcher](card_offer.s) at $03:A6E1 selects one of
eleven steps using the shop phase. Sales check the protection flag,
cap the balance at 999 and adjust the cursor before compacting the bag.
Purchases check capacity before credits and append the selected type
and attributes together. The [portable merchant](../src/field_game.c)
implements these interactions using the [shop rules](../src/engine/shop.c).

The [rescue card picker](namek.s) and [C implementation](../src/engine/shop.c)
show six cards per page. A directional press plays cue 1 even if the cursor
is at the edge. During the Namek rescue, offering an ineligible card plays
cue 2 and leaves the picker open. Offering a healing card, Shenron or
Porunga consumes it, plays cue 3 and closes the picker.

[The text printer](text.s) initializes the window, selects the drawing
speed, inserts names and counts down the delay before clearing a
message. At its fastest setting it processes up to three ordinary
glyphs or two inserted glyphs per frame. The [C printer](../src/engine/text.c)
uses those rates to time battle results. Commands $F6–$F8 select
formatted amounts and $F9–$FB select names. The name token chooses
a fighter, support card, technique or label in that priority order.
The cartridge build now includes these commands, short phrase lookup,
portrait placement and the flashing prompt.

[Battle reactions](reactions.s) implements the cartridge routines behind
[the C combat rules](../src/engine/combat.c). A qualifying school match
adds one quarter of the fighter’s power. The comparison uses the low
24 bits of that sum. The defender can counter once on a miss or block,
with a one-in-four or two-in-four chance depending on that comparison.
The accuracy retry at $05:B62C shares its scoring logic with the
first strike. The cartridge now builds the group target scan,
selection of the active pair, the branch that skips reactions and
the two background scroll changes between kicks.
The damage routines now build from the active pair through the
24-bit damage cap, including the arithmetic in bank $1C. The portable
C engine uses ordinary integer multiplication and division with an
explicit 40-bit mask. The turn sequence is assembled in reactions.s.

[Melee packing](flyers.c) splits each step in the [C combinations](../src/engine/melee.c)
into attack and guard commands. Both sides change pose and wait for the
same interval. The guard script also selects the contact point for
each flash. The builder calculates each script pointer as it writes the
commands and includes the final stop byte of each list.

[Title packing](title.c) reads the same [artwork](../src/engine/title_art.inc)
and [lettering](../src/engine/title.c) as the player. The logo uses a
fixed layout with repeated cells. Editing one of those cells requires
the same change at every occurrence of that tile. The cloud palette
ends at its ninth color. The following seven entries belong to the
subtitle and are emitted once.

[Opening graphics](nimbus.c) use the same [indexed artwork](../src/nimbus_art.inc)
as the standalone player. The builder deduplicates the riders into 64 tiles
and places them across the seam of the two screens. It packs the six cloud
sizes as 40 objects of 16×16 pixels. Both sets use four bit planes per tile.

[Cast packing](cast.c) emits shared pose data once. The final four
walker pointers also begin the first player list. The unused list at
$02:EE7E names indoor resident 24. The final eleven walker event lookups
overlap the map dispatcher. Its instructions are counted only once.

[Field graphics packing](field_art.c) encodes 1,020 tiles. Sheet 6
ends with a literal zero at $0F:A0E2. That byte also starts the length
word of sheet 7. The builder checks equality and emits it once. The builder fills
the unused spaces between sheets with $FF.

[Landscape packing](landscape.c) reconstructs 120 page pointers from
100 shared pages. The builder keeps the unreferenced interior at
$0C:C400 separate from playable layouts.
The two atlas tables end with five cells each. Their short final rows
leave gaps in both the tile and surface tables.

[Portrait packing](portraits.c) groups 76 drawings into 39 pairs with
two empty slots. Each record selects a palette in bank $09, a 24-bit
block address and one bit for the face within the block. The builder
derives these values from the [pair layout](portrait_addresses.inc)
and the engine's speaker assignments. The builder adds two bytes of
$FF padding at $16:8728–8729 between compressed blocks.

The graphics builder in [art.c](art.c) converts the editable pixel rows
to two bit planes for text and four for fighters and scenery.
The [encoder](compress.c) uses a 4,078-byte sliding history window with
an 18-byte lookahead. A binary search tree for each initial byte resolves
ties by retaining the first longest match. Inserting the zero-filled
prefixes in order and replacing full matches preserves the exact
distances in the original bitstream. When an old node expires, the
rightmost node of its left subtree replaces it if it has two children.
After the first 4 KiB, the final lookahead contains bytes from the previous
lap of the ring buffer. They decide which matching distance wins before
the last token is shortened. This affects the last two bytes of the logo.
The compression test exercises four data patterns up to 65,535 bytes,
including lengths on both sides of the history window boundary.

The [address map](sprite_addresses.inc) locates the scattered sections.
The builder sorts them with the fixed sections. Every section must
start exactly where the previous one ended, and the last must end at
the 1 MiB boundary. Verification covers every compressed byte.

The training selector uses immediate comparisons. The assembler puts a
house index in each operand. The builder checks the opcodes and indices
before substituting the same building IDs used by the portable engine.
The cartridge test corrupts the first index to verify rejection.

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

The cartridge test builds without a comparison ROM, checks plain and
headered comparisons, validates the
output hashes and refuses to overwrite the input. It replaces the first
instruction with a NOP to verify that an incorrect assembly fails even
when its length is correct. It also tests missing and extra section bytes.
