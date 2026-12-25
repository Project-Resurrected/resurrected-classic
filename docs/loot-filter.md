# Loot filter

The Project Resurrected loot filter hides, colours and renames items on the ground. It changes only what you see: drops
are the same for everyone. Credits and licence are in [NOTICE.md](../NOTICE.md).

## The default filter

It hides nothing and writes the names of gems and skulls in violet. Ground labels stay off until you show them, as in
1.06b; `auto_show_items_on_join` in `loot-filter.toml` changes that. Gold is always picked up.

## Settings

**Esc > Loot Filter** opens the filter's settings. Every change is saved at once in `loot-filter.toml`.

| Setting | What it does |
| --- | --- |
| Loot Filter | Turns the filter on or off. On again takes the profile you used last, after a restart the first in the list |
| Profile | The filter files in the filter folder, and "None (Off)" |
| Reload | Reads the filter file again, and finds new files |
| Reload When the File Changes | Does the same by itself when you save the file |
| Ctrl Shows Hidden Items | See below |
| Show Item Names When a Game Starts | Switches the ground labels on when you join a game |

The page is in English in every language.

## Commands

| Type in chat | What it does |
| --- | --- |
| `/filter` | Turns the filter on or off |
| `/filter status` | Shows which filter is on and how many rules it has |
| `/filter reload` | Reads the filter file again |

If your filter hides items, hold **Ctrl** to see them and pick them up.

## Your own filter

1. Put a `.json` file in `mods\ResurrectedClassic\d2rloader\config\filter\`.
2. Open **Esc > Loot Filter** and pick it under Profile. An edited filter reloads by itself, or with Reload.

If the file has an error, the last working filter stays on and `d2rloader\logs\loot-filter.log` names the line.

Do not edit `classic-default.json`: installing the mod replaces it. Copy it instead. This example hides two kinds of
armour and shows rings in gold:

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
- Conditions: `code`, `baseName` (weapons and armour), `itemType`, `tier` (`normal`, `exceptional`), `rarity`,
  `itemLevel`, `sockets`, `quantity`, `identified`, `ethereal`, `sellPrice`.
- Use the names of the original game's items. An unknown `baseName`, such as an expansion item, is an error, and the
  last working filter stays on. An unknown `itemType` is only a warning. `elite` matches nothing.

## Limits

There are no light beams or glows on D2RLoader 1.3.1 and no drop sounds. D2R's own loot filter is off: the settings page
takes the place of its screen. Never load a second loot filter.
