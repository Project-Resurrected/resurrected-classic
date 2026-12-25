# Loot filter

The Project Resurrected loot filter hides, colours and renames items on the ground. It changes only what you see: drops
are the same for everyone. Credits and licence are in [NOTICE.md](../NOTICE.md).

## Filters that come with the mod

| Filter | What it does |
| --- | --- |
| Classic Default | Writes the names of gems and skulls in violet |
| Classic Highlights | The same, and marks unique and set items and perfect gems and skulls with light beams, glows, minimap icons and a sound |

Neither hides anything. Ground labels stay off until you show them, as in
1.06b; `auto_show_items_on_join` in `loot-filter.toml` changes that. Gold is always picked up.

## Settings

**Esc > Loot Filter** opens the filter's settings, and so does **Options > Loot Filter** in a controller's menu. Every change is saved at once in `loot-filter.toml`.

| Setting | What it does |
| --- | --- |
| Loot Filter Profile | The filter files in the filter folder, and "None (Off)" |
| Minimap Icons | Marks items on the minimap |
| Light Beams | Beams of light on items |
| Light Glows | Glows on the ground under items |
| Drop Sounds | Plays a sound when an item drops |
| 3D Drop Audio | That sound comes from where the item is, and is quieter far away |
| Auto-Show Items | Switches the ground labels on when you join a game |
| Ctrl Shows Hidden Items | See below |
| Auto-Reload Filter | Reads the filter file again when you save it |

The filter you pick decides which items get an icon, a beam, a glow or a sound; the page switches each kind on or off.

Beams and glows need the new graphics. The page is in English in every language.

## Commands

| Type in chat | What it does |
| --- | --- |
| `/filter` | Turns the filter on or off |
| `/filter status` | Shows which filter is on and how many rules it has |
| `/filter reload` | Reads the filter file again |

If your filter hides items, hold **Ctrl** to see them and pick them up.

## Your own filter

1. Put a `.json` file in `mods\ResurrectedClassic\d2rloader\config\filter\`.
2. Open **Esc > Loot Filter** and pick it under Profile. An edited filter reloads by itself, or with `/filter reload`.

If the file has an error, the last working filter stays on and `d2rloader\logs\loot-filter.log` names the line.

Do not edit the two that come with the mod: copy one instead. This example hides two kinds of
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
- `lightBeam`, `lightGlow`, `minimapIcon` and `dropSound` in a `show` rule mark its items: see `classic-highlights.json`.
  `dropSound` is the name of one of D2R's own sounds.

## Limits

D2R's own loot filter is off: the settings page takes the place of its screen. Never load a second loot filter.
