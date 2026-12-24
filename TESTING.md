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


## Skill tables (#8)

Not run in game yet. merge/table_gate.py compares the damage of every skill and missile, and every mana cost, with 1.06b at
levels 1, 10 and 20 (merge/skill_damage.py). In game, look at the skill panel and one hit, without gear or masteries.

| Do | Expected |
| --- | --- |
| Fire Bolt, level 1 and 20 | 3-6 and 31-34 damage, 2.5 mana at both |
| Lightning, level 20 | 1-192 damage, 17.5 mana; faster cast rate changes nothing |
| Frozen Orb, level 1 and 20 | 32-35 and 146-149, no casting delay |
| Any skill panel | No "receives bonuses from", no casting delay; points in another skill change no number |
| Blizzard, Fire Wall, Meteor at level 20 | Cast twice at once; the Blizzard and the Fire Wall last longer than at level 1 |
| Hydra | More than six at once; Fire Mastery does not raise their damage |
| Fire Mastery, level 1 and 20 | +18% and +100% |
| Cold Mastery, level 1 and 20 (stat 335) | 23 and 85 |
| Lightning Mastery | No damage bonus. Its mana discount is not ported |
| Energy Shield, level 1 | 15% of the damage, 2 mana for a point |
| Inferno, held on one monster | Damage per second near the panel's: `LastCollide` is 1.06b's 0 |
| Fire, Cold, Ice, Exploding, Immolation and Freezing Arrow, Poison and Plague Javelin | Always hit; Magic Arrow can miss |
| Cold and Immolation Arrow | Half of the bow's damage |
| Exploding and Freezing Arrow, two monsters close together | In 1.06b the second one also takes the bow's damage; write down what D2R does |
| Charged Strike, level 1 and 20 | Three bolts at both, 2-4 and 40-42 |
| Decoy | The Amazon's own maximum life, no resistances |
| Valkyrie, level 2 | 20% more life and damage, 5% defense and attack rating; can be cast again at once |
| Raise Skeleton and Raise Skeletal Mage, level 5 | Five of each |
| Skeletons with Skeleton Mastery 1 | 7 more life, 2 more damage; mages keep their life |
| Iron Golem, level 1 and 2 | No thorns, then 150% |
| Revive, level 1, no Skeleton Mastery | Three times the life and 7, damage +102% |
| Prayer, level 1 | 2 life each pulse; Cleansing and Meditation do not heal |
| Resist auras, level 1 | 54%, and no higher maximum |
| Conviction, level 1 and 20 | Resistances -26 and -57 in the row; a percent of the resistance once #13 has its hook |
| Blessed Hammer with Concentration 1 | +60% damage; half as much again on undead, not on demons |
| Sword Mastery 1 and 20 | Swords only: +28% damage and attack rating, 2% critical hit; then +123%, +180%, 40% |
| Berserk, level 1 | +56% damage and attack rating |
| Whirlwind, level 1 | -50% damage |
| Monsters with missiles (Quill Rat, Skeleton Archer, Carver Shaman), all difficulties | They hurt: their missiles carry 1.06b's own damage |
