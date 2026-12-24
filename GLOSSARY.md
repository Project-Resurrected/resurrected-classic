# Terms

**Resurrected Classic**: this mod project: Diablo II 1.06b gameplay in Diablo II: Resurrected.

**Toolkit**: the external d2rAI-toolkit checkout pinned by toolkit.version.

**Reference baseline**: the 1.06b files whose SHA-256s are in 106b-baseline.json: the 1.06b patch archive and binaries,
over the base archive d2data.mpq. They stay on the developer's machine.

**Classic bank**: D2R's `data/global/excel/base/` tables, version 0 rows: the ones a Classic character uses.

**Classic mode**: D2R's native Classic game version (save version byte 1), with the expansion and Reign of the Warlock
off.

**Deviation**: a player-visible difference from 1.06b that we keep on purpose, listed in docs/deviations.md.

**Generated data**: reproducible output in generated/data/, excluded from git.

**Part**: one hook or patch of a plugin, with its own off word in `<plugin>-off.txt`.

**Plugins**: classic-rules (shared rules), classic-maps (shared area and world behaviour), classic-ui (client only).
