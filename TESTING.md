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
| A weapon with 3 Perfect Skulls, in Nightmare | Besides their properties the skulls add 7,500 when you sell it, and at most 3,750 to a repair |
| Repair a plain Great Maul at half durability | About 201 gold: an eighth of its price for the missing half, at every smith |
| A plain wand or staff without skills | Three times its base price: Wand 615 |
| A Cap with 3 and one with 5 defense | 63 and 106 gold; Charsi asks 59 and 99 |
| Vendors at character level 25 or more | Still sell plain items |
| Vendors in Nightmare and Hell | No exceptional items; healing potions are Greater in Nightmare and Super in Hell |

`drcap` shows only on monsters: no 1.06b item grants physical resistance.

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module classic_checks list first, then run a tag in a locked slot.
A slot on another drive must be reached through a junction on the drive the config names, or the game exits at start-up.

