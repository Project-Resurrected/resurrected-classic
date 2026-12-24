# Loot filter

The shared Project-Resurrected loot filter, by PyreFly and Lukaszpg (Unhoarder), used by permission: see
[NOTICE.md](../../NOTICE.md) and [LICENSE](LICENSE). Player page: [docs/loot-filter.md](../../docs/loot-filter.md).

Copied from `upstream/` of Project-Resurrected/pd2r-loot-filter-private at
`fe526236d1035296ac1d803ebcdf8ad3bfc12e55` (PyreFly's 1.4.0 rev.0 with the project's changes). To see what differs, compare the
two folders. Only the plugin's README and the SDK submodule were left out, and these files were changed, all under `plugins/pyre-lootfilter/`:

| File | Change |
| --- | --- |
| src/filter_tables.h | Reads `excel/base/` instead of `excel/`, and only version 0 rows |
| src/filter_schema.h | The sound folder is one level further up from `base/`; a tier with no items matches nothing instead of everything |
| src/plugin.cpp | No chat command service (plugin ABI 5): `/filter` uses the native registration. Loads only from the mod. Does not patch the loader's build number. Author line |
| src/ground_model.h | Accepts loader 1.3.1's game image, where the function has the same bytes |
| src/version.rc, loot-filter.toml | Company name; the default filter's file name; ground labels are not switched on when a game starts |
| tests/artifact_tests.cpp, tests/schema_and_tables_tests.cpp | The same author, file name, folder and label setting |

Every hook site was compared with loader 1.3.1's image (stamp 0x6ab3782c). A site that differs at run time is not hooked.
Light beams and glows need loader 1.4 and private particle files, so they stay off here.
