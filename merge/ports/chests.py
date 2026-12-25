"""What chests, barrels, urns, corpses and the like hold, and a quest boss's bonus item. ports/drops.py adds the classes;
plugin/classic-rules/chests.cpp and boss_items.cpp pick one by its name.

1.06b has ten lists (treasureclass rows 48 to 57, table D2Game 0x6fd60210): three for each of Acts 1 to 3 and one for Act 4,
the same in all difficulties. One item of the list falls, all entries equally likely (0x6fcc9f70). Nine lists name an item 1.06b
does not have, bqv: then nothing falls (0x6fce6f40).

Duriel, Mephisto, Diablo and the Cow King drop one more item from a list of their own (0x6fcffe60; the Cow King has Diablo's).
"""
from collections import Counter

from reference import Table

CHESTS = [f"Classic chest {act}{part}" for act in (1, 2, 3) for part in "abc"] + ["Classic chest 4"]
LISTS = {name: number for number, name in enumerate(CHESTS, 48)}
LISTS |= {"Classic bonus Duriel": 61, "Classic bonus Mephisto": 62, "Classic bonus Diablo": 64}
COLUMNS = ["Treasure Class", "Picks", "NoDrop"] + [f"{part}{i}" for i in range(1, 11) for part in ("Item", "Prob")]


def rows(name: str, codes: list[str], known: set[str]) -> list[list[str]]:
    """The class of one list. D2R's classes hold 10 entries, so its parts are classes too, each before the one that uses it."""
    entries = list(Counter(code for code in codes if code in known).items())
    parts = [entries[i:i + 10] for i in range(0, len(entries), 10)]
    made = [(f"{name} part {number}", part) for number, part in enumerate(parts, 1)]
    made.append((name, [(part, sum(count for _, count in items)) for part, items in made]))
    lost = str(sum(code not in known for code in codes))
    return [[made_name, "1", lost if made_name == name else ""] + [str(cell) for entry in items for cell in entry] + [""] * (20 - 2 * len(items))
            for made_name, items in made]


def classes(reference) -> Table:
    source = reference.table("treasureclass")
    lists = list(source.records())
    known = {table.get(row, "code") for table in map(reference.table, ("weapons", "armor", "misc")) for row in table.records()}
    made = []
    for name, number in LISTS.items():
        row = lists[number]
        made += rows(name, [source.get(row, f"code{i}") for i in range(1, int(source.get(row, "numcodes")) + 1)], known)
    return Table("treasureclassex", COLUMNS, made)
