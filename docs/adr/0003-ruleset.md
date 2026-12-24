# 0003: The 1.06b ruleset

Status: accepted by the owner, 2026-12-24.

- **Baseline:** Diablo II 1.06b, pre-expansion: five classes, four acts, Diablo as the last boss. The local 1.06b rules are
  the standard, in single player and multiplayer alike.
- **Reference files:** 106b-baseline.json. The base archive d2data.mpq is Blizzard's later installer copy; it is not proven
  equal to the 2000 disc.
- **Game version:** D2R's native Classic mode with the expansion and Reign of the Warlock off.
- **Runtime:** D2RLoader 1.3.1-beta with D2R 3.4 data (build 95032). Do not move to loader 1.4: it rewrites saves one way.
- **Scope:** port only what players notice. A table difference alone is not a task.
- **Order of means:** tables, then loader services, then native hooks.

Decisions:

| Topic | Decision |
| --- | --- |
| Stash | No work for now: D2R Classic's 6x4 personal stash, no shared stash |
| Horadric Cube | Exact recipes only. 1.06b's matcher, which also destroys extra items, is not reproduced |
| `/players` | Off |
| Crashes, item duplication, corrupt saves | Not reproduced |
| Loot filter | Reuse the project's modified PyreFly filter, by permission, with credit to PyreFly and Lukaszpg |
| Sibling mods | Hook sites may be reused from Resurrected 09; its values are 1.09d's and may not |
