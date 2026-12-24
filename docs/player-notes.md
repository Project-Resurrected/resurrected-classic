# Resurrected Classic: player notes

Resurrected Classic plays Diablo II as it was at version **1.06b**, before the expansion, inside Diablo II: Resurrected. You get
five classes, four acts and Diablo as the last boss, with D2R's graphics and comforts.

It is not released yet. These notes describe the build that a release would be made from.

## What you need

- Your own copy of Diablo II: Resurrected 3.4 (build 95032) or 3.3 (build 93847).
- [D2RLoader](https://d2rloader.net/) 1.3.1-beta. Do not use 1.4: it changes save files, and this mod is built for 1.3.1.
- Never play it on Battle.net. A modified game can cost you your account.

## Install

1. Close the game. Unpack the archive into `<D2R folder>\mods\`, so that
   `mods\ResurrectedClassic\ResurrectedClassic.mpq\modinfo.json` exists. To update, delete `mods\ResurrectedClassic` first, after
   saving your own loot filter from `d2rloader\config\filter\` if you made one.
2. Make `ResurrectedClassic` the default mod in D2RLoader's settings, then start `D2RLoader.exe`.
3. Make a new character. Characters are kept apart from your normal ones, in
   `Saved Games\Diablo II Resurrected\mods\ResurrectedClassic\`. Do not copy other characters into it.

## What is different from today's Diablo II: Resurrected

**Characters**
- Amazon, Barbarian, Necromancer, Paladin and Sorceress only. No expansion, no Act V, no runes, charms or jewels.
- Skills have 1.06b's numbers. There are no synergies and no casting delays, and nothing resets your points: Akara does not offer it.
- Attack, cast, block and hit recovery speed on items count in full, without diminishing returns.
- Experience you lose by dying is gone, also when you pick up your corpse.
- Mercenaries gain a level only when you do. **A mercenary loses the levels it gained when you leave the game**, and is back at the
  level it was hired at. That is 1.06b's rule, not a fault. You also lose it when it dies, when you die and when you
  change act, and it carries no items.

**Monsters**
- No monster is immune to anything. Resistances you lower can go below zero without a limit.
- Each player in the game adds the full life of the monster once more, and a better chance that something drops. `/players` does nothing.
- Physical damage reduction stops at 95%.
- Monsters move and choose their attacks as in 1.06b.
- No Terror Zones, Heralds or Ubers. The cow level closes for good once you have killed the Cow King in that difficulty.

**Items**
- Magic find counts in full, for unique items too. Elites drop magic items and, in Act IV, some rare ones.
- Unique and set items have 1.06b's stats, a set gives its bonus only when complete, and a unique item asks for no level of its own.
- **Enhanced damage is worth much less on a two-handed sword.** It raises only the damage the sword does in one hand: a Great Sword
  with 100% does 39 to 62 in two hands, where today's D2R gives 50 to 84. Axes, mauls, polearms, spears, staves and bows keep
  all or nearly all of their bonus.
- **Enhanced damage on armor does almost nothing, as in 1.06b.** War Bonnet, Venomsward, Frostburn and Tancred's Skull show their
  percentage but add only one point of damage, and the 100% of Vidala's complete set adds nothing. This is not a fault of the mod.
- Exceptional items need level 25. There are no elite items.
- Vendors sell no mana potions, pay a quarter of the price, and gambling costs the same at any level.
- The Horadric Cube knows 1.06b's recipes only.
- The stash is one page of 6 by 4. There is no shared stash.

**Comforts that stay:** automatic gold pickup, quick cast, controller play, item comparison, moving items with one click, buying in
bulk, and a loot filter that colours gems and hides nothing unless you tell it to (`/filter` turns it off).

Skill texts show what the skills do in this build, in every language of the game.

## What is still different from 1.06b

The full list with reasons is in `docs/deviations.md` in the project. What you are most likely to notice:

- The cube refuses a recipe when anything else lies in it, instead of destroying it. The Garnet Ring needs one stack of exactly 4
  Exploding Potions.
- The gamble window shows new items each time you open it.
- Which unique ring or amulet drops is rolled among all of them. In 1.06b they came in a fixed order.
- Prices of magic and rare items follow D2R's formula and can be off, sometimes by a lot.
- Portals stay shut for 5 seconds after someone declares hostility.
- The attack rating on the character screen includes your class's bonus or penalty, so it is the number that is rolled.
- Crashes, item duplication and other bugs of 1.06b are not brought back.

## Playing offline and with friends

- Offline play is what this mod is made and checked for.
- Playing with friends works over D2RLoader's TCP/IP games. Everybody needs the same version of this mod and of D2RLoader. The one
  who makes the game sets the rules. This has been tested less than playing alone.
- There is no ladder, no server and no Battle.net play.
- Mods can crash the game or damage characters. Copy your save folder now and then.
