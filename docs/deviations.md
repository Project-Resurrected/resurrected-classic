# Deviations

Player-visible differences from 1.06b that this mod keeps on purpose. Until the ruleset is ported (docs/roadmap.md), the mod
still plays like D2R's Classic mode; what is not ported yet is not a deviation and is not listed here.

| Feature | 1.06b | Here | Reason |
| --- | --- | --- | --- |
| Horadric Cube | Accepts extra items and destroys them | Exact recipes only | Owner decision: it can eat a player's items |
| Experience for each extra player | Two thirds of the monster's, exact | The nearest whole percent (67, 133, 200, ...) | D2R's table holds whole percents; the total is within 0.2% |
| Physical resist of the Itchies class (swarms) | Caps at 99 percent | Caps at 95 percent, like every monster | Needs a hook of its own; only a swarm with a bonus such as Stone Skin goes past 95 |
| A minion kills while its owner is dead | The dead owner gets a share on top of the living members' | D2R's split: nothing for the owner beside two or more living members in the area, all of it beside one | Paying a dead player looks like an oversight |
| Mercenary hire level | The level is a sum of random traits, so the middle of the range is likelier | Same range, every level equally likely | The hire list has one draw per hireling |
| Town portal after hostility | No wait found | Portals stay shut for 5 seconds after a hostility change | D2R's player-kill protection |
| Loot filter | None | A filter colours the names of gems and skulls and hides nothing unless the player adds a rule; `/filter off` turns it off | Owner decision (ADR 0003): a convenience, drops do not change |
