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

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module classic_checks list first, then run a tag in a locked slot.
A slot on another drive must be reached through a junction on the drive the config names, or the game exits at start-up.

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
| Prismatic amulet | Fire, lightning, cold and poison resistance roll separately, 15 to 24 each (1.06b never rolls the listed 25); one "All Resistances" line only when the four are equal. Required level 20 |
| An item with a fixed value to all resistances | Still one "All Resistances" line |
| Stoutnail | `basedamage on` in the plugin status. Its enhanced damage works from 6-7, a normal Spiked Club's from 5-6; the tooltip damage follows |
| Weapons with enhanced damage: magic, unique, set, superior, from the cube | Each one point above its base type before the percentage, a two-handed weapon and a bow too |
| Superior throwing weapon with enhanced damage | The percentage and the point raise its melee damage; its throw damage is the base type's |
| Great Sword, two-handed, with 100% enhanced damage | 52 to 86. 1.06b does 39 to 62 (docs/deviations.md, the owner decides) |
| Gull, a weapon of Craftsmanship | Plain + to damage gives no extra point: Gull works from the dagger's 1-4 |
| Hand Axe with 10-15% enhanced damage | Shows the percentage, not "+1 to maximum damage" |
| Save, leave and load twice with those weapons | The damage stays the same, not a point more or less |
| Arcanna's Sign, then a second Arcanna item | Required level 15, +15 mana, 20% mana regeneration; no set bonus until all four are worn |
| Complete Sigon set | 12-24 fire damage, attacker takes 12, damage reduced by 7. Nothing with five pieces |
| 100 magic items from one act | None has an affix 1.06b lacks: Maiden's, Valkyrie's, of Equilibrium, of the Wraith |
| Save, leave and load with those items | Every name and number stays |

The affix level (item level + 2), four to six affixes on rares, the fixed order of unique rings and the durability of
unique and set items need the hooks of #14.
