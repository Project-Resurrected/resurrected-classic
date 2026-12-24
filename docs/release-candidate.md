# Release candidate

```text
python tools/release_candidate.py --version 0.1.0-rc1
```

builds everything from the committed tree and writes three files to the git-ignored `dist/<version>/`:

| File | Content |
| --- | --- |
| `ResurrectedClassic-<version>.7z` | The mod folder, ready to unpack into `<D2R folder>\mods\` |
| `manifest.json` | Size and SHA-256 of every file; the commit; the pinned toolkit, PluginSDK, D2RLoader and game image |
| `SHA256SUMS` | Of the two files above |

It needs what the README's developer environment lists, plus 7-Zip. It reads no game slot and starts no game. It never uploads,
tags or publishes. It refuses:

- a tree with uncommitted or untracked files, before and after the build, and a toolkit checkout with changes;
- a toolkit or PluginSDK that is not at its pin;
- a failing table conversion, modkit build, table gate, test of merge/ or tools/, plugin build or plugin test;
- a file that must not ship (saves, logs, debug settings), by the toolkit's own list.

The packing is the toolkit's `release/stage.py` and `release/package_release.py`, set up in [release.toml](../release.toml).
The plugins are not built bit for bit the same twice, so two runs of one commit differ in the DLLs.

In-game checks are not part of the command: see "Qualification" in [TESTING.md](../TESTING.md).

## Blizzard's data in the archive

Open question for the owner: may the archive be given to others? It holds, all built and never committed here:

- 64 tables in `data/global/excel/`: D2R's own, with 1.06b's values in the cells the port takes. Four of them, `rareprefix.txt`
  and `raresuffix.txt` in both folders, are the game's files unchanged; the loot filter reads them.
- 4 string files: D2R's own, with the few texts of `patches/080-texts.json` changed. A mod's string file replaces the whole file.
- 5 screen layouts, D2R's own with our changes.

No 1.06b file, picture, sound or map is in it.

PD2 Resurrected does the same: its public releases hold whole tables and string files made from D2R's, and its NOTICE says that this
data stays Blizzard's, that a player needs the game, and how to ask for a takedown. Resurrected 09 has not released anything, so there
is no example there. This repository's NOTICE has no such text yet; it would need one before publication.

## The two game builds

D2RLoader 1.3.1 runs its own engine image (build 93847) whichever build is installed, so the plugins meet the same code on both. The
installed game supplies the files the mod does not replace. Between the two builds the tables a Classic character uses
(`excel/base/`) are the same; the differences are five tables of the expansion side and a few texts and interface files.

So both need a check, but not the same one: the full qualification on 95032, which players have now, and on 93847 a short one:
start, create a character, play to the first quest, read a few tooltips, save and reload.
