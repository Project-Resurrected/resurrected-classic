# Deviations

Player-visible differences from 1.06b that this mod keeps on purpose. Until the ruleset is ported (docs/roadmap.md), the mod
still plays like D2R's Classic mode; what is not ported yet is not a deviation and is not listed here.

| Feature | 1.06b | Here | Reason |
| --- | --- | --- | --- |
| Horadric Cube | Accepts extra items and destroys them | Exact recipes only | Owner decision: it can eat a player's items |
| Cube: Garnet Ring | Needs 4 or more Exploding Potions, counted over their stacks | One stack of exactly 4 | Exact recipes: D2R uses a stack up whole, and a recipe cannot add stacks together |
| Cube: Antidote Potion | Needs 1 or more Rancid Gas Potions | A stack of exactly 1 | Exact recipes: D2R uses a stack up whole |
| Cube: shield of Spikes, sword of the Leech | Also accept a rare, set or unique shield or sword | Magic ones only | Exact recipes: a better item is not used up by mistake |
| Throwing potions on the ground | One at a time | A stack of 1 to 9 | D2R rolls the amount in code; the table sets only the smallest |
| Gamble window | Keeps its items until you leave town | New items each time it is opened | D2R ties the items to the open trade; keeping them needs a larger hook |
| Price of magic properties | From each property and skill by 1.06b's formula, plus 100 gold when you buy | D2R's formula. A skill of the last tier at +3 adds about 322,000, in 1.06b about 131,000 | Another formula for each property and skill; what a vendor pays is capped at 25,000 |
| Price of an item with gems | Twice the base price plus a tenth of each gem, whatever the gems do | The base price, a tenth of each gem, and D2R's price for the gems' properties | D2R adds the properties in many places before it looks at the gems |
