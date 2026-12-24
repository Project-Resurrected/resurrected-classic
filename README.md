<p align="center">
  <img src="docs/images/readme-banner.svg" alt="Resurrected Classic: Diablo II 1.06b. Five classes, four acts, before
  the expansion." width="100%">
</p>

<h3 align="center">Diablo II as it was before the expansion, in Diablo II: Resurrected.</h3>

<p align="center">
  The rules of version 1.06b, with D2R's graphics and comforts.
</p>

<p align="center">
  <img alt="Release: none yet"
  src="https://img.shields.io/badge/release-none%20yet-B58A54?style=flat-square&amp;labelColor=252127"> <img alt="Co-op:
  TCP/IP" src="https://img.shields.io/badge/co--op-TCP%2FIP-8E4B43?style=flat-square&amp;labelColor=252127"> <a
  href="#install"><img alt="Platform: Windows"
  src="https://img.shields.io/badge/platform-Windows-455F78?style=flat-square&amp;labelColor=252127"></a> <a
  href="https://www.nexusmods.com/diablo2resurrected/mods/1119?tab=files"><img alt="D2RLoader 1.3.1-beta"
  src="https://img.shields.io/badge/D2RLoader-1.3.1--beta-68636E?style=flat-square&amp;labelColor=252127"></a> <a
  href="LICENSE"><img alt="License: MIT"
  src="https://img.shields.io/badge/license-MIT-367C73?style=flat-square&amp;labelColor=252127"></a> <a
  href="https://discord.com/invite/KWGqVxmpDR"><img alt="Discord"
  src="https://img.shields.io/badge/-Discord-5865F2?style=flat&amp;logo=discord&amp;logoColor=white&amp;labelColor=222226"></a>
</p>

<p align="center">
  <strong><a href="https://discord.com/invite/KWGqVxmpDR">Join Discord</a></strong>
</p>

<p align="center">
  <a href="#install">Installation</a> ·
  <a href="docs/player-notes.md">Player notes</a> ·
  <a href="CHANGELOG.md">Changelog</a> ·
  <a href="docs/deviations.md">Known differences</a>
</p>

---

> [!IMPORTANT]
> **Release candidate.** The port is finished and was checked in the game piece by piece, but nobody has played it from
> start to finish yet. There is no public download, and the mod is not in the launcher. Back up your characters.

## What you can play

- **The game before Lord of Destruction.** Amazon, Barbarian, Necromancer, Paladin and Sorceress, from the Rogue
  Encampment to Diablo, in three difficulties. No runes, charms, jewels or Act V.
- **Skills without synergies.** Damage, mana and auras have 1.06b's numbers, and there are no casting delays.
- **Monsters with their old strength.** They move, choose their attacks and drop items as in 1.06b. None is immune, and
  each extra player adds a full life bar.
- **Loot, cube and vendors of the time.** 1.06b's magic, rare, set and unique items, cube recipes, vendor stock and
  gambling odds.
- **Alone or with friends.** Co-op uses D2RLoader's TCP/IP multiplayer. Everybody needs the same version of the mod.

## Install

These steps are for the release archive, `ResurrectedClassic-<version>.7z`. It cannot be downloaded yet.

1. Install D2RLoader **1.3.1-beta** from
   [Nexus Mods](https://www.nexusmods.com/diablo2resurrected/mods/1119?tab=files). Look under "Old files" if it is not
   among the main files. Newer versions are not supported.
2. Close the game and unpack the archive into the game's `mods` folder, so that
   `mods\ResurrectedClassic\ResurrectedClassic.mpq\modinfo.json` exists.
3. Start `D2RLoader.exe`. On the character screen open the gear, choose `ResurrectedClassic` as **Default Mod**, press
   **Apply**, then close the game and start `D2RLoader.exe` again.
4. Make a new character. It worked if only the five classes and only "Classic" are offered.

<details>
<summary>Game versions, updates and other mods</summary>

- **Game version:** checked with Diablo II: Resurrected 3.4 (build 95032) on Windows. 3.3 (build 93847) should work, but
  has not been tried.
- **Updating:** save your own loot filter if you made one, delete `mods\ResurrectedClassic`, then unpack the new
  archive. Your characters are in another folder and stay.
- **Together with PD2 Resurrected:** that mod needs a newer D2RLoader. Use a separate copy of the game for each.
- **Never play on Battle.net with a modified game.** It can cost you your account.
</details>

## Comforts that stay

- **From D2R:** both graphics modes, automatic gold pickup, quick cast, item comparison, moving items with one click and
  controller play. The mod changes none of them, but it has not been tried with a real controller yet.
- **Loot filter:** the Project Resurrected loot filter colours gems and skulls and hides nothing by default. Type
  `/filter` to turn it off, or [write your own](docs/loot-filter.md).
- **Honest skill texts:** they say what a skill does in this mod, in every language of the game.

## What will surprise you

1.06b has rules that look like faults today. The ones players ask about first:

- A mercenary loses the levels it gained when you leave the game.
- Enhanced damage raises only the one-hand damage of a two-handed sword, and does almost nothing on armour.
- Experience you lose by dying is gone, even if you pick up your corpse.

The [player notes](docs/player-notes.md) explain them. The [known differences](docs/deviations.md) list where the mod
departs from 1.06b on purpose, such as a cube that never destroys an extra item.

## Roadmap

| Step | Status |
| --- | --- |
| Rules, items, monsters and skills of 1.06b | Done |
| Release candidate: a playthrough from start to finish | Now |
| First release | No date yet |
| Classic League | Not started |

[Technical roadmap](https://github.com/Project-Resurrected/resurrected-classic/blob/main/docs/roadmap.md)

## Help improve it

[Report a bug](https://github.com/Project-Resurrected/resurrected-classic/issues/new/choose) ·
[Build it or contribute](https://github.com/Project-Resurrected/resurrected-classic/blob/main/CONTRIBUTING.md)

The mod is built with [d2rAI-toolkit](https://github.com/Project-Resurrected/d2rAI-toolkit) and D2RLoader's
[PluginSDK](https://github.com/D2RLoader/PluginSDK), and follows the architecture of
[PD2 Resurrected](https://github.com/Project-Resurrected/pd2-resurrected). The loot filter includes work by PyreFly and
Lukaszpg.

Our own code is [MIT-licensed](LICENSE). Game data, the loot filter and other third-party parts have separate terms; see
[NOTICE.md](NOTICE.md). This is a free fan project, not affiliated with or endorsed by Blizzard Entertainment. You need
your own copy of Diablo II: Resurrected.
