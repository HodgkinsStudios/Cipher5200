# Atari 5200 ROM compatibility — v0.2

**Scope:** title screen, menu, attract mode, recognizable gameplay or equivalent demo/diagnostic display. Not full-game playability or reference-hardware accuracy.

**BIOS:** required by this core; the supplied 2,048-byte BIOS was installed for every fresh run. SHA-256: `06b250f18983d058c0f156ce7ee88ae48b6eaf11e6f10f21dccf6ac7ffb6a6af`. No BIOS-free mode is supported; no such test was performed.

## Summary

| Category | Tested | PASS | FAIL | Inconclusive |
|---|---:|---:|---:|---:|
| Commercial collection | 69 | 69 | 0 | 0 |
| Prototypes | 29 | 29 | 0 | 0 |
| Homebrew and hacks | 117 | 117 | 0 | 0 |
| **Total** | **215** | **215** | **0** | **0** |

All 215 files (212 unique byte images) completed 600 simulated frames. All 1,075 fresh PNG captures exactly match the visually reviewed CP40 captures. Seven prior issue candidates were each rerun for 3,600 frames with the appropriate input: all 189 targeted captures match CP40. Ballblazer and Rescue on Fractalus were additionally rerun for 1,800 frames and their later screens visually inspected. The startup status uses the fresh captures and matched prior visual observations; no independent physical hardware or full-game certification is implied.

**PASS** = recognizable startup/equivalent observed; **FAIL** = confirmed startup failure or execution stop; **INCONCLUSIVE** = startup not established. Each file is listed individually, even duplicates. `600 / 3600` denotes initial plus targeted frame budgets, not a single uninterrupted run. Observations are not exact graphics or audio certifications. Full raw identifiers, hashes and execution data: [CSV](ROM_COMPATIBILITY.csv). Reproduction: [Testing](TESTING.md).

## Complete per-ROM chart


### Commercial games (1982–1984)

