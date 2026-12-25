# Player notes

Resurrected Classic plays Diablo II as it was at version **1.06b**, before the expansion, inside Diablo II: Resurrected
(D2R). You get five classes, four acts and Diablo as the last boss, with D2R's graphics and comforts.

These notes belong to the first release.

## What you need

- Your own copy of Diablo II: Resurrected 3.4 (build 95032). The launcher starts the mod only on
  that build. 3.3 (build 93847) should work when installed by hand, but has not been tried.
- Windows. Linux has not been tried.
- D2RLoader **1.3.1-beta**, from [Nexus Mods](https://www.nexusmods.com/diablo2resurrected/mods/1119?tab=files). Look
  under "Old files" if it is not among the main files. 1.4 and newer change save files, and this mod does not support
  them.

Never play with a modified game on Battle.net. It can cost you your account.

## Install

1. Close the game. Unpack the archive into `<D2R folder>\mods\`, so that
   `mods\ResurrectedClassic\ResurrectedClassic.mpq\modinfo.json` exists.
2. Start `D2RLoader.exe`. On the character screen open the gear, choose `ResurrectedClassic` as **Default Mod** and
   press **Apply**.
3. Close the game and start `D2RLoader.exe` again. The mod is running if only the five classes and only "Classic" are
   offered for a new character. If not, look at the Default Mod again.
4. Make a new character. Characters are kept apart from your normal ones, in
   `Saved Games\Diablo II Resurrected\mods\ResurrectedClassic\`. Do not copy other characters into it.

**To update** by hand, save `loot-filter.toml` and your own filters from `d2rloader\config\`, delete
`mods\ResurrectedClassic`, unpack the new archive and put them back. The launcher keeps them.

## What is different from today's Diablo II: Resurrected

### Characters

- Amazon, Barbarian, Necromancer, Paladin and Sorceress only. No expansion, no Act V, no runes, charms or jewels.
- Skills have 1.06b's numbers. There are no synergies and no casting delays, and nothing resets your points: Akara does
  not offer it.
- Attack, cast, block and hit recovery speed on items count in full, without diminishing returns.
- Experience you lose by dying is gone, also when you pick up your corpse.

### Mercenaries

- A mercenary gains a level only when you do.
- **It loses the levels it gained when you leave the game**, and is back at the level it was hired at. That is 1.06b's
  rule, not a fault.
- You also lose it when it dies, when you die and when you change act. It carries no items.

### Monsters

- No monster is immune to anything. Resistances you lower can go below zero without a limit.
- Physical damage reduction stops at 95%.
- Each extra player in the game adds the monster's full life once more, and a better chance that something drops.
  `/players` does nothing.
- Monsters move and choose their attacks as in 1.06b.
- When a boss has both Multiple Shots and Lightning Enchanted, its bolts are multiplied too. One hit can release 24.
- No Terror Zones, Heralds or Ubers. The cow level closes for good once you have killed the Cow King in that difficulty.

### Items

- Magic find counts in full, for unique items too. Elites drop magic items and, in Act IV, some rare ones.
- Unique and set items have 1.06b's stats. A set gives its bonus only when complete, and a unique item asks for no level
  of its own.
- **Enhanced damage is worth much less on a two-handed sword.** It raises only the damage the sword does in one hand: a
  Great Sword with 100% does 39 to 62 in two hands, where today's D2R gives 50 to 84. Axes, mauls, polearms, spears,
  staves and bows keep all or nearly all of their bonus.
- **Enhanced damage on armour does almost nothing.** War Bonnet, Venomsward, Frostburn and Tancred's Skull show their
  percentage but add only one point of damage, and the 100% of Vidala's complete set adds nothing.
- **Speed bonuses on items are words, not numbers**, from "Fast" to "Fastest", and for attacks from "Slightly" to
  "Greatly Increased". The words belong to the bonus and not to its size: 20% can be "Faster" on one item and "Fastest"
  on another. The advanced stats page shows your total in percent.
- Exceptional items need level 25. There are no elite items.
- Vendors sell no mana potions and pay a quarter of the price. Gambling costs the same at any level.
- The Horadric Cube knows 1.06b's recipes only.
- The stash is one page of 6 by 4. There is no shared stash.

### Comforts that stay

Automatic gold pickup, quick cast, item comparison, moving items with one click, buying in bulk and controller play are
D2R's own and unchanged. Controller play has not been tried with a real controller yet.

The [Project Resurrected loot filter](loot-filter.md) colours gems and skulls and hides nothing unless you tell it to.
`/filter` or Esc > Loot Filter turns it off.

Skill texts show what the skills do in this mod, in every language of the game.

## What is still different from 1.06b

The [known differences](deviations.md) are the full list with reasons. What you are most likely to notice:

- The cube refuses a recipe when anything else lies in it, instead of destroying it. The Garnet Ring needs one stack of
  exactly 4 Exploding Potions.
- The gambling window shows new items each time you open it.
- Which unique ring or amulet drops is random among all of them. In 1.06b they came in a fixed order.
- Prices of magic and rare items follow D2R's formula and can be off, sometimes by a lot.
- Skill texts show the radius a skill really reaches. 1.06b showed less.
- The attack rating on the character screen includes your class's bonus or penalty, so it is the number that is rolled.
- Tristram is a little larger, and the Kurast Causeway half as wide again.
- Maps, sound, music, what the townspeople say, most quest rewards, shrines and wells are D2R's. They were never
  compared with 1.06b.
- Portals stay shut for 5 seconds after someone declares hostility.
- Crashes, item duplication and other bugs of 1.06b are not brought back.

## Playing with friends

- Games over D2RLoader's TCP/IP multiplayer work. Everybody needs the same version of this mod and of D2RLoader. The one
  who makes the game sets the rules.
- This was checked with two players on one PC. It has been tested less than playing alone.
- There is no ladder, no server and no Battle.net play.

## If something goes wrong

Mods can crash the game or damage characters. Copy your save folder now and then. Report faults on
[GitHub](https://github.com/Project-Resurrected/resurrected-classic/issues/new/choose) or
[Discord](https://discord.com/invite/KWGqVxmpDR).
