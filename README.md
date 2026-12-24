# Resurrected Classic

Diablo II **1.06b** (pre-expansion, five classes, four acts) recreated in Diablo II: Resurrected, using [d2rAI-toolkit](https://github.com/Project-Resurrected/d2rAI-toolkit)
and the architecture of [pd2-resurrected](https://github.com/Project-Resurrected/pd2-resurrected).

**Status: before the first release candidate.** The 1.06b rules are ported: characters, skills, items, drops, prices, monsters,
their behaviour, mercenaries and the world rules. What is left is playing it through ([validation](TESTING.md)) and the owner's
decision on publication. Nothing has been released.

For players: [what it is, how to install it, what differs](docs/player-notes.md). The rules are in the
[ruleset](docs/adr/0003-ruleset.md), what stays different from 1.06b in [deviations](docs/deviations.md).

## Structure

| Path | Purpose |
| --- | --- |
| mod.json, patches/, assets/, files/data/ | Modkit project and authored inputs |
| 106b-baseline.json | SHA-256 of every 1.06b reference file |
| merge/ | The 1.06b table converter, its rules (merge/ports/) and the diff gate; generated data goes in ignored generated/data/ |
| plugin/classic-rules/ | Rules plugin for host and guests: combat, drops, prices, experience, monster behaviour |
| plugin/classic-maps/ | World plugin for host and guests: portals, cow level, Atma |
| plugin/classic-ui/ | Client-only plugin: Classic characters only, no respec |
| third_party/loot-filter/ | The shared loot filter, a client-only plugin of its own ([docs](docs/loot-filter.md), [credits](NOTICE.md)) |
| plugin/common/ | Project lifecycle and project-only engine facts |
| tools/ | Toolkit entry point, Windows build, install and release candidate helpers, portable tests |
| tests/game/ | Opt-in toolkit game checks |
| companions/ | Default loot filter |
| docs/adr/, GLOSSARY.md, docs/deviations.md | Decisions, vocabulary and known gaps |

See [architecture](docs/adr/0001-project-architecture.md), [roadmap](docs/roadmap.md) and [validation](TESTING.md).
Each gameplay hook is a part with its own off word (TESTING.md). There are no PD2 content imports.

## Developer environment

Use Python 3.12+, Git, numpy/Pillow for modkit, and an external toolkit checkout at the exact commit in
toolkit.version. Set D2R_TOOLKIT to that checkout, or put d2rAI-toolkit beside this repository.
The three canonical finders are vendored from that pin to support worktrees; shared engine code stays in the toolkit.
On Windows, native builds additionally need CMake 3.29+, Visual Studio C++ x64 and PluginSDK 0.4.0 (the submodule, plugin
ABI 4: loader 1.3.1 refuses newer ones). The game is D2R 3.4 (build 95032) under D2RLoader 1.3.1, which runs its own
3.3 image (build 93847, stamp 0x6ab3782c); that image is the engine-address target.

```powershell
git submodule update --init third_party/PluginSDK
python tools/project.py doctor
python tools/project.py fetch
python merge/merge_106b.py
python tools/project.py build
python merge/table_gate.py
powershell -ExecutionPolicy Bypass -File plugin/build.ps1
```

fetch/build require a legitimate game install or the toolkit's local cache. Game files, archives, generated data,
build artifacts and machine testing settings are excluded from git.

## Tests and installation

```text
python -m unittest discover -s tools/tests -v
python -m unittest discover -s merge/tests -v
```

These portable tests use temporary synthetic files with the real pinned modkit Build class; they do not run or
install D2R. Native compilation and in-game behavior need separate Windows qualification (TESTING.md).

To install, close the target game first and use tools/install.ps1 -Game <test-game-folder>.
It builds the data and delegates configured test slots to slot_install.py; the four DLLs go into the mod's own folder.
Slot locks are managed by the toolkit. Use a dedicated copy; slot numbers are machine settings and are not kept here.
The mod has its own extended-save folder and requires D2RLoader. Do not reuse real characters.

`python tools/release_candidate.py` builds a versioned archive with a manifest into `dist/` from the committed tree and uploads
nothing: [docs/release-candidate.md](docs/release-candidate.md).

CI is started by hand only, when a clean machine is the thing being tested; no PR or merge needs it (AGENTS.md).
It runs portable checks only and installs dependencies inside its disposable GitHub runner.
If the toolkit is private, configure TOOLKIT_READ_TOKEN with read access to it; the repository token alone may
not read another private repository. No self-hosted PC or game runner is configured.

## Provenance

Architecture reference: pd2-resurrected 97489f680cc2d87c889f8f9938d845ccd9031add.
Toolkit pin: 59af102997eb67cf47219e8ded316c1da8d2202b. SDK pin: 03a5af9e0feb3f95f95e148e330e01f6635950df.
The toolkit's next commits move its plugin template to loader 1.4; this project stays on 1.3.1 (ADR 0003).
Toolkit finder copies retain their upstream contents; update them deliberately when updating the pin.

