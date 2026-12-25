# Cipher5200 — Game compatibility

[Documentation index](README.md) · [Project README](../README.md)

The reviewed title-screen observations below are historical v0.2 evidence; v0.3.1 execution verification reproduced the recorded metrics. The collection is not exhaustive; additional releases, revisions and homebrew may remain untested.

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

**PASS** = recognizable startup/equivalent observed; **FAIL** = confirmed startup failure or execution stop; **INCONCLUSIVE** = startup not established. Each file is listed individually, even duplicates. `600 / 3600` denotes initial plus targeted frame budgets, not a single uninterrupted run. Observations are not exact graphics or audio certifications. Each SHA-256 identifies the exact uncompressed cartridge file bytes, including any cartridge header present; filenames are descriptive only. On Linux, run `sha256sum /path/to/game.a52` (extract a ZIP first), then search this page for the full 64-character digest. Matching a digest identifies the tested image, not a guarantee of full gameplay. The 215 hashes were independently recomputed from the supplied ROM collection and all matched the release test records. Full raw identifiers, hashes and execution data: [CSV](ROM_COMPATIBILITY.csv). Reproduction: [Testing](TESTING.md).

## Complete per-ROM chart


### Commercial games (1982–1984)

| # | ROM filename | SHA-256 | Startup | Frames | Observed screen / behaviour |
|---:|---|---|:---:|---:|---|
| 1 | Activision Decathlon, The (1984) (Activision).a52 | `9ffda583a583582991ac504d92741a4fe41da094ab63373425937be94eef086d` | PASS | 600 | Welcome/Decathlon stadium screen; 100m event display |
| 2 | Astro Chase (1982) (Parker Bros-First Star Software).bin | `f3c1a48b736a06cf5c181e2d3c6c093512a592c4adf91c3e7e8f3e2bbdc2a126` | PASS | 600 | Recognizable Astro Chase city/spacecraft playfield |
| 3 | Atari Diagnostics V2.3 (1983) (Atari).bin | `3ecbee24baaa079524ff6f8d5d4e78500a665d5752169799099020940b983195` | PASS | 600 | PAM Diagnostics welcome and function menu |
| 4 | Ballblazer (1984) (Atari-Lucasfilm Games).bin | `0eaf2b96806f2b6f4f6e0a7dc8887472597b3ad4c48e4a82c49b236637f968ea` | PASS | 600 / 1800 | Lucasfilm logo at 360–600; split-screen Ballblazer arena at 900–1800 |
| 5 | Beamrider (1984) (Activision).a52 | `1ca70eb59bf139b494f8440ad958794db0f2fa18ee96cbec713426987c853226` | PASS | 600 | Beamrider title and author over grid |
| 6 | Berzerk (1983) (Atari).bin | `3f3a9aa1ed3768be015ecba399655d7eb30b1ed4bfaecce472fba3c7f959967d` | PASS | 600 | Berzerk logo and maze; game maze after START |
| 7 | Blueprint (1982) (CBS).a52 | `a4bfac6b2b477ac111f3668ed162736e6a134ec59c349b9e4407f52e523043fa` | PASS | 600 | Blue Print title and player menu; maze after START |
| 8 | Bounty Bob Strikes Back (Merged) (Big Five Software).bin | `d5e86a3fb67325d5633050ebbc14df5073497d9791656045559a9816aee65ddf` | PASS | 600 / 3600 | ANTIC address decode $D400–$D4FF; $D500 no longer writes DMACTL. Level 1 visible, moving actors and bonus timer. |
| 9 | Buck Rogers - Planet of Zoom (1983) (Sega).bin | `29d66bb75791a7ced485a49cf2116aa667b32713dc1a67d22430035dde1c4c08` | PASS | 600 | Buck Rogers title; score and road/ship display |
| 10 | Centipede (1982) (Atari).bin | `06312922c2fe951c6980e9fcec041607db6babab7bfd0ca8d0b2c2b0c8964039` | PASS | 600 | Centipede attract screen with recognizable mushrooms and sprites |
| 11 | Choplifter (1984) (Atari).a52 | `15583375bc28a8d94d8726a9f35ecb095430ccd817e34c169b715d396c3d379a` | PASS | 600 | Choplifter title over recognizable game scene |
| 12 | Congo Bongo (1983) (Sega).bin | `c9ef59ed85b3eb5384c6d6aa3918b862345427b3a58511e9df36acfcb2e0885f` | PASS | 600 | Congo Bongo isometric game/attract scene |
| 13 | Countermeasure (1983) (Atari).bin | `1a453b467c75c736ba9e96884721286608976ce7f3d8b81fccc619168955f4d1` | PASS | 600 | Countermeasure overhead playfield and HUD |
| 14 | Defender (1982) (Atari).a52 | `0bc2f5fee89560f286b9c6444642d92ab12b922d1f3a1246c9511ce24ea73507` | PASS | 600 | Defender selection menu; radar/game field after START |
| 15 | Dig Dug (1983) (Atari).bin | `e68dfe857ae9f602403fa990d97e0e9989768e5f110984babaf9960adb199ac1` | PASS | 600 | Dig Dug title and player selection; underground playfield |
| 16 | Dreadnaught Factor, The (1983) (Atari).a52 | `5493c7d3145c68392c3f12972be30a2db4c75e14a12740d7b3b0abbfe3f36747` | PASS | 600 | Recognizable startup/game display; ANTIC decode changed transition timing. |
| 17 | Frogger (1983) (Parker Bros).a52 | `16e4a304548e60b98cf3db125115d8ca11232d4ef8dc7d0ebeb1f06ed764bdd6` | PASS | 600 | Frogger road/river game field |
| 18 | Frogger 2 - Threedeep! (1984) (Parker Bros).bin | `87bdba18b4db61d3701f7c8ce931a9ddc75b5b75892ca69b7e4e419bfa68e46d` | PASS | 600 | Frogger II aquatic playfield |
| 19 | Galaxian (1982) (Atari).a52 | `469209803f3c2d9119be2ef4347d25dcb94e6c30930e107cd93a5b94bde16b8c` | PASS | 600 | Galaxian formation and score display |
| 20 | Gorf (1982) (CBS).a52 | `e017a57cd829e6e57f8cc973713178748d5bf25bb9c4fb4e3aa680fa5639693a` | PASS | 600 | GORF title and player/rank menu |
| 21 | Gremlins (1984) (Atari).bin | `2940b26dc24edc33a9fb840a9f3ef77be73ab0e223525d4bca7d0e0cf14d4a3e` | PASS | 600 | Gremlins title and player options; arena after START |
| 22 | Gyruss (1982) (Parker Bros).bin | `8e2a264ee07f486de9b40e74d405acc5405d9d1da5e64a24564d4d769366ba54` | PASS | 600 | Gyruss title and stage display |
| 23 | H.E.R.O. (1984) (Activision).a52 | `34a5c081c26a71ae883cd474c7db7e76aa264a5dbd392424d51f224766bf707f` | PASS | 600 | H.E.R.O. cave playfield and HUD |
| 24 | James Bond 007 (1983) (Parker Bros).bin | `5ac85a569f6fe178db4e2111f608949045999d5123b047b20ef03feeccfb1b49` | PASS | 600 | James Bond 007 title; options/start display |
| 25 | Jungle Hunt (1983) (Atari).bin | `53795541ce22cacb9397475926e28ac545940054172a7720650918ab8f693a81` | PASS | 600 | Jungle Hunt player selection; forest playfield |
| 26 | K-razy Shoot-Out (1982) (CBS).a52 | `2468f75c9ae7a96a2eeb9e9a32b62f56740e6a78687cd90e02d694368577c246` | PASS | 600 | CBS K-Razy Shoot-Out title; enter sector prompt |
| 27 | KABOOM! (1983) (Activision).a52 | `2382504eba619372d7f5fb780a7489163bce198376900405f28f6e8fa452030e` | PASS | 600 | Kaboom playfield and score; falling objects |
| 28 | Kangaroo (1982) (Atari).bin | `94b994879aa91434da1e72bff6aa1b9fffb1a50cbe26052ea21eed54c6e16ded` | PASS | 600 | Kangaroo title and options; platform playfield |
| 29 | Keystone Kapers (1984) (Activision).a52 | `2269556b53b9c28a1ed75208605f92ae21ccf5e29fc0cd51b160a50bcc1bb5d0` | PASS | 600 | Keystone Kapers recognizable mall scene |
| 30 | Mario Brothers (1983) (Atari).bin | `d8b66ea9b9f4f13584ce349ddefea219c31eee99d0a5565627b9322b4b183cbb` | PASS | 600 | Mario Bros title and player selection; platforms |
| 31 | Megamania (1983) (Activision).a52 | `75b60c591276918fa0e208086900133484d5edd050c931422cbbc19cb9b23997` | PASS | 600 | Megamania logo and playfield |
| 32 | Meteorites (1983) (Electra Concepts).bin | `73e372b99cdf8f2f30c071dcc0a7ac0bc532ce5300595f166eefa23c46915e77` | PASS | 600 | Meteorites title and asteroid objects |
| 33 | Miner 2049er (1983) (Big Five Software).a52 | `6207cb90590953dd48db0afeb6b40db6f447a8f0a9d48dc758b0654769a2e871` | PASS | 600 | Miner 2049er title and platform scene |
| 34 | Missile Command (1983) (Atari).a52 | `792b23a61fd5af990538bf4d7c81bf773079caed875603efca01ca6d6fa4d00b` | PASS | 600 | Missile Command selection/points display and ground |
| 35 | Montezuma's Revenge (1984) (Parker Bros).a52 | `0dcd83e64083e12a358425f6c256bf2bb384d7f9705784035b183dd1db205e16` | PASS | 600 | Montezuma platform/room playfield |
| 36 | Moon Patrol (1983) (Atari).bin | `549394b200ea0d58aa5d166d81e7a7439b11c810cd53eee186839dd5239b1ad5` | PASS | 600 | Moon Patrol title and options; terrain |
| 37 | Mountain King (1984) (Sunrise Software).a52 | `8d99f09862caf68212d1d22a28e5964c41307ef52d8b8be027feefba675f9e6a` | PASS | 600 | Mountain King title and cave display |
| 38 | Mr. Do's Castle (1984) (Parker Bros).a52 | `6b0832baf6b9d84e79c9ec4fc41fb4b40930855d44d554f0f237619849841548` | PASS | 600 | Mr. Do’s Castle platform and ladder field |
| 39 | PAM SALT V1.02 (1982) (Atari).a52 | `f86f6400a627f64161ff43809579828437edeb825aceaccb767df15e45d1fa68` | PASS | 600 | PAM system test information screen |
| 40 | Pac-Man (1982) (Atari).bin | `5097b4763eefd8650781698e36b68bc0c9ae0863916312e6fa4364e4da104080` | PASS | 600 | Pac-Man title/options; maze after START |
| 41 | Pengo (1983) (Atari).bin | `2897aac47fefadd344b5a39e5aaf8bd5d097821cc6321b2d83fa3a04232a2971` | PASS | 600 | Pengo title/player selection; ice maze |
| 42 | Pitfall II - The Lost Caverns (1984) (Activision).a52 | `9095b40ab3b2219a1ce931a99d57de2299a0e641e78005836739323c8a1daca3` | PASS | 600 | Pitfall II forest/underground playfield |
| 43 | Pitfall! (1982) (Activision).a52 | `e57563c4f469b58a768c00f3dabcdfa4e52883906ab64263961ed5a033968651` | PASS | 600 | Pitfall forest and ladder scene |
| 44 | Pole Position (1983) (Atari).bin | `700bdbb98aef4494e39bce978e788dcf2c28a49e06f111c57ff29004f54d7f22` | PASS | 600 | Pole Position road and racing HUD |
| 45 | Popeye (1983) (Parker Bros).bin | `2ac41cd4643a81716597de8c4132f421aa9a7d1bec97c30b7706780f66ff9c5c` | PASS | 600 | Popeye recognizable platform/character display |
| 46 | Q-bert (1983) (Parker Bros).a52 | `dd71b0c2eb40c27bc2e5bf428743e7086f5e23fd23a1125652a9256bcfb55df4` | PASS | 600 | Q-bert pyramid and scores |
| 47 | QIX (1982) (Atari).a52 | `29537d2da46d760cdb98c4c968fe37763e3da32c434b2bf7118e811b7e0d7673` | PASS | 600 | QIX logo and playfield border; moving objects at 900–1800 |
| 48 | Quest for Quintana Roo (1984) (Sunrise Software).a52 | `7ed12b0ef8746429661006f26acead4a87748e389c89bc19ed2a058bea091857` | PASS | 600 | Quest for Quintana Roo start/entry-code prompt |
| 49 | Realsports Baseball (1983) (Atari).a52 | `698e156b564645913aef5a9a874bf21b2f0a4e9dde2005a6bb5f4446c4e4edc0` | PASS | 600 | Baseball title/options; field after START |
| 50 | Realsports Football (1982) (Atari).bin | `cc8a5829a923361cd1a6898053f199f7b46a00cb3b3c8ab979c52fd4c95089db` | PASS | 600 | Football field and team HUD |
| 51 | Realsports Soccer (1982) (Atari).bin | `b13bbb9e3dc3d47812b7626dcd3483002ca7698c1b2aceb7aa54e09f5dd6de5a` | PASS | 600 | Soccer title/player options; pitch after START |
| 52 | Realsports Tennis (1982) (Atari).bin | `5cb84867d6d781e3688c1d346a1947340f6aaefef0c118179b5c89e92e0843b5` | PASS | 600 | Tennis court and score display |
| 53 | Rescue on Fractalus (1984) (Atari-Lucasfilm Games).bin | `145514c439665e7d37929283039c1e2d4b4713f067ecfd011c303e34531e144d` | PASS | 600 / 1800 | Lucasfilm logo through 600; Rescue on Fractalus cockpit at 900–1800 |
| 54 | River Raid (1983) (Activision).a52 | `65a649a34ae8e2942eec74e6ca849145ad605e5742602339427887656a9317d9` | PASS | 600 | River Raid river, aircraft and HUD |
| 55 | Robotron 2084 (1983) (Atari).a52 | `e70955b742ebba1835ed1f4f95a10e059a1142d0d68a2d81dbeb54a2d7b59016` | PASS | 600 | Robotron 2084 title/options; arena |
| 56 | Space Dungeon (1983) (Atari).bin | `1d688fc6f572e6fb437530e917ff033f6ed037c09a5c95161482a9a1429b3a22` | PASS | 600 | Space Dungeon title/options; game display |
| 57 | Space Invaders (1982) (Atari).a52 | `5ee4d7c4834fb2faee22e326a51d0131faeddc4988d774c81ce84692143a4a84` | PASS | 600 | Space Invaders formation and shields |
| 58 | Space Shuttle - A Journey Into Space (1983) (Activision).bin | `a7b30ffe1e43e481920e72a5bad30fe81d81d32245c8f0893c42b134eac4eff6` | PASS | 600 | Space Shuttle cockpit/instrument display |
| 59 | Star Raiders (1982) (Atari).bin | `cffaf52ae0e7755ad908652964598489b66ea3513677114b5d457313260f2c5e` | PASS | 600 | Star Raiders starfield and instrument text |
| 60 | Star Trek - Strategic Operations Simulator (1983) (Sega).a52 | `09b9b5e1c23453d3d60c00ed0b35f742640eaeda3f036d105dca958b72cdbc28` | PASS | 600 | Star Trek logo and copyright; game HUD |
| 61 | Star Wars - ROTJ - Death Star Battle (1983) (Parker Bros).a52 | `970d7cdf11f06373828c27ba9cc0a2e01e616b40c59352838fa0ee32d2fae222` | PASS | 600 | Death Star Battle spacecraft/space playfield |
| 62 | Star Wars - The Arcade Game (1983) (Parker Bros).bin | `919b65f04ef0c64b3cb551d50bfaa3d923eba4bd33ed17d15af1ed7ad5dc599c` | PASS | 600 | Star Wars vector-style objects and game menu |
| 63 | Super Breakout (1982) (Atari).a52 | `81d99c73080e57e4066138c44ca34ae9cf5f0fef1ca43f6b3136a36c7435e031` | PASS | 600 | Super Breakout brick field and player text |
| 64 | Super Cobra (1983) (Parker Bros).a52 | `2b06045c19600011b8adab0209e097af367aba0e72cb678211e7fe98738d2d6d` | PASS | 600 | Super Cobra title; helicopter playfield |
| 65 | Vanguard (1983) (Atari).bin | `871bd42c17733667ddbd3eca844dbf99f330c350c8da3166f004f4a13b018d02` | PASS | 600 | Vanguard tunnel playfield and player text |
| 66 | Wizard of Wor (1982) (CBS).a52 | `8483d4bf3a7ff75112ef3dad3d2bde44e0698c27629499c9cad0cc3b9cdedff8` | PASS | 600 | Wizard of Wor title; GET READY |
| 67 | Zaxxon (1984) (Sega).bin | `2644685d76ba806f7f078831cd93644d37d9a5ef62561a70ae4345b2021a8f3d` | PASS | 600 | Zaxxon title/logo visible at 600 |
| 68 | Zenji (1984) (Atari).a52 | `981df40e898891e098493ae4c5c0c6062c8acbb2cad74510b9fdba3b3e57a0c4` | PASS | 600 | Zenji menu and playfield |
| 69 | Zone Ranger (1984) (Activision).a52 | `8edbded59f4fa7182b31dbf0a6ef8da3a3bce1fcca12328aca15446ca1bccd79` | PASS | 600 | Zone Ranger title and space display |

