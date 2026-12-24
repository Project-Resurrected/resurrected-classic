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
`drcap` shows only on monsters: no 1.06b item grants physical resistance.

## Item generation (#14)

Not run in game. plugin/tests checks the odds; these check that the hooks reach the game. The regular drop chance and the elite
drops also need 1.06b's treasure classes (#11).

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

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module classic_checks list first, then run a tag in a locked slot.
A slot on another drive must be reached through a junction on the drive the config names, or the game exits at start-up.

