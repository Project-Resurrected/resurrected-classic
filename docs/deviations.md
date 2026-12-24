# Deviations

Player-visible differences from 1.06b that this mod keeps on purpose. Until the ruleset is ported (docs/roadmap.md), the mod
still plays like D2R's Classic mode; what is not ported yet is not a deviation and is not listed here.

| Feature | 1.06b | Here | Reason |
| --- | --- | --- | --- |
| Horadric Cube | Accepts extra items and destroys them | Exact recipes only | Owner decision: it can eat a player's items |
| Which unique ring or amulet drops | In table order: Nagelring, Manald Heal, Stone of Jordan; Nokozan Relic, Eye of Etlich, Mahim-Oak Curio. One that a player in the game carries counts as dropped | D2R's roll by rarity among all of them. If the one it picks has already dropped in the game, the item becomes rare | Players could carry the first two and force a Stone of Jordan; open question for the owner (#14) |
| Exceptional item 3 or more levels above the monster, from the act's own list (1 drop in 20) | It stays at 3 levels, above that nothing drops | A random item of its type that the monster is high enough for, as from the monster's own lists | The drop code does not know which list an item came from |
| Find Item | Only the monster's own lists | Also the act's list, 1 time in 20 | One treasure class holds both |
| Corpse, crate or stash whose list gives the item 1.06b does not have (1 time in 26 to 30) | Stays closed and can be tried again | Opens empty | D2R opens it whatever falls |
