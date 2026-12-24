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
| Prismatic amulet | 15 to 24 to all resistances, required level 20 |
| Arcanna's Sign, then a second Arcanna item | Required level 15, +15 mana, 20% mana regeneration; no set bonus until all four are worn |
| Complete Sigon set | 12-24 fire damage, attacker takes 12, damage reduced by 7. Nothing with five pieces |
| 100 magic items from one act | None has an affix 1.06b lacks: Maiden's, Valkyrie's, of Equilibrium, of the Wraith |
| Save, leave and load with those items | Every name and number stays |

The affix level (item level + 2), four to six affixes on rares, the fixed order of unique rings and the durability of
unique and set items need the hooks of #14.
