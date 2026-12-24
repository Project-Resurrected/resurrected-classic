# Validation

| Check | Expected | Status |
| --- | --- | --- |
| tools/tests unit/integration tests | Modkit consumes the scaffold, layering works, no-op patch changes no gameplay | Passed, 2026-12-24, Windows |
| plugin/build.ps1 | Three x64 DLLs compile with the pinned SDK and toolkit | Passed, 2026-12-24, toolkit 59af102, PluginSDK 0.4.0 |
| merge/tests, merge/table_gate.py | Every difference from 1.06b in a ported table is taken or has a reason | Passed, 2026-12-24 |
| classic-plugins-loaded | Three plugins load, `drcap on`, `classicmode on` | Passed, 2026-12-24 |
| classic-create-a, -b, -hardcore | The five classes, and a Hardcore Barbarian, save as Classic (version byte 1) | Passed, 2026-12-24 |

By hand, create screen: only the five classes and only "Classic" in the version list show; the same in legacy graphics (Toggle),
with no Expansion box. A character that somehow is another class is refused, and no save is written.
By hand, weapon table: a normal War Hammer shows 11 to 20 damage and a Hunter's Bow 2 to 7, with no level requirement.
With a controller, character select: on a Classic character the convert button does nothing. No dialog opens, and select, delete,
create and the tabs still work. Not run yet.
On a profile that has not seen the tutorial, with no characters: its tips end after Delete, with none about converting. Not run yet.
`drcap` has nothing to show alone: it covers players and mercenaries, and no 1.06b item grants physical resistance. D2R does not
cap other monsters; that is issue #12.

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module classic_checks list first, then run a tag in a locked slot.
A slot on another drive must be reached through a junction on the drive the config names, or the game exits at start-up.

## Monsters, drops and mercenaries (#11)

Not run in game yet. merge/tests/test_monsters.py compares life, defence, attack rating, damage and experience of all 410 monsters
in the three difficulties with 1.06b. Needs the hooks of #12 (`monelem`), #14 and #16 and the missile damage of #8: without
`monelem` a monster's melee deals no elemental damage, without #8 archers, skeleton mages and wisps deal none or D2R's.

| Check | How | Expected |
| --- | --- | --- |
| Life and experience | Kill Zombies in the Blood Moor, level 1 | 5 to 9 life, 33 experience before the level difference |
| Boss life | Andariel in Normal, Diablo in Hell | 666; about 37,650 (1.06b 37,663) |
| Elites | A champion, a unique and its minions in one area | 4, 8 and 2 times the life of the plain monster, in every difficulty |
| Elite packs | Clear the Cold Plains in Normal and Hell | As many packs in Hell as in Normal |
| Plain drops | 100 Zombies alone, no magic find | About 20 drop something |
| Elite drops | Ten uniques in Act 1 to 3 | Always one magic item and one healing potion, never rare, set or unique |
| Boss drops | Andariel, first and later kills | Two magic items and a healing potion every time (a third item when the first cannot be magic) |
| Experience | Level 76, 81, 86, 91 | A half, third, quarter and fifth of the plain amount |
| Leech | Life leech on skeletons, Hell | The same share as in Normal |
| Chill | Cold hit on any monster, Hell | Half speed; a quarter of the Normal duration |
| Hire list | Kashya, Greiz, Asheara, Normal | Levels 3 to 10, 9 to 17, 15 to 26; life 30 to 58, 120 to 184, 240 to 405; no auras. Greiz: plain, Jab Attack or Poison Resistant |
| Shields | 50 melee hits each on Andariel, Duriel and Mephisto, then Diablo, any difficulty | The first three never block, Diablo about half the hits that would land |
| Poison | One poisoning hit from Radament (one in four), Normal, no resistance | 90 to 135 life over 46 seconds, with the poison hook of #12 |
| Warped Fallen | Durance of Hate 1 and 2 | They appear, in groups |
| Creation | A new Classic character enters each act in the three difficulties | No error about a table or treasure class |

## Monster combat (#31)

Not run in game yet. Run the rows that name a part twice, the second time with the part's word in `classic-rules-off.txt`: the last column
is what D2R does then. The other rows are cells and have no word.

| Part or check | How | Expected | With the word |
| --- | --- | --- | --- |
| championdamage | Champions in the Blood Moor, 30 hits without armour | The lowest hit of the plain monster, the highest twice its | The lowest doubles too |
| enchanted | A fire, a lightning and a cold enchanted unique, 20 hits each | As much of the element as physical damage; cold chills for 1.6 seconds; it hits more often than a plain unique | No damage of the element |
| enchanted, spectral hit | Corpsefire (Den of Evil), 40 hits; then a unique with Spectral Hit and Fire Enchanted | Every hit has one of fire, lightning, magic, cold or poison, as much as its physical damage (poison far less, but it lingers); the second one's hits always burn too | No damage of the element |
| fireburst | A fire enchanted unique killed beside a character with no resistance, Hell | 60 to 100% of half its plain life in Normal, once physical and once fire: under 5 each from a Zombie; it reaches a character 6 subtiles away in Normal, 8 in Nightmare and 10 in Hell (5 to a tile) | From its life in Hell, many times that; nothing beyond 4, 5 and 6 subtiles |
| dollburst | Bone Fetishes killed one by one beside a character with no resistance, Hell | 75 to 100% of an eighth of the doll's own life: 24 to 52; it reaches a character 6 subtiles (a bit over one tile) away | 60 to 100% of an eighth of the strongest doll's life: 31 to 52; nothing beyond 5 subtiles |
| bossdeath | Kill Blood Raven with undead 8 to 11 tiles (40 to 55 subtiles) away, then Andariel and Radament with monsters that far | In the boss's room and the rooms next to it they die too, within 5 seconds (Andariel 2, Radament may take longer), up to 12 tiles away; with Blood Raven only undead | Those more than 7 tiles away live |
| hitrecovery | A character with 120 life, no block | While standing or walking, every hit above 10 physical damage interrupts, none at or below it, no fire, cold or lightning alone; never while frozen or poisoned, nor during Smite, Concentrate, a kick, an Amazon's Dodge, Avoid or Evade, or a skill made of a sequence of moves (Whirlwind, Charge, Jab, Lightning and so on) other than Inferno | Chance decides, elements count |
| Critical hits | 200 hits of one plain monster, then 200 arrows of a Dark Archer | About ten of each do double damage | |
| Summoner | His fire wall, Arcane Sanctuary | The damage and length of the sorceress's Fire Wall at level 3 | |
| Corpses | Find Potion and Grim Ward on a skeleton, a wraith and a Thorned Hulk; Find Potion on a Sand Maggot Queen | They work | |
| Corpulents | A Corpulent near a dead skeleton | It eats it | |
| Crows' nests | Stony Field, ten new games | About one group of crows in five is a single nest | |
| Mercenary stun | A mercenary stunned by Smite or Duriel | 10 seconds at most | |
| Falling meteors | The meteors of Act 4, Normal and Hell, two minutes each | As many in Hell as in Normal | |
