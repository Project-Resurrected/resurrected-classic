# Deviations

Player-visible differences from 1.06b that this mod keeps on purpose. Until the ruleset is ported (docs/roadmap.md), the mod
still plays like D2R's Classic mode; what is not ported yet is not a deviation and is not listed here.

| Feature | 1.06b | Here | Reason |
| --- | --- | --- | --- |
| Horadric Cube | Accepts extra items and destroys them | Exact recipes only | Owner decision: it can eat a player's items |
| Thorns and Iron Golem against players | Return a smaller share than against monsters | The same share | D2R has one number for both |
| Blessed Hammer | Takes the caster's whole damage bonus, Might and Fanaticism too (D2Game 0x6fccfb40) | Only Concentration's | D2R's hit function reads that one aura |
| Fend | Strikes every monster in reach | At most 12 | D2R's own limit; more do not fit around a player |
| Mace Mastery | Scepters, wands, clubs, hammers and maces (D2Common 0x6fe01b14) | Staves too | D2R's item type for blunt weapons includes them, and other rules use the same type |
