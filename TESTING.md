# Validation

| Check | Expected | Status |
| --- | --- | --- |
| tools/tests unit/integration tests | Modkit consumes the scaffold, layering works, no-op patch changes no gameplay | Passed, 2026-12-24, Windows |
| plugin/build.ps1 | Four x64 DLLs compile with the pinned SDK and toolkit; the C++ tests pass | Passed, 2026-12-24, toolkit 59af102, PluginSDK 0.4.0 |
| plugin/tests/parts_test | All parts on by default, one word each, no two parts at the same bytes. With a game image as its argument it compares the bytes too | Passed, 2026-12-24, blank and on the loader 1.3.1 image |
| merge/tests, merge/table_gate.py | Every difference from 1.06b in a ported table is taken or has a reason | Passed, 2026-12-24 |
| classic-plugins-loaded | The three classic-* plugins load and every part says "on" | Passed, 2026-12-24, with `drcap` and `classicmode` only |
| classic-create-a, -b, -hardcore | The five classes, and a Hardcore Barbarian, save as Classic (version byte 1) | Passed, 2026-12-24 |

By hand, create screen: only the five classes and only "Classic" in the version list show; the same in legacy graphics (Toggle),
with no Expansion box. A character that somehow is another class is refused, and no save is written.
By hand, weapon table: a normal War Hammer shows 11 to 20 damage and a Hunter's Bow 2 to 7, with no level requirement.
With a controller, character select: on a Classic character the convert button does nothing. No dialog opens, and select, delete,
create and the tabs still work. Not run yet.
On a profile that has not seen the tutorial, with no characters: its tips end after Delete, with none about converting. Not run yet.
`drcap` has nothing to show alone: it covers players and mercenaries, and no 1.06b item grants physical resistance. With
`monresist` its cap counts for monsters too; see the Stone Skin check below.

