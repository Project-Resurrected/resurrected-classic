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

## Combat hooks (#13)

Not run in game yet. Run each row twice, the second time with the part's word in `classic-rules-off.txt`: the last column is
what D2R does then. Unit tests: plugin/tests/combat_test.cpp.

| Part | Do | 1.06b | Part off |
| --- | --- | --- | --- |
| (all) | classic-plugins-loaded | Twelve parts say "on" | - |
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
| coldmastery | Level 1, monster with 50% cold resistance (needs the skill row of #8: the stat must read 23) | Resistance 39 | 27 |
| conviction | Level 20 (needs the skill row of #8: 57%), monster with 50% fire resistance, stat 39 | 22 | 50 less the row's number |
| conviction | The same after Lower Resist level 20, then Lower Resist cast inside the aura, two pulses later | Both the same, a little above the value without Conviction | Lower by the full number |
| conviction | A hostile player with 75% resistance and no "maximum resistance" gear | No change | Lower |
| blocklock | Paladin with a shield among melee monsters, 100 blocked hits | No block animation, attacks are not cut short | The animation plays between attacks |
| blocklock | Low level Paladin blocks strong arrows while attacking | The block animation cuts the attack short, also twice in a row | Only between attacks, at most every 16 frames |
| whirlwind | Frames from attack to attack with a slow two-hander, a fast sword and two swords | 4 with each, one attack each time | By weapon speed, two attacks with two swords |
| absorborder | Energy Shield, 75% fire resistance, one fire hit | Mana pays for a share of the resisted hit | About four times the mana |
| (all) | Host and guest over TCP/IP, attack and cast with 100% speed on both | Both see the same animation speed | - |
