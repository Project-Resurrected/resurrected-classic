# Import inputs

Mappings, stable ID lists and curated transforms from the 1.06b tables (106b-baseline.json) to D2R's Classic bank.

```text
python merge/merge_106b.py        # reference tables + D2R's tables -> generated/data/
python tools/project.py build     # layers generated/ and patches/ into out/
python merge/table_gate.py        # compares out/ with the reference; exit 0 only when every difference in a ported table is accounted for
                                  # and every skill's damage and mana match 1.06b at levels 1, 10 and 20 (skill_damage.py)
python -m unittest discover -s merge/tests
```

`properties.py` turns 1.06b item property codes and value ranges into D2R's; every port with item mods uses it.
`ports/` says what is taken from each table and why the rest stays, one file per area; `rules.py` holds what they share. `reference.py` reads the archives in place and
refuses them when a hash differs. D2_PATCHES names their folder, MODKIT_CACHE the folder of D2R's extracted tables.

The converter writes ignored generated/data/; modkit layers files/data/, generated/data/, then patches/.
Do not copy PD2 rules or IDs, and never commit an extracted or converted table.
