# 0003: The 1.06b ruleset

Status: accepted by the owner, 2026-12-24.

- **Baseline:** Diablo II 1.06b, pre-expansion: five classes, four acts, Diablo as the last boss. The local 1.06b rules
  are the standard, in single player and multiplayer alike.
- **Reference files:** 106b-baseline.json. The base archive d2data.mpq is Blizzard's later installer copy; it is not
  proven equal to the 2000 disc.
- **Game version:** D2R's native Classic mode with the expansion and Reign of the Warlock off.
- **Runtime:** D2RLoader 1.3.1-beta with D2R 3.4 data (build 95032). Do not move to loader 1.4: it rewrites saves one
  way.
- **Scope:** port only what players notice. A table difference alone is not a task.
- **Order of means:** tables, then loader services, then native hooks.

Decisions:

| Topic | Decision |
| --- | --- |
| Stash | D2R Classic's own: a 6x4 personal stash, no shared stash |
| Horadric Cube | Exact recipes only. 1.06b's matcher, which also destroys extra items, is not reproduced |
| `/players` | Off |
| Crashes, item duplication, corrupt saves | Not reproduced |
| Loot filter | The Project Resurrected loot filter as a prebuilt binary; credits and licence in NOTICE.md |
| Two-handed weapons, and enhanced damage on armour | As in 1.06b: the percentage raises only the one-hand damage, and armour adds one point |
| Mercenaries | As in 1.06b: they lose the levels gained in a game when you leave it |
| Multiple Shots with Lightning Enchanted | As in 1.06b: the bolts are multiplied too |
| Gambling window | D2R's: new items each time, with the refresh button |
| Unique rings and amulets | Random among all, not in 1.06b's fixed order |
| Radius in the skill texts | The radius the skill really reaches, not 1.06b's smaller number |
| Sibling mods | Hook sites may be reused from Resurrected 09; its values are 1.09d's and may not |
