# Resurrected Classic

Development scaffold for a Diablo II: Resurrected mod, using [d2rAI-toolkit](https://github.com/Project-Resurrected/d2rAI-toolkit)
and the architecture of [pd2-resurrected](https://github.com/Project-Resurrected/pd2-resurrected).

**Status: scaffold only.** Gameplay is stock D2R. A classic patch/ruleset and reference baseline have not been chosen.
Nothing is installed on your PC by creating this repository or running its cloud checks.

## Structure

| Path | Purpose |
| --- | --- |
| mod.json, patches/, assets/, files/data/ | Modkit project and authored inputs |
| merge/ | Future source mappings; generated data goes in ignored generated/data/ |
| plugin/core-rules/ | Shared rules plugin |
| plugin/core-maps/ | Shared map/event plugin |
| plugin/core-ui/ | Client-only presentation plugin |
| plugin/common/ | Project lifecycle and future project-only engine facts |
| tools/ | Toolkit entry point, Windows build/install helpers and portable tests |
| tests/game/ | Opt-in toolkit game checks |
| companions/ | Future companion choices |
| docs/adr/, GLOSSARY.md, docs/deviations.md | Decisions, vocabulary and known gaps |

See [architecture](docs/adr/0001-project-architecture.md), [roadmap](docs/roadmap.md) and [validation](TESTING.md).
There are no PD2 content imports or gameplay hooks in this scaffold.

## Developer environment (future use; not executed on the owner's PC)

Use Python 3.12+, Git, numpy/Pillow for modkit, and an external toolkit checkout at the exact commit in
toolkit.version. Set D2R_TOOLKIT to that checkout, or put d2rAI-toolkit beside this repository.
The three canonical finders are vendored from that pin to support worktrees; shared engine code stays in the toolkit.
On Windows, native builds additionally need CMake 3.29+, Visual Studio C++ x64, PluginSDK 0.4.0,
D2R 3.3 and D2RLoader 1.3.1. Build 93847 is the current engine-address target.

```powershell
git submodule update --init third_party/PluginSDK
python tools/project.py doctor
python tools/project.py fetch
python tools/project.py build
powershell -ExecutionPolicy Bypass -File plugin/build.ps1
```

fetch/build require a legitimate game install or the toolkit's local cache. Game files, archives, generated data,
build artifacts and machine testing settings are excluded from git. This scaffold has an intentionally empty
patch, so it can be built without introducing arbitrary gameplay edits.

## Tests and installation

```text
python -m unittest discover -s tools/tests -v
```

These portable tests use temporary synthetic files with the real pinned modkit Build class; they do not run or
install D2R. Native compilation and in-game behavior need separate Windows qualification (TESTING.md).

When explicitly installing later, close the target game first and use tools/install.ps1 -Game <test-game-folder>.
It builds the data, delegates configured test slots to slot_install.py, and copies the three core DLLs game-wide,
as in pd2-resurrected. Slot locks are managed by the toolkit. Use a dedicated copy; no test slot is assigned here.
The mod has its own extended-save folder and requires D2RLoader. Do not reuse real characters.

CI is started by hand only, when a clean machine is the thing being tested; no PR or merge needs it (AGENTS.md).
It runs portable checks only and installs dependencies inside its disposable GitHub runner.
If the toolkit is private, configure TOOLKIT_READ_TOKEN with read access to it; the repository token alone may
not read another private repository. No self-hosted PC or game runner is configured.

## Provenance

Architecture reference: pd2-resurrected 97489f680cc2d87c889f8f9938d845ccd9031add.
Toolkit pin: c775e4e82a123ab535f7ca43af0edb6286695c3c. SDK pin: 03a5af9e0feb3f95f95e148e330e01f6635950df.
Toolkit finder copies retain their upstream contents; update them deliberately when updating the pin.

