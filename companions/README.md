# Companion plugins

No companions are selected or downloaded. Keep any future release/version/hash manifest here;
reuse the toolkit's packaging approach. A companion is separate from this project's plugins.

config/filter/ holds the loot filter's default rules ([docs/loot-filter.md](../docs/loot-filter.md)). tools/install.ps1 copies it into
the mod's d2rloader/config/; a release package must do the same. examples/ is not installed: it holds a filter that hides items.