### Homebrew and ROM Hacked Games

| # | ROM filename | SHA-256 | Startup | Frames | Observed screen / behaviour |
|---:|---|---|:---:|---:|---|
| 70 | Adventure II.bin | `2be188305df8f2ab62d4e70f81c416736b1e24aa8a62ce8474f5d29a5ab01330` | PASS | 600 | Adventure II title |
| 71 | Analog Classics (Demo).BIN | `02c4f76f1d0de634d7f46fc761ee50eb1171999c8de385abc9f8b00137fde24d` | PASS | 600 | Analog Classics menu; Elevator Repairman title |
| 72 | Analog Classics (Version 1).bin | `da1638321a47baba500accc711d83863bd22fbf5a99d040be1ef7369497f5a6a` | PASS | 600 | Analog Classics menu; Livewire title |
| 73 | Analog Multi-Cart (Version 2).bin | `da1638321a47baba500accc711d83863bd22fbf5a99d040be1ef7369497f5a6a` | PASS | 600 | Analog Classics multicart menu; Livewire title |
| 74 | Archon (Conv).bin | `f5a302fa37a60c95df03c0cd2452f3c6d3d6ed63bb1801e2e165292f7e3bc49e` | PASS | 600 | Archon title; chess-like board |
| 75 | Asteroids VE Revision 2.bin | `3856b72ef1d60c6428e633668a12997e93c10317f62209466a17d672e30aac6e` | PASS | 600 | Asteroids vector playfield |
| 76 | Asteroids Vector Edition.bin | `cb31d1df4c8f3893ca65d2c080ae6c383d35e04e50d7f97610d4c3e51c73a1a6` | PASS | 600 | Asteroids vector playfield |
| 77 | B.C.'s Quest For Tires (Atari 8-bit conversion).bin | `2543a9ec5ea5cc154ef4823de60494687808c9c9657e50ef835c810e01474077` | PASS | 600 | B.C. character and desert playfield |
| 78 | Beef Drop (AtariMax ROM Edition).rom | `ac9c81cde3f5f702dc0b9efae47c2c4aba54dbd887a8218406cf498e12cb0d80` | PASS | 600 | Beef Drop title and scores |
| 79 | Beef Drop + (Beef Drop Hack).bin | `d42056b0ba60954c9b8556a976556464a9a21b6e6257b0b252c882add9fa6665` | PASS | 600 | Beef Drop+ title and game platforms |
| 80 | Blaster.bin | `a9e44669c27be42a2219df12d18d6b672f249e20efb6b398513bb7b448313b37` | PASS | 600 / 3600 | Wireframe game display with score increasing to 700; exact rendering fidelity not certified. |
| 81 | Bosconian 5200 - Ultimate Version.bin | `03b01a897ad87fe782e63596c6009a07b326f59cda26c2b52e18ba2b037d9ab4` | PASS | 600 | Bosconian title; PLAYER ONE READY and HUD |
| 82 | Buried Bucks (XL Conversion).bin | `9da5bfee34cf82962744f2a38ba367db637ee7f4e49f0a70ab9c64c72bd554d6` | PASS | 600 | Buried Bucks player/options display and game field |
| 83 | COSMI.BIN | `610082728fde1d8848fb89e67484fb06954d84fb52abd7a5b8e75d47224f5466` | PASS | 600 | COSMI Forbidden Forest/Slinky menu; forest scene |
| 84 | Captain Beeble (Conv).bin | `289186ff1c799cac98a52583004cd8936077a4f634677155f2beb786faed200e` | PASS | 600 | Captain Beetle title/scene and score |
| 85 | Capture the Flag.rom | `7787122c5aef19b4a1d8c717c115a41642f8fa610dd0ac4ffc2a5a6f669a6f16` | PASS | 600 | Capture the Flag split-screen field and heading |
| 86 | Castle Crisis (Fixed).bin | `2c8816664654ede5665e21b05161eab39f7d1f7392eeb3173344ebe1224d3c24` | PASS | 600 | Castle Crisis title/player-start prompt and arena |
| 87 | Caverns of Mars (Atari 8-bit conversion).bin | `5b8f10543700d58b7dc0fc828b4c7f1a8329581dc19a7a9c9ff343d30b8687a7` | PASS | 600 | Caverns of Mars conversion credits; game HUD/playfield |
| 88 | Chess (Conv).bin | `f962915db7091916bd5bf3fdceaf36278d3cf214f0dac262274de84a8e080ad9` | PASS | 600 | Chess board and pieces |
| 89 | Chop Suey.rom | `a98205e52025ba1b3d31153e37a06fa6ea40f1d4e43644f125c5b6ca387d9ed4` | PASS | 600 | Chop Suey title and ring |
| 90 | Claim Jumper.rom | `54324b6f99c98613b9caaee9ac3e5e9e6c59896a17eb17a96655d3a84061bfa6` | PASS | 600 | Claim Jumper title |
| 91 | Combat II Demo.a52 | `077b7deae253d181ea83d76c5885634a98826baf511b7facdcba95ce1648da9c` | PASS | 600 | Combat II presents text and arena at 600 |
| 92 | Crazy Otto (throttle hack) (32k).bin | `b3d037016a48e75f4cbb46aa7b398b4bf1aa6b98b4ba067f10f7aa571f648201` | PASS | 600 | Ms. Pac-Man-style title/options |
| 93 | Crazy Otto (throttle hack).bin | `bcc1fdbccc72141c3ba9de35d6190dc07a1e4c7a7747dd33c6cc33fe40e01120` | PASS | 600 | Ms. Pac-Man-style title/options |
| 94 | Crystal Castles (Final conversion).bin | `a896602eb334f4779ec644f24efd1d4339f39409a27786acb8a025b806cd092e` | PASS | 600 | Crystal Castles text and isometric stepped playfield |
| 95 | Crystal Castles (W.I.P conversion).bin | `bbcb75a6df4d164ac5bc4c4ecf355362621c078eef62de36bdf0a8324727fc42` | PASS | 600 | Crystal Castles Atari title and isometric scene |
| 96 | Diagnostic Cart.bin | `3ecbee24baaa079524ff6f8d5d4e78500a665d5752169799099020940b983195` | PASS | 600 | PAM Diagnostics welcome and function menu |
| 97 | Donkey Kong (Conv).bin | `bca35870d02edaaf41f530433f576601a218c33f215adb825476a8b1baa7952a` | PASS | 600 | Donkey Kong title and player prompt |
| 98 | Donkey Kong (Saint Patrick's Day Hack).bin | `1ff51d60952d530423e3e96458c96b0baced7ce649062e70edde418153dedc00` | PASS | 600 | Donkey Kong title and player prompt |
| 99 | Donkey Kong Encore (Donkey Kong Hack).bin | `b8b94aaef0d76469b49635c40810483bb5086f2aae069d43f43569a1d10bc3aa` | PASS | 600 | Donkey Kong title and player prompt |
| 100 | Donkey Kong Jr. (Conv).bin | `db82dab57f6aaba6182e09bd37acebd60c860b0e3e39d5537471bda83aa949f1` | PASS | 600 | Donkey Kong Junior title and platforms |
| 101 | Donkey Kong Jr. Encore (Arcade GFX) (Donkey Kong Jr. Hack).bin | `e90f4308f8f0fc5765d995cbdaf57bfc35469f27bf2d1e703da44a6d91d41d68` | PASS | 600 | Donkey Kong Junior title and platforms |
| 102 | Donkey Kong Jr. Encore (Enhanced) (Donkey Kong Jr. Hack).bin | `0a66981c6ee0dab3160c152ecbf00c18a9f95d7bfc4630c2e46f4409feae3e3c` | PASS | 600 | Donkey Kong Junior title and platforms |
| 103 | Doom by Jeffry Johnston (PD).bin | `6905b02aa2237f3adc7bdcbd17c6cdd0b8e1873e799a8fc4d0f6a652bbcc7be9` | PASS | 600 / 3600 | Full host analog range 1–228; right-only test POT 208→228, distinct angle values 1→80. Stripes are raycast wall rendering. |
| 104 | Dreadnaught Factor 2, The.bin | `c9d4dc69a693decf49d2a32e3e8903603598c260bec74be63246c4106ce10810` | PASS | 600 | Recognizable startup/game display; ANTIC decode changed transition timing. |
| 105 | E.T. Phone Home (Atari 8-bit conversion).bin | `be736bb633c81e0e106c3433f06545c54dc47f44178305beef24e486f3b22c79` | PASS | 600 | E.T. Phone Home title and scene |
| 106 | Fort Apocalypse (8-bit conversion).bin | `c2ec730d5cf3d011386f371238584b7db76f1992d54dc1eab1542072ad7a7582` | PASS | 600 | Fort Apocalypse title and control/status display |
| 107 | Freecell.bin | `98eb1983c7bcc3ced175afa3f8d1254b2b9b7a3acbb9a6d60ded2f5129b68afa` | PASS | 600 | Freecell card layout and instructions |
| 108 | Frogger (no button hack).bin | `acb789daa6b401015b21b59c608a3519896c1aa207e1a0504e1f4abb4bc93fff` | PASS | 600 | Frogger road/river field |
| 109 | GalacticcChase.bin | `7d772b64a9ee32dde45b99b4687629f470c26540ee493954076cae7263654e6f` | PASS | 600 | Galactic Chase enemy formation and HUD |
| 110 | Gateway to Apshai.bin | `be20d3128c50c6e5110d2c3120eec5b0f7aa30e6a14ddad81fe0a0891198b8e7` | PASS | 600 | Gateway to Apshai title; character stats |
| 111 | Gorf (fixed controller hack).bin | `e5499edf24741d9eb2276ca1b3462471447b7d22a7c12e7ab874998934f496ce` | PASS | 600 | GORF title/options and game field |
| 112 | Gyruss (autofire hack).bin | `4961ff2b45e40e5c7b9aaa27bcb2c91f0a35e7104be1a07d06e7ac7a0214847f` | PASS | 600 | Gyruss title and stage display |
| 113 | HANG (hangs the 5200).BIN | `deabb3cc939b445df9505f8dcc94ce8938ed2f6437b3559027cbe6116c619c14` | PASS | 600 | Pac-Man title/options and maze |
| 114 | Hangly Man (Pac-Man Hack).bin | `deabb3cc939b445df9505f8dcc94ce8938ed2f6437b3559027cbe6116c619c14` | PASS | 600 | Pac-Man title/options and maze |
| 115 | Hangly-Man (Ghost Eyes Hack).bin | `7475357a8b598fbe056010d051c36f2212f3eec769aca6421d45a8306d7a27aa` | PASS | 600 | Pac-Man title/options and maze |
| 116 | Hangly-Plus (Ghost Eyes Hack).bin | `b3a313f4d2be7e7ae38d2ebcc9d7b7adcf1e34737cbb35e65bd084d2490f0798` | PASS | 600 | Pac-Man title/options and maze |
| 117 | Intellidiscs (Beta 1).bin | `9b79dbb1f60ec0ceb86d43b43e696c1b6e2f23b164aefd37a0391e8dd15e5cd1` | PASS | 600 | Intellidiscs title and player/game mode menu |
| 118 | Intellidiscs (Beta 1.1).bin | `d4b566bc626635fa2da9a6a779dbb11f8e37b7d7e27a29984f9cabcad6711a09` | PASS | 600 | Intellidiscs title and player/game mode menu |
| 119 | Intellidiscs (Beta 2).bin | `6817d1648b5a5954be607a220d01f6556fb069bad5ea92ef83fec7a228febc91` | PASS | 600 | Intellidiscs title and player/game mode menu |
| 120 | Intellidiscs (Beta 3).bin | `6c57c487d29d082dec81e5b26d5f27e1d15861b0f87418d4483a6cd4c5ad3291` | PASS | 600 | Intellidiscs title and player/game mode menu |
| 121 | Intellidiscs (Final Release).bin | `a695c77ad4f0cf4170403616bf3d3cb38af162f54d94e5ec6e633915547b1b52` | PASS | 600 | Intellidiscs title and player/game mode menu |
| 122 | Intellidiscs (Release candidate 1).bin | `539f35e20d7bc3f92fc198c34e59d8058d26ce40dbc2cf0e5110c09746749e94` | PASS | 600 | Intellidiscs title and player/game mode menu |
| 123 | John Anderson's Rally Speedway.bin | `67ee3bd28ee643c5abfa0ffaef5597fefd0f07ddd844f87be4f55107a87bc56b` | PASS | 600 | Rally Speedway title; track selection menu |
| 124 | Journey to the Planets.rom | `7715570a59ce584f60f6289db15eb1d8f20aa42574fbe676aa7ed7a1bc70f13b` | PASS | 600 | Journey to the Planets title and game display |
| 125 | K-Razy Shootout (2 port hack).bin | `c57c76c4660dd44c72ed0abc59188b32c9dab2e4d3e09b2448667d2390e79289` | PASS | 600 | CBS K-Razy Shoot-Out title and enter sector prompt |
| 126 | Kaboom (no 1812 Overture hack).bin | `d6f1ad68f980c8d5099e43b82cd2b3c2446483977e2b90f46ee7c5f1f1edb1bb` | PASS | 600 | Kaboom playfield and score |
| 127 | Kid Grid (Atari 8-bit conversion).rom | `c1810b57d06909d03f48e6df6f61c08d3a8b05ae9ee4d6ebb01ab505ad37c761` | PASS | 600 | Kid Grid title and grid playfield |
| 128 | Koffi - Yellow Kopter.bin | `ce8e09624f52f7a488cbb592c11304d0c05340c64e3443cc3d0f9d19926df7fd` | PASS | 600 | Koffi Yellow Kopter title and terrain |
| 129 | Laser Gates.bin | `4746cd1818a743055e19f0218d2d986744fba464ade56ecb8d5e3d5690fe7882` | PASS | 600 | Laser Gates title-like text and game HUD |
| 130 | Magical Fairy Force (1.0 Release).bin | `22c24bbd34d7acb9ec76538b9bdd700cc912e5174897ddb3a610b829fbbcc402` | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 131 | Magical Fairy Force (1.01 Release).bin | `1e93f8bbf741f15e38d7e2b6394739ccec23a812d15914bb69eef76a0c9654f4` | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 132 | Magical Fairy Force (1.02 Release).bin | `f7fdfaad764a4c02f3b534614eed1019e4e684e4ff60f68900578d0845d947b1` | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 133 | Magical Fairy Force (Alpha 1 Build).bin | `6e04e3d7125a68d88c7591e8b2bbf9e02667eaffc6403b49aa308a2a528a4100` | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 134 | Magical Fairy Force (Alpha 2 Build).bin | `60fc65ed94a162d95b3090abc626d5837a69af38c06f69a76d88809fc0cb53a7` | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 135 | Magical Fairy Force (Beta 1 Build).bin | `27eef6e6e690c94ec2b1ff633315f47aba158181c77be4bdf067224f1aa75468` | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 136 | Magical Fairy Force (Beta 2 Build).bin | `d7498cde3f6e99cd6ccadcf131ac4a32329f51b7efc66c9e4ffa5c8037f42f2b` | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 137 | Magical Fairy Force (Short Text Display).bin | `b13100b43b521eff181e66730132354ab260668c46229a34f02f273988f3b369` | PASS | 600 | Magical Fairy Force title and keypad 1/2 prompt; static in sampled frames (keypad not tested) |
| 138 | Mario Bros. Encore (Mario Bros. Hack).bin | `258f2e40bb5bf67412dd4ba3485b02c0295a5b1815f4a58ef80674f42eddb973` | PASS | 600 | Mario Bros title/player selection and platforms |
| 139 | Moon Patrol Redux (Moon Patrol Hack).bin | `4819b93753bd62dcfdb0062ebe542933f8d8ebe80e0e58bb09da0564b188189b` | PASS | 600 | Moon Patrol Redux title and terrain |
| 140 | Mountain King (2 port hack).bin | `0769bf6393651671c78b47e054443f03096863ebd98caacdd986e712be463fc8` | PASS | 600 | Mountain King title and cave display |
| 141 | Ms. Pac-Man (throttle hack).bin | `397447c41706bfc4792090e666114fc8b6e5139484948cbcb29685b296fc6a17` | PASS | 600 | Ms. Pac-Man title/options |
| 142 | Ms. Pac-Man Encore (Ms. Pac-Man Hack).BIN | `0b0fdfbd13b08ca687b36c27d055f79b5a446f6b895b97a172a4f52c3e2cd759` | PASS | 600 | Ms. Pac-Man title/options |
| 143 | Necromancer.bin | `0633e77e92e5bf1562b1aa719287c59505318c92433eec1473f11e2626f541b1` | PASS | 600 | Necromancer title and level prompt |
| 144 | Pac-Man (Bugs Fixed Hack) (32k).bin | `79c1e2270e04b52635441cd91959a3430e3f0dfe41a37aada4ce868ba5497830` | PASS | 600 | Pac-Man title/options and maze |
| 145 | Pac-Man (Bugs Fixed Hack).bin | `fec0c6a2f2639a98f11b03942234beb99bcd9349a6f04ec63cb8812756382ebc` | PASS | 600 | Pac-Man title/options and maze |
| 146 | Pac-Man (Ghost Eyes Hack).bin | `e14de0aedd498865c062e9b20c8c524b437b520a05e79ac37611019d34895609` | PASS | 600 | Pac-Man title/options and maze |
| 147 | Pac-Man Arcade (Demo).bin | `775eb7a5510385d84f8a6c7fa308c3f09aeabc2990c9d5723bbe078d92c92493` | PASS | 600 | Pac-Man arcade logo and maze |
| 148 | Pac-Man Plus (Ghost Eyes Hack).bin | `a176badb95fdbafec522e85a20a9bf336e6502f0cc0c56d41abb5e2e251f8a25` | PASS | 600 | Pac-Man Plus title/options and maze |
| 149 | Pac-Man Plus (gameplay hack).BIN | `bf11344ceea41f9ffe3ab90c0e088ca377db6da81f86d14b2c4972e988799bc7` | PASS | 600 | Pac-Man Plus title/options and maze |
| 150 | Pastfinder (HIP Demo).bin | `c64e83e1fb265c01679558839e697b6823dde83e837085ab1af6826954c1ac84` | PASS | 600 | Pastfinder HIP still-image demo; static identifiable graphic |
| 151 | Pete's Diagnostic Cart.bin | `97e0a3b06e33fe523d0415927d4ce5a5a50bd673fd50b86e5e5411dcf4142f00` | PASS | 600 | Pete diagnostic test patterns; border and grayscale ramp |
| 152 | Pirate Pete (Version 1) (Jungle Hunt Hack) (32k).bin | `ad0758aef1f3e30d54c781b67473ae3c796b98e9daf873d70a6bf426bafe7945` | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 153 | Pirate Pete (Version 1) (Jungle Hunt Hack).bin | `c0e09612836180a0b8b1cec56d87fcbd8bf4f53fc37e55293bd87ddd080436e0` | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 154 | Pirate Pete (Version 2) (Jungle Hunt Hack) (32k).bin | `d2974da3abea7a0a7bd407fbf20543096faa04bea3b2170da2ee2828b8c6b593` | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 155 | Pirate Pete (Version 2) (Jungle Hunt Hack).bin | `b9402efea2097e002b56cb68403f6cef200c95bd7b408aa63f23d4ba14d4a5f5` | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 156 | Pirate Pete (Version 3) (Jungle Hunt Hack) (32k).bin | `a962978c3c559930abe836b1463853b99fe4fec5b5708e783db1ab75a114f2cb` | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 157 | Pirate Pete (Version 3) (Jungle Hunt Hack).bin | `11e60217f37dc715eb27f4c4bae9d83b37e0d234146a3955c8f8c9b36b40557e` | PASS | 600 | Pirate Pete title/player selection and forest playfield |
| 158 | Pitfall! (2 port hack).bin | `f948d2a74e5e01250435602dce92471e1328e03c8175b41e9de77705c72f37d2` | PASS | 600 | Pitfall forest scene |
| 159 | Pitfall! (Classics Fix).bin | `89e95dd71666801501aafe7ce791f3d5fac087cf7fdba910c305b1f2d0d0f47a` | PASS | 600 | Pitfall forest scene |
| 160 | Pong (patched).bin | `44edf774d504b9d60517edf7f884bdd4c2a094e8f199da40e6261d7d0279e2ca` | PASS | 600 | Pong paddle/ball playfield |
| 161 | Popeye Encore (Mono Punch) (Popeye Hack).bin | `3d4246f4f9a507f3504f993178a76ff92c88c12a80581b536c33ad9b8e24d48a` | PASS | 600 | Popeye platform/character playfield |
| 162 | Popeye Encore (Popeye Hack).bin | `2b9a039981b37765c1cb641f5145c0ab082ab3b92412c77749fd7fc6b056a221` | PASS | 600 | Popeye platform/character playfield |
| 163 | Preppie 5200 (8-bit conversion).bin | `ee270a3bf2e363544931274f1f5f7a2769f6cbc18de6026f387922001daf97e1` | PASS | 600 | Preppie title and PLAYER 1 prompt |
| 164 | Q-bert-nobutton (32k).bin | `f670fa0cdce6c1d963a14d2ca9260009d6f21e67f17163a672d4335cda815d64` | PASS | 600 | Q-bert pyramid and score display |
| 165 | Q-bert-nobutton (8k).bin | `27c876f08ede615e3156b94b1cb32196892ac19c6e1b0c5ecc434159dbfff1e7` | PASS | 600 | Q-bert pyramid and score display |
| 166 | Q-bert-nobutton.bin | `0d96cde62783ef31172f5dd1705c129c6cae6871dbc427be8f38ac3d8c033d78` | PASS | 600 | Q-bert pyramid and score display |
| 167 | Raster Music Tracker Demo (Conv).bin | `fbbfdcfef86cb0d4abfd7f349e1e4edabb62fb5820fc570f0b4203fa01618e4a` | PASS | 600 | Raster Music Tracker keyboard graphic and text at 600 |
| 168 | Realsports Basketball (Final Version).bin | `4cf2f205a30c7e26653f68733d5c0f07c351c9fa383bb2b7b54caec416ef0868` | PASS | 600 | Basketball options and court |
| 169 | Robotron 2084 Arcade Hack (Alt Color).bin | `ac8ae732fd883617fe0289fff7256482ba94539135c830d539f26f61f9ceacd7` | PASS | 600 | Robotron 2084 title/options and arena |
| 170 | Robotron 2084 Arcade Hack.bin | `76f49f5389656147865c5d75e630583fcd421ef51331f6ba7c8d1946bd19face` | PASS | 600 | Robotron 2084 title/options and arena |
| 171 | Runner Bear.bin | `4d6547c97a0caadaed5a700b1fb1afa3816dba59cb72b068d023ab394a3f9120` | PASS | 600 | Runner Bear title and game scene |
| 172 | Satan's Hollow (Atari 8-bit conversion).bin | `fa4a5736c6e35cecc5b3ff18da1d24ad5d2f13e641dcfcf648fa9546049b0682` | PASS | 600 | Satan’s Hollow title and player options |
| 173 | Scramble.bin | `04a840e0f2eba58874073bde4fccedf41ff1aba47370b4fdd75acd6723f0958d` | PASS | 600 | Scramble high scores and game scene |
| 174 | Shamus Case II (Atari 8-bit conversion).rom | `77a9d77e65aa2075a7fac86122fada6860cb7ca7d5d1086bc00b31fed16de755` | PASS | 600 | Shamus Case II title/difficulty; room at 1200 |
| 175 | Sinistar (Atari 8-bit conversion).bin | `3f057b29e5615add75a4fa97eaaae3492d16dde18cb0cf216cf32c4ba0588c3b` | PASS | 600 | Sinistar title/copyright |
| 176 | Space Invaders Arcade (Space Invaders Hack).bin | `a9da9fe718e5662bfdced5f896b4d17f80403242d9cad3608244a1a237d2e038` | PASS | 600 | Space Invaders formation and shields |
| 177 | Space Invaders Deluxe (Rolkan Version) (Atari 8-bit conversion).bin | `35692b96daa3143dc75297acf03912079d423dce1c99009077382ad8cbf855ed` | PASS | 600 | Invaders title; formation/shields game field |
| 178 | Spy Hunter (Atari 8-bit conversion).bin | `849591a72b44286ea207e5835c0b144a465fd1c3461a4149eddda9a8cfc72f42` | PASS | 600 | Spy Hunter title/START prompt and road |
| 179 | SuperPacMan(Adj.Bluetime2chiphack)(32k).bin | `619aa4d1c97aee9dad83a486677e23f18e331a6bab634d1a2f119bc9e13afcac` | PASS | 600 | Super Pac-Man title/options |
| 180 | SuperPacMan(Adj.Bluetime2chiphack).bin | `917d771b13a2294ab8b558c72e8cb6d91482570b10d712f612433058037f616b` | PASS | 600 | Super Pac-Man title/options |
| 181 | Tapper (Atari 8-bit conversion).bin | `21983042c4ba921b4f48e767065e7bb3e920e7d63cfac2d6292cb12ef81f0e8d` | PASS | 600 | Tapper title/options and bar playfield |
| 182 | Time Runner (Atari 8-bit conversion).bin | `bd81474faea8cafd67a39775bcb17ec14ff29d3d1cb07f31df17c4a3ccd649ec` | PASS | 600 | Time Runner title |
| 183 | Up and Down (Atari 8-bit conversion).bin | `ee947e4906e32cb2709f363f3e7126dffab1d866d54b59e53e54cc59a4d3002e` | PASS | 600 | Up ’n Down title and player options |
| 184 | Xagon (Atari 8-bit conversion).bin | `c3e487a538c1f2703a9834b1f31a6c8e0080c3913e6af0be4e504e6ac7c90e60` | PASS | 600 | Xagon title and high-score/demo display |
| 185 | Xmas Demo.BIN | `06180de44181bf76388edf7dd48745cdca64deb191b11b1c7f03c9d1b6ee2943` | PASS | 600 | Christmas tree and greeting demo |
| 186 | Yar's Strike.bin | `66c2823ea75f02cba2267ae9018d54883e985e55ff08eb7a3bff9a93999487a5` | PASS | 600 / 3600 | Moving sprite, patterned zone, score/level display and resumed play; exact rendering fidelity not certified. |

### Prototype Games

| # | ROM filename | SHA-256 | Startup | Frames | Observed screen / behaviour |
|---:|---|---|:---:|---:|---|
| 187 | 5200 Menu (USA) (Proto).a52 | `8c8b2c40a5c3628b1459697a780dc0ee9d6fa4b1bf2ddcb83a12d5edaf9f98c5` | PASS | 600 | 5200 multicart/menu selection screen |
| 188 | A.E. (Anti-Enviormental Encounter) (1984) (Atari).bin | `73b910172bbb3b124be25ccccbcf0ce3db9ac7b886aa67aa82b3ee6cb1eab06a` | PASS | 600 | A.E. title and vector game display |
| 189 | Asteroids (1983) (Atari).bin | `58f7e1ab67a664865199c5b0528d1c084f218e32199abd431b9724afdc6d6662` | PASS | 600 | Asteroids field and title/score |
| 190 | Astro Grover (1983) (Atari).bin | `48953348aad01754927841503b6708b4d31cb098f2da103b1de1ee6f17b6852c` | PASS | 600 | Astro Grover title and character scene |
| 191 | Barroom Baseball (1983) (Atari).bin | `d31b3d6b341cd99d616408ffe3449d7eaf814146253232123084806d177bb7b8` | PASS | 600 | Baseball selection and field |
| 192 | Battlezone (1983) (Atari).bin | `db6e5251b350e8d09ae53b1f44bb50f6d2c0d6bcec0b5a8b61d6a5b214bfb0d9` | PASS | 600 | Battlezone tank/terrain display and title at 600 |
| 193 | Black Belt (1982) (Atari).bin | `aa3ac67931629a17d931c9a1634c46d33dd15c2c5f2373d202b204d121279286` | PASS | 600 | Black Belt isometric building scene |
| 194 | Blaster (1984) (Atari).bin | `e8c863fd55c1a261a86ea812467119ed6f46b99aea668fa30cbe446447fa48ac` | PASS | 600 / 3600 | Wireframe gameplay and increasing score; identical 16 KiB payload to repeated 32 KiB Blaster image. Exact visual fidelity not certified. |
| 195 | Boogie Demo (1982) (Atari).bin | `156805649bd19cbdfa6f579e67cce0ebeab747ccbaba1e9f906df02388812441` | PASS | 600 | Atari Boogie demo title/logo |
| 196 | Final Legacy (1984) (Atari).bin | `29f64b6f3d0daae5a876114cca8faead11f8fd0854f4a69033c66e16a15eaa43` | PASS | 600 | Final Legacy map/copyright and difficulty prompt at 450/1800 |
| 197 | Frisky Tom (1982) (Atari).bin | `53dac12aedfd9efaf11a8619a84f6914f67cf63febddc02ed2c48bdf591c3653` | PASS | 600 | Frisky Tom title and pipe maze |
| 198 | Jr. Pac-Man (1984) (Atari).bin | `747a0f8310d62b51e2b5229849c25a38dacee55f96bd8ff1aeca48b253bf8ead` | PASS | 600 | Jr. Pac-Man title/options and maze |
| 199 | Looney Tunes Hotel (1983) (Atari).a52 | `f9ee3a083d89fd78e60d6169888c39faee6bf6b699d371c79bc3f37b00961c3e` | PASS | 600 | Looney Tunes Hotel title and door-grid game field |
| 200 | Meebzork (1983) (Atari).a52 | `c1194c3612fba25dd7bee711688bdab7cdba4b155526cef3d4d88eb7061af7d1` | PASS | 600 | Meebzork title/options and field |
| 201 | Microgammon SB (1983) (Atari).a52 | `f275c21845c71aaa0fe94bbd93e6bc49b5d740601c82e53dfedd9c64a56e0b2f` | PASS | 600 | Microgammon backgammon board |
| 202 | Millipede (1984) (Atari).a52 | `3cd0e22123f2add19c9af41f1f283d3f2f5739b260a5183b305d1d5fc8aab771` | PASS | 600 | Millipede title/player selection and playfield |
| 203 | Miniature Golf (1983) (Atari).a52 | `9c62ba7e382cb0ddc91623cb114b586b372fd063fe21fd78dd9fcdfeecc9bda3` | PASS | 600 | Miniature Golf overhead course and score display |
| 204 | Pete's Diagnostics (1982) (Atari).a52 | `d9843af118f6046d4dd13ac9f5a86b172dfe9d374dece972bbca4b5c484fa059` | PASS | 600 | Pete’s Diagnostics patterns; border and grayscale ramp |
| 205 | RealSports Basketball (1983) (Atari).bin | `5d88a2db75cced05aecb77b7c8dac49669fab4a095dfa6845a83b00235b9e35c` | PASS | 600 | Basketball options and court |
| 206 | Roadrunner (1982) (Atari).a52 | `2f90e50d57d751155cd3553a67e8d92e0ed2880d42fdb7c73bb6295c859cd882` | PASS | 600 | Roadrunner character scene and maze |
| 207 | Spitfire (1984) (Atari).a52 | `48143ed46227128eba8f1afa16eb2ad6763448f86c19e55f9cdce59e18950e61` | PASS | 600 / 3600 | Documented asterisk/keypad and START sequence reaches flight HUD and 3D objects on unchanged CP36. |
| 208 | Sport Goofy (1983) (Atari).a52 | `a23784ba01982b33179ba8f07683877b498d2f3d143e143d4694d7f1b640cada` | PASS | 600 | Sport Goofy title and platform display |
| 209 | Stargate (1984) (Atari).a52 | `4bda10d851864513df0ec47c307c7fcc7ea9b0afc141c6a67ef6ab636c79d61e` | PASS | 600 | Stargate title/options and game field |
| 210 | Super Pac-Man (1982) (Atari).bin | `484e2488429eb5b1598566cd832a3e3b0b90cb277b99e8c3dfe7e9fc8ecffaaa` | PASS | 600 | Super Pac-Man title/options |
| 211 | Tempest (1983) (Atari).a52 | `b7283b53cfd6e4972ec3cd04e49ffd20de3195f895ec6a59c92da719f0aa9cce` | PASS | 600 | Tempest title/menu and vector playfield |
| 212 | The Last Starfighter (1984) (Atari).bin | `290cabd38be198cc874f543e8642429352390f8c296d4ce0366cd7e299d7290e` | PASS | 600 | Last Starfighter scene at 450; cockpit and HUD at 600–1800 |
| 213 | Track & Field (1984) (Atari).a52 | `2a74517e4eadd286b8c2d507bba0fc5f530ce6746686a95d6a60d22dd10ae6cd` | PASS | 600 | Track and Field title/options and athletics display |
| 214 | Xari Arena (1983) (Atari).bin | `c4c9a5fe83d70df121233e4187225f3ddf6c240464ea6b35b7df4628e3ae08c9` | PASS | 600 | Xari Arena playfield and player prompt |
| 215 | Xevious (1984) (Atari).bin | `82254ee8ba44cf43d0bf728aff85f14f738ee4473334e4c057e9f5c59777dd15` | PASS | 600 / 3600 | Scrolling terrain, active enemies, changing lives; later-stage and reference fidelity not certified. |

## Known limitations
All seven former issue candidates now demonstrate initial operation. Bounty Bob and Doom benefited from general ANTIC decoding and analog range fixes. Spitfire needed its documented keypad sequence; the other four show initial interactive gameplay. Later levels, reference graphics, audio, real controllers and full-speed performance remain unverified. No ROM is certified fully playable. See [Accuracy](ACCURACY.md).

## v0.3.1 regression comparison

All 215 files matched the v0.3.0 build in the 120-frame input-driven comparison (sampled video and drained PCM SHA-256). 214 completed; Gorf stopped after 60 frames in both. This new result does not supersede the historical title-screen status table. See `verification/rom_comparison.csv` and TESTING.md.

## v0.3.1 release-candidate execution sweep

On 2026-12-13 all 215 supplied files (212 unique SHA-256 images) completed the 600-frame BIOS-backed survey: 129,000 frames total, no load rejects or CPU stops. The BIOS hash above, all 215 cartridge hashes, filenames, execution status, frames, final PC, halt flags, nonzero audio sample counts and sampled color statistics match the historical CSV row by row. Gorf completes this later-Start-input survey; the earlier 120-frame comparison stopped identically in both versions. The core and public headers are unchanged. This verifies execution and regression metrics, not a fresh human review of every title screen or full-game playability. [Fresh execution CSV](verification/v031_startup_execution.csv).
