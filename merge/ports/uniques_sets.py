"""Unique items, set items and sets.

1.06b's setitems.txt holds one row per set: the items, then two mods for each item in turn, then the mods of the whole
set (D2Common 0x6fdb9cb0, case 4). There is no bonus for a part of a set (0x6fdc11d0).
"""
from modkit.tsv import Table
from prices import Prices
from properties import mod
from reference import d2r_table
from rules import CODING, NOT_ITEMS, ROW, Rule, absent, always, port, requirement

D2R_NAME = "D2R's name: the item's text and picture are found by it"
PICTURE = "picture"
TAKEN = "taken above, in D2R's columns"
OTHER_BANK = "empty in base/, the bank a Classic character uses"
ANY_LEVEL = always("1")  # neither picker looks at the item level (D2Game 0x6fccab90 case 7, D2Common 0x6fdc23e0)


def sets_106b(reference) -> list[dict[str, str]]:
    table = reference.table("setitems")
    return [dict(zip((c.lower() for c in table.header), row)) for row in table.records()]


def slots(row: dict[str, str], numbers: range) -> list[str]:
    return [row[f"propertymod{n}{part}"] for n in numbers for part in ("code", "min", "max")]


def header(count: int) -> list[str]:
    return [f"mod{n}{part}" for n in range(1, count + 1) for part in ("code", "min", "max")]


def set_items(reference) -> Table:
    """One row per set item, in D2R's order: the sets stand in 1.06b's, but Sigon's items do not.

    `gap`: the picker starts at a random set and keeps the last one that has the base item (0x6fdc23e0), so a set wins
    as often as there are sets from it to the next one with that base."""
    sets = sets_106b(reference)
    bases = [[row[f"item{n}"] for n in range(1, int(row["numitems"]) + 1)] for row in sets]
    d2r = d2r_table("setitems")
    order = [d2r.get(row, "item") for row in d2r.records()]
    prices = Prices(reference)
    rows = []
    for number, row in enumerate(sets):
        theirs = order[len(rows):len(rows) + len(bases[number])]
        for base in theirs:
            item = bases[number].index(base)
            gap = next(g for g in range(1, len(sets) + 1) if base in bases[(number + g) % len(sets)])
            mods = slots(row, range(2 * item + 1, 2 * item + 3))
            rows.append([base, row["level"], str(gap), prices.add(base, [mods[:3], mods[3:]], unique=False), *mods])
    return Table("setitems", ["item", "level", "gap", "price", *header(2)], rows)


def set_bonuses(reference) -> Table:
    rows = []
    for row in sets_106b(reference):
        full = slots(row, range(2 * int(row["numitems"]) + 1, int(row["numproperties"]) + 1))
        rows.append([row["name"], *full, *[""] * (24 - len(full))])
    return Table("sets", ["name", *header(8)], rows)


def unique_items(reference) -> Table:
    """The mods past `nummods` are never applied (0x6fdb9cb0): SuperKhalimFlail lists six and counts five."""
    table = reference.table("uniqueitems")
    names = [column.lower() for column in table.header]
    prices = Prices(reference)
    for row in table.records():
        for n in range(int(row[names.index("nummods")]) + 1, 11):
            row[names.index(f"itemmod{n}code")] = ""
        row.append(prices.add(row[names.index("code")], [
            [row[names.index(f"itemmod{n}{part}")] for part in ("code", "min", "max")] for n in range(1, 11)], unique=True))
    table.header.append("price")
    return table


UNIQUE_MODS, FULL_SET = {}, {}
for n in range(1, 11):
    UNIQUE_MODS |= mod(f"itemmod{n}", (f"prop{n}", f"par{n}", f"min{n}", f"max{n}"))
for n in range(1, 9):
    FULL_SET |= mod(f"mod{n}", (f"fcode{n}", f"fparam{n}", f"fmin{n}", f"fmax{n}"))
ITEM_MODS = mod("mod1", ("prop1", "par1", "min1", "max1")) | mod("mod2", ("prop2", "par2", "min2", "max2"))


def empty(*names: str) -> dict:
    return {name: absent for name in names}


port({
    "uniqueitems": Rule(
        key=("name", "index"),
        source=unique_items,
        cols=UNIQUE_MODS | empty(*(f"{part}{n}" for n in (11, 12) for part in ("prop", "par", "min", "max"))) | {
            "code": "code", "diablocloneweight": absent, "lvl": ANY_LEVEL,
            "lvl req": absent,  # 0x6fdbd2c0 takes no level from the unique itself, only from + skills and exceptional bases
            # 1.06b has no switch for a row (loader 0x6fd8d590). It takes the first unique of a base that this game has
            # not dropped yet; until a hook does that, the rings and amulets are equally likely.
            "spawnable": always("1"), "rarity": always("1"),
            "cost mult": always("0"), "cost add": "price",
        },
        kept={"itemmod*": TAKEN, "nummods": TAKEN, "name": D2R_NAME, "type": NOT_ITEMS,
              "transform": CODING, "transformcolor": CODING, "invtransform": CODING,
              "completed": NOT_ITEMS, "beta": "loaded, never tested"},
        new={"index": D2R_NAME, "chrtransform": CODING,
             "flippyfile": PICTURE, "invfile": PICTURE, "dropsound": PICTURE, "dropsfxframe": PICTURE, "usesound": PICTURE,
             "*ladderseason": OTHER_BANK, "disablechronicle": OTHER_BANK},
        new_rows={name: "a heading, not an item" for name in
                  ("armor", "elite uniques", "rings", "class specific", "warlock class pack")},
    ),
    "setitems": Rule(
        key=(ROW, ROW),
        source=set_items,
        cols=ITEM_MODS | empty("add func", *(f"{part}{n}" for n in range(3, 10) for part in ("prop", "par", "min", "max")),
                               *(f"a{part}{n}{half}" for n in range(1, 6) for half in "ab"
                                 for part in ("prop", "par", "min", "max"))) | {
            "item": "item", "lvl": ANY_LEVEL, "lvl req": requirement("level"), "rarity": "gap",
            "cost mult": always("0"), "cost add": "price",
        },
        kept={"mod*": TAKEN, "level": TAKEN},
        new={"index": D2R_NAME, "set": CODING, "spawnable": CODING,
             "chrtransform": CODING, "invtransform": CODING, "invfile": PICTURE, "flippyfile": PICTURE,
             "dropsound": PICTURE, "dropsfxframe": PICTURE, "usesound": PICTURE, "*ladderseason": OTHER_BANK},
    ),
    "sets": Rule(
        key=(ROW, ROW),
        source=set_bonuses,
        cols=FULL_SET | empty(*(f"p{part}{n}{half}" for n in range(2, 6) for half in "ab"
                                for part in ("code", "param", "min", "max"))),
        kept={"mod*": TAKEN, "name": D2R_NAME},
        new={"index": D2R_NAME, "uiclass": OTHER_BANK},
    ),
})
