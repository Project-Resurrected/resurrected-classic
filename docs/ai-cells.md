# Monster AI cells

What D2R's `monstats.txt` must hold for monsters to think as in 1.06b. The `ai-*` parts of classic-rules rely on these
cells. `P1`-`P5` are the row's 1.06b `AIParam1`-`AIParam5`, `d` is 0, 1, 2 for Normal, Nightmare, Hell. 1.06b has one
value for all three, so `aipN`, `aipN(N)` and `aipN(H)` get the same one unless `d` appears. An `aip` not named here
stays as D2R has it.

1.06b keeps one byte of an AIParam (Fog.dll `0x6ff69a1d`), so take the low byte: 270 is 14, 300 is 44, 600 is 88.

Whole think replaced by a part (or already equal), so the cells are the parameters themselves:

| AI | Cells |
| --- | --- |
| SandRaider, PantherWoman, ClawViper, Vampire, PinHead, Tentacle, TentacleHead, PantherJavelin, SandMaggot, SkeletonBow | aip1-5 = P1-5 |
| Arach | aip1 P1, aip3-5 = P3-5 |
| ThornHulk, MaggotLarva, FingerMage, HighPriest, SandLeaper, FlyingScimitar | aip1-4 = P1-4 |
| Brute, FallenShaman, ZakarumPriest, WillOWisp | aip1-3 = P1-3 |
| FetishShaman, FrogDemon, MaggotEgg | aip1-2 = P1-2; FrogDemon aip8 9 |
| SandMaggotQueen | aip1 P1, aip2 P2 (44, 19, 250, 225, 200) |
| SkeletonMage | aip1 P1 |
| Regurgitator | aip1 P1, aip3 P3, aip5 P5 |
| Summoner | aip1-3 = P1-3, aip5 P5 |

D2R's think with 1.06b's numbers:

| AI | aip1 | aip2 | aip3 | aip4 | aip5 | aip6 | aip7 | aip8 | 1.06b think |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Skeleton | P1 | P3 | P2 | P4 | | | | | 0x6fd2c750 |
| Zombie | P2+10d | P1+5d | | P3 | | | | | 0x6fd2fee0 |
| Zombie, row zombie4 | 100 | 255 | | P3 | | | | | the same |
| Bighead | P1 | 40 | 0 | 60 | | | | | 0x6fd2ea10 |
| BloodHawk | 30 | 89 | 0 | 50 | 100 | | | | 0x6fd2e8f0 |
| Fallen | P1 | P3 | P4 | P2 | | | | | 0x6fd2f2f0 |
| Wraith | P1 | P3 | P2 | | | | | | 0x6fd2c960 |
| CorruptRogue | P1 | P3 | P2 | 100 | 15d | | | | 0x6fd2ed60 |
| Baboon | 33 | P3 | P1 | P2 | 1 | | | | 0x6fd28d50 |
| Goatman | 75 | 10 | 80 | | | | | | 0x6fd28370 |
| QuillRat | P1 | P2 | P3 | P4 | | | | | 0x6fd2fca0 |
| Swarm | 60 | 20 | 50 | | | | | | 0x6fd30990 |
| Scarab | P1 | P2 | P3 | P4 | 20 | | | | 0x6fd2d610 |
| Mummy | P1 | P2 | 100 | P3 | 10 | | | | 0x6fd30760 |
| GreaterMummy | P1 | P2 | P3 | P4 | 25 | | | | 0x6fd2f6e0 |
| Vulture | P1 | 8 | 75 | 30 | P5 | | | | 0x6fd28650 |
| Mosquito | | | P3 | P4 | 5 | | | | 0x6fd34ef0 |
| Andariel | 30 | 10 | 30 | 50 | | | | | 0x6fd2d970 |
| CorruptArcher | P1 | P2 | P3 | P4+10d | 20-3d | 0 | 0 | 10 | 0x6fd2eb70 |
| CorruptLancer | P1 | P2 | P3 | 15d | 15 | 0 | 0 | | 0x6fd2f170 |
| ZakarumZealot | P1 | P2 | P3 | P4+10d | | | | | 0x6fd2ae10 |
| FetishBlowgun | 20 | 30 | | | | | | | constants, not P1 and P2 |
| Duriel | 5 | 34 | 50 | 50 | 60 | | | | 0x6fd30b00 |
| Izual | P1 | 75 | 33 | 0 | 32 | 0 | | | 0x6fd35710 |
| VileMother | 16 | 5 | 35 | 80 | 70 | 100 | 10 | | 0x6fd35b00 |
| VileDog | 80 | 10 | 80 | | | | | | 0x6fd35d20 |
| DoomKnight | 90 | 10 | 80 | 10 | | | | | 0x6fd27dd0 |
| AbyssKnight | 40 | 80 | 90 | 10 | 6 | 1 | 70 | 32767 | 0x6fd27e40 |
| OblivionKnight | 6 | 25 | 500 | 50 | 80 | 30 | 30 | 9 | 0x6fd27ff0; D2R's row has these in Normal only |
| QuillMother | P1 | P2 | P3 | P3 | | | | | 0x6fd2fde0 |
| Megademon | 0 | 100-P1 | 100 | 80 | 0 | 0 | | | 0x6fd2d440 |
| EvilHole | 10 | 25 | | | | | | | 0x6fd331e0 |
| InvisoSpawner | 4 | 5 | 0 | | | | | | 0x6fd35880 |
| GargoyleTrap | P1 | P2 | P3 | P3 | | | | | 0x6fd30200; D2R waits aip4 where 1.06b waits P3 again |
| FoulCrowNest | P1 | | P3 | | | | | | 0x6fd30a20 |
| MosquitoNest | 16 | 25 | 199 | | | | | | 0x6fd31130 |
| Sarcophagus | 125 | | 16 | | | | | | 0x6fd31050 |
| Trap-RightArrow, Trap-LeftArrow | 6 | 14 | 30 | 200 | | | | | 0x6fd352e0, 0x6fd35420 |
| Trap-Missile, Trap-Poison, Trap-Nova | 19 | 1 | | | | | | | 0x6fd35100, 0x6fd35160, 0x6fd35220 |
| Trap-Melee | 70 | 20 | | | | | | | 0x6fd35560 |
| ArcaneTower | 1 | 182 | 182 | 1 | 150 | 150 | | | 0x6fd305b0 |
| DesertTurret, row firetower | 30 | 32767 | 30 | 32767 | 16 | | | | 0x6fd30370 |

Other cells:

- `diablo`: Sk4mode S1; D2R has S3 (1.06b `0x6fd33e60` casts skill 197 in mode 8). Sk7mode stays S3.
- `duriel`: Skill4 Holy Freeze, Sk4mode NU (1.06b gives him skill 114 at level 5; D2R takes the level from aip1).
- `mephisto`: Skill4 stays MephistoMissile (334), D2R's number for 1.06b's 183; `ai-mephisto` casts it by that id.
- `summoner`: Skill4 Fire Wall (51), Sk4lvl 3; D2R has VampireFirewall (170), a far weaker wall. `ai-summoner` casts
  what the row holds.
- `fetishshaman1`-`5`: Skill1-3 stay FetishInferno, FetishAura and Resurrect2 (327), D2R's number for 1.06b's 181.
- `izual`: aidel 16 in all three difficulties.
- `blunderbore1`-`4`: Sk1mode seq_pinheadsmite, as D2R has it.
- `SkNlvl` is 1.06b's `SkillNLvl` for every monster whose skills are the same.
