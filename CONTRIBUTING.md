# Contributing

Players: see the [README](README.md). This page is for people who build or change the mod. Contributions to our own code
are under the MIT licence ([LICENSE](LICENSE)); [NOTICE.md](NOTICE.md) names the parts with other terms.

Security problems: do not open a public issue; see [SECURITY.md](SECURITY.md).

## How it is built

The mod is a [d2rAI-toolkit](https://github.com/Project-Resurrected/d2rAI-toolkit) project. A converter takes 1.06b's
numbers into D2R's tables, a few JSON patches change layouts and texts, and five D2RLoader plugins carry the rules that
tables cannot. Four of the plugins are built here. The fifth, the loot filter, is a prebuilt binary: its source is
private and its licence does not allow others to build it ([NOTICE.md](NOTICE.md)).

| Path | Purpose |
| --- | --- |
| `mod.json`, `patches/` | The modkit project and its authored patches |
| `106b-baseline.json` | SHA-256 of every 1.06b reference file |
| `merge/` | The 1.06b table converter, its rules (`merge/ports/`) and the table gate ([more](merge/README.md)) |
| `plugin/classic-rules/` | Rules for host and guests: combat, drops, prices, experience, monster behaviour |
| `plugin/classic-maps/` | World rules for host and guests: portals, cow level, Atma |
| `plugin/classic-ui/` | Client only: Classic characters only, no respec, speed bonuses in words |
| `plugin/settings-host/` | Client only: the loot filter's page behind Esc > Loot Filter (`aa-settings-host.dll`), with its layout in `files/` |
| `plugin/common/` | What the plugins share: the entry point and checked byte patches |
| `plugin/loot-filter/loot-filter.dll` | The Project Resurrected loot filter, a client-only plugin, as the binary `pin.json` names |
| `companions/` | The default loot filter rules and an example |
| `tools/` | Toolkit entry point, install and release candidate commands, portable tests |
| `tests/game/` | Checks that run inside the game, through the toolkit |

Each gameplay hook is a part with its own off word ([TESTING.md](TESTING.md)). Only
`plugin/settings-host/` and its layout in `files/` come from PD2 Resurrected.

Documents: [ruleset](docs/adr/0003-ruleset.md) and the other [decisions](docs/adr/), [terms](GLOSSARY.md),
[known differences](docs/deviations.md), [monster AI cells](docs/ai-cells.md), [roadmap](docs/roadmap.md),
[release candidate](docs/release-candidate.md), [branches and releases](docs/releasing.md).

## Setup

You need Windows, Python 3.12 or newer with numpy and Pillow, Git, CMake 3.29 or newer, and Visual Studio's C++ x64
tools.

1. Check out the toolkit at the exact commit in `toolkit.version`, beside this repository or anywhere with `D2R_TOOLKIT`
   set to it.
2. Run `git submodule update --init third_party/PluginSDK`. It is PluginSDK 0.4.0 (plugin ABI 4); loader 1.3.1 refuses
   newer ones.
3. The converter reads your own 1.06b files: `D2_PATCHES` names their folder. Their hashes are in `106b-baseline.json`.

D2RLoader 1.3.1-beta runs its own game image (build 93847, stamp `0x6ab3782c`) whichever build is installed. Engine
addresses are for that image. The project stays on 1.3.1 ([ruleset](docs/adr/0003-ruleset.md)).

## Build and test

```powershell
python tools/project.py doctor
python tools/project.py fetch
python merge/merge_106b.py
python tools/project.py build
python merge/table_gate.py
powershell -ExecutionPolicy Bypass -File plugin/build.ps1
python -m unittest discover -s tools/tests
python -m unittest discover -s merge/tests
```

`fetch` and `build` need a game install or the toolkit's local cache. The tests in `tools/tests` need neither; those in
`merge/tests` that compare with 1.06b are skipped without the reference files.

`plugin/build/Release/parts_test.exe <game image>` also compares every patched address with the real game image.

GitHub Actions runs the portable tests and builds the plugins on every pull request. Both must be green to merge.

## Install into a test copy

Close the game, then run `tools/install.ps1 -Game <test game folder>`. It builds the data and installs it with the five
plugins. Use a separate copy of the game, never the one you play. Test slots are locked through the toolkit; their
numbers are machine settings and stay out of this repository.

## Pull requests

- Branch from `next` and target it; `main` is the last release ([branches and releases](docs/releasing.md)).
  The PR body opens with `Closes #<issue>`.
- Port only differences a player notices. Never invent 1.06b behaviour: name the table cell or the function address.
- A departure from 1.06b gets a row in [docs/deviations.md](docs/deviations.md).
- For anything a player notices, add `changelog.d/<issue>-<slug>.md`: one bullet, `- ` and a plain sentence. A release
  folds these into [CHANGELOG.md](CHANGELOG.md).
- A gameplay change needs a check in the game and an entry in [TESTING.md](TESTING.md).
- Never commit game files, extracted or converted tables, saves, DLLs or build output.
- Write British spelling and lines of at most 120 characters. Names from the game keep the game's spelling.
