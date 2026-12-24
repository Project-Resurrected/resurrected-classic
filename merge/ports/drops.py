"""Monster treasure classes: merge/treasure.py builds them."""
from reference import Table
from rules import Rule, port
from treasure import COLUMNS, drops


def classes(reference):
    return Table("treasureclassex", COLUMNS, [[str(row.get(c, "")) for c in COLUMNS] for row in drops(reference)[0].classes.values()])


port({
    "treasureclassex": Rule(
        key=("treasure class", "treasure class"),
        source=classes,
        added=True,
        cols={column: column for column in COLUMNS},
        new_rows={"*": "D2R's own classes stay for chests and other objects"},
    ),
})
