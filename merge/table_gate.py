"""Compare a built mod with the 1.06b reference, cell by cell. Exit 0 only when every difference is accounted for.

    python merge/table_gate.py [--built <folder that holds the build's data/>]     (default: out/)

It fails on
  * a cell the rules take from 1.06b that the build does not hold (a patch or a wrong merge changed it);
  * a 1.06b column that differs from D2R and is in neither the rule's `cols` nor its `kept`;
  * a cell of either bank that differs from D2R's and that no rule or `PATCHED` entry claims.
"""
from __future__ import annotations

import argparse
import sys
from fnmatch import fnmatchcase
from pathlib import Path

from merge_106b import as_dict, expected, pairs
from reference import BANKS, ROOT, Reference, d2r_table
from rules import PATCHED, RULES

from modkit.tsv import Table


def norm(value: str) -> str:
    return "" if value.strip() in ("", "0", "xxx") else value.strip()


def gate(name: str, rule, source, d2r, built) -> list[str]:
    """Open differences as 'table.row.column: ...'."""
    problems = []
    if built.header != d2r.header or len(built.rows) != len(d2r.rows):
        return [f"{name}: the build's columns or row count differ from D2R's"]
    original = {id(b): a for a, b in zip(d2r.rows, built.rows)}
    claimed = set()
    taken = {c.lower() for c in rule.cols} if rule else set()
    if rule:
        for src, row in pairs(rule, source, built):
            key = src[rule.key[0].lower()]
            if row is None:
                if key not in rule.kept_rows:
                    problems.append(f"{name}.{key}: no Classic row in D2R")
                continue
            before = as_dict(d2r, original[id(row)])
            now = as_dict(built, row)
            for column, want in expected(rule, src, before).items():
                claimed.add((id(row), column.lower()))
                if norm(now[column.lower()]) != norm(want):
                    problems.append(f"{name}.{key}.{column}: 1.06b {want!r}, build {now[column.lower()]!r}")
            for column, value in src.items():
                if (column in before and column not in taken and norm(value) != norm(before[column])
                        and not any(fnmatchcase(column, pattern) for pattern in rule.kept)):
                    problems.append(f"{name}.{key}.{column}: 1.06b {value!r}, D2R {before[column]!r}, no rule")
    for row in built.rows:
        for column, was, now in zip(built.header, original[id(row)], row):
            if was != now and (id(row), column.lower()) not in claimed and (name, row[0], column) not in PATCHED:
                problems.append(f"{name}.{row[0]}.{column}: changed {was!r} to {now!r}, no rule")
    return problems


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--built", type=Path, default=ROOT / "out")
    built = parser.parse_args(argv).built
    reference = Reference()
    problems, count = [], 0
    for bank, folder in BANKS.items():
        for name in sorted(set(RULES) | {p.stem for p in (built / folder).glob("*.txt")}):
            count += 1
            path = built / folder / f"{name}.txt"
            if not path.is_file():
                problems.append(f"{bank}/{name}: not in the build (run merge_106b.py, then modkit build)")
                continue
            rule = RULES.get(name)
            problems += [f"{bank}/{p}" for p in gate(name, rule, reference.table(name) if rule else None,
                                                     d2r_table(name, bank), Table.parse(name, path.read_text("latin-1")))]
    for problem in problems[:60]:
        print(problem)
    print(f"{'FAIL' if problems else 'PASS'}: {count} table(s), {len(problems)} open difference(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
