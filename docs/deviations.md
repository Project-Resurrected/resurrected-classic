# Deviations

Player-visible differences from 1.06b that this mod keeps on purpose. Until the ruleset is ported (docs/roadmap.md), the mod
still plays like D2R's Classic mode; what is not ported yet is not a deviation and is not listed here.

| Feature | 1.06b | Here | Reason |
| --- | --- | --- | --- |
| Horadric Cube | Accepts extra items and destroys them | Exact recipes only | Owner decision: it can eat a player's items |
| Corpulents (monster AI) | Pick a corpse in reach at random | Pick the nearest | D2R's corpse search; both walk to one corpse |
| Oblivion Knight (monster AI) | Shields the last ally its search finds | Shields the nearest | D2R's own think, which is 1.06b's otherwise |
| Pets without an owner (monster AI) | Stand still | Go to the last owner | D2R's code; seen only as the owner leaves |
| Izual, fire towers (monster AI) | Fixed waits of 48 and shots every 32 frames | Within 10 frames of that | D2R's own thinks with 1.06b's numbers; no patch for a difference nobody sees |
| Baboons (monster AI) | A hurt one runs for 1 to 5 moves, and always claws with its first attack when cornered | 2 to 6 moves, and either attack | D2R's own think with 1.06b's numbers; one move more is not seen |
| Mummy sarcophagi (monster AI) | Look for a target every 20 frames | Every 25 | D2R's own think; the mummies come at 1.06b's pace of 125 frames |
| Crow nests (monster AI) | Look for a target every 20 frames | Every 25, or 20 to 29 when no bird can come out | D2R's own think; the birds come at 1.06b's pace of 100 frames |
