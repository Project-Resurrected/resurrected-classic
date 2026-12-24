# Loot filter

`loot-filter.dll` hides, colours and renames items on the ground. It changes only what you see: drops are the same for everyone.
It is the shared Project-Resurrected filter by PyreFly and Lukaszpg, used by permission ([NOTICE.md](../NOTICE.md)).

**The default filter** hides nothing. It writes the names of gems and skulls in violet.
Ground labels stay off until you show them, as in 1.06b; `auto_show_items_on_join` in `loot-filter.toml` changes that.

If your own filter hides items, hold **Ctrl** to see and pick them up. Gold is always picked up.
[hide-potions.json](../companions/examples/hide-potions.json) is a small example that hides two potions; it is not installed.

**Your own filter:** put a `.json` file in `mods/ResurrectedClassic/d2rloader/config/filter/` and name it in
`selected_filter` in `d2rloader/config/loot-filter.toml`, then restart the game. An edited filter reloads by itself, or with Ctrl+Shift+F9.
Do not edit `classic-default.json`: installing the mod replaces it. Copy it instead.

```json
{
  "name": "My filter",
  "version": 3,
  "rules": [
    { "hide": { "conditions": { "baseName": ["Cap", "Sash"], "rarity": "normal" } } },
    { "show": { "conditions": { "itemType": "Ring" }, "tooltip": { "textColor": "RGBA(255, 215, 0, 1)" } } }
  ]
}
```

- The first rule that matches an item decides. An item no rule matches looks as usual.
- Conditions: `code`, `baseName` (weapons and armour), `itemType`, `tier` (`normal`, `exceptional`), `rarity`, `itemLevel`,
  `sockets`, `quantity`, `identified`, `ethereal`, `sellPrice`.
- Names come from the tables a Classic character uses (`excel/base/`, version 0). An unknown `baseName`, such as an expansion
  item, is an error, and the last working filter stays on. An unknown `itemType` is only a warning. `elite` matches nothing.

**Commands:** `/filter` turns the filter on or off. `/filter status` and `/filter reload` do what they say.

**Not available on loader 1.3.1:** light beams and glows. The mod has no settings page and no drop sounds of its own yet.
Never load a second loot filter.
