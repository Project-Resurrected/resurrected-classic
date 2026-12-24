"""Treasure classes: merge/treasure.py builds those of monsters, chests.py those of chests and other objects."""
from ports import chests
from reference import Table
from rules import Rule, port
from treasure import COLUMNS, drops


def classes(reference):
    objects = chests.classes(reference)
    made = [*drops(reference)[0].classes.values(), *(dict(zip(objects.header, row)) for row in objects.records())]
    return Table("treasureclassex", COLUMNS, [[str(row.get(c, "")) for c in COLUMNS] for row in made])


port({
    "treasureclassex": Rule(
        key=("treasure class", "treasure class"),
        source=classes,
        added=True,
        cols={column: column for column in COLUMNS},
        new_rows={"*": "D2R's own classes: a few objects still use them"},
    ),
})
