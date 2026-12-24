# Table converter

Takes 1.06b's numbers (106b-baseline.json) into the tables D2R uses for Classic characters.

```text
python merge/merge_106b.py        # 1.06b's tables + D2R's tables -> generated/data/
python tools/project.py build     # generated/ and patches/ -> out/
python merge/table_gate.py        # compares out/ with 1.06b
python -m unittest discover -s merge/tests
```

The gate passes only when every difference in a ported table is accounted for, and when the damage and mana cost of
every skill match 1.06b at levels 1, 10 and 20 (`skill_damage.py`).

`properties.py` turns 1.06b item property codes and value ranges into D2R's; every port with item mods uses it. `ports/`
says what is taken from each table and why the rest stays, one file per area; `rules.py` holds what they share.
`reference.py` reads the archives in place and refuses them when a hash differs. D2_PATCHES names their folder,
MODKIT_CACHE the folder of D2R's extracted tables.

The converter writes the git-ignored `generated/data/`; modkit applies `patches/` on top. Never commit an extracted or
converted table.
