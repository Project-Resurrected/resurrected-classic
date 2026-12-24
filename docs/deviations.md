# Deviations

Player-visible differences from 1.06b that this mod keeps on purpose. Until the ruleset is ported (docs/roadmap.md), the mod
still plays like D2R's Classic mode; what is not ported yet is not a deviation and is not listed here.

| Feature | 1.06b | Here | Reason |
| --- | --- | --- | --- |
| Horadric Cube | Accepts extra items and destroys them | Exact recipes only | Owner decision: it can eat a player's items |
| Corpulents (monster AI) | Pick a corpse in reach at random | Pick the nearest | D2R's corpse search; both walk to one corpse |
| Oblivion Knight (monster AI) | Shields the last ally its search finds | Shields the nearest | D2R's own think, which is 1.06b's otherwise |
| Fallen (monster AI) | Run from a death within 20 east or west, 40 north or south | Within 20 all round | 1.06b halves the distance on one axis and quarters it on the other: reads as a slip. Question for the owner on #17 |
| Pets without an owner (monster AI) | Stand still | Go to the last owner | D2R's code; seen only as the owner leaves |
| Izual, Corrupt Archers, fire towers (monster AI) | Fixed waits of 48, a run of 9 and shots every 32 frames | Within 10 frames or a tile or two of that | D2R's own thinks with 1.06b's numbers; no patch for a difference nobody sees |
| Baboons, Gloams, the Arcane Sanctuary's elemental beasts, crow nests, mummy sarcophagi (monster AI) | 1.06b's own thinks | D2R's | Resurrected 09's owner kept D2R's; a question for the owner on #17 |
