# Validation

| Check | Expected | Status |
| --- | --- | --- |
| tools/tests unit/integration tests | Modkit consumes the scaffold, layering works, no-op patch changes no gameplay | Passed, 2026-12-24, Windows |
| plugin/build.ps1 | Four x64 DLLs compile with the pinned SDK and toolkit; the C++ tests pass | Passed, 2026-12-24, toolkit 59af102, PluginSDK 0.4.0 |
| classic-plugins-loaded | The three classic-* DLLs log the mod name and scaffold-only status | Requires a configured, locked Windows test slot; not run |
| slot-savepath | Slot's own save folder used | Not run |

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module scaffold_checks list first, then run scaffold in a locked slot.
The plugin smoke check creates no characters. Future gameplay tests use the toolkit's character/setup rules.

## Loot filter

Without the game (plugin/build.ps1): loot_filter_test loads the shipped default filter on made-up Classic tables. Antidote and
Thawing Potions are hidden, a gem is coloured, a ring is untouched, version 100 rows do not count, an `elite` rule matches nothing.
The filter's own three test programs run with it.

In game, not run yet. Use a Classic character in a locked slot:

| Check | Expected |
| --- | --- |
| Loader log | `[loot-filter] Ready.` and `Ground model transform verified`; no `witness` or `mismatch` line except the light beams' |
| `/filter status` in chat, then in the console | `ON`, `classic-default.json`, `rules=2`, `hide=1`, `text=1` |
| Drop an Antidote Potion (yps) and a Thawing Potion (wms) | No label, no model, a click does not pick them up |
| Hold Ctrl | Both show and can be picked up |
| Drop a Ruby (gsr) and a Perfect Skull (skz) | Violet name, RGB 200, 120, 255 |
| Drop a Ring, a Cap and gold | Normal labels; gold is picked up by walking over it |
| `/filter off`, then `/filter on` | The potions show, then hide again |
| 30 or more drops on one screen, 10 minutes | No crash, no flicker |