| # | ROM filename | Startup | Frames | Observed screen / behaviour |
|---:|---|:---:|---:|---|
| 1 | Activision Decathlon, The (1984) (Activision).a52 | PASS | 600 | Welcome/Decathlon stadium screen; 100m event display |
| 2 | Astro Chase (1982) (Parker Bros-First Star Software).bin | PASS | 600 | Recognizable Astro Chase city/spacecraft playfield |
| 3 | Atari Diagnostics V2.3 (1983) (Atari).bin | PASS | 600 | PAM Diagnostics welcome and function menu |
| 4 | Ballblazer (1984) (Atari-Lucasfilm Games).bin | PASS | 600 / 1800 | Lucasfilm logo at 360–600; split-screen Ballblazer arena at 900–1800 |
| 5 | Beamrider (1984) (Activision).a52 | PASS | 600 | Beamrider title and author over grid |
| 6 | Berzerk (1983) (Atari).bin | PASS | 600 | Berzerk logo and maze; game maze after START |
| 7 | Blueprint (1982) (CBS).a52 | PASS | 600 | Blue Print title and player menu; maze after START |
| 8 | Bounty Bob Strikes Back (Merged) (Big Five Software).bin | PASS | 600 / 3600 | ANTIC address decode $D400–$D4FF; $D500 no longer writes DMACTL. Level 1 visible, moving actors and bonus timer. |
| 9 | Buck Rogers - Planet of Zoom (1983) (Sega).bin | PASS | 600 | Buck Rogers title; score and road/ship display |
| 10 | Centipede (1982) (Atari).bin | PASS | 600 | Centipede attract screen with recognizable mushrooms and sprites |
| 11 | Choplifter (1984) (Atari).a52 | PASS | 600 | Choplifter title over recognizable game scene |
| 12 | Congo Bongo (1983) (Sega).bin | PASS | 600 | Congo Bongo isometric game/attract scene |
| 13 | Countermeasure (1983) (Atari).bin | PASS | 600 | Countermeasure overhead playfield and HUD |
| 14 | Defender (1982) (Atari).a52 | PASS | 600 | Defender selection menu; radar/game field after START |
| 15 | Dig Dug (1983) (Atari).bin | PASS | 600 | Dig Dug title and player selection; underground playfield |
| 16 | Dreadnaught Factor, The (1983) (Atari).a52 | PASS | 600 | Recognizable startup/game display; ANTIC decode changed transition timing. |
| 17 | Frogger (1983) (Parker Bros).a52 | PASS | 600 | Frogger road/river game field |
| 18 | Frogger 2 - Threedeep! (1984) (Parker Bros).bin | PASS | 600 | Frogger II aquatic playfield |
| 19 | Galaxian (1982) (Atari).a52 | PASS | 600 | Galaxian formation and score display |
| 20 | Gorf (1982) (CBS).a52 | PASS | 600 | GORF title and player/rank menu |
| 21 | Gremlins (1984) (Atari).bin | PASS | 600 | Gremlins title and player options; arena after START |
| 22 | Gyruss (1982) (Parker Bros).bin | PASS | 600 | Gyruss title and stage display |
| 23 | H.E.R.O. (1984) (Activision).a52 | PASS | 600 | H.E.R.O. cave playfield and HUD |
| 24 | James Bond 007 (1983) (Parker Bros).bin | PASS | 600 | James Bond 007 title; options/start display |
| 25 | Jungle Hunt (1983) (Atari).bin | PASS | 600 | Jungle Hunt player selection; forest playfield |
| 26 | K-razy Shoot-Out (1982) (CBS).a52 | PASS | 600 | CBS K-Razy Shoot-Out title; enter sector prompt |
| 27 | KABOOM! (1983) (Activision).a52 | PASS | 600 | Kaboom playfield and score; falling objects |
| 28 | Kangaroo (1982) (Atari).bin | PASS | 600 | Kangaroo title and options; platform playfield |
| 29 | Keystone Kapers (1984) (Activision).a52 | PASS | 600 | Keystone Kapers recognizable mall scene |
| 30 | Mario Brothers (1983) (Atari).bin | PASS | 600 | Mario Bros title and player selection; platforms |
| 31 | Megamania (1983) (Activision).a52 | PASS | 600 | Megamania logo and playfield |
| 32 | Meteorites (1983) (Electra Concepts).bin | PASS | 600 | Meteorites title and asteroid objects |
| 33 | Miner 2049er (1983) (Big Five Software).a52 | PASS | 600 | Miner 2049er title and platform scene |
| 34 | Missile Command (1983) (Atari).a52 | PASS | 600 | Missile Command selection/points display and ground |
| 35 | Montezuma's Revenge (1984) (Parker Bros).a52 | PASS | 600 | Montezuma platform/room playfield |
| 36 | Moon Patrol (1983) (Atari).bin | PASS | 600 | Moon Patrol title and options; terrain |
| 37 | Mountain King (1984) (Sunrise Software).a52 | PASS | 600 | Mountain King title and cave display |
| 38 | Mr. Do's Castle (1984) (Parker Bros).a52 | PASS | 600 | Mr. Do’s Castle platform and ladder field |
| 39 | PAM SALT V1.02 (1982) (Atari).a52 | PASS | 600 | PAM system test information screen |
| 40 | Pac-Man (1982) (Atari).bin | PASS | 600 | Pac-Man title/options; maze after START |
| 41 | Pengo (1983) (Atari).bin | PASS | 600 | Pengo title/player selection; ice maze |
| 42 | Pitfall II - The Lost Caverns (1984) (Activision).a52 | PASS | 600 | Pitfall II forest/underground playfield |
| 43 | Pitfall! (1982) (Activision).a52 | PASS | 600 | Pitfall forest and ladder scene |
| 44 | Pole Position (1983) (Atari).bin | PASS | 600 | Pole Position road and racing HUD |
| 45 | Popeye (1983) (Parker Bros).bin | PASS | 600 | Popeye recognizable platform/character display |
| 46 | Q-bert (1983) (Parker Bros).a52 | PASS | 600 | Q-bert pyramid and scores |
| 47 | QIX (1982) (Atari).a52 | PASS | 600 | QIX logo and playfield border; moving objects at 900–1800 |
| 48 | Quest for Quintana Roo (1984) (Sunrise Software).a52 | PASS | 600 | Quest for Quintana Roo start/entry-code prompt |
| 49 | Realsports Baseball (1983) (Atari).a52 | PASS | 600 | Baseball title/options; field after START |
| 50 | Realsports Football (1982) (Atari).bin | PASS | 600 | Football field and team HUD |
| 51 | Realsports Soccer (1982) (Atari).bin | PASS | 600 | Soccer title/player options; pitch after START |
| 52 | Realsports Tennis (1982) (Atari).bin | PASS | 600 | Tennis court and score display |
| 53 | Rescue on Fractalus (1984) (Atari-Lucasfilm Games).bin | PASS | 600 / 1800 | Lucasfilm logo through 600; Rescue on Fractalus cockpit at 900–1800 |
| 54 | River Raid (1983) (Activision).a52 | PASS | 600 | River Raid river, aircraft and HUD |
| 55 | Robotron 2084 (1983) (Atari).a52 | PASS | 600 | Robotron 2084 title/options; arena |
| 56 | Space Dungeon (1983) (Atari).bin | PASS | 600 | Space Dungeon title/options; game display |
| 57 | Space Invaders (1982) (Atari).a52 | PASS | 600 | Space Invaders formation and shields |
| 58 | Space Shuttle - A Journey Into Space (1983) (Activision).bin | PASS | 600 | Space Shuttle cockpit/instrument display |
| 59 | Star Raiders (1982) (Atari).bin | PASS | 600 | Star Raiders starfield and instrument text |
| 60 | Star Trek - Strategic Operations Simulator (1983) (Sega).a52 | PASS | 600 | Star Trek logo and copyright; game HUD |
| 61 | Star Wars - ROTJ - Death Star Battle (1983) (Parker Bros).a52 | PASS | 600 | Death Star Battle spacecraft/space playfield |
| 62 | Star Wars - The Arcade Game (1983) (Parker Bros).bin | PASS | 600 | Star Wars vector-style objects and game menu |
| 63 | Super Breakout (1982) (Atari).a52 | PASS | 600 | Super Breakout brick field and player text |
| 64 | Super Cobra (1983) (Parker Bros).a52 | PASS | 600 | Super Cobra title; helicopter playfield |
| 65 | Vanguard (1983) (Atari).bin | PASS | 600 | Vanguard tunnel playfield and player text |
| 66 | Wizard of Wor (1982) (CBS).a52 | PASS | 600 | Wizard of Wor title; GET READY |
| 67 | Zaxxon (1984) (Sega).bin | PASS | 600 | Zaxxon title/logo visible at 600 |
| 68 | Zenji (1984) (Atari).a52 | PASS | 600 | Zenji menu and playfield |
| 69 | Zone Ranger (1984) (Activision).a52 | PASS | 600 | Zone Ranger title and space display |

