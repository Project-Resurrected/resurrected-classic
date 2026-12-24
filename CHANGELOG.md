# Changelog

## Unreleased

- Initial development scaffold; no gameplay changes.
- Baseline fixed: Diablo II 1.06b. Plugins renamed to classic-* and loaded from the mod's own folder.
- Weapon damage and reach from 1.06b. Base items have no level requirement.
- Monsters are never immune, gain full life for each extra player, and party experience is split by level across the area.
  Revived monsters keep that life, and a kill by a dead player gives no experience. Experience lost at death stays lost,
  and `/players` does nothing.
- Monster poison has 1.06b's strength and length. Minions of uniques get no extra levels or experience.
- Negative resists have no floor, and below level 25 monsters 10 levels above give 5% experience instead of 2%.
- New characters are Classic characters of the five classes only, in both graphics modes.
- Physical resistance caps at 95 percent, as in 1.06b.
