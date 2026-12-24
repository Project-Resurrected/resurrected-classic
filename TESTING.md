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
`drcap` has nothing to show alone: it covers players and mercenaries, and no 1.06b item grants physical resistance. With
`monresist` its cap counts for monsters too; see the Stone Skin check below.

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module classic_checks list first, then run a tag in a locked slot.
A slot on another drive must be reached through a junction on the drive the config names, or the game exits at start-up.

## Monster and party rules (#12)

classic-rules parts `monresist`, `monelem`, `monplayers`, `noplayers`, `partyexp`, `lowexp`, `corpseexp`. Not run in game yet. Each
one is off when its word is in classic-rules-off.txt. A tester alone leaves `noplayers` out and types `/players 8`; that
raises the count, not the party. Levels, life and experience are the 1.06b cells only once the monster tables are ported.

| Check | Expected | With the part off |
| --- | --- | --- |
| Console: `classic-rules` | Every part says "on" | - |
| Fire on a Hell Burning Dead (fire resist 100) | A quarter of the damage; no "Immune to Fire" under the name | No damage, and the text |
| Weapon hit on a Hell Dark Shape (wraith, physical resist 80); the same with Stone Skin | 20% of the damage; 5%, never none | 20%; none at 100 or more |
| Fire on Andariel (fire resist -50) under a Lower Resist of more than 50 | 150% plus the curse's percent, so over 200% | 200% |
| Lower Resist on it | The full reduction counts from 100 | A fifth counts |
| Skeleton level in Normal, Nightmare, Hell | 2, 27, 52 (table port, no hook) | - |
| Hit by a monster with an elemental attack, after the table port | Elemental damage taken | None |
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
