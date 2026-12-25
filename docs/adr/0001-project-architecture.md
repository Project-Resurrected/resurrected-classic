# 0001: Toolkit project and three plugin boundaries

Status: accepted, 2026-11-13. Brought up to date for the finished port, 2026-12-24.

Follow pd2-resurrected at 97489f680cc2d87c889f8f9938d845ccd9031add: mod.json and patches/ for modkit, merge/ for the
tables, tools/, tests/game/, companions/, changelog fragments and docs/adr/. Build three DLLs with the same split of
responsibilities as that project; the loot filter is a fourth, prebuilt one. A small fifth, aa-settings-host,
is the filter's settings page (#57); it is client only and loads in any mod. The three are named classic-rules,
classic-maps
and classic-ui and load only from this mod's own folder (changed 2026-12-24: the first names, core-*, are that project's
game-wide plugin names, so the two mods would have overwritten each other's files). Rules/maps declare Shared; UI
declares Client. Each rejects an active mod other than ResurrectedClassic. Shared implementation comes from toolkit
plugin_common, not copied engine headers. Every hook compares the image and its bytes before it installs, is a part with
its own off word, and is declared as NativeHooks. The SDK is a pinned git submodule; the toolkit is an external pinned
checkout with canonical finders.

