"""What the port takes from each 1.06b table, one Rule per D2R table.

Start here when porting a table: run the gate, then place every column it names.

`cols` maps a D2R column to its 1.06b column, or to a function (1.06b row, D2R row) -> value where the two tables do not
mean the same thing. `kept` names every 1.06b column (fnmatch patterns) whose D2R cell stays although it differs, with the
reason: the gate (table_gate.py) fails on a difference that is in neither. Rows are dicts with lower-case column names.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Callable, Union

Row = dict[str, str]


@dataclass
class Rule:
    key: tuple[str, str]  # the row key's column in 1.06b and in D2R
    cols: dict[str, Union[str, Callable[[Row, Row], object]]]
    kept: dict[str, str] = field(default_factory=dict)
    kept_rows: dict[str, str] = field(default_factory=dict)  # 1.06b rows D2R has no row for


def one_hand(column: str):
    """1.06b fills both damage pairs on every weapon; D2R leaves the pair a weapon cannot use empty."""
    return lambda src, d2r: "" if src["2handed"] == "1" and d2r["1or2handed"] != "1" else src[column]


def two_hand(column: str):
    return lambda src, d2r: src[column] if src["2handed"] == "1" else ""


def thrown(column: str):
    return lambda src, d2r: src[column] if src["throwable"] == "1" else ""


M3, M6 = "not ported yet: milestone 3", "not ported yet: milestone 6"
CODING = "same meaning, written another way in D2R"

RULES: dict[str, Rule] = {
    "weapons": Rule(
        key=("code", "code"),
        cols={
            "mindam": one_hand("mindam"), "maxdam": one_hand("maxdam"),
            "2handmindam": two_hand("2handmindam"), "2handmaxdam": two_hand("2handmaxdam"),
            "minmisdam": thrown("minmisdam"), "maxmisdam": thrown("maxmisdam"),
            "rangeadder": "rangeadder",
        },
        kept={
            "type": CODING, "hit class": CODING, "ubercode": CODING, "name": CODING,
            "uniqueinvfile": "picture", "hasinv": CODING, "missiletype": CODING, "unique": CODING,
            "rarity": M6, "level": M6, "spawnable": M6, "cost": M6, "nightmareupgrade": M6, "hellupgrade": M6,
            "*min": M6, "*max": M6, "*magiclvl": M6,  # vendor stock
            "strbonus": M3, "dexbonus": M3, "reqstr": M3, "reqdex": M3, "1or2handed": M3, "gemsockets": M3,
            "durability": M3, "nodurability": M3, "minstack": M3, "maxstack": M3,
        },
    ),
}

# Cells a patches/ file changes on purpose: (table, first column, column).
PATCHED: set[tuple[str, str, str]] = set()
