# Changelog

## Unreleased

- Development scaffold.
- Baseline fixed: Diablo II 1.06b. Plugins renamed to classic-* and loaded from the mod's own folder.
- Weapon damage and reach from 1.06b. Normal base items have no level requirement.
- New characters are Classic characters of the five classes only, in both graphics modes, and cannot be converted to the expansion.
- Physical resistance caps at 95 percent, as in 1.06b, for players and monsters.
- Nightmare and Hell monsters have 1.06b's full life, defence, attack rating, damage and experience: D2R halves their life and
  lowers the rest in Classic games.
- Monsters are never immune, gain full life for each extra player, and party experience is split by level across the area.
  Revived monsters keep that life, and a kill by a dead player gives no experience. Experience lost at death stays lost,
  and `/players` does nothing.
- Monster poison has 1.06b's strength and length. Minions of uniques get no extra levels or experience.
- Negative resists have no floor, and below level 25 monsters 10 levels above give 5% experience instead of 2%.
- World rules from 1.06b: mercenaries level only with you, the cow level closes for good, town portals work outside a
  party, Atma does not heal, Akara offers no reset.
- Loot filter by PyreFly and Lukaszpg, for Classic items: colours gems and skulls, hides nothing by default.
- Item bases, gems, potions, vendor stock, gamble odds and Horadric Cube recipes from 1.06b. Exceptional items need level 25.
- 1.06b combat rules: full speed bonuses, attack rating, dual wield, block, crushing blow, open wounds, Cold Mastery,
  Conviction, Whirlwind's attack rate, the block animation, and Energy Shield and Bone Armor after resistances.
- Jab strikes twice, and Jab, Impale, Double Swing, Frenzy, Lightning, Chain Lightning and Leap Attack keep 1.06b's frames.
- Monsters, champions, uniques, act bosses, their drops, experience above level 75 and mercenaries from 1.06b.
- Magic, rare, superior, unique and set item mods from 1.06b: its own affix pool with equal odds, no level requirement on
  unique items, and set bonuses only for the complete set.
- All resistances rolls each of the four separately, and enhanced damage also raises the weapon's own minimum and maximum
  damage by one, as in 1.06b. It no longer raises throw damage.
- Enhanced damage on a two-handed weapon raises only its one-hand damage, as in 1.06b: a Great Sword with 100% does 39 to 62
  instead of 52 to 86 (D2R's 50 to 84 plus the extra point). On armor and as Vidala's set bonus the percentage no longer raises
  the attack.
- Vendors, prices and the gamble window from 1.06b: vendors pay a quarter of the price, a gamble costs the same at any level.
- Skills and missiles from 1.06b: damage, mana, masteries and auras; no synergies, no casting delays. Lightning Mastery makes the skills of its tab cheaper.
- Item quality, magic find, affixes, rares, sockets, set and unique level gates, exceptional upgrades and the drop chance per
  extra player follow 1.06b.
- Monsters think as in 1.06b, one off switch (`ai-*`) per kind; their numbers are the cells of docs/ai-cells.md.
- Chests, barrels, corpses and other objects drop one item of 1.06b's lists at a time, and their gold ignores gold find.
- Unique and set items cost what 1.06b asks for them at average rolls. An item with gems costs twice its base price plus a
  tenth of each gem, a low-quality item a quarter.
- Monster thinks read 1.06b's numbers, bosses cast at 1.06b's skill levels, and only monsters with a shield, Diablo and the first Doom Knight block.
- Monster hits, champions, enchanted uniques, their explosions, hit recovery, usable corpses and the deaths around a slain act boss follow 1.06b.
- The bolts of cantors, vampires, Mephisto and Doom Knights grow with the monster's level.
- Freezing Arrow's blast carries the bow's damage, and Multiple Shots bosses fire 3 or 5 missiles, Lightning Enchanted bolts included. Fist of the Heavens can be cast without a target. Skeletal mages' missiles and the skeletons' speed follow 1.06b.
- Blasts, curses, auras and chain skills reach as far as in 1.06b, about 1.7 times as far as before, and the skill panels show it. A dying Fire Golem explodes again.
- Leap Attack hits only its target. Howl's panel shows the radius it really has.
- Skill tooltips say what the skills do here: arrows and javelins that always hit, the real mana of Double Swing, Frenzy and Prayer,
  the damage taken under Decrepify and Berserk, and no promises the build does not keep, in every language.
- Auras pulse every 3 seconds instead of 2, Holy Fire, Holy Shock and Sanctuary with them, and their effects last 8 seconds from the
  last pulse. Prayer costs mana only for a pulse that
  heals, and once instead of twice. Sanctuary is free.
- Player notes, and one command that builds a release candidate archive.
- Lightning Mastery's lower mana cost is now charged, not only shown. A part whose code the loader has replaced reports "failed" instead of "on".
