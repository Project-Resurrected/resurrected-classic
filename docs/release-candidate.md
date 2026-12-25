# Release candidate

```text
python tools/release_candidate.py
```

builds everything from the committed tree and writes three files to the git-ignored `dist/<version>/`:

| File | Content |
| --- | --- |
| `ResurrectedClassic-<version>.7z` | The mod folder, ready to unpack into `<D2R folder>\mods\` |
| `manifest.json` | Size and SHA-256 of every file; the commit; the pinned toolkit, PluginSDK, D2RLoader and game image |
| `SHA256SUMS` | Of the two files above |

It needs what [CONTRIBUTING.md](../CONTRIBUTING.md) lists under Setup, plus 7-Zip. It reads no game slot and starts no
game. It never uploads, tags or publishes. It refuses:

- a tree with uncommitted or untracked files, before and after the build, and a toolkit checkout with changes;
- a toolkit or PluginSDK that is not at its pin;
- a failing table conversion, modkit build, table gate, test of `merge/` or `tools/`, plugin build or plugin test;
- a `loot-filter.dll` that is not the one `plugin/loot-filter/pin.json` names;
- a package without the filter's settings page, its plugin, its two pause menu buttons, its settings, its filters or its beam
  and glow;
- a file that must not ship (saves, logs, debug settings), by the toolkit's own list.

The packing is the toolkit's `release/stage.py` and `release/package_release.py`, set up in
[release.toml](../release.toml). The four plugins built here are not bit for bit the same twice, so two runs of one
commit differ in those DLLs. `loot-filter.dll` is the same in every build. The manifest's `released` date is the
commit's, not the day of the build.

The archive also holds the README, the changelog, the player notes, the known differences, the loot filter page, NOTICE
and the licences. A test checks that every link between them works there.

In-game checks are not part of the command: see "The short list" in [TESTING.md](../TESTING.md).

## For the launcher

```text
python tools/release_candidate.py --launcher <newer toolkit> <D2R folder>
```

also writes `dist/<version>/launcher/`: the same archive with the `release-manifest.json` and `feed.json` that
[resurrected-launcher](https://github.com/Project-Resurrected/resurrected-launcher) reads. The settings are in
[launcher.toml](../launcher.toml). The toolkit there only packs what the pinned one built, and needs
`catalog.gate_game_build`. The D2R folder is the one the release was tested in, with D2RLoader 1.3.1; it is only read. It
downloads the live feed to add this product to it, and uploads nothing. The patch notes are the changelog's section for
the version, so step 2 below comes first.

The plugins differ in each build, so publish the files of one run and do not build again. From that toolkit, with
`RESURRECTED_VALIDATE_RELEASE` set as its `docs/release.md` says:

```text
python release/github_release.py <version> --assets <dist>/launcher --config <dist>/launcher.toml --commit <built commit>
```

It makes the release public first and changes the feed last. The built commit is in `manifest.json`.

## Before a real release

1. Set `version` in `mod.json`. The plugins and the archive take it from there; `--version` alone does not reach the
   plugins.
2. Rename `### Unreleased` in [CHANGELOG.md](../CHANGELOG.md) to `### <version> (<YYYY-MM-DD>)`, with the bullets from
   `changelog.d/` folded in.
3. Correct what says that nothing is released: the README's badge, note and install section, the player notes, and the
   roadmap.

## Blizzard's data in the archive

The owner decides whether the archive may be given to others. It holds, all built and never committed here:

- 68 tables in `data/global/excel/`: D2R's own, with 1.06b's values in the cells the port takes. Four of them,
  `rareprefix.txt` and `raresuffix.txt` in both folders, are the game's files unchanged; the loot filter reads them.
- 6 string files: D2R's own, with the few texts of `patches/080-texts.json` and `090-speed-words.json` changed. A mod's
  string file replaces the whole file.
- 7 screen layouts, D2R's own with our changes, and the loot filter's settings page, which is ours.
- 2 particle effects for the loot filter's beam and glow, made from the game's own.
- `dataversionbuild.txt`, the number 93847: the same as that build's own file.

No 1.06b file, picture, sound or map is in it. PD2 Resurrected's public releases hold the same kind of data.
[NOTICE.md](../NOTICE.md), which is in the archive, says that it stays Blizzard's, that a player needs the game, and how
to ask for a takedown.

## The two game builds

D2RLoader 1.3.1 runs its own engine image (build 93847) whichever build is installed, so the plugins meet the same code
on both. The installed game supplies the files the mod does not replace. Between the two builds the tables a Classic
character uses (`excel/base/`) are the same; the differences are five tables of the expansion side and a few texts and
interface files.

The archive's string files are made from 93847's. On 95032 that takes back one text of `skills.json` which 93847 only
has in English: `StrSkillChainMaxCount` is blank in the other 12 languages. Only a Warlock skill uses it, so a Classic
character never sees it.

The release archive was checked on 95032, which players have now. On 93847 it is enough to start the game and load a
character; that has not been done.
