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
| Radius in the skill panels | Two thirds of the table radius in yards (D2Client 0x6fbb71e0), less than the skill reaches | What the skill reaches | The panel should not understate the area; 1.06b's search reaches 1.73 times its radius |
| Areas inside one room | When a box of the plain radius lies wholly inside the caster's room, only that room is searched, so an area with radius 15 stops at the room's edge, 19 to 20 subtiles away, instead of 25. If the box touches a border, all neighbours are searched (D2Common 0x6fdd46f0) | The full circle | D2R picks rooms with the full radius |
| Corpse Explosion, levels where the radius is odd | Two blasts a step apart, half physical and half fire (D2Game 0x6fd41730) | Two blasts of about the middle radius | D2R halves one cell |
| Taunt without a target | Finds the nearest monster up to 34 subtiles away (D2Game 0x6fd44020) | Up to 20 | Fixed number in D2R's code |
| Fetish Shaman's aura | Reaches 21 to 35 subtiles at levels 1 to 5 (D2Game 0x6fd3f770) | 24 to 32 | D2R's code adds 2 a level |
| Second target of Double Swing, Frenzy and Leap Attack | Within 5 subtiles, whatever the weapon (D2Game 0x6fd3a040) | In melee reach and within 4 subtiles plus the weapon's reach | D2R's code asks for both; the difference is about a subtile |
| Charge, next target when the first is gone | In melee reach and within 5 subtiles (D2Game 0x6fd4af20) | In melee reach and within 3 | One register holds the radius and the target filter in D2R's code (0x5622c0); melee reach is nearly the same limit |
