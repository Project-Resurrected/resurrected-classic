# Validation

| Check | Expected | Status |
| --- | --- | --- |
| tools/tests unit/integration tests | Modkit consumes the scaffold, layering works, no-op patch changes no gameplay | Passed, 2026-12-24, Windows |
| plugin/build.ps1 | Three x64 DLLs compile with the pinned SDK and toolkit | Passed, 2026-12-24, toolkit 59af102, PluginSDK 0.4.0 |
| classic-plugins-loaded | All three DLLs log the mod name and scaffold-only status | Requires a configured, locked Windows test slot; not run |
| slot-savepath | Slot's own save folder used | Not run |

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module scaffold_checks list first, then run scaffold in a locked slot.
The plugin smoke check creates no characters. Future gameplay tests use the toolkit's character/setup rules.

## Combat hooks (#13)

Not run in game yet. Run each row twice, the second time with the part's word in `classic-rules-off.txt`: the last column is
what D2R does then. Unit tests: plugin/tests/combat_test.cpp.

| Part | Do | 1.06b | Part off |
| --- | --- | --- | --- |
| (all) | classic-plugins-loaded | Nine parts say "on" | - |
| speed | Sorceress, frames per cast at 20 / 60 / 120% faster cast | 11 / 8 / 6 | 11 / 10 / 8 |
| speed | Amazon, Jab without speed gear | The rate is 30 points higher | Slower |
| dualwield | Barbarian, two weapons of different speed, unit rate on each swing | That weapon's own rate + 10 | The average, the same for both hands |
| attackrating | New Amazon, Sorceress, Necromancer, Paladin, Barbarian without gear, character screen | 72, 57, 64, 57, 62 | 95, 75, 80, 85, 85 |
| block | Paladin with a shield, 200 hits while running and 200 standing | The same share blocked | A third while running |
| crushblow | 100% crushing blow, one melee hit on a Zombie at full life | Loses the hit, then half of what is left | A quarter, then the hit |
| crushblow | The same on a champion, a unique, Andariel, and with a bow | No extra loss | An eighth to a quarter |
| openwounds | Level 30, 100% open wounds, one melee hit on a Zombie | Stat 74 is 20 lower for 160 frames (12 life in all) | Much stronger, 200 frames |
| openwounds | The same on a unique, and with a bow | No wound | A wound |
| coldmastery | Level 1, monster with 50% cold resistance (needs the skill row of #8: the stat must read 23) | Resistance 39 | 27 |
| absorborder | Energy Shield, 75% fire resistance, one fire hit | Mana pays for a share of the resisted hit | About four times the mana |
| (all) | Host and guest over TCP/IP, attack and cast with 100% speed on both | Both see the same animation speed | - |
