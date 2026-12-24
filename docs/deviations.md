# Deviations

Player-visible differences from 1.06b that this mod keeps on purpose. Until the ruleset is ported (docs/roadmap.md), the mod
still plays like D2R's Classic mode; what is not ported yet is not a deviation and is not listed here.

| Feature | 1.06b | Here | Reason |
| --- | --- | --- | --- |
| Horadric Cube | Accepts extra items and destroys them | Exact recipes only | Owner decision: it can eat a player's items |
| Andariel, Duriel, Mephisto, Diablo, Izual, Hephasto | Exact life, defence, attack rating, experience | Up to 1.1% off, life up to 0.3% | Some values are over 32,767, the most a D2R monster cell holds; theirs are whole percents of another table |
| Enchanted uniques' missiles with damage of their own | The missile's damage is added once more as the element, for Spectral Hit a random one | Only the shooter's damage is | Few uniques shoot one; it needs a hook on every missile hit |
| Hit recovery during Concentrate and Smite | A hard hit interrupts them (D2Game 0x6fced6d0) | It never does | D2R asks the skill's `interrupt` cell, which is 0 for both; 1.06b has the same cell but asks only for the kind of move |
| Claw viper cold | On its charge only | On its bite | D2R gives the charge the bite's element |
| Act 4 bosses' extra item (Izual, Diablo) | Always magic | Rare one time in eight | #14's hook takes every elite class in Act 4 alike |
| Blood Raven's extra item | Magic while her quest is open, superior on later kills | Always magic | #14's hook makes every item of a unique's class magic |
| Drops of the Preserved Dead in Act 3 (sewers, dungeon) | Act 3's | Act 2's, where they live too | A D2R monster has one treasure class for a difficulty; every other kind lives in one act |
| Mercenary stats | Life, defence, weapon and skill drawn apart | They rise together with the level, between the same ends | D2R has one gain per level |
| Mercenary cost | A sum of the traits | Right in the middle of the range; 40% high for the cheapest rogue, 12% low for the dearest | D2R adds 15% a level |
| Mercenary kinds | One rogue in three has no skill; half of the iron wolves cast faster | Every rogue has an arrow, no fast casters; a rogue's arrow is level 1 in Normal, not 0 | D2R's list has a fixed kind per number, and no skill level 0 |
| Iron wolf spells | The monster versions (Prime Bolt, Prime Spike and so on) | The player spells D2R gives them, at 1.06b's levels | D2R's mercenary code is built on them |
