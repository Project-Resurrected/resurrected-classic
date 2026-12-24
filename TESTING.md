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

## Monster and party rules (#12)

classic-rules parts `monresist`, `monelem`, `monplayers`, `noplayers`, `partyexp`, `corpseexp`. Not run in game yet. Each
one is off when its word is in classic-rules-off.txt. A tester alone leaves `noplayers` out and types `/players 8`; that
raises the count, not the party. Levels, life and experience are the 1.06b cells only once the monster tables are ported.

| Check | Expected | With the part off |
| --- | --- | --- |
| Console: `classic-rules` | Seven parts say "on" | - |
| Fire on a Hell Burning Dead (fire resist 100) | A quarter of the damage; no "Immune to Fire" under the name | No damage, and the text |
| Lower Resist on it | The full reduction counts from 100 | A fifth counts |
| Skeleton level in Normal, Nightmare, Hell | 2, 27, 52 (table port, no hook) | - |
| Hit by a monster with an elemental attack, after the table port | Elemental damage taken | None |
| Hell Skeleton life at 1, 2, 8 players | 321-445, 642-890, 2568-3560 | 50% more for each player |
| Hell Skeleton experience stat at 1, 2, 8 players | 2442, about 4078, about 13846 | 50% more for each player |
| Valkyrie or golem, summoned at 8 players | Eight times its life at 1 player; a mercenary's life does not change | No change |
| `/players 8` | No message; the next monsters have life for the real player count | Message, more life |
| Two level 40 characters in a party, two screens apart in one area, kill a level 35 to 40 monster | Killer 55%, the other 50% of its experience | Killer 100%, the other nothing |
| The same in two areas | The killer gets 100% | - |
| Die in Nightmare, pick up the corpse | Experience does not change | 75% of the loss returns |
