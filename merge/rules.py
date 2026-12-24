"""How a port says what it takes from a 1.06b table: one Rule per D2R table, in merge/ports/<area>.py.

Start here when porting a table: run the gate, then place every column it names.

`cols` maps a D2R column to its 1.06b column, or to a function (1.06b row, D2R row) -> value where the two tables do not
mean the same thing. `kept` names every 1.06b column (fnmatch patterns) whose D2R cell stays although it differs or that
D2R lacks, `new` every column only D2R has, both with the reason: the gate (table_gate.py) fails on anything that is in
none of them. Rows are dicts with lower-case column names.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from fnmatch import fnmatchcase
from importlib import import_module
from pathlib import Path
from typing import Callable, Union

Row = dict[str, str]


@dataclass
class Rule:
    key: tuple[str, str]  # the row key's column in 1.06b and in D2R
    cols: dict[str, Union[str, Callable[[Row, Row], object]]]
    kept: dict[str, str] = field(default_factory=dict)
    new: dict[str, str] = field(default_factory=dict)
    kept_rows: dict[str, str] = field(default_factory=dict)  # 1.06b rows D2R has no row for (patterns)
    new_rows: dict[str, str] = field(default_factory=dict)  # Classic rows 1.06b does not have (patterns, the first one counts)
    values: dict[str, dict[str, str]] = field(default_factory=dict)  # new row -> the cells that carry a 1.06b value
    source: str = ""  # the 1.06b table, when it has another name than D2R's


def decided(name: str, patterns: dict[str, str]) -> bool:
    return any(fnmatchcase(name, pattern) for pattern in patterns)


def absent(src: Row, d2r: Row) -> str:
    """For a D2R column 1.06b has no counterpart of, where D2R's value would show."""
    return ""


def one_hand(column: str):
    """1.06b fills both damage pairs on every weapon; D2R leaves the pair a weapon cannot use empty."""
    return lambda src, d2r: "" if src["2handed"] == "1" and d2r["1or2handed"] != "1" else src[column]


def two_hand(column: str, shot: str):
    """`shot`: 1.06b takes an arrow's damage from the one-hand pair (D2Game 0x6fcce3ce, stats 21 and 22)."""
    return lambda src, d2r: src[shot if src["type"] in LAUNCHERS else column] if src["2handed"] == "1" else ""


def thrown(column: str):
    return lambda src, d2r: src[column] if src["throwable"] == "1" else ""


LAUNCHERS = ("27", "35")  # 1.06b item types: bow, crossbow
M3, M6 = "not ported yet: milestone 3", "not ported yet: milestone 6"
CODING = "same meaning, written another way in D2R"
ACT5 = "only used in Act 5"
UNREACHED = "no 1.06b monster, skill or missile leads to it"  # checked: reach.py
NOT_ITEMS = "1.06b reads this column in another table"

# Cells a patches/ file changes on purpose: (table, first column, column).
PATCHED: set[tuple[str, str, str]] = set()
RULES: dict[str, Rule] = {}


def port(rules: dict[str, Rule], patched: set[tuple[str, str, str]] = frozenset()) -> None:
    """Called by each merge/ports/ file. Two files may not port the same table."""
    if twice := RULES.keys() & rules.keys():
        raise ValueError(f"ported twice: {sorted(twice)}")
    RULES.update(rules)
    PATCHED.update(patched)


def load() -> None:
    for path in sorted((Path(__file__).parent / "ports").glob("*.py")):
        import_module(f"ports.{path.stem}")
