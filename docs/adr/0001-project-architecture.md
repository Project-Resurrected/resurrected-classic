# 0001: Toolkit project and three plugin boundaries

Status: accepted for scaffolding, 2026-11-13.

Follow pd2-resurrected at 97489f680cc2d87c889f8f9938d845ccd9031add: modkit mod.json and patches/, optional files/data/ and generated/data/ layers,
merge/ inputs, tools/, tests/game/, companions/, changelog fragments and docs/adr/.
Build three DLLs with the same responsibilities as that project. They are named classic-rules, classic-maps and
classic-ui and load only from this mod's own folder (changed 2026-12-24: the first names, core-*, are that project's
game-wide plugin names, so the two mods would have overwritten each other's files).
Rules/maps declare Shared; UI declares Client. Each rejects an active mod other than ResurrectedClassic.
Shared implementation comes from toolkit plugin_common, not copied engine headers.
The scaffold installs no native hooks; future engine parts require image and byte guards and NativeHooks metadata.
The SDK is a pinned git submodule; the toolkit is an external pinned checkout with canonical finders.

