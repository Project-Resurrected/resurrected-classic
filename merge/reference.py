"""The 1.06b reference tables, read straight from the local d2-patches archives (never extracted into this repository).

`Reference()` refuses the archives when a SHA-256 differs from 106b-baseline.json, so nothing is ever converted from
another version. The folder is $D2_PATCHES, else the d2-patches folder beside the toolkit checkout or a parent of it.
"""
from __future__ import annotations

import hashlib
import json
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from toolkit_path import find_toolkit

TOOLKIT = find_toolkit(ROOT)
sys.path.insert(0, str(TOOLKIT))
from modkit.tsv import Table
from shared.classic_import import mpq

COMMON = "Classic/1.06b/D2Common.dll"  # loads every table
D2R_BUILD = "95032"  # D2R 3.4, the data players run


class BaselineError(Exception):
    pass


def patches_dir() -> Path:
    if os.environ.get("D2_PATCHES"):
        return Path(os.environ["D2_PATCHES"])
    for level in TOOLKIT.parents:
        if (level / "d2-patches").is_dir():
            return level / "d2-patches"
    raise BaselineError("d2-patches not found: set D2_PATCHES")


def verify(folder: Path, hashes: dict[str, str]) -> None:
    bad = []
    for name, want in hashes.items():
        path = folder / name
        if not path.is_file():
            bad.append(f"{name}: missing")
        elif hashlib.sha256(path.read_bytes()).hexdigest() != want:
            bad.append(f"{name}: SHA-256 differs from 106b-baseline.json")
    if bad:
        raise BaselineError("not the 1.06b reference:\n  " + "\n  ".join(bad))


class Reference:
    def __init__(self, folder: Path | None = None):
        folder = folder or patches_dir()
        baseline = json.loads((ROOT / "106b-baseline.json").read_text("utf-8"))
        archives = baseline["archives"]
        verify(folder, archives | {COMMON: baseline["binaries"][COMMON]})
        self._common = (folder / COMMON).read_bytes().lower()
        self.archives = [mpq.Archive(folder / name) for name in archives]  # the patch first, as the game reads them

    def reads(self, column: str) -> bool:
        """Does 1.06b look this column up in any table? Designers' notes and spreadsheet helpers are not in the DLL."""
        return b"\0" + column.lower().encode("latin-1") + b"\0" in self._common

    def table(self, name: str) -> Table:
        for archive in self.archives:
            try:
                raw = archive.read(f"data\\global\\excel\\{name}.txt")
            except KeyError:
                continue
            return clean(Table.parse(name, raw.decode("latin-1")))
        raise BaselineError(f"no {name}.txt in the 1.06b archives")


def clean(table: Table) -> Table:
    """1.06b cells carry stray spaces and quotes, and tables end in blank rows."""
    table.header = [c.strip() for c in table.header]
    table.rows = [[c.strip().strip('"') for c in row] for row in table.rows if any(c.strip() for c in row)]
    if any(any(row[len(table.header):]) for row in table.rows):
        raise BaselineError(f"{table.name}: a row has more cells than the header")
    return Table(table.name, table.header, table.rows)


BANKS = {"base": "data/global/excel/base", "excel": "data/global/excel"}  # base is the one a Classic character uses


def d2r_table(name: str, bank: str = "base") -> Table:
    """D2R's own table."""
    cache = Path(os.environ.get("MODKIT_CACHE") or TOOLKIT / "d2r-data")
    path = cache / D2R_BUILD / BANKS[bank] / f"{name}.txt"
    if not path.is_file():
        raise BaselineError(f"{path} is missing: run modkit fetch on a D2R {D2R_BUILD} install")
    return Table.parse(name, path.read_text("latin-1"))