By hand, item bases, gems, cube and gambling (#9), on new items in a new Classic game:
- Requirements: a Maul needs 69 strength, a Hatchet or any other exceptional base level 25, no normal base and no
  quest item a level (Khalim's Flail, Khalim's Will and the Gidbinn must work at any level).
- Gems, perfect: Amethyst +58 attack rating, +10 strength, +17 defense (weapon, helm, shield). Ruby 6-9 fire damage, +24 life,
  29% fire resistance. Sapphire +24 mana in a helm. Topaz 1-14 lightning damage, 24% magic find. Diamond +68% damage to undead,
  +30 attack rating, 19% all resistances. Emerald about 6 poison damage over 3 seconds. No gem asks for a level.
- Potions: healing and mana show 20, 40, 60, 80 and 100 from Minor to Super and take about 5 seconds (before the class bonus).
  A Stamina Potion fills stamina without a recovery bonus; Antidote and Thawing cure without a resistance bonus.
- Vendors: nobody sells mana potions or an endless supply of throwing potions. Keys stack to 6, arrows to 250, bolts to 150.
- Cube: 3 healing + 3 mana potions give a Rejuvenation Potion, with any gem added a Full one. 3 perfect gems + a magic item reroll
  it. 6 gems + a sword give a Long Sword with 3 sockets. 3 rings give a magic amulet, 3 amulets a magic ring. An extra item stops
  every recipe. 3 Rejuvenation Potions, and recipes with a Stone of Jordan, do nothing.
  Each recipe with a fixed affix gives the one in its name: Prismatic Amulet, Garnet, Cobalt, Coral and Viridian Ring, Small Shield
  of Spikes, Long Sword of the Leech, Savage Bardiche.
- Cube, throwing potions: ring + any ruby + one stack of exactly 4 Exploding Potions gives a Garnet Ring; a stack of 3 or 5, or two
  stacks of 2, does nothing and stays. Healing potion + a single Rancid Gas Potion gives an Antidote; a stack of 2 does nothing.
- Gambling: 85% magic, 7% rare, 5% set, 3% unique. Over 200 items expect about 14 rare, 10 set and 6 unique.

By hand, vendors and gambling (#26). The plugin log must say `on:` for `gambling`, `vendorstock` and `wornprice`; each stays off with
its word in the off switch.

| Check | Expected |
| --- | --- |
| Open a gamble window 5 times | 12 items, no sure ring or amulet, never a throwing weapon; a bought item leaves its place empty |
| Gamble prices, at any level | Ring 48,000, amulet 63,000, Great Maul 83,375, Full Plate Mail 591,400 |
| Buy and sell the same plain weapon | The vendor pays a quarter. Scroll of Town Portal 100, Identify 80, 250 arrows 62 |
| Sell a good item | At most 5,000 / 10,000 / 15,000 / 20,000 by act in Normal, 25,000 in Nightmare and Hell |
| Sell a weapon at half durability | Half of what it brings when repaired |
| Sell throwing weapons | A quarter of the price of each piece left: a plain Throwing Spear, 32 of 80, brings 784 |
| Repair with a throwing weapon that is not full | Neither the smith nor "repair all" refills it or charges for it |
| A weapon with 3 Perfect Skulls, in Nightmare | It costs twice its base price plus 30,000: a plain Great Maul brings 9,107, and with half its durability a repair costs about 2,280 |
| A low-quality Great Maul | Brings 200, a plain one 803 |
| A low-quality Throwing Spear, 32 of 80 | Brings 192, a plain one 784 |
| Sell a unique and a set item | Bonesob 9,178, The Gnasher 8,869, Vidala's Snare 1,138, at any roll. In Act 1, Normal, no more than 5,000 |
| Repair a plain Great Maul at half durability | About 201 gold: an eighth of its price for the missing half, at every smith |
| A plain wand or staff without skills | Three times its base price: Wand 615 |
| A Cap with 3 and one with 5 defense | 63 and 106 gold; Charsi asks 59 and 99 |
| Vendors at character level 25 or more | Still sell plain items |
| Vendors in Nightmare and Hell | No exceptional items; healing potions are Greater in Nightmare and Super in Hell |

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module classic_checks list first, then run a tag in a locked slot.
A slot on another drive must be reached through a junction on the drive the config names, or the game exits at start-up.

## Monster and party rules (#12)

classic-rules parts `monbase`, `monresist`, `monelem`, `monplayers`, `minions`, `noplayers`, `partyexp`, `lowexp`, `corpseexp`. Not run in
game yet. Each one is off when its word is in classic-rules-off.txt. A tester alone leaves `noplayers` out and types `/players 8`; that
raises the count, not the party.

| Check | Expected | With the part off |
| --- | --- | --- |
| Console: `classic-rules` | Every part says "on" | - |
| Fire on a Hell Burning Dead (fire resist 100) | A quarter of the damage; no "Immune to Fire" under the name | No damage, and the text |
| Weapon hit on a Hell Dark Shape (wraith, physical resist 80); the same with Stone Skin | 20% of the damage; 5%, never none | 20%; none at 100 or more |
| Fire on Andariel (fire resist -50) under a Lower Resist of more than 50 | 150% plus the curse's percent, so over 200% | 200% |
| Lower Resist on it | The full reduction counts from 100 | A fifth counts |
| Hell Skeleton alone, server stats | Life 321-445, defence 305, attack rating 964, damage 25-57, experience 2442 | 160-222, 254, 642, 20-47, 939 (seen in game 2026-12-24, before the part) |
| Nightmare Skeleton alone | Life 102-141, defence 147, attack rating 352, damage 11-25, experience 454 | 51-70, 122, 234, 9-20, 267 (seen likewise) |
| Hell Hungry Dead (zombie2) alone | Life 367-662, experience 3147 | 183-331, 1210 (seen likewise) |
| Skeleton level in Normal, Nightmare, Hell | 2, 27, 52 (table port, no hook) | - |
| Hit by a monster with an elemental attack | Elemental damage taken | None |
| Radament's poison in Normal, length 232 (1000 cut to a byte) | 90 to 135 life over 46 seconds, before resistance | None; with D2R's own factors four times that in 19 seconds |
| Kill one of Rakanishu's Carvers | The experience of a plain Carver | Five times as much, 3 levels higher |
| Kill Rakanishu; a champion | 5 times the experience of the plain monster; 3 times | The same |
| Hell Skeleton life at 1, 2, 8 players | 321-445, 642-890, 2568-3560 | 50% more for each player |
| Hell Skeleton experience stat at 1, 2, 8 players | 2442, about 4078, about 13846 | 50% more for each player |
| Valkyrie or golem, summoned at 8 players | Eight times its life at 1 player; a mercenary's life does not change | No change |
| Revive a Hell Skeleton killed at 8 players, at its level or above | 2568-3560 life before the skill's bonus | 321-445 |
| `/players 8` | No message; the next monsters have life for the real player count | Message, more life |
| Two level 40 characters in a party, two screens apart in one area, kill a level 35 to 40 monster | Killer 55%, the other 50% of its experience | Killer 100%, the other nothing |
| The same in two areas | The killer gets 100% | - |
| Poison a monster, die, and let the poison kill it | Nobody gets experience | The dead player gets it |
| A level 10 character alone kills a monster of level 20 or more | 5% of its experience | 2% |
| Die in Nightmare, pick up the corpse | Experience does not change | 75% of the loss returns |

## World rules (#16)

Not run in game. Each part has an off word for `classic-maps-off.txt`, `classic-rules-off.txt` or `classic-ui-off.txt`;
the control run with the word set must show D2R's behaviour. Two players are needed where it says so.

| Part (off word) | Steps | Expected | Control |
| --- | --- | --- | --- |
| Hire level (`merclevel`) | Read the hire list at Kashya, Greiz and Asheara with a level 40 character, Normal | Levels start at the hireling row's Level and spread by its HiringMaxLevelDifference: 3 to 10, 9 to 17 and 15 to 26, plus 25 in Nightmare and 40 in Hell | 35 to 39 |
| Mercenary growth (`merclevel`) | Hire below your level, let it kill until you gain a level | Kills give it no experience. When you gain a level it gains one, 10 life and full life, and "I feel much stronger now" shows over its head. At your level: nothing | It levels from its own kills |
| Mercenary after a reload (`merclevel`) | Save and exit after it gained a level, enter again | It is back at the level it was hired at | - |
| Cow lock (`cowlock`) | Finish Terror's End, open the cow level, kill the Cow King, make a new game in the same difficulty, use the cube again | The portal does not open and the character says so; it still opens in another difficulty | It opens |
| Cow lock, two players | The second player stands in the cow level when the Cow King dies | Both are locked out | Both can open it |
| Cow portal (`portals`), two players | A player without Terror's End in this difficulty clicks the cow portal | Refused | Enters |
| Town portal (`portals`), two players | Not in a party, not hostile: use the other's portal, also one to the Arcane Sanctuary without its quest | Enters | Refused |
| Town portal, hostile, two players | One declares hostility, then clicks the other's portal | Refused | Refused |
| Atma (`atma`) | Talk to Atma hurt, then to Fara | Atma does not heal, Fara does | Atma heals |
| Respec (`respec`) | Finish the Den of Evil, talk to Akara; also in Hell | No "Reset Stat/Skill Points" entry; the other entries work | The entry shows |
| Off without our help | Play an hour in Hell, open the stash | No Terror Zone message or purple level, one 6x4 stash page, no charms, keys, essences or tokens drop | - |

What D2R adds and how it is off in a Classic game (read in the code and tables, build 0x6ab3782c):

| Feature | Off by |
| --- | --- |
| Akara's stat and skill reset | Hook `respec` |
| Terror Zones and Heralds | The engine: the server leaves before it makes a zone when the game is Classic (0x488660) |
| Shared stash and extra tabs | The engine: Classic uses the 6x4 page only |
| Sunder charms, uber keys and organs, essences, Token of Absolution | The tables: items and recipes are version 100, which a Classic game does not use |

## Loot filter

Without the game (plugin/build.ps1): loot_filter_test loads two filters on made-up Classic tables. The shipped default
colours a gem and hides nothing; companions/examples/hide-potions.json hides Antidote and Thawing Potions.
A ring is untouched, version 100 rows do not count, an `elite` rule matches nothing. The filter's own three test programs run too.

In game, not run yet. Use a Classic character in a locked slot:

| Check | Expected |
| --- | --- |
| Loader log | `[loot-filter] Ready.` and `Ground model transform verified`; no `witness` or `mismatch` line except the light beams' |
| `/filter status` in chat, then in the console | `ON`, `classic-default.json`, `rules=1`, `hide=0`, `text=1` |
| Start a game without touching the label key | Ground labels are off |
| With the default filter, drop yps and wms | Normal labels |
| Close the game, copy companions/examples/hide-potions.json to the config/filter folder, set `selected_filter = "filter/hide-potions.json"`, start the game | `/filter status` shows `rules=1`, `hide=1` |
| Drop an Antidote Potion (yps) and a Thawing Potion (wms) | No label, no model, a click does not pick them up |
| Hold Ctrl | Both show and can be picked up |
| `/filter off`, then `/filter on` | The potions show, then hide again |
| Close the game, set `filter/classic-default.json` again, start it, drop a Ruby (gsr) and a Perfect Skull (skz) | Violet name, RGB 200, 120, 255 |
| Drop a Ring, a Cap and gold | Normal labels; gold is picked up by walking over it |
| 30 or more drops on one screen, 10 minutes | No crash, no flicker |

## Combat hooks (#13)

Not run in game yet. Run each row twice, the second time with the part's word in `classic-rules-off.txt`: the last column is
what D2R does then. Unit tests: plugin/tests/combat_test.cpp and sequences_test.cpp.

| Part | Do | 1.06b | Part off |
| --- | --- | --- | --- |
| (all) | classic-plugins-loaded | Every part says "on" | - |
| speed | Sorceress, frames per cast at 20 / 60 / 120% faster cast | 11 / 8 / 6 | 11 / 10 / 8 |
| speed | Amazon, frames from hit to hit of Jab with a slow and with a fast spear | The same with both, also with 100% speed gear | The weapon and the gear change it |
| dualwield | Barbarian, two weapons of different speed, unit rate on each swing of Attack, Bash and Berserk | That weapon's own rate + 10 | That weapon's own rate |
| dualwield | The same with one weapon, with a shield, with a two-hander; and an Amazon | No change | No change |
| attackrating | New Amazon, Sorceress, Necromancer, Paladin, Barbarian without gear, character screen | 72, 57, 64, 57, 62 | 95, 75, 80, 85, 85 |
| block | Paladin with a shield, 200 hits while running and 200 standing | The same share blocked | A third while running |
| crushblow | 100% crushing blow, one melee hit on a Zombie at full life | Loses the hit, then half of what is left | No crushing blow at all |
| crushblow | The same on a champion, a unique, Andariel, and with a bow | No extra loss | No extra loss |
| crushblow | Barbarian, Leap Attack on a Zombie at full life | Loses only the hit; open wounds still work | No crushing blow at all |
| openwounds | Level 30, 100% open wounds, one melee hit on a Zombie | Stat 74 is 20 lower for 160 frames (12 life in all) | No open wounds at all |
| openwounds | The same on a unique, and with a bow | No wound | No wound |
| coldmastery | Level 1, monster with 50% cold resistance (stat 335 reads 23) | Resistance 39 | 27 |
| conviction | Level 20 (57%), monster with 50% fire resistance, stat 39 | 22 | -7: 50 less the row's 57 |
| conviction | The same after Lower Resist level 20, then Lower Resist cast inside the aura, two pulses later | Both the same, a little above the value without Conviction | Lower by the full number |
| conviction | A hostile player with 75% resistance and no "maximum resistance" gear | No change | Lower |
| blocklock | Paladin with a shield among melee monsters, 100 blocked hits | No block animation, attacks are not cut short | The animation plays between attacks |
| blocklock | Low level Paladin blocks strong arrows while attacking | The block animation cuts the attack short, also twice in a row | Only between attacks, at most every 16 frames |
| whirlwind | Frames from attack to attack with a slow two-hander, a fast sword and two swords | 4 with each, one attack each time | By weapon speed, two attacks with two swords |
| sequences | Amazon, Jab with a javelin and with a spear | Two hits, 6 and 7 frames apart; 12 and 14 frames in all | Three hits; 18 and 21 frames |
| sequences | Amazon, Impale with a javelin and with a spear | Hit after 10 and 12 frames; 22 and 25 in all | After 13 and 15; 21 and 24 |
| sequences | Barbarian, Double Swing with a different weapon in each hand, two monsters in reach | First the target with the right hand, 8 frames later the other one with the left; 17 frames | 5 frames apart; 17 frames |
| sequences | Barbarian, Frenzy | Two hits, 8 frames apart; 17 frames in all | 5 frames apart; 17 frames |
| sequences | Sorceress, Lightning and Chain Lightning | Bolt after 9 frames; 23 in all | After 7; 19 in all |
| sequences | Barbarian, Leap Attack with a sword, a two-hander and a staff | One hit on landing, ready again as fast as with bare hands | Ready 3 to 6 frames later |
| sequences | The skills above in both graphics modes | No jump in the animation; count the stabs HD draws for Jab | HD draws three stabs |
| absorborder | Energy Shield, 75% fire resistance, one fire hit | Mana pays for a share of the resisted hit | About four times the mana |
| (all) | Host and guest over TCP/IP, attack and cast with 100% speed on both; the guest uses Jab, Frenzy and Lightning | Both see the same animation speed and the hits on the same frame | - |

## Monsters, drops and mercenaries (#11)

Not run in game yet. merge/tests/test_monsters.py compares life, defence, attack rating, damage and experience of all 410 monsters
in the three difficulties with 1.06b. The quality and number of drops need the parts of #14. Without the part
`monelem` a monster's melee deals no elemental damage.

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

## Affixes, unique and set items (#10)

`merge/tests/test_items.py` compares the affix pool of every kind of base item at item levels 1 to 99 with 1.06b's own
tables: 86 prefixes and 108 suffixes roll, the same ones on the same items, with equal shares. It is skipped without the
reference files. Not yet checked in a game; use a new Classic character in a locked slot.

| Check | Expected |
| --- | --- |
| The Gnasher at level 1 | No level requirement. +30 attack rating, 50% open wounds, 20% crushing blow, no enhanced damage |
| The Stone of Jordan | No level requirement. +20 mana, 25% mana, 1-12 lightning damage, +1 all skills |
| Howling weapon | "Hit causes monster to flee 100%"; every hit on a normal monster makes it run |
| of Craftsmanship | Always +1 maximum damage |
| Prismatic amulet | Fire, lightning, cold and poison resistance roll separately, 15 to 24 each (1.06b never rolls the listed 25); one "All Resistances" line only when the four are equal. Required level 20 |
| An item with a fixed value to all resistances | Still one "All Resistances" line |
| Stoutnail | `basedamage on` in the plugin status. Its enhanced damage works from 6-7, a normal Spiked Club's from 5-6; the tooltip damage follows |
| Weapons with enhanced damage: magic, unique, set, superior, from the cube | Each one point above its base type before the percentage, a two-handed weapon and a bow too |
| Superior throwing weapon with enhanced damage | The percentage and the point raise its melee damage; its throw damage is the base type's |
| Great Sword, two-handed, with 100% enhanced damage | 52 to 86. 1.06b does 39 to 62 (docs/deviations.md, the owner decides) |
| Gull, a weapon of Craftsmanship | Plain + to damage gives no extra point: Gull works from the dagger's 1-4 |
| Hand Axe with 10-15% enhanced damage | Shows the percentage, not "+1 to maximum damage" |
| Save, leave and load twice with those weapons | The damage stays the same, not a point more or less |
| Arcanna's Sign, then a second Arcanna item | Required level 15, +15 mana, 20% mana regeneration; no set bonus until all four are worn |
| Complete Sigon set | 12-24 fire damage, attacker takes 12, damage reduced by 7. Nothing with five pieces |
| 100 magic items from one act | None has an affix 1.06b lacks: Maiden's, Valkyrie's, of Equilibrium, of the Wraith |
| Save, leave and load with those items | Every name and number stays |

The affix level (item level + 2), four to six affixes on rares and the durability of unique and set items need the part
`itemrolls` (#14).

## Skill tables (#8)

Not run in game yet. merge/table_gate.py compares the damage of every skill and missile, and every mana cost, with 1.06b at
levels 1, 10 and 20 (merge/skill_damage.py). In game, look at the skill panel and one hit, without gear or masteries.

| Do | Expected |
| --- | --- |
| Fire Bolt, level 1 and 20 | 3-6 and 31-34 damage, 2.5 mana at both |
| Lightning, level 20 | 1-192 damage, 17.5 mana; faster cast rate changes nothing |
| Frozen Orb, level 1 and 20 | 32-35 and 146-149, no casting delay |
| Any skill panel | No "receives bonuses from", no casting delay; points in another skill, masteries aside, change no number |
| Blizzard, Fire Wall, Meteor at level 20 | Cast twice at once; the Blizzard and the Fire Wall last longer than at level 1 |
| Hydra | More than six at once; Fire Mastery does not raise their damage |
| Fire Mastery, level 1 and 20 | +18% and +100% |
| Cold Mastery, level 1 and 20 (stat 335) | 23 and 85 |
| Lightning Mastery | No damage bonus; the discount is in "Skill hooks (#29)" |
| Energy Shield, level 1 | 15% of the damage, 2 mana for a point |
| Inferno, held on one monster | Damage per second near the panel's: `LastCollide` is 1.06b's 0 |
| Fire, Cold, Ice, Exploding, Immolation and Freezing Arrow, Poison and Plague Javelin | Always hit; Magic Arrow can miss |
| Cold and Immolation Arrow | Half of the bow's damage |
| Charged Strike, level 1 and 20 | Three bolts at both, 2-4 and 40-42 |
| Decoy | The Amazon's own maximum life, no resistances |
| Valkyrie, level 2 | 20% more life and damage, 5% defense and attack rating; can be cast again at once |
| Iron Maiden from an Oblivion Knight on the player, level 1 to 3 | 20%, 22% and 25% of the player's hit; monsters cursed by a Necromancer 200%, 225% and 250% |
| Telekinesis and Blessed Hammer panels | "Magic Damage" and plain "Damage" |
| Poison Javelin and Plague Javelin, level 1 and 20 | 9-14 and 98-103 poison damage over 3 seconds |
| Poison Dagger, level 1 and 20 | 7-15 over 4 seconds and 168-217 over 23 |
| Poison Explosion, level 1 and 20 | 25-50 over 4 seconds and 120-240 over 19 |
| Poison Nova, level 1 and 20 | 50-75 over 8 seconds and 145-217 over 23 |
| Raise Skeleton and Raise Skeletal Mage, level 5 | Five of each |
| Skeletons with Skeleton Mastery 1 | 7 more life, 2 more damage; mages keep their life |
| Iron Golem, level 1 and 2 | No thorns, then 150% |
| Revive, level 1, no Skeleton Mastery | Three times the life and 7, damage +102% |
| Prayer, level 1 | 2 life each pulse; Cleansing and Meditation do not heal |
| Resist auras, level 1 | 54%, and no higher maximum |
| Conviction, level 1 and 20 | Resistances -26 and -57 in the row; the part `conviction` takes that percent of the resistance |
| Blessed Hammer with Concentration 1 | +60% damage; half as much again on undead, not on demons |
| Sword Mastery 1 and 20 | Swords only: +28% damage and attack rating, 2% critical hit; then +123%, +180%, 40% |
| Berserk, level 1 | +56% damage and attack rating |
| Whirlwind, level 1 | -50% damage |
| Exploding Arrow | The blast reaches as far as Fire Ball's; Freezing Arrow's reaches farther |
| Lightning spire, trap that casts Nova | 1-20 lightning damage at level 1, 7 more a level |
| Vampire's meteor | The fire it leaves does Meteor's fire damage, 14-18 and 6 a level at a quarter point |
| Megademon's breath | A Fetish Shaman's, 2-4 and 2 a level; levels 2, 3, 4 |
| Countess's fire wall | The sides burn 3.6 seconds, the middle 40 |
| Claw viper's charge | Double damage at level 1 and 25% more a level (levels 1 to 5), at charge speed |
| Monsters with missiles (Quill Rat, Skeleton Archer, Carver Shaman), all difficulties | They hurt: their missiles carry 1.06b's own damage |

## Item generation (#14)

Not run in game. plugin/tests checks the odds; these check that the hooks reach the game.

| Check | Expected |
| --- | --- |
| Plugin log | `itemrolls`, `itemquality` and `dropchance` say `on:`; each stays off with its word in the off switch |
| 200 or more kills in one area with 1 player, then with 4 | Drops from about 20% of plain monsters, then about 80%; never above 90%, also for a Council Member alone |
| 1,000 or more normal items from plain level 30 monsters, no magic find | Magic 3.4%, set 1.0%, rare 0.6%, unique 0.1% |
| The same with 300% magic find on the killer | Magic 13.4%, set 4.0%, rare 2.3%, unique 0.4% |
| Champions, uniques and act bosses, Acts 1 to 3 | The elite drop is always magic |
| The same in Act 4 | Magic, about 1 in 8 rare; never set or unique |
| Elites in Normal, Nightmare and Hell | Exceptional bases 0%, 20%, 40% of what has an exceptional version; never a unique or set one |
| Plain monsters in Nightmare and Hell | Fewer than 10% and 20%: none whose item level is more than 2 above the monster's. A level 27 Skeleton never drops a Rune Sword |
| Diablo and Izual, 20 kills each | The item that falls after the potion is always magic. The other one can be rare |
| Blood Raven, 20 kills with her quest open and 20 with it done | The item after the potion is magic with the quest open, superior with it done (better at the odds of magic find; a ring is magic) |
| Find Item on 30 corpses, with 300% magic find and without | At most one item for each success, never rare, set or unique, and no more magic items with magic find. Gold does not grow with gold find |
| 100 or more plain normal items that can have sockets | 33% have them, always the base's maximum (at most 3, a helm 2). Superior items have none |
| Rare items | 4 to 6 affixes, none with a level above the item's level + 2 |
| Sets and uniques from low-level monsters | Can drop above the item's level; a second copy of a unique in one game never drops |
| Durability | A unique has 5 times its base's, a set item 2 times, at most 255 |
| Gambling in Nightmare and Hell | No exceptional items |
| Chests with 1 and with 8 players | The same amount of loot |

## Monster AI (#17)

Reads the cells of [docs/ai-cells.md](docs/ai-cells.md). Each part has its own word in the off list and logs `ai: <monster> (n so far)`
the 1st, 100th and 10,000th time it thinks; the byte patches (`ai-greater-mummy`, `ai-zealot`, `ai-maggot-queen`,
`ai-arrow-trap`, `ai-evil-hole`, `ai-corrupt-archer`, `ai-diablo`) only report `on` at start. Not run in a game yet.

| Check | Expected |
| --- | --- |
| classic-rules log at start | 35 `ai-*` parts say `on`, none `failed` |
| Diablo | Casts his fire wall (skill 197) in mode S1, not S3; when he does nothing he waits 10 frames in every difficulty |
| Mephisto, in reach and at 10 tiles | Strikes or casts the nova up close, one volley in nine thinks; volleys of three different missiles; beyond 20 he comes closer; at 20% life he runs |
| Oblivion Knight | One curse in six is Iron Maiden |
| Fetish Shaman | Raises his own dead fetishes within 100 (skill 327, D2R's number); puts Fetish Aura on a living one when you are nearer than 20 |
| Clay Golem | Follows, fights and returns by 1.06b's leash |
| Bats | Swoop in, bite and flutter off; no straight chase |
| Fallen | Run when one dies within 20 along the map's x axis (screen upper left to lower right) or 40 along y (upper right to lower left); their shaman raises only his own |
| Gloam that appears beside you | Strikes at once, or shoots if you stepped back; never drifts off first |
| Hurt baboon (below 33% life) | On half its thinks runs up to 15 tiles, for a few moves, then comes back |
| Zealot in reach | After its first strike it strikes on part of its thinks and else waits or circles; a wait does not make the next strike certain |
| Corrupt Archer beyond 20 tiles | Runs in 9 tiles at a time, in Normal too |
| Crow nest (Stony Field, Black Marsh, Far Oasis), within 20 | One bird every 100 frames; dies after 6, 8 and 10 |
| Mummy sarcophagus (Act II tombs), within 25 | One mummy every 125 frames in every difficulty; dies after 17 |
| Corpulent with several corpses in its room, some many steps away | Goes to one at random, not the nearest; eats it if one walk gets it there, spits once, then runs 16 |
| Frog demon at 20 tiles | Stays up; it dives again only beyond 32 |
| Zakarum priest in reach | Never casts; below 33% life teleports past you |
| High Council at full life | No Hydra; below 99% Hydra or a heal; below 20% runs, five times at most |
| Summoner | Frost Nova nearer than 4; Glacial Spike, Fire Ball, Fire Wall and Weaken otherwise; favours the element you resist less |
| Izual | Walks in on half his thinks, Frost Nova only within 10, about every other second |
| Evil Hole | Opens at 10 tiles; ten monsters, one every 50 frames |
| Arrow trap that shoots a special ball (Act II and later) | Eight seconds between shots; the plain one 30 frames |

## Chests and other objects (#14)

Not run in game. A new game for each round, one player.

| Check | Expected |
| --- | --- |
| Plugin log | `chests` says `on:` |
| 100 plain, unlocked small chests | About 25 empty, the others hold one item or pile of gold. A locked one is never empty and holds two |
| 60 plain, unlocked large chests (Act 1, tombs, Kurast) | About a quarter empty, of the others half hold two items |
| 100 caskets, corpses and stashes in the Den of Evil or the Cold Plains | One item each; about 3 in 10 gold, the rest potions, scrolls and plain Act 1 items |
| 100 barrels or urns | About 21 hold something, always one item |
| The same chests with 300% gold find | The same piles as without |
| 60 armor stands and 60 weapon racks in Normal, area level 10 (item level 9) | One item each. 14 armors, each about 7%: ring mail, scale mail, a helm and studded leather as often as a cap. 27 weapons, each about 4% |
| The same in Nightmare and Hell | Never an exceptional base, bone helm, bone shield or spiked shield |
| Glowing chest | At least one magic item, 1 in 20 of these chests rare instead |
| The Countess's chest | Three drops of the area's list, about one of them magic (37% to 43% of what it holds can be), two healing and two mana potions |
| Cube, staff and scroll chests, sun altar | The quest item only, no gold and no magic item |
| Khalim's chests | The quest item, 5 to 9 piles of gold and one more drop: magic 35% to 37% of the time, nothing 4% of the time |
| Nightmare and Hell chests | Normal and, 10% and 20% of the time, exceptional items; no affix above level 66 |
| The chest of Hell's Act 4 (object 397) | As in D2R: 2% unique, 4% set, 6% rare first tries |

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

## Skill hooks (#29)

Not run in game yet. Each line names the part's off word in classic-rules-off.txt.

| Do | Expected |
| --- | --- |
| `ltngmastery`: Lightning Mastery 1 and 20, look at Nova level 1 (15 mana) and cast it | The panel shows 13 and 6, and the cast takes the same; Fire Ball does not change. 1.06b's own panel showed 12 and 5 while it charged 13 and 6 (D2Client 0x6fbb4ac0 rounds down after the shift); ours shows the real charge |
| `monsterbolts`: a cantor's lightning in Normal and Hell (monster level 22 and 72) | 23-26 and 73-76 damage before resistances |
| `monsterbolts`: Mephisto's ice bolt in Normal and Hell (level 26 and 76) | 87-93 and 237-243 cold damage, and 28-29 and 78-79 physical |
| `monsterbolts`: a Doom Knight's fire bolt in Normal and Hell (level 27 and 77) | 57-63 and 157-163 |
| `mercmaiden`: a mercenary cursed by an Oblivion Knight's Iron Maiden hits | The mercenary takes back 200% to 250% of the damage dealt, the player a tenth of that |
| `freezearrow`: Freezing Arrow into a close group | Everyone in the blast takes the bow's damage and the cold, the struck monster once; Exploding Arrow gives the bow's damage only to the struck one |
| `multishot`: several Multiple Shots bosses that shoot | Some always fire 3 missiles, the others always 5; every missile that hits is visible |
| A boss with Multiple Shots and Lightning Enchanted, hit it | Its charged bolts are multiplied too, and all of them are visible |
| Fist of the Heavens on empty ground | The cast plays, nothing falls and no mana is taken. If the mana globe dips when the client predicts the cost, it must be back at once |
| Skeletal mages with Skeleton Mastery 0 and 10 | Their missiles have level 1 and 11 |
| Raise Skeleton, walk away | The skeletons keep up like the mages (speed 6) |
| `ltngmastery`: the same with less mana than Nova's full cost | It cannot be cast: 1.06b asks for the full cost |
| `ltngmastery`, after the fix of the server's charge: Nova level 1 with Lightning Mastery 0, 1 and 20, and Fire Ball | Nova takes 15, 13 and 6 mana on the server and the client, Fire Ball 5 each time; the globe does not jump back after a cast |
| `ltngmastery` at 20: a Charged Bolt, Teleport, Thunder Storm and Telekinesis each; then Prayer or Sanctuary active, and a Double Throw | The first four take what their panel shows; the others take the same as without the part (`ltngmastery` in classic-rules-off.txt) |

## Area radii (#29)

Not run in game yet. 1.06b reaches 1.73 times the radius in its tables (D2Common 0x6fdd498e), D2R the radius itself, so ours
are larger. A yard is 1.5 subtiles, and a floor tile is 5. Measure from the centre to the monster's position. 1.06b's own
panels print the smaller table radius; ours print what the skill reaches, so a longer radius than in 1.06b's panel is right.

| Do | Expected |
| --- | --- |
| Fire Ball and Exploding Arrow into a loose group | Hits to 5 subtiles from the blast, 3 before; Fire Ball's panel says 3.3 yards (1.06b's radius is 2) |
| Freezing Arrow | 9 subtiles, panel 6 yards (1.06b's radius is 3.3) |
| Immolation Arrow, the blast; the fire on the ground is as before | 5 subtiles |
| Glacial Spike | 7 subtiles, panel 4.6 yards |
| Meteor, level 1 | 10 subtiles, panel 6.6 yards |
| Static Field, level 1 and 5 | 9 and 16 subtiles, panel 6 and 10.6 yards |
| Thunder Storm, Chain Lightning, Lightning Strike, Lightning Fury | Find targets up to 26, 14, 17 and 26 subtiles away |
| Corpse Explosion, level 1 and 20 | 7 and 23 subtiles, panel 4.6 and 15.6 yards |
| Amplify Damage, level 1; Iron Maiden | 5 and 12 subtiles, panel 3.3 and 8 yards |
| Might and the other party auras, level 1 and 20 | Panel 12.6 and 56.6 yards. Level 1: on at 18 subtiles, off at 21. Level 20: on at 40 subtiles; both games search only the caster's room and its neighbours, so the last part of the 85 may be out of reach |
| Holy Fire and Holy Freeze, level 1; Holy Shock and Sanctuary, level 1 | 10 subtiles, panel 6.6 yards; 9 subtiles, panel 6 yards |
| Fist of the Heavens | Holy bolts seek undead up to 35 subtiles from the target |
| Leap, level 1 | Knocks back to 7 subtiles from the landing |
| Leap Attack into a group | Only the target takes damage and is knocked back; no ring runs out from the landing. The panel has no radius line and says "leaps and attacks target enemy" |
| Howl, level 1, 6 and 20 | Reaches about 5, 11 and 16 subtiles, panel 3.3, 7.3 and 10.6 yards |
| Battle Cry, War Cry; Shout, Battle Orders and Battle Command | About 5, 7 and 20 subtiles, panel 3.3, 4.6 and 12.6 yards, which are D2R's own numbers |
| Grim Ward, level 1 | Monsters closer than 4 subtiles flee, panel 2.6 yards |
| Oil, Explosive and Fulminating Potion | 3, 5 and 10 subtiles |
| A Fire Golem dies | 100 physical and 100 fire damage, so 200 without resistances, to monsters up to 10 subtiles away; the first skill port left it without a blast |
| Vampire fireball beside the player or a pet | Only the one it strikes takes damage; Desert Mage fireballs reach 3 subtiles, vampire meteors 9 at level 1 |

## Tooltips (#43)

Every line of the 150 class skills was rendered from the built tables at levels 1, 2 and 20 and compared with what the build
does; item stat lines, gem texts, shrines, the character screen, NPC and quest texts were read against the
tables and parts. Corrected texts are D2R's own in every language, except the six in patches/080-texts.json, which have all 13.
None of these has been looked at in the game yet.

- Fire, Cold, Ice, Exploding, Immolation and Freezing Arrow, Poison and Plague Javelin: "Always Hits", no attack rating on the
  character screen's skill box, and no miss in 50 shots at a monster far above your level. Impale does show one, and can miss.
- Double Swing takes 2 mana and Frenzy 3 for the whole swing, as their tooltips say; Double Throw takes 1 for each weapon.
- Prayer and Sanctuary: the mana globe falls by half their cost a second (level 1: 0.5), as the tooltip says.
- Lightning Mastery shows "Mana Cost: -15%" at level 1; a Lightning skill's own mana line falls by as much.
- Decrepify and Berserk show "Damage Taken: +50%". Blizzard shows both its cold damage and its plain damage.
- Fire Golem: a damage line, and a Holy Fire line that stops growing at level 13 with the aura.
- Blade Mastery names swords only, Skeleton Mastery no revived monsters, Holy Bolt undead only, Lower Resist no maximum
  resistances. Holy Fire, Holy Freeze and Holy Shock promise nothing for your own attack, Fanaticism no damage.
- `/help players` says the command has no effect. In another language than English these texts are translated too.

Still not said: Revive's 7 life a level and Enchant's third for missiles (D2R never says it). Radii: see Area radii.

## D2R's conveniences in a Classic game (#43)

Read in the code of build 0x6ab3782c and the tables; the in-game column has not been run. No patch, part or layout of this mod
touches any of them, and none of the code read asks for the expansion.

| Convenience | Read | In game |
| --- | --- | --- |
| Automatic gold pickup | 0x193010: only the setting, being on foot and the gold limit of 10,000 a level count; it clicks the gold like a player | Turn it on, walk past gold; full gold stays on the ground |
| Quick purchase | 0x53d850: items marked `multibuy` that the vendor sells without end; the same price for each, none while gambling | Shift + right click a scroll, a potion and keys (they stop at 6) |
| Fill the belt | A client command that moves potions from the bag. Picked up rejuvenation potions go to the bag, as in 1.06b (`autobelt` 0) | Hold the button on a controller |
| Shift-click transfer | Bag, 6x4 stash and cube only; a Classic game has no shared stash | Move an item each way |
| Quick cast, controller | Settings; both send the same skill commands, so mana, range and hit rolls stay the server's | One skill of each class with a target, on both |
| Item comparison | Shows the same stat lines as the item | Hold Shift over a weapon and over a mercenary's |

## No respec (#43)

D2R offers Akara's reset to a Classic character too. Part `respec` of classic-ui takes the entry out of every NPC's menu (see
World rules). The other way in, the Token of Absolution, is an item and a recipe of version 100, which the checks below keep out.

## No expansion access (#43)

Game + 0x106 is 1 in a Classic game. What is open to it, read in build 0x6ab3782c and the built tables:

| Way in | Closed by |
| --- | --- |
| Assassin, Druid, Warlock; an expansion character; converting one | Part `classicmode`: the create screen only holds "Classic", the convert dialogs do not open |
| Runes, jewels, charms, essences, keys, class and elite items from drops | Items of version 100: their share leaves the odds (flag set at 0x3a7e0a, read at 0x4408bb) and a drop refuses them again (0x440edc) |
| The same from vendors and gambling | 0x53cb7a and 0x541a1b refuse version 100 |
| Expansion recipes in the cube, runeword and upgrade recipes, the token, the Uber portals | 0x529090 skips recipes of version 100. The 51 left are 1.06b's |
| Affixes, uniques | Rows of version 100 are not rolled; the ported pool is 1.06b's |
| Act V | No level of Acts I to IV leads there. The portal after Diablo only works outside Classic (0x5e57e0), and D2R has a waypoint panel without Act V for Classic |
| Items on a mercenary | Both commands that open its equipment panel stop in a Classic game (0x11bf74, 0x1e71d0) |
| Terror Zones, Heralds, Sunder charms | See World rules |

Not closed: a save file of an expansion character that the player copies into the mod's save folder still shows on the character
screen and plays as an expansion character. Whether it can join a Classic game over TCP/IP has not been read.

By hand: kill Diablo in Normal, Nightmare and Hell. The end screen shows and the next difficulty opens; no portal leads to Act V.

## Release candidate (#43)

| Check | Expected | Status |
| --- | --- | --- |
| tools/release_candidate.py on a clean commit | An archive, manifest.json and SHA256SUMS in dist/<version>/, from a build whose gates and tests passed | Passed, 2026-12-24, Windows |
| The same with an untracked file | Refused, nothing built | Passed, 2026-12-24 |
| Unpack the archive into the mods folder of a test copy | The game starts, every part of the three plugins says "on", a new character can be made and saved | Not run |

## Qualification (milestone 8)

One full pass in the game before a release candidate is called good. Nothing here has been run on the merged build. Use the archive
of the release candidate, not a developer install, and note its commit. A row passes when nothing in it contradicts 1.06b or
docs/deviations.md, the game never crashes, and the loader log has no error of a classic-* plugin.

| # | Check | How |
| --- | --- | --- |
| 1 | Acts I to IV, Normal | One character from the first step to Diablo, every quest, every waypoint, the cow level once |
| 2 | Nightmare and Hell through Hell Diablo | The same character or a prepared one; each act boss, and each boss area once |
| 3 | Each class | Amazon, Barbarian, Necromancer, Paladin, Sorceress: create, play Act I, use each skill of the three tabs once (prepared character), read its tooltip at level 1 and 20 |
| 4 | Softcore and hardcore | Die in both: softcore loses experience and gold and gets its corpse back, hardcore cannot enter a game again |
| 5 | Save and reload | After each act, with items in bag, belt, cube, stash and hands, a hired mercenary and a half-done quest; all is back, only the mercenary's gained levels are gone |
| 6 | Host and guest | Two players over TCP/IP, both with this archive: the same party through one act and an act boss; portals, shared experience, drops, a trade, a duel; swap host and guest |
| 7 | No expansion access | The by-hand steps of "No expansion access"; no rune, jewel, charm, elite item, respec or fifth act anywhere in rows 1 to 6 |
| 8 | Comforts | The in-game column of "D2R's conveniences in a Classic game" |
| 9 | Languages | Read the skill tab of one class in German, Russian, Japanese and both Chinese scripts, in both graphics modes: no missing text, no cut-off line |
| 10 | Build 95032 | Rows 1 to 9 |
| 11 | Build 93847 | Start, create a character, play to the first quest, read the tooltips of one class, save and reload. The engine is the same one, see docs/release-candidate.md |
