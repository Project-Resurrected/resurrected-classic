"""Magic prefixes and suffixes, the names of rare items, and superior items.

D2R keeps 1.06b's affixes at their own row numbers as version 0 and blanked those that can never roll. But its picker
(0x58c940) skips a row with frequency 0, which is every one of them, so Classic items roll from the version 1 rows
behind them. This port turns that round. No row moves or is added: an item's save holds the row number.
"""
from properties import mod
from rules import CODING, NOT_ITEMS, ROW, Rule, absent, always, port, requirement

NEVER = ("never rolls in 1.06b either: not spawnable, or only for item types the picker does not know "
         "(charm and orb; D2Common 0x6fdba0f0)")
TYPES = "same item types, written as itype and etype in D2R (merge/tests/test_items.py compares every one)"
FLAGS = ("armor", "weapon", "shield", "scepter", "wand", "staff", "bow", "boots", "gloves", "belt", "ring", "amulet")
SLOTS = {}
for n in "123":
    SLOTS |= mod(f"mod{n}", (f"mod{n}code", f"mod{n}param", f"mod{n}min", f"mod{n}max"))


def affixes(never: tuple[int, ...]) -> Rule:
    return Rule(
        key=(ROW, ROW),
        cols=SLOTS | {
            "spawnable": "spawnable", "level": "level", "group": "group", "levelreq": requirement("level"),
            "maxlevel": absent, "rare": always("1"),  # rares use the same picker (0x6fdc2090)
            # Equal odds. D2R gives the last row in the pool one share more, so a share has to be small.
            "frequency": always("100"),
        },
        kept=dict.fromkeys(FLAGS, TYPES) | {
            "transformcolor": CODING, "transform": CODING, "nummods": CODING, "effect?": NOT_ITEMS},
        new={"itype?": TYPES, "etype?": TYPES},
        kept_rows={str(row): NEVER for row in never},
        off={"spawnable": "0", "frequency": "0"},
    )


NAMES = "only the words in a rare item's name: about one in four is allowed on slightly different weapon or armour types"
NAME_PRICE = ("D2R has no price for a name. 1.06b's are 0, except for ten names of belts that add the belt's base price once more "
              "(D2Common 0x6fdbe190)")
RARE_NAMES = Rule(key=(ROW, ROW), cols={}, new={"itype?": NAMES, "etype?": NAMES},
                  kept=dict.fromkeys((*FLAGS, "name", "helm", "sword", "axe", "mace", "spear"), NAMES)
                  | dict.fromkeys(("add", "multiply", "divide"), NAME_PRICE))

port({
    "magicprefix": affixes((0, 9, 10, 11, 20, 21, 22, 23, 30, 43, 44, 45, 46, 47, 50, 51, 53, 61, 62, 70, 72, 73, 79, 81,
                            82, 88, 90, 91, 97, 99, *range(115, 117), *range(118, 128))),
    "magicsuffix": affixes((4, 9, 62, 69, 100, 103)),
    "rareprefix": RARE_NAMES,
    "raresuffix": RARE_NAMES,
    "qualityitems": Rule(
        key=(ROW, ROW),
        cols={column: take for column, take in SLOTS.items() if column[3] in "12"},
        kept={"nummods": CODING, "effect?": "a designer's note"} | dict.fromkeys(
            ("level", "multiply", "add"), "1.06b never loads it (0x6fd8f888): a superior item costs what its properties cost"),
    ),
})
