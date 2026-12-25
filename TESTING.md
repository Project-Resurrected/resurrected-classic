# Validation

## The short list

What is checked in the game before a release. The sections below it hold reference values for looking into a problem;
they are not run as a plan. Results are from 2026-12-24, with D2RLoader 1.3.1-beta and game build 95032. Many situations
were set up through the console: monsters, items, levels and most boss kills. The hits, casts and clicks that were
measured were real.

"Early build" is commit `2b96421`. The release archives are the first of `e2c1d89`, the second of `dcfc6c6` and the
third of `bfc76a7`.

| Check | Result |
| --- | --- |
| All parts say "on" | Passed, second and third archive: 84 of 84 |
| One Nightmare and one Hell monster: life, damage, experience, shown hit chance | Passed, first archive |
| Nova's cost at Lightning Mastery 0 and 20 | Passed, first archive |
| Prayer's cost | Failed on the first archive (charged twice while healing), fixed in #48, passed on the second |
| Aura pulses every 3 seconds and lingers, alone and with a guest | Passed, second archive |
| A Corpulent eats a corpse in its room | Passed, first archive |
| Reach of a skill, an aura and a fire enchanted corpse | Passed, first archive |
| Monsters die with Andariel | Passed, first archive |
| Leap Attack in a group; a Fire Golem's death | Passed, first archive |
| Enhanced damage (#49): Great Sword in one and two hands, Great Maul, Hunter's Bow, War Bonnet; tooltip, character screen and real hits | Passed, third archive |
| Enhanced damage after reloads: a Large Axe and a Two-Handed Sword bought from Charsi keep their numbers | Passed, third archive |
| Install the archive, create a character, save and reload | Passed, first archive |
| Death in softcore and in hardcore | Passed, first archive |
| Every act boss, the way to the next act, Diablo in Hell, no portal to Act V | Passed, first archive; the bosses were killed through the console |
| One fight with a host and a guest | Passed, first archive; both on one PC, by LAN |
| One skill tab in Chinese | Passed with a limit, first archive: the texts were read in the English client |
| The loot filter hides what a filter names | Passed, first archive |
| Five classes, acts I to IV, class skills, prices, repair, gambling, cube, mercenary growth, cow lock, Akara, Atma | Passed, early build |

Not run:

- **A normal playthrough from start to finish.**
- The convert button with a real controller, and any other controller play. No controller was at hand.
- Showing filtered items with Ctrl. The test tool cannot press the real key.
- The game itself set to Chinese, with its own font.
- Game build 93847: start the game and load a character.
- Poison Dagger and the Amazon's other melee and javelin skills; only Jab was measured.
- Attack speed with much speed gear on both players over TCP/IP.

## Automated checks

| Check | Expected | Status |
| --- | --- | --- |
| `tools/tests` | Modkit builds and layers the project, the release command refuses what it must, every link in the documents works | Passed, 2026-12-24, Windows |
| `merge/tests`, `merge/table_gate.py` | Every difference from 1.06b in a ported table is taken or has a reason | Passed, 2026-12-24 |
| `plugin/build.ps1` | The plugins compile with the pinned SDK and toolkit; the C++ tests pass | Passed, 2026-12-24, toolkit 59af102, PluginSDK 0.4.0 |
| `parts_test` | All 100 parts on by default, one word each, no two parts at the same bytes. With a game image as its argument it compares the bytes too | Passed, 2026-12-24, blank and on the loader 1.3.1 image |
| `tools/release_candidate.py` on a clean commit | An archive, `manifest.json` and `SHA256SUMS` in `dist/<version>/`; refused with an untracked file | Passed, 2026-12-24, Windows |
| `classic-plugins-loaded` (in the game) | The three classic-* plugins load and every part says "on" | Passed, 2026-12-24, early build |
| `classic-create-a`, `-b`, `-hardcore` (in the game) | The five classes, and a Hardcore Barbarian, save as Classic (version byte 1) | Passed, 2026-12-24 |

To run the checks in the game, copy `modkit-testing.example.toml` to the ignored `modkit-testing.toml`, set its paths,
and lock one of the slots your machine's registry gives this project. Use `MODKIT_TESTING_CONFIG` and `MODKIT_RUN` with
the toolkit's `testing/game_slots.py` and `slot_install.py`. Then run `game_checks.py --path <absolute
project>/tests/game --module classic_checks list`, and after that a tag. A slot on another drive must be reached through
a junction on the drive the config names, or the game exits at start-up.

## Characters, cube and vendors

Create screen: only the five classes and only "Classic" in the version list show; the same in legacy graphics (Toggle),
with no Expansion box. A character that somehow is another class is refused, and no save is written. With a controller,
character select: on a Classic character the convert button does nothing. No dialog opens, and select, delete, create
and the tabs still work. On a profile that has not seen the tutorial, with no characters: its tips end after Delete,
with none about converting. `drcap` has nothing to show alone: it covers players and mercenaries, and no 1.06b item
grants physical resistance. With `monresist` its cap counts for monsters too; see the Stone Skin check below.

The cube (#9), on new items in a new Classic game:

- Cube: 3 healing + 3 mana potions give a Rejuvenation Potion, with any gem added a Full one. 3 perfect gems + a magic
  item reroll it. 6 gems + a sword give a Long Sword with 3 sockets. 3 rings give a magic amulet, 3 amulets a magic
  ring. An extra item stops every recipe. 3 Rejuvenation Potions, and recipes with a Stone of Jordan, do nothing. Each
  recipe with a fixed affix gives the one in its name: Prismatic Amulet, Garnet, Cobalt, Coral and Viridian Ring, Small
  Shield of Spikes, Long Sword of the Leech, Savage Bardiche.
- Cube, throwing potions: ring + any ruby + one stack of exactly 4 Exploding Potions gives a Garnet Ring; a stack of 3
  or 5, or two stacks of 2, does nothing and stays. Healing potion + a single Rancid Gas Potion gives an Antidote; a
  stack of 2 does nothing.

Vendors and gambling (#26). The plugin log must say `on:` for `gambling`, `vendorstock` and `wornprice`.

| Check | Expected |
| --- | --- |
| Open a gamble window 5 times | 12 items, no sure ring or amulet, never a throwing weapon; a bought item leaves its place empty |
| Buy and sell the same plain weapon | The vendor pays a quarter. Scroll of Town Portal 100, Identify 80, 250 arrows 62 |
| Sell a good item | At most 5,000 / 10,000 / 15,000 / 20,000 by act in Normal, 25,000 in Nightmare and Hell |
| Sell a weapon at half durability | Half of what it brings when repaired |
| Repair with a throwing weapon that is not full | Neither the smith nor "repair all" refills it or charges for it |
| Sell a unique and a set item | Bonesob 9,178, The Gnasher 8,869, Vidala's Snare 1,138, at any roll. In Act 1, Normal, no more than 5,000 |
| Repair a plain Great Maul at half durability | About 201 gold: an eighth of its price for the missing half, at every smith |
| A plain wand or staff without skills | Three times its base price: Wand 615 |
| A Cap with 3 and one with 5 defence | 63 and 106 gold; Charsi asks 59 and 99 |
| Vendors at character level 25 or more | Still sell plain items |
| Vendors in Nightmare and Hell | No exceptional items; healing potions are Greater in Nightmare and Super in Hell |

## Monster and party rules (#12)

classic-rules parts `monbase`, `monresist`, `monelem`, `monplayers`, `minions`, `noplayers`, `partyexp`, `lowexp`,
`corpseexp`. Each one is off when its word is in classic-rules-off.txt. A tester alone leaves `noplayers` out and types
`/players 8`; that raises the count, not the party.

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
| Character screen in Hell after fighting a Skeleton, your defence 500: hover Defense, then Attack Rating | It hits you 65.8% of the time at equal levels; your chance counts its defence as 305 | 56.2%; 254 |
| Hit by a monster with an elemental attack | Elemental damage taken | None |
| Kill one of Rakanishu's Carvers | The experience of a plain Carver | Five times as much, 3 levels higher |
| Kill Rakanishu; a champion | 5 times the experience of the plain monster; 3 times | The same |
| Valkyrie or golem, summoned at 8 players | Eight times its life at 1 player; a mercenary's life does not change | No change |
| Revive a Hell Skeleton killed at 8 players, at its level or above | 2568-3560 life before the skill's bonus | 321-445 |
| `/players 8` | No message; the next monsters have life for the real player count | Message, more life |
| Two level 40 characters in a party, two screens apart in one area, kill a level 35 to 40 monster | Killer 55%, the other 50% of its experience | Killer 100%, the other nothing |
| The same in two areas | The killer gets 100% | - |
| Poison a monster, die, and let the poison kill it | Nobody gets experience | The dead player gets it |
| Die in Nightmare, pick up the corpse | Experience does not change | 75% of the loss returns |

## World rules (#16)

Each part has an off word for `classic-maps-off.txt`, `classic-rules-off.txt` or `classic-ui-off.txt`;
Control is D2R's behaviour. Two players are needed where it says so.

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

## The 1.06b parity fixes (#57)

One run on commit `3b0c9bb`, 2026-12-24, D2RLoader 1.3.1-beta, image 0x6ab3782c. All 100 parts said "on" and nothing
crashed. Monsters, items, levels and the boss kills came from the console. Hits, casts and jumps were real, and the
numbers were read from the server's units.

| Check | Expected | Result |
| --- | --- | --- |
| Bonus item: first kill of Mephisto, Duriel, Diablo and the Cow King, Normal, one each | A rare, unique or set item from the boss's own list | Passed: a unique `bhm`, `spt` and `wst`, a rare `gts`. Which of a boss's items is the extra one cannot be told apart |
| Skeleton, mage, Clay, Fire and Blood Golem of a level 99 Necromancer, Normal | Level 99; defence and attack rating of the monster's row | Passed: skeleton 5 and 12, mage 24 and 12, Clay Golem 20 and 160 |
| Valkyrie and Decoy of a level 99 Amazon | Level 28 | Passed |
| Aura Enchanted, 21 uniques in Hell, and two super uniques in Normal | Seven auras; Might, Conviction and Fanaticism at a quarter of the level, the Holy auras at half, Blessed Aim in full | Passed. Lord De Seis, level 33: Conviction 8. Bremm Sparkfist, level 28: Blessed Aim 28 |
| Death of a Fire and Cold Enchanted unique | 2 explosions, 2 novas | Passed: 2, and 128 missiles, two rings of 64 |
| Hit recovery of a Fire and Lightning Enchanted unique | Explosion and bolts, no crash | Passed, 2 of 2 recoveries |
| Bishibosh's minions | Fallen Shamans | Passed |
| Extra Fast, 4 uniques | Speed +60; attack rate 200 for the leader, 100 for minions | Passed. One zombie in some has 100 more speed; plain zombies have it too |
| Magic Resistant | 75 to fire, lightning and cold for the leader only; not in Act I | Passed in Act II, Normal: 75, minions 0. None in 87 random uniques of Act I in Hell |
| Teleporting | An archer jumps when you are close; a melee monster only below 30% life, and may heal a sixth | Passed: 2 archers jumped, 2 of 4 zombies jumped below 30%, one healed 16% |
| Falchion (7 to 15), strength 100, Blade Mastery +123%, 45 hits | 31.2 to 66.9, criticals 62.4 to 133.8 | Passed: 32.9 to 132.8. D2R's sum would stop at 96.9 |
| 50% physical resistance and 10 flat reduction, hits of 35 to 61 | 7.5 to 20.5 | Passed: 8.3 to 20.3 for single hits. D2R's order would start at 12.5 |
| Knockback | Melee only | Passed: a club 12 of 18 hits, a bow 0 of 23 |
| War Cry's stun | Plain monsters always, uniques half, Mephisto never | Passed: 15 of 15, 16 of 36, 0 of 14 |
| Throwing items | Drop from monsters | Passed: a Glaive, a throwing knife and an exploding potion |
| Curse chance of a Cursed unique | 50 | Passed as the value the game has loaded. The rate was not counted |

Not run: the number of rooms in Nightmare and Hell dungeons, checked in the tables only; the other item effects that
need a melee hit; champions' stun; the reduction for elements.

## Loot filter

The filter's own tests, which also load the filters in `companions/`, run in its private repository. Here
`tools/tests` and `parts_test` check that the DLL is the pinned build, fits this loader and shares no address with a
part, that the filters are the ones it was tested with, and that the page, the DLL, the settings and the beam and glow files
fit together.

In game, with a Classic character in a locked slot:

| Check | Expected |
| --- | --- |
| Esc | One Loot Filter button. It opens the settings; closing them with the cross or Esc goes back to the menu with that button lit, and the next Esc to the game, where a click walks |
| Every control of that page | The tick or the profile changes on the page and in `loot-filter.toml`, and is the same after a restart. Off shows the potions the example filter hid |
| The page with a controller | It opens on the profile list. Up, down and A reach and change every row, also after a pick, and never the menu behind; B goes back to the menu |
| Classic Highlights, drop a unique ring and a perfect ruby | Beam, glow, minimap star and a sound on the ring, glow and circle on the ruby; each goes with its switch and comes back |
| Without `loot-filter.dll` | The menu has no Loot Filter button, and its place does nothing |
| Loader log | `[loot-filter] Ready.` and `Ground model transform verified`; `Native particle ownership admitted`; no `witness`, `mismatch` or `light beams stay off` line |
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

The first three rows passed with mouse and keyboard on 2026-12-24 (#57). Not tried: the menu and the page with a
controller, for lack of one.

## Combat hooks (#13)

The last column is what D2R does with the part's word in `classic-rules-off.txt`.
Unit tests: plugin/tests/combat_test.cpp and sequences_test.cpp.

| Part | Do | 1.06b | Part off |
| --- | --- | --- | --- |
| (all) | classic-plugins-loaded | Every part says "on" | - |
| speed | Sorceress, frames per cast at 20 / 60 / 120% faster cast | 11 / 8 / 6 | 11 / 10 / 8 |
| speed | Amazon, frames from hit to hit of Jab with a slow and with a fast spear | The same with both, also with 100% speed gear | The weapon and the gear change it |
| dualwield | Barbarian, two weapons of different speed, unit rate on each swing of Attack, Bash and Berserk | That weapon's own rate + 10 | That weapon's own rate |
| dualwield | The same with one weapon, with a shield, with a two-hander; and an Amazon | No change | No change |
| block | Paladin with a shield, 200 hits while running and 200 standing | The same share blocked | A third while running |
| crushblow | 100% crushing blow, one melee hit on a Zombie at full life | Loses the hit, then half of what is left | No crushing blow at all |
| crushblow | The same on a champion, a unique, Andariel, and with a bow | No extra loss | No extra loss |
| crushblow | Barbarian, Leap Attack on a Zombie at full life | Loses only the hit; open wounds still work | No crushing blow at all |
| openwounds | Level 30, 100% open wounds, one melee hit on a Zombie | Stat 74 is 20 lower for 160 frames (12 life in all) | No open wounds at all |
| openwounds | The same on a unique, and with a bow | No wound | No wound |
| conviction | The same after Lower Resist level 20, then Lower Resist cast inside the aura, two pulses later | Both the same, a little above the value without Conviction | Lower by the full number |
| conviction | A hostile player with 75% resistance and no "maximum resistance" gear | No change | Lower |
| blocklock | Paladin with a shield among melee monsters, 100 blocked hits | No block animation, attacks are not cut short | The animation plays between attacks |
| blocklock | Low level Paladin blocks strong arrows while attacking | The block animation cuts the attack short, also twice in a row | Only between attacks, at most every 16 frames |
| whirlwind | Frames from attack to attack with a slow two-hander, a fast sword and two swords | 4 with each, one attack each time | By weapon speed, two attacks with two swords |
| sequences | Barbarian, Double Swing with a different weapon in each hand, two monsters in reach | First the target with the right hand, 8 frames later the other one with the left; 17 frames | 5 frames apart; 17 frames |
| sequences | Barbarian, Leap Attack with a sword, a two-hander and a staff | One hit on landing, ready again as fast as with bare hands | Ready 3 to 6 frames later |
| sequences | The skills above in both graphics modes | No jump in the animation; count the stabs HD draws for Jab | HD draws three stabs |
| absorborder | Energy Shield, 75% fire resistance, one fire hit | Mana pays for a share of the resisted hit | About four times the mana |
| (all) | Host and guest over TCP/IP, attack and cast with 100% speed on both; the guest uses Jab, Frenzy and Lightning | Both see the same animation speed and the hits on the same frame | - |

## Movement and stash gold (#56)

One session. `movespeed`, `charge` and `stashgold` are the off words. Without `movespeed` the table's 7 and 11 count in full.

| Do | Expected |
| --- | --- |
| Without gear, walk and then run 20 tiles (100 subtiles) in a straight line; again with +30% faster run/walk; a guest watches | 12.2 and 6.9 seconds, with the item 8.7 and 5.6 (D2R: 10.7 and 7.1). No jumping back on either screen |
| Paladin, Charge over 20 tiles; Barbarian, a far Leap | Charge is a third faster than running, from a standstill and out of a run, not two and a half times. Leap is a little faster than running and lands on its target |
| Level 25, deposit more than the stash takes | The stash shows a maximum of 150,000 and stops there |
| Level 25 with 700,000 in the stash: save and reload, try to deposit, withdraw 10,000, buy something the carried gold does not pay | 700,000 after the reload, no deposit, 690,000, and then less by the rest of the price; never 0 |

## Monsters, drops and mercenaries (#11)

merge/tests/test_monsters.py compares life, defence, attack rating, damage and experience of all 410 monsters
in the three difficulties with 1.06b. The quality and number of drops need the parts of #14. Without the part
`monelem` a monster's melee deals no elemental damage.

| Check | How | Expected |
| --- | --- | --- |
| Elites | A champion, a unique and its minions in one area | 4, 8 and 2 times the life of the plain monster, in every difficulty |
| Creation | A new Classic character enters each act in the three difficulties | No error about a table or treasure class |

## Affixes, unique and set items (#10)

`merge/tests/test_items.py` compares the affix pool of every kind of base item at item levels 1 to 99 with 1.06b's own
tables: 86 prefixes and 108 suffixes roll, the same ones on the same items, with equal shares. It is skipped without the
reference files.

| Check | Expected |
| --- | --- |
| Howling weapon | "Hit causes monster to flee 100%"; every hit on a normal monster makes it run |
| Prismatic amulet | Fire, lightning, cold and poison resistance roll separately, 15 to 24 each (1.06b never rolls the listed 25); one "All Resistances" line only when the four are equal. Required level 20 |
| An item with a fixed value to all resistances | Still one "All Resistances" line |
| Stoutnail | `basedamage on` in the plugin status. Its enhanced damage works from 6-7, a normal Spiked Club's from 5-6; the tooltip damage follows |
| Weapons with enhanced damage: magic, unique, set, superior, from the cube | Each one point above its base type before the percentage, a two-handed weapon and a bow too; the percentage raises the one-hand damage only |
| Superior throwing weapon with enhanced damage | The percentage and the point raise its melee damage; its throw damage is the base type's |
| Great Sword with 100% enhanced damage | 39 to 62 in two hands, 26 to 38 in a Barbarian's one hand. Tooltip, character screen (no strength bonus) and hits agree |
| Great Maul, Hunter's Bow with 100% enhanced damage | 72 to 112 and 6 to 16: the full bonus |
| Damage numbers of those weapons in the tooltip | Blue with enhanced damage, both lines of a Barbarian's Great Sword too; white on a plain Great Maul |
| War Bonnet on and off with a weapon in hand | One point more minimum and maximum damage, no 40% |
| Vidala's complete set | Its 100% enhanced damage changes no damage |
| Gull, a weapon of Craftsmanship | Plain + to damage gives no extra point: Gull works from the dagger's 1-4 |
| Hand Axe with 10-15% enhanced damage | Shows the percentage, not "+1 to maximum damage" |
| Save, leave and load twice with those weapons | The damage stays the same, not a point more or less |
| Arcanna's Sign, then a second Arcanna item | Required level 15, +15 mana, 20% mana regeneration; no set bonus until all four are worn |
| Speed words (`speedwords`): the tooltips of Steeldriver, Culwen's Point, Magefist and Treads of Cthon, also compared with a worn item (Shift) and on a complete set with a speed bonus; then wear Magefist and open the advanced stats | "Greatly Increased Attack Speed"; "Faster Hit Recovery" and "Faster Block Rate"; "Fastest Cast Rate"; "Fastest Run/Walk"; no line with a number and no line twice. The advanced stats still say +20% Faster Cast Rate; with the word in the off file that line is empty. Make new items: older ones show no speed line |
| Complete Sigon set | 12-24 fire damage, attacker takes 12, damage reduced by 7. Nothing with five pieces |
| Save, leave and load with those items | Every name and number stays |

The affix level (item level + 2), four to six affixes on rares and the durability of unique and set items need the part
`itemrolls` (#14).

## Skill tables (#8)

merge/table_gate.py compares the damage of every skill and missile, and every mana cost, with 1.06b at
levels 1, 10 and 20 (merge/skill_damage.py). In game, look at the skill panel and one hit, without gear or masteries.

| Do | Expected |
| --- | --- |
| Hydra | More than six at once; Fire Mastery does not raise their damage |
| Decoy | The Amazon's own maximum life, no resistances |
| Skeletons with Skeleton Mastery 1 | 7 more life, 2 more damage; mages keep their life |
| Revive, level 1, no Skeleton Mastery | Three times the life and 7, damage +102% |
| Blessed Hammer with Concentration 1 | +60% damage; half as much again on undead, not on demons |

## Item generation (#14)

plugin/tests checks the odds; these show that the hooks reach the game.

| Check | Expected |
| --- | --- |
| Plugin log | `itemrolls`, `itemquality` and `dropchance` say `on:` |
| Find Item on 30 corpses, with 300% magic find and without | At most one item for each success, never rare, set or unique, and no more magic items with magic find. Gold does not grow with gold find |
| 100 or more plain normal items that can have sockets | 33% have them, always the base's maximum (at most 3, a helm 2). Superior items have none |
| Rare items | 4 to 6 affixes, none with a level above the item's level + 2 |
| Sets and uniques from low-level monsters | Can drop above the item's level; a second copy of a unique in one game never drops |
| Durability | A unique has 5 times its base's, a set item 2 times, at most 255 |
| Gambling in Nightmare and Hell | No exceptional items |
| Chests with 1 and with 8 players | The same amount of loot |

## Monster AI (#17)

Reads the cells of [docs/ai-cells.md](docs/ai-cells.md). Each part has its own word in the off list and logs `ai:
<monster> (n so far)` the 1st, 100th and 10,000th time it thinks; the byte patches (`ai-greater-mummy`, `ai-zealot`,
`ai-maggot-queen`, `ai-arrow-trap`, `ai-evil-hole`, `ai-corrupt-archer`, `ai-diablo`) only report `on` at start.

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

A new game for each round, one player.

| Check | Expected |
| --- | --- |
| Plugin log | `chests` says `on:` |
| 100 plain, unlocked small chests | About 25 empty, the others hold one item or pile of gold. A locked one is never empty and holds two |
| 60 plain, unlocked large chests (Act 1, tombs, Kurast) | About a quarter empty, of the others half hold two items |
| 100 barrels or urns | About 21 hold something, always one item |
| The same chests with 300% gold find | The same piles as without |
| The same in Nightmare and Hell | Never an exceptional base, bone helm, bone shield or spiked shield |
| Glowing chest | At least one magic item, 1 in 20 of these chests rare instead |
| The Countess's chest | Three drops of the area's list, about one of them magic (37% to 43% of what it holds can be), two healing and two mana potions |
| Cube, staff and scroll chests, sun altar | The quest item only, no gold and no magic item |
| Khalim's chests | The quest item, 5 to 9 piles of gold and one more drop: magic 35% to 37% of the time, nothing 4% of the time |
| Nightmare and Hell chests | Normal and, 10% and 20% of the time, exceptional items; no affix above level 66 |
| The chest of Hell's Act 4 (object 397) | As in D2R: 2% unique, 4% set, 6% rare first tries |

## Monster combat (#31)

The last column is what D2R does with the part's word in `classic-rules-off.txt`.

| Part or check | How | Expected | With the word |
| --- | --- | --- | --- |
| championdamage | Champions in the Blood Moor, 30 hits without armour | The lowest hit of the plain monster, the highest twice its | The lowest doubles too |
| enchanted | A fire, a lightning and a cold enchanted unique, 20 hits each | As much of the element as physical damage; cold chills for 1.6 seconds; it hits more often than a plain unique | No damage of the element |
| enchanted, spectral hit | Corpsefire (Den of Evil), 40 hits; then a unique with Spectral Hit and Fire Enchanted | Every hit has one of fire, lightning, magic, cold or poison, as much as its physical damage (poison far less, but it lingers); the second one's hits always burn too | No damage of the element |
| fireburst | A fire enchanted unique killed beside a character with no resistance, Hell | 60 to 100% of half its plain life in Normal, once physical and once fire: under 5 each from a Zombie; it reaches a character 6 subtiles away in Normal, 8 in Nightmare and 10 in Hell (5 to a tile) | From its life in Hell, many times that; nothing beyond 4, 5 and 6 subtiles |
| dollburst | Bone Fetishes killed one by one beside a character with no resistance, Hell | 75 to 100% of an eighth of the doll's own life: 24 to 52; it reaches a character 6 subtiles (a bit over one tile) away | 60 to 100% of an eighth of the strongest doll's life: 31 to 52; nothing beyond 5 subtiles |
| bossdeath | Kill Blood Raven with undead 8 to 11 tiles (40 to 55 subtiles) away, then Andariel and Radament with monsters that far | In the boss's room and the rooms next to it they die too, within 5 seconds (Andariel 2, Radament may take longer), up to 12 tiles away; with Blood Raven only undead | Those more than 7 tiles away live |
| hitrecovery | A character with 120 life, no block | While standing or walking, every hit above 10 physical damage interrupts, none at or below it, no fire, cold or lightning alone; never while frozen or poisoned, nor during Smite, Concentrate, a kick, an Amazon's Dodge, Avoid or Evade, or a skill made of a sequence of moves (Whirlwind, Charge, Jab, Lightning and so on) other than Inferno | Chance decides, elements count |

## Skill hooks (#29)

Each line names the part's off word in classic-rules-off.txt.

| Do | Expected |
| --- | --- |
| `ltngmastery`: Lightning Mastery 1 and 20, look at Nova level 1 (15 mana) and cast it | The panel shows 13 and 6, and the cast takes the same; Fire Ball does not change. 1.06b's own panel showed 12 and 5 while it charged 13 and 6 (D2Client 0x6fbb4ac0 rounds down after the shift); ours shows the real charge |
| `monsterbolts`: a cantor's lightning in Normal and Hell (monster level 22 and 72) | 23-26 and 73-76 damage before resistances |
| `mercmaiden`: a mercenary cursed by an Oblivion Knight's Iron Maiden hits | The mercenary takes back 200% to 250% of the damage dealt, the player a tenth of that |
| `freezearrow`: Freezing Arrow into a close group | Everyone in the blast takes the bow's damage and the cold, the struck monster once; Exploding Arrow gives the bow's damage only to the struck one |
| `multishot`: several Multiple Shots bosses that shoot | Some always fire 3 missiles, the others always 5; every missile that hits is visible |
| A boss with Multiple Shots and Lightning Enchanted, hit it | Its charged bolts are multiplied too, and all of them are visible |
| Fist of the Heavens on empty ground | The cast plays, nothing falls and no mana is taken. If the mana globe dips when the client predicts the cost, it must be back at once |
| Skeletal mages with Skeleton Mastery 0 and 10 | Their missiles have level 1 and 11 |
| Raise Skeleton, walk away | The skeletons keep up like the mages (speed 6) |
| `ltngmastery`: the same with less mana than Nova's full cost | It cannot be cast: 1.06b asks for the full cost |
| `ltngmastery`: Nova level 1 with Lightning Mastery 0, 1 and 20, and Fire Ball | Nova takes 15, 13 and 6 mana on the server and the client, Fire Ball 5 each time; the globe does not jump back after a cast |
| `ltngmastery` at 20: a Charged Bolt, Teleport, Thunder Storm and Telekinesis each; then Prayer active while hurt, and a Double Throw | The first four take what their panel shows; the others take their full cost |
| Holy Fire, then Holy Freeze and Conviction, a monster in reach for 15 seconds | Holy Fire hurts it once every 3 seconds. The other two never flicker: it stays slowed, and the aura stays on it, from pulse to pulse |
| `auralength`: Holy Freeze on a monster, then change to Might | Your own Holy Freeze is gone at once; the monster stays slowed for 5 to 8 seconds more and then walks at its normal speed. With the word: at most 3 seconds |

## Area radii (#29)

1.06b reaches 1.73 times the radius in its tables (D2Common 0x6fdd498e), D2R the radius itself, so ours are larger. A
yard is 1.5 subtiles, and a floor tile is 5. Measure from the centre to the monster's position. 1.06b's own panels print
the smaller table radius; ours print what the skill reaches, so a longer radius than in 1.06b's panel is right.

| Do | Expected |
| --- | --- |
| Fire Ball and Exploding Arrow into a loose group | Hits to 5 subtiles from the blast, 3 before; Fire Ball's panel says 3.3 yards (1.06b's radius is 2) |
| Might and the other party auras, level 1 and 20 | Panel 12.6 and 56.6 yards. Level 1: on at 18 subtiles, off at 21. Level 20: on at 40 subtiles; both games search only the caster's room and its neighbours, so the last part of the 85 may be out of reach |
| Holy Fire and Holy Freeze, level 1; Holy Shock and Sanctuary, level 1 | 10 subtiles, panel 6.6 yards; 9 subtiles, panel 6 yards |
| Fist of the Heavens | Holy bolts seek undead up to 35 subtiles from the target |
| Leap, level 1 | Knocks back to 7 subtiles from the landing |
| Leap Attack into a group | Only the target takes damage and is knocked back; no ring runs out from the landing. The panel has no radius line and says "leaps and attacks target enemy" |
| Howl, level 1, 6 and 20 | Reaches about 5, 11 and 16 subtiles, panel 3.3, 7.3 and 10.6 yards |
| Battle Cry, War Cry; Shout, Battle Orders and Battle Command | About 5, 7 and 20 subtiles, panel 3.3, 4.6 and 12.6 yards, which are D2R's own numbers |
| Grim Ward, level 1 | Monsters closer than 4 subtiles flee, panel 2.6 yards |
| A Fire Golem dies | 100 physical and 100 fire damage, so 200 without resistances, to monsters up to 10 subtiles away |
| Vampire fireball beside the player or a pet | Only the one it strikes takes damage; Desert Mage fireballs reach 3 subtiles, vampire meteors 9 at level 1 |

## Tooltips (#43)

Every line of the 150 class skills was rendered from the built tables at levels 1, 2 and 20 and compared with what the
build does; item stat lines, gem texts, shrines, the character screen, NPC and quest texts were read against the tables
and parts. Corrected texts are D2R's own in every language, except the six in patches/080-texts.json and
the speed words in patches/090-speed-words.json, which have all 13.

- Fire, Cold, Ice, Exploding, Immolation and Freezing Arrow, Poison and Plague Javelin: "Always Hits", no attack rating
  on the character screen's skill box, and no miss in 50 shots at a monster far above your level. Impale does show one,
  and can miss.
- Double Swing takes 2 mana and Frenzy 3 for the whole swing, as their tooltips say; Double Throw takes 1 for each
  weapon.
- Prayer (`auramana`), level 1, alone: hurt, 2 life for 1 mana every 3 seconds, as "Mana Cost: 1" and "Heals: +2" say
  (level 20: 4.6 mana); at full life the mana globe does not move. With the word in `classic-rules-off.txt` it pays 1 at
  full life and 2 while it heals. Sanctuary takes no mana and its tooltip names none.
- Lightning Mastery shows "Mana Cost: -15%" at level 1; a Lightning skill's own mana line falls by as much.
- Decrepify and Berserk show "Damage Taken: +50%". Blizzard shows both its cold damage and its plain damage.
- Fire Golem: a damage line, and a Holy Fire line that stops growing at level 13 with the aura.
- Blade Mastery names swords only, Skeleton Mastery no revived monsters, Holy Bolt undead only, Lower Resist no maximum
  resistances. Holy Fire, Holy Freeze and Holy Shock promise nothing for your own attack, Fanaticism no damage.
- `/help players` says the command has no effect. In another language than English these texts are translated too.

Still not said: Revive's 7 life a level and Enchant's third for missiles (D2R never says it). Radii: see Area radii.

## D2R's conveniences in a Classic game (#43)

Read in the code of build 0x6ab3782c and the tables. No patch, part or layout of this mod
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

D2R offers Akara's reset to a Classic character too. Part `respec` of classic-ui takes the entry out of every NPC's menu
(see World rules). The other way in, the Token of Absolution, is an item and a recipe of version 100, which the checks
below keep out.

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

Not closed: a save file of an expansion character that the player copies into the mod's save folder still shows on the
character screen and plays as an expansion character. Whether it can join a Classic game over TCP/IP has not been read.

By hand: kill Diablo in Normal, Nightmare and Hell. The end screen shows and the next difficulty opens; no portal leads
to Act V.

## Raise Skeleton movement speed (#59)

The targeted converter test fails at 175 before the correction and passes at 200 afterwards.
Both built skill tables contain velocitypercent +125; the 68-table gate has zero open differences.
The owner waived in-game verification; this is an offline correction only.
