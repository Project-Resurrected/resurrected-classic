# Changelog

Player-facing changes, newest first. The first section lists what differs from Diablo II: Resurrected; what still
differs from 1.06b is in the [known differences](docs/deviations.md).

### 0.1.0-alpha (2026-12-25)

#### Characters

- New characters are Classic characters of the five original classes, in both graphics modes, and cannot be converted to
  the expansion. Akara offers no reset.
- Faster attack, cast, block and hit recovery count in full. Attack rating, two-weapon fighting, blocking, crushing blow
  and open wounds follow 1.06b.
- A blocked hit no longer interrupts you, except a hard missile. A physical hit for more than a
  twelfth of your life does.
- Experience lost at death stays lost. Party experience is split by level across the whole area.
- Below level 25, monsters 10 levels above you give 5% of their experience instead of 2%.
- Critical hits, masteries and undead damage multiply each other in melee. Damage reduction comes off after resistance,
  item effects such as knockback need a melee hit, and stun resistance works as in 1.06b.
- Without speed bonuses you walk an eighth slower and run a little faster than in D2R, and Whirlwind moves at your
  walking speed.

#### Skills

- Damage, mana, masteries and auras of 1.06b, without synergies or casting delays.
- Jab strikes twice. Jab, Impale, Double Swing, Frenzy, Lightning, Chain Lightning and Leap Attack have 1.06b's timing.
- Charge and Leap are slower: Charge moves a third faster than you run, not two and a half times as fast.
- Lightning Mastery makes the skills of its tab cheaper.
- Auras pulse every 3 seconds, and their effect lasts 8 seconds after the last pulse. Prayer costs mana only when it
  heals. Sanctuary is free.
- Blasts, curses, auras and chain skills reach about 1.7 times as far. Skill texts show the real reach.
- Leap Attack hits only its target. Freezing Arrow's blast carries the bow's damage. Fist of the Heavens can be cast
  without a target.
- Energy Shield and Bone Armor work after your resistances. Cold Mastery and Conviction follow 1.06b.
- Summons keep 1.06b's level and defence, and raised skeletons walk at its speed.
- Skill texts say what the skills do in this mod, in every language.

#### Items

- Weapon and armour bases, gems, potions and throwing weapons of 1.06b. Normal items ask for no level, exceptional ones
  for level 25.
- Magic, rare, superior, unique and set items have 1.06b's properties. Unique items ask for no level, and a set gives
  its bonus only when complete.
- Enhanced damage on a two-handed weapon raises only its one-hand damage: a Great Sword with 100% does 39 to 62 instead
  of 50 to 84. On armour it adds one point of damage. It no longer raises throw damage.
- Speed bonuses are named in 1.06b's words, such as "Fastest Cast Rate", instead of a number. The bonus is the same.
- "All Resistances" rolls each of the four resistances separately.
- The Horadric Cube knows 1.06b's recipes and refuses a recipe when anything else lies in it.

#### Drops and vendors

- Item quality, magic find, sockets and the drops of monsters, chests and barrels follow 1.06b. Magic find counts in
  full.
- Act bosses give their extra item, and throwing items drop.
- Vendors have 1.06b's stock and pay a quarter of the price. Gambling costs the same at any level.
- Unique and set items cost what 1.06b asks for them at average rolls.
- The stash holds 50,000 gold, and 50,000 more for every ten levels. Gold you already have above that stays.

#### Monsters

- Nightmare and Hell monsters have 1.06b's full life, defence, attack rating, damage and experience.
- No monster is immune. Lowered resistances have no floor, and physical damage reduction stops at 95% for everyone.
- Each extra player adds a monster's full life and a better chance of a drop. `/players` does nothing.
- Monsters move, choose their attacks and cast as in 1.06b.
- Champions, uniques, their explosions and the deaths around a slain act boss follow 1.06b. Multiple Shots multiplies
  Lightning Enchanted's bolts too.
- Unique monsters have 1.06b's modifiers and minions.
- Minions of uniques get no extra levels or experience. Monster poison has 1.06b's strength and length.

#### Mercenaries and world

- Mercenaries level only with you and lose those levels when you leave the game.
- Dungeons have 1.06b's sizes.
- The cow level closes for good once you have killed the Cow King. Town portals work outside a party. Atma does not
  heal.

#### Comforts

- The Project Resurrected loot filter colours gems and skulls and hides nothing by default. A second filter, Classic
  Highlights, marks unique and set items and perfect gems.
- **Esc > Loot Filter** opens its settings, the same page as in PD2 Resurrected: the profile, minimap icons, light beams,
  light glows, drop sounds, 3D drop audio, labels at game start, Ctrl for hidden items, and auto-reload.