### Homebrew and ROM Hacked Games

| # | ROM filename | Startup | Frames | Observed screen / behaviour |
|---:|---|:---:|---:|---|
| 70 | Adventure II.bin | PASS | 600 | Adventure II title |
| 71 | Analog Classics (Demo).BIN | PASS | 600 | Analog Classics menu; Elevator Repairman title |
| 72 | Analog Classics (Version 1).bin | PASS | 600 | Analog Classics menu; Livewire title |
| 73 | Analog Multi-Cart (Version 2).bin | PASS | 600 | Analog Classics multicart menu; Livewire title |
| 74 | Archon (Conv).bin | PASS | 600 | Archon title; chess-like board |
| 75 | Asteroids VE Revision 2.bin | PASS | 600 | Asteroids vector playfield |
| 76 | Asteroids Vector Edition.bin | PASS | 600 | Asteroids vector playfield |
| 77 | B.C.'s Quest For Tires (Atari 8-bit conversion).bin | PASS | 600 | B.C. character and desert playfield |
| 78 | Beef Drop (AtariMax ROM Edition).rom | PASS | 600 | Beef Drop title and scores |
| 79 | Beef Drop + (Beef Drop Hack).bin | PASS | 600 | Beef Drop+ title and game platforms |
| 80 | Blaster.bin | PASS | 600 / 3600 | Wireframe game display with score increasing to 700; exact rendering fidelity not certified. |
| 81 | Bosconian 5200 - Ultimate Version.bin | PASS | 600 | Bosconian title; PLAYER ONE READY and HUD |
| 82 | Buried Bucks (XL Conversion).bin | PASS | 600 | Buried Bucks player/options display and game field |
| 83 | COSMI.BIN | PASS | 600 | COSMI Forbidden Forest/Slinky menu; forest scene |
| 84 | Captain Beeble (Conv).bin | PASS | 600 | Captain Beetle title/scene and score |
| 85 | Capture the Flag.rom | PASS | 600 | Capture the Flag split-screen field and heading |
| 86 | Castle Crisis (Fixed).bin | PASS | 600 | Castle Crisis title/player-start prompt and arena |
| 87 | Caverns of Mars (Atari 8-bit conversion).bin | PASS | 600 | Caverns of Mars conversion credits; game HUD/playfield |
| 88 | Chess (Conv).bin | PASS | 600 | Chess board and pieces |
| 89 | Chop Suey.rom | PASS | 600 | Chop Suey title and ring |
| 90 | Claim Jumper.rom | PASS | 600 | Claim Jumper title |
| 91 | Combat II Demo.a52 | PASS | 600 | Combat II presents text and arena at 600 |
| 92 | Crazy Otto (throttle hack) (32k).bin | PASS | 600 | Ms. Pac-Man-style title/options |
| 93 | Crazy Otto (throttle hack).bin | PASS | 600 | Ms. Pac-Man-style title/options |
| 94 | Crystal Castles (Final conversion).bin | PASS | 600 | Crystal Castles text and isometric stepped playfield |
| 95 | Crystal Castles (W.I.P conversion).bin | PASS | 600 | Crystal Castles Atari title and isometric scene |
| 96 | Diagnostic Cart.bin | PASS | 600 | PAM Diagnostics welcome and function menu |
| 97 | Donkey Kong (Conv).bin | PASS | 600 | Donkey Kong title and player prompt |
| 98 | Donkey Kong (Saint Patrick's Day Hack).bin | PASS | 600 | Donkey Kong title and player prompt |
| 99 | Donkey Kong Encore (Donkey Kong Hack).bin | PASS | 600 | Donkey Kong title and player prompt |
| 100 | Donkey Kong Jr. (Conv).bin | PASS | 600 | Donkey Kong Junior title and platforms |
| 101 | Donkey Kong Jr. Encore (Arcade GFX) (Donkey Kong Jr. Hack).bin | PASS | 600 | Donkey Kong Junior title and platforms |
| 102 | Donkey Kong Jr. Encore (Enhanced) (Donkey Kong Jr. Hack).bin | PASS | 600 | Donkey Kong Junior title and platforms |
| 103 | Doom by Jeffry Johnston (PD).bin | PASS | 600 / 3600 | Full host analog range 1–228; right-only test POT 208→228, distinct angle values 1→80. Stripes are raycast wall rendering. |
| 104 | Dreadnaught Factor 2, The.bin | PASS | 600 | Recognizable startup/game display; ANTIC decode changed transition timing. |
| 105 | E.T. Phone Home (Atari 8-bit conversion).bin | PASS | 600 | E.T. Phone Home title and scene |
| 106 | Fort Apocalypse (8-bit conversion).bin | PASS | 600 | Fort Apocalypse title and control/status display |
| 107 | Freecell.bin | PASS | 600 | Freecell card layout and instructions |
| 108 | Frogger (no button hack).bin | PASS | 600 | Frogger road/river field |
| 109 | GalacticcChase.bin | PASS | 600 | Galactic Chase enemy formation and HUD |
| 110 | Gateway to Apshai.bin | PASS | 600 | Gateway to Apshai title; character stats |
| 111 | Gorf (fixed controller hack).bin | PASS | 600 | GORF title/options and game field |
| 112 | Gyruss (autofire hack).bin | PASS | 600 | Gyruss title and stage display |
| 113 | HANG (hangs the 5200).BIN | PASS | 600 | Pac-Man title/options and maze |
| 114 | Hangly Man (Pac-Man Hack).bin | PASS | 600 | Pac-Man title/options and maze |
| 115 | Hangly-Man (Ghost Eyes Hack).bin | PASS | 600 | Pac-Man title/options and maze |
| 116 | Hangly-Plus (Ghost Eyes Hack).bin | PASS | 600 | Pac-Man title/options and maze |
| 117 | Intellidiscs (Beta 1).bin | PASS | 600 | Intellidiscs title and player/game mode menu |
| 118 | Intellidiscs (Beta 1.1).bin | PASS | 600 | Intellidiscs title and player/game mode menu |
| 119 | Intellidiscs (Beta 2).bin | PASS | 600 | Intellidiscs title and player/game mode menu |
| 120 | Intellidiscs (Beta 3).bin | PASS | 600 | Intellidiscs title and player/game mode menu |
| 121 | Intellidiscs (Final Release).bin | PASS | 600 | Intellidiscs title and player/game mode menu |
| 122 | Intellidiscs (Release candidate 1).bin | PASS | 600 | Intellidiscs title and player/game mode menu |
| 123 | John Anderson's Rally Speedway.bin | PASS | 600 | Rally Speedway title; track selection menu |
| 124 | Journey to the Planets.rom | PASS | 600 | Journey to the Planets title and game display |
| 125 | K-Razy Shootout (2 port hack).bin | PASS | 600 | CBS K-Razy Shoot-Out title and enter sector prompt |
| 126 | Kaboom (no 1812 Overture hack).bin | PASS | 600 | Kaboom playfield and score |
| 127 | Kid Grid (Atari 8-bit conversion).rom | PASS | 600 | Kid Grid title and grid playfield |
| 128 | Koffi - Yellow Kopter.bin | PASS | 600 | Koffi Yellow Kopter title and terrain |
| 129 | Laser Gates.bin | PASS | 600 | Laser Gates title-like text and game HUD |
| 130 | Magical Fairy Force (1.0 Release).bin | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 131 | Magical Fairy Force (1.01 Release).bin | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 132 | Magical Fairy Force (1.02 Release).bin | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 133 | Magical Fairy Force (Alpha 1 Build).bin | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 134 | Magical Fairy Force (Alpha 2 Build).bin | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 135 | Magical Fairy Force (Beta 1 Build).bin | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 136 | Magical Fairy Force (Beta 2 Build).bin | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 137 | Magical Fairy Force (Short Text Display).bin | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 138 | Mario Bros. Encore (Mario Bros. Hack).bin | PASS | 600 | Mario Bros title/player selection and platforms |
| 139 | Moon Patrol Redux (Moon Patrol Hack).bin | PASS | 600 | Moon Patrol Redux title and terrain |
| 140 | Mountain King (2 port hack).bin | PASS | 600 | Mountain King title and cave display |
| 141 | Ms. Pac-Man (throttle hack).bin | PASS | 600 | Ms. Pac-Man title/options |
| 142 | Ms. Pac-Man Encore (Ms. Pac-Man Hack).BIN | PASS | 600 | Ms. Pac-Man title/options |
| 143 | Necromancer.bin | PASS | 600 | Necromancer title and level prompt |
| 144 | Pac-Man (Bugs Fixed Hack) (32k).bin | PASS | 600 | Pac-Man title/options and maze |
| 145 | Pac-Man (Bugs Fixed Hack).bin | PASS | 600 | Pac-Man title/options and maze |
| 146 | Pac-Man (Ghost Eyes Hack).bin | PASS | 600 | Pac-Man title/options and maze |
| 147 | Pac-Man Arcade (Demo).bin | PASS | 600 | Pac-Man arcade logo and maze |
| 148 | Pac-Man Plus (Ghost Eyes Hack).bin | PASS | 600 | Pac-Man Plus title/options and maze |
| 149 | Pac-Man Plus (gameplay hack).BIN | PASS | 600 | Pac-Man Plus title/options and maze |
| 150 | Pastfinder (HIP Demo).bin | PASS | 600 | Pastfinder HIP still-image demo; static identifiable graphic |
| 151 | Pete's Diagnostic Cart.bin | PASS | 600 | Pete diagnostic test patterns; border and grayscale ramp |
| 152 | Pirate Pete (Version 1) (Jungle Hunt Hack) (32k).bin | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 153 | Pirate Pete (Version 1) (Jungle Hunt Hack).bin | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 154 | Pirate Pete (Version 2) (Jungle Hunt Hack) (32k).bin | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 155 | Pirate Pete (Version 2) (Jungle Hunt Hack).bin | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 156 | Pirate Pete (Version 3) (Jungle Hunt Hack) (32k).bin | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 157 | Pirate Pete (Version 3) (Jungle Hunt Hack).bin | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 158 | Pitfall! (2 port hack).bin | PASS | 600 | Pitfall forest scene |
| 159 | Pitfall! (Classics Fix).bin | PASS | 600 | Pitfall forest scene |
| 160 | Pong (patched).bin | PASS | 600 | Pong paddle/ball playfield |
| 161 | Popeye Encore (Mono Punch) (Popeye Hack).bin | PASS | 600 | Popeye platform/character playfield |
| 162 | Popeye Encore (Popeye Hack).bin | PASS | 600 | Popeye platform/character playfield |
| 163 | Preppie 5200 (8-bit conversion).bin | PASS | 600 | Preppie title and PLAYER 1 prompt |
| 164 | Q-bert-nobutton (32k).bin | PASS | 600 | Q-bert pyramid and score display |
| 165 | Q-bert-nobutton (8k).bin | PASS | 600 | Q-bert pyramid and score display |
| 166 | Q-bert-nobutton.bin | PASS | 600 | Q-bert pyramid and score display |
| 167 | Raster Music Tracker Demo (Conv).bin | PASS | 600 | Raster Music Tracker keyboard graphic and text at 600 |
| 168 | Realsports Basketball (Final Version).bin | PASS | 600 | Basketball options and court |
| 169 | Robotron 2084 Arcade Hack (Alt Color).bin | PASS | 600 | Robotron 2084 title/options and arena |
| 170 | Robotron 2084 Arcade Hack.bin | PASS | 600 | Robotron 2084 title/options and arena |
| 171 | Runner Bear.bin | PASS | 600 | Runner Bear title and game scene |
| 172 | Satan's Hollow (Atari 8-bit conversion).bin | PASS | 600 | Satan’s Hollow title and player options |
| 173 | Scramble.bin | PASS | 600 | Scramble high scores and game scene |
| 174 | Shamus Case II (Atari 8-bit conversion).rom | PASS | 600 | Shamus Case II title/difficulty; room at 1200 |
| 175 | Sinistar (Atari 8-bit conversion).bin | PASS | 600 | Sinistar title/copyright |
| 176 | Space Invaders Arcade (Space Invaders Hack).bin | PASS | 600 | Space Invaders formation and shields |
| 177 | Space Invaders Deluxe (Rolkan Version) (Atari 8-bit conversion).bin | PASS | 600 | Invaders title; formation/shields game field |
| 178 | Spy Hunter (Atari 8-bit conversion).bin | PASS | 600 | Spy Hunter title/START prompt and road |
| 179 | SuperPacMan(Adj.Bluetime2chiphack)(32k).bin | PASS | 600 | Super Pac-Man title/options |
| 180 | SuperPacMan(Adj.Bluetime2chiphack).bin | PASS | 600 | Super Pac-Man title/options |
| 181 | Tapper (Atari 8-bit conversion).bin | PASS | 600 | Tapper title/options and bar playfield |
| 182 | Time Runner (Atari 8-bit conversion).bin | PASS | 600 | Time Runner title |
| 183 | Up and Down (Atari 8-bit conversion).bin | PASS | 600 | Up ’n Down title and player options |
| 184 | Xagon (Atari 8-bit conversion).bin | PASS | 600 | Xagon title and high-score/demo display |
| 185 | Xmas Demo.BIN | PASS | 600 | Christmas tree and greeting demo |
| 186 | Yar's Strike.bin | PASS | 600 / 3600 | Moving sprite, patterned zone, score/level display and resumed play; exact rendering fidelity not certified. |

### Prototype Games

| # | ROM filename | Startup | Frames | Observed screen / behaviour |
|---:|---|:---:|---:|---|
| 187 | 5200 Menu (USA) (Proto).a52 | PASS | 600 | 5200 multicart/menu selection screen |
| 188 | A.E. (Anti-Enviormental Encounter) (1984) (Atari).bin | PASS | 600 | A.E. title and vector game display |
| 189 | Asteroids (1983) (Atari).bin | PASS | 600 | Asteroids field and title/score |
| 190 | Astro Grover (1983) (Atari).bin | PASS | 600 | Astro Grover title and character scene |
| 191 | Barroom Baseball (1983) (Atari).bin | PASS | 600 | Baseball selection and field |
| 192 | Battlezone (1983) (Atari).bin | PASS | 600 | Battlezone tank/terrain display and title at 600 |
| 193 | Black Belt (1982) (Atari).bin | PASS | 600 | Black Belt isometric building scene |
| 194 | Blaster (1984) (Atari).bin | PASS | 600 / 3600 | Wireframe gameplay and increasing score; identical 16 KiB payload to repeated 32 KiB Blaster image. Exact visual fidelity not certified. |
| 195 | Boogie Demo (1982) (Atari).bin | PASS | 600 | Atari Boogie demo title/logo |
| 196 | Final Legacy (1984) (Atari).bin | PASS | 600 | Final Legacy map/copyright and difficulty prompt at 450/1800 |
| 197 | Frisky Tom (1982) (Atari).bin | PASS | 600 | Frisky Tom title and pipe maze |
| 198 | Jr. Pac-Man (1984) (Atari).bin | PASS | 600 | Jr. Pac-Man title/options and maze |
| 199 | Looney Tunes Hotel (1983) (Atari).a52 | PASS | 600 | Looney Tunes Hotel title and door-grid game field |
| 200 | Meebzork (1983) (Atari).a52 | PASS | 600 | Meebzork title/options and field |
| 201 | Microgammon SB (1983) (Atari).a52 | PASS | 600 | Microgammon backgammon board |
| 202 | Millipede (1984) (Atari).a52 | PASS | 600 | Millipede title/player selection and playfield |
| 203 | Miniature Golf (1983) (Atari).a52 | PASS | 600 | Miniature Golf overhead course and score display |
| 204 | Pete's Diagnostics (1982) (Atari).a52 | PASS | 600 | Pete’s Diagnostics patterns; border and grayscale ramp |
| 205 | RealSports Basketball (1983) (Atari).bin | PASS | 600 | Basketball options and court |
| 206 | Roadrunner (1982) (Atari).a52 | PASS | 600 | Roadrunner character scene and maze |
| 207 | Spitfire (1984) (Atari).a52 | PASS | 600 / 3600 | Documented asterisk/keypad and START sequence reaches flight HUD and 3D objects on unchanged CP36. |
| 208 | Sport Goofy (1983) (Atari).a52 | PASS | 600 | Sport Goofy title and platform display |
| 209 | Stargate (1984) (Atari).a52 | PASS | 600 | Stargate title/options and game field |
| 210 | Super Pac-Man (1982) (Atari).bin | PASS | 600 | Super Pac-Man title/options |
| 211 | Tempest (1983) (Atari).a52 | PASS | 600 | Tempest title/menu and vector playfield |
| 212 | The Last Starfighter (1984) (Atari).bin | PASS | 600 | Last Starfighter scene at 450; cockpit and HUD at 600–1800 |
| 213 | Track & Field (1984) (Atari).a52 | PASS | 600 | Track and Field title/options and athletics display |
| 214 | Xari Arena (1983) (Atari).bin | PASS | 600 | Xari Arena playfield and player prompt |
| 215 | Xevious (1984) (Atari).bin | PASS | 600 / 3600 | Scrolling terrain, active enemies, changing lives; later-stage and reference fidelity not certified. |

## Known limitations
All seven former issue candidates now demonstrate initial operation. Bounty Bob and Doom benefited from general ANTIC decoding and analog range fixes. Spitfire needed its documented keypad sequence; the other four show initial interactive gameplay. Later levels, reference graphics, audio, real controllers and full-speed performance remain unverified. No ROM is certified fully playable. See [Accuracy](ACCURACY.md).
