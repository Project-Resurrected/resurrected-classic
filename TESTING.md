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


## Skill hooks (#29)

Not run in game yet. Each line names the part's off word in classic-rules-off.txt.

| Do | Expected |
| --- | --- |
| `ltngmastery`: Lightning Mastery 1 and 20, look at Nova level 1 (15 mana) and cast it | The panel shows 13 and 6, and the cast takes the same; Fire Ball does not change. 1.06b's own panel showed 12 and 5 while it charged 13 and 6 (D2Client 0x6fbb4ac0 rounds down after the shift); ours shows the real charge |
| `monsterbolts`: a cantor's lightning in Normal and Hell (monster level 22 and 72) | 23-26 and 73-76 damage before resistances |
| `monsterbolts`: Mephisto's ice bolt in Normal and Hell (level 26 and 76) | 87-93 and 237-243 cold damage, and 28-29 and 78-79 physical |
| `monsterbolts`: a Doom Knight's fire bolt in Normal and Hell (level 27 and 77) | 57-63 and 157-163 |
| `mercmaiden`: a mercenary cursed by an Oblivion Knight's Iron Maiden hits | The mercenary takes back 200% to 250% of the damage dealt, the player a tenth of that |
| `freezearrow`: Freezing Arrow into a close group | Everyone in the blast takes the bow's damage and the cold, the struck monster once; Exploding Arrow gives the bow's damage only to the struck one |
| `multishot`: several Multiple Shots bosses that shoot | Some always fire 3 missiles, the others always 5; every missile that hits is visible |
| A boss with Multiple Shots and Lightning Enchanted, hit it | Its charged bolts are multiplied too, and all of them are visible |
| Fist of the Heavens on empty ground | The cast plays, nothing falls and no mana is taken. If the mana globe dips when the client predicts the cost, it must be back at once |
| Skeletal mages with Skeleton Mastery 0 and 10 | Their missiles have level 1 and 11 |
| Raise Skeleton, walk away | The skeletons keep up like the mages (speed 6) once 1.06b's monster speeds are in; without the port they crawl at 3 |
| `ltngmastery`: the same with less mana than Nova's full cost | It cannot be cast: 1.06b asks for the full cost |

## Area radii (#29)

Not run in game yet. 1.06b reaches 1.73 times the radius in its tables (D2Common 0x6fdd498e), D2R the radius itself, so ours
are larger. A yard is 1.5 subtiles, and a floor tile is 5. Measure from the centre to the monster's position. 1.06b's own
panels print the smaller table radius; ours print what the skill reaches, so a longer radius than in 1.06b's panel is right.

| Do | Expected |
| --- | --- |
| Fire Ball and Exploding Arrow into a loose group | Hits to 5 subtiles from the blast, 3 before; Fire Ball's panel says 3.3 yards (1.06b's radius is 2) |
| Freezing Arrow | 9 subtiles, panel 6 yards (1.06b's radius is 3.3) |
| Immolation Arrow, the blast; the fire on the ground is as before | 5 subtiles |
| Glacial Spike | 7 subtiles, panel 4.6 yards |
| Meteor, level 1 | 10 subtiles, panel 6.6 yards |
| Static Field, level 1 and 5 | 9 and 16 subtiles, panel 6 and 10.6 yards |
| Thunder Storm, Chain Lightning, Lightning Strike, Lightning Fury | Find targets up to 26, 14, 17 and 26 subtiles away |
| Corpse Explosion, level 1 and 20 | 7 and 23 subtiles, panel 4.6 and 15.6 yards |
| Amplify Damage, level 1; Iron Maiden | 5 and 12 subtiles, panel 3.3 and 8 yards |
| Might and the other party auras, level 1 and 20 | Panel 12.6 and 56.6 yards. Level 1: on at 18 subtiles, off at 21. Level 20: on at 40 subtiles; both games search only the caster's room and its neighbours, so the last part of the 85 may be out of reach |
| Holy Fire and Holy Freeze, level 1; Holy Shock and Sanctuary, level 1 | 10 subtiles, panel 6.6 yards; 9 subtiles, panel 6 yards |
| Fist of the Heavens | Holy bolts seek undead up to 35 subtiles from the target |
| Leap, level 1 | Knocks back to 7 subtiles from the landing |
| Leap Attack into a group | Only the target takes damage and is knocked back; no ring runs out from the landing. The panel has no radius line and says "leaps and attacks target enemy" |
| Howl, level 1 and 20 | Reaches about 7 and 8 subtiles, panel 4.6 and 5.3 yards |
| Battle Cry, War Cry; Shout, Battle Orders and Battle Command | About 7, 10 and 26 subtiles, panel 4.6, 6.6 and 17.3 yards. The reach is as before, only the panel changed |
| Grim Ward, level 1 | Monsters closer than 4 subtiles flee, panel 2.6 yards |
| Oil, Explosive and Fulminating Potion | 3, 5 and 10 subtiles |
| A Fire Golem dies | 100 physical and 100 fire damage, so 200 without resistances, to monsters up to 10 subtiles away; the first skill port left it without a blast |
| Vampire fireball beside the player or a pet | Only the one it strikes takes damage; Desert Mage fireballs reach 3 subtiles, vampire meteors 9 at level 1 |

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
| Lightning Mastery | No damage bonus; the discount is in "Skill hooks (#29)" |
| Energy Shield, level 1 | 15% of the damage, 2 mana for a point |
| Inferno, held on one monster | Damage per second near the panel's: `LastCollide` is 1.06b's 0 |
| Fire, Cold, Ice, Exploding, Immolation and Freezing Arrow, Poison and Plague Javelin | Always hit; Magic Arrow can miss |
| Cold and Immolation Arrow | Half of the bow's damage |
| Exploding and Freezing Arrow, two monsters close together | In 1.06b the second one also takes the bow's damage; write down what D2R does |
| Charged Strike, level 1 and 20 | Three bolts at both, 2-4 and 40-42 |
| Decoy | The Amazon's own maximum life, no resistances |
| Valkyrie, level 2 | 20% more life and damage, 5% defense and attack rating; can be cast again at once |
| Iron Maiden from an Oblivion Knight on the player, level 1 to 3 | 20%, 22% and 25% of the player's hit; monsters cursed by a Necromancer 200%, 225% and 250% |
| Telekinesis and Blessed Hammer panels | "Magic Damage" and plain "Damage" |
| Poison Javelin and Plague Javelin, level 1 and 20 | 9-14 and 98-103 poison damage over 3 seconds |
| Poison Dagger, level 1 and 20 | 7-15 over 4 seconds and 168-217 over 23 |
| Poison Explosion, level 1 and 20 | 25-50 over 4 seconds and 120-240 over 19 |
| Poison Nova, level 1 and 20 | 50-75 over 8 seconds and 145-217 over 23 |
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
| Exploding Arrow | The blast reaches as far as Fire Ball's; Freezing Arrow's reaches farther |
| Lightning spire, trap that casts Nova | 1-20 lightning damage at level 1, 7 more a level |
| Vampire's meteor | The fire it leaves does Meteor's fire damage, 14-18 and 6 a level at a quarter point |
| Megademon's breath | A Fetish Shaman's, 2-4 and 2 a level; the levels 2, 3, 4 come with #11 |
| Countess's fire wall | The sides burn 3.6 seconds, the middle 40 |
| Claw viper's charge | Double damage at level 1 and 25% more a level (levels 1 to 5 come with #11), at charge speed |
| Monsters with missiles (Quill Rat, Skeleton Archer, Carver Shaman), all difficulties | They hurt: their missiles carry 1.06b's own damage |
