# Validation

| Check | Expected | Status |
| --- | --- | --- |
| tools/tests unit/integration tests | Modkit consumes the scaffold, layering works, no-op patch changes no gameplay | Passed, 2026-12-24, Windows |
| plugin/build.ps1 | Four x64 DLLs compile with the pinned SDK and toolkit; the C++ tests pass | Passed, 2026-12-24, toolkit 59af102, PluginSDK 0.4.0 |
| merge/tests, merge/table_gate.py | Every difference from 1.06b in a ported table is taken or has a reason | Passed, 2026-12-24 |
| classic-plugins-loaded | The three classic-* plugins load, `drcap on`, `classicmode on` | Passed, 2026-12-24 |
| classic-create-a, -b, -hardcore | The five classes, and a Hardcore Barbarian, save as Classic (version byte 1) | Passed, 2026-12-24 |

By hand, create screen: only the five classes and only "Classic" in the version list show; the same in legacy graphics (Toggle),
with no Expansion box. A character that somehow is another class is refused, and no save is written.
By hand, weapon table: a normal War Hammer shows 11 to 20 damage and a Hunter's Bow 2 to 7, with no level requirement.
`drcap` shows only on monsters: no 1.06b item grants physical resistance.

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module classic_checks list first, then run a tag in a locked slot.
A slot on another drive must be reached through a junction on the drive the config names, or the game exits at start-up.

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
