"""How a port says what it takes from a 1.06b table: one Rule per D2R table, in merge/ports/<area>.py.

Start here when porting a table: run the gate, then place every column it names.

`cols` maps a D2R column to its 1.06b column, or to a function (1.06b row, D2R row) -> value where the two tables do not
mean the same thing. `kept` names every 1.06b column (fnmatch patterns) whose D2R cell stays although it differs or that
D2R lacks, `new` every column only D2R has, both with the reason: the gate (table_gate.py) fails on anything that is in
none of them. Rows are dicts with lower-case column names. A key of ROW matches rows by number, for a table whose names
repeat; a D2R row without a name is no match, because D2R blanked the rows it dropped.
"""
from __future__ import annotations

import json
from dataclasses import dataclass, field
from fnmatch import fnmatchcase
from importlib import import_module
from pathlib import Path
from typing import Callable, Union

Row = dict[str, str]
ROW = "#"


@dataclass
class Rule:
    key: tuple[str, str]  # the row key's column in 1.06b and in D2R
    cols: dict[str, Union[str, Callable[[Row, Row], object]]]
    kept: dict[str, str] = field(default_factory=dict)
    new: dict[str, str] = field(default_factory=dict)
    kept_rows: dict[str, str] = field(default_factory=dict)  # 1.06b rows D2R has no row for (patterns)
    new_rows: dict[str, str] = field(default_factory=dict)  # Classic rows 1.06b does not have (patterns, the first one counts)
    values: dict[str, dict[str, str]] = field(default_factory=dict)  # new row -> the cells that carry a 1.06b value
    source: Union[Callable, None] = None  # (Reference) -> Table, when 1.06b's table of that name is laid out differently
    off: dict[str, str] = field(default_factory=dict)  # cells for the version 1 rows, which Classic items roll too
    added: bool = False  # append the source rows D2R lacks


def decided(name: str, patterns: dict[str, str]) -> bool:
    return any(fnmatchcase(name, pattern) for pattern in patterns)


def absent(src: Row, d2r: Row) -> str:
    """For a D2R column 1.06b has no counterpart of, where D2R's value would show."""
    return ""


def always(value: str):
    return lambda src, d2r: value


def requirement(column: str):
    """The level an affix or set of this level asks for: three quarters of it, at least 1 (D2Common 0x6fdbd2c0)."""
    return lambda src, d2r: str(max(1, int(src[column]) * 3 // 4))


def one_hand(column: str):
    """1.06b fills both damage pairs on every weapon; D2R leaves the pair a weapon cannot use empty."""
    return lambda src, d2r: "" if src["2handed"] == "1" and d2r["1or2handed"] != "1" else src[column]


def add_rows(rule: Rule, source, target) -> None:
    if rule.added:
        have = {target.get(row, rule.key[1]).lower() for row in target.records()}
        for row in source.records():
            if source.get(row, rule.key[0]).lower() not in have:
                target.append({rule.key[1]: source.get(row, rule.key[0])})


def two_hand(column: str, shot: str):
    """`shot`: 1.06b takes an arrow's damage from the one-hand pair (D2Game 0x6fcce3ce, stats 21 and 22)."""
    return lambda src, d2r: src[shot if src["type"] in LAUNCHERS else column] if src["2handed"] == "1" else ""


def thrown(column: str):
    return lambda src, d2r: src[column] if src["throwable"] == "1" else ""


def levelreq(src: Row, d2r: Row) -> str:
    """1.06b asks only for level 25 on an exceptional base (D2Common 0x6fdbd170); affixes raise it.

    Exceptional: no better version, not a quest item, no throwing potion (type 38).
    """
    return "25" if src["ubercode"] == "0" and src["quest"] in ("", "0") and src["type"] != "38" else ""


def gamble_cost(share: int = 1):
    """1.06b's price in a gamble window (D2Common 0x6fdbe190); D2R reads it here with the gambling hooks on."""
    return lambda src, d2r: min(800000, (int(src["cost"] or 0) * 5 + 600) * 5 // share)


def drops(column: str):
    """D2R's own value stays on items that never drop: quest items, and the rows only Act 5 uses."""
    return lambda src, d2r: src[column] if d2r["spawnable"] == "1" else d2r[column]


def stock(**given) -> dict:
    """The vendor columns. 1.06b's vendors skip an item that is not spawnable (D2Game 0x6fd25bf0)."""
    def of(column):
        return lambda src, d2r: src[column.lower()] if src["spawnable"] == "1" else ""
    cols = {f"{vendor}{part}": of(f"{vendor}{part}") for vendor in VENDORS for part in ("Min", "Max", "MagicMin", "MagicMax")}
    cols |= {f"Hratli{part}": of(f"Hralti{part}") for part in ("Min", "Max", "MagicMin", "MagicMax")}
    return cols | {f"{vendor}MagicLvl": f"{vendor}MagicLvl" for vendor in VENDORS} | given


VENDORS = ("Charsi", "Gheed", "Akara", "Fara", "Lysander", "Drognan", "Alkor", "Ormus", "Elzix", "Asheara", "Cain",
           "Halbu", "Jamella")  # and Hratli, whom 1.06b's tables and loader spell Hralti
LAUNCHERS = ("27", "35")  # 1.06b item types: bow, crossbow
M3, M6 = "not ported yet: milestone 3", "not ported yet: milestone 6"
CODING = "same meaning, written another way in D2R"
ACT5 = "only used in Act 5"
PICTURE = "picture"
SPAWNABLE = "D2R also marks exceptional bases and three armors; classic-rules leaves them out of drops, stands and racks (item_base.h)"
UNREACHED = "no 1.06b monster, skill or missile leads to it"  # checked: reach.py
NOT_ITEMS = "1.06b reads this column in another table"

ITEM_KEPT = {  # the same answer in weapons, armor and misc
    "type": CODING, "name": CODING, "ubercode": CODING, "sound": CODING, "bodyloc?": CODING, "throwable": CODING,
    "uniqueinvfile": PICTURE, "spawnable": SPAWNABLE,
    "hralti*": "this spelling is taken as Hratli*",
    "completed": "development flag; unfinished rows still drop",
    "unique": "in D2R it would stop normal drops",
}
ITEM_NEW = {
    "namestr": CODING, "normcode": CODING, "ultracode": CODING, "usesound": CODING, "dropsound": CODING,
    "dropsfxframe": CODING, "type2": CODING, "gemapplytype": CODING, "questdiffcheck": CODING, "setinvfile": PICTURE,
    "larzuk*": ACT5, "anya*": ACT5, "malah*": ACT5, "nameable": ACT5,
}

# Cells a patches/ file changes on purpose: (table, first column, column).
PATCHED: set[tuple[str, str, str]] = set()
RULES: dict[str, Rule] = {}


def port(rules: dict[str, Rule], patched: set[tuple[str, str, str]] = frozenset()) -> None:
    """Called by each merge/ports/ file. Two files may not port the same table."""
    if twice := RULES.keys() & rules.keys():
        raise ValueError(f"ported twice: {sorted(twice)}")
    RULES.update(rules)
    PATCHED.update(patched)


def patched(name: str) -> set[tuple[str, str, str]]:
    """The cells a file in patches/ sets, for PATCHED."""
    ops = json.loads((Path(__file__).parents[1] / "patches" / name).read_text("utf-8"))["ops"]
    return {(op["table"], op["set"].get("description", op["key"]), column) for op in ops for column in op["set"]}


def load() -> None:
    for path in sorted((Path(__file__).parent / "ports").glob("*.py")):
        import_module(f"ports.{path.stem}")
