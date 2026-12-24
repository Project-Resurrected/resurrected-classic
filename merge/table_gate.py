"""Compare a built mod with the 1.06b reference, cell by cell. Exit 0 only when a ported table has no open difference.

    python merge/table_gate.py [--built <folder that holds the build's data/>]     (default: out/)

It fails on
  * a cell the rules take from 1.06b that the build does not hold (a patch or a wrong merge changed it);
  * a 1.06b column that differs from D2R, or that 1.06b reads and D2R lacks, and is in neither `cols` nor `kept`;
  * a column only D2R has that holds a value in a Classic row and is in neither `cols` nor `new`;
  * a Classic row on one side only that is in neither `kept_rows` nor `new_rows`;
  * a D2R-only skill or missile a 1.06b monster, skill or missile leads to, whose reason says none does (reach.py);
  * a cell of either bank that differs from D2R's and that no rule or `PATCHED` entry claims;
  * a skill or missile whose damage or mana cost at level 1, 10 or 20 is not 1.06b's (skill_damage.py).
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

from merge_106b import as_dict, classic_rows, expected, off_rows, pairs, source_table
from reference import BANKS, ROOT, Reference, d2r_table
import skill_damage
from reach import reachable
from rules import PATCHED, RULES, UNREACHED, add_rows, decided, load

from modkit.tsv import Table


def norm(value: str) -> str:
    return "" if value.strip() in ("", "0", "xxx") else value.strip()


def gate(name: str, rule, source, d2r, built, reads=lambda column: True) -> list[str]:
    """Open differences as 'table.row.column: ...'. reads(column): does 1.06b's code use the column?"""
    problems = []
    if rule:
        add_rows(rule, source, d2r)
    if built.header != d2r.header or len(built.rows) != len(d2r.rows):
        return [f"{name}: the build's columns or row count differ from D2R's"]
    if any(len(a) != len(b) for a, b in zip(d2r.rows, built.rows)):
        return [f"{name}: a row of the build has more or fewer cells than D2R's"]
    original = {id(b): a for a, b in zip(d2r.rows, built.rows)}
    claimed = set()
    taken = {c.lower() for c in rule.cols} if rule else set()
    if rule:
        for column in {c.lower() for c in source.header} - {c.lower() for c in d2r.header}:
            if (reads(column) and not decided(column, rule.kept)
                    and any(norm(as_dict(source, row)[column]) for row in source.records())):
                problems.append(f"{name}.{column}: 1.06b reads this column and D2R has none, no rule")
        matched = set()
        for src, row in pairs(rule, source, built):
            key = src[rule.key[0].lower()]
            if row is None:
                if not decided(key, rule.kept_rows):
                    problems.append(f"{name}.{key}: no Classic row in D2R")
                continue
            matched.add(id(row))
            before = as_dict(d2r, original[id(row)])
            now = as_dict(built, row)
            for column, want in expected(rule, src, before).items():
                claimed.add((id(row), column.lower()))
                if norm(now[column.lower()]) != norm(want):
                    problems.append(f"{name}.{key}.{column}: 1.06b {want!r}, build {now[column.lower()]!r}")
            for column, value in src.items():
                if (column in before and column not in taken and norm(value) != norm(before[column])
                        and not decided(column, rule.kept)):
                    problems.append(f"{name}.{key}.{column}: 1.06b {value!r}, D2R {before[column]!r}, no rule")
            for column, value in before.items():
                if (column not in src and column not in taken and column != "version" and not column.startswith("*")
                        and norm(value) and not decided(column, rule.new)):
                    problems.append(f"{name}.{key}.{column}: only D2R has it ({value!r}), no rule")
        for row in off_rows(rule, built):
            for column, want in rule.off.items():
                claimed.add((id(row), column))
                if as_dict(built, row)[column] != want:
                    problems.append(f"{name}.{row[0]}.{column}: a version 1 row is still on")
        for key, row in classic_rows(rule, built).items():
            if id(row) not in matched and not decided(key, rule.new_rows):
                problems.append(f"{name}.{key}: Classic row 1.06b does not have, no rule")
            for column, want in rule.values.get(key, {}).items():
                claimed.add((id(row), column.lower()))
                if norm(got := as_dict(built, row)[column.lower()]) != norm(want):
                    problems.append(f"{name}.{key}.{column}: 1.06b {want!r}, build {got!r}")
    for row in built.rows:
        for column, was, now in zip(built.header, original[id(row)], row):
            if was != now and (id(row), column.lower()) not in claimed and (name, row[0], column) not in PATCHED:
                problems.append(f"{name}.{row[0]}.{column}: changed {was!r} to {now!r}, no rule")
    return problems


def unreached(reference: Reference, built: Path) -> list[str]:
    """Rows a rule calls unreachable that something in 1.06b's tables leads to."""
    if not {"skills", "missiles"} <= set(RULES):
        return []
    known = {name: {as_dict(source, row)["id"] for row in source.records()}
             for name in ("skills", "missiles") for source in [reference.table(name)]}
    known["monstats"] = {str(i) for i, _ in enumerate(reference.table("monstats").records())}
    problems = []
    for bank, folder in BANKS.items():
        tables = {name: Table.parse(name, path.read_text("latin-1")) if (path := built / folder / f"{name}.txt").is_file()
                  else d2r_table(name, bank) for name in ("monstats", "skills", "missiles")}
        for (name, key), source in reachable(tables, known).items():
            if next((why for row, why in RULES[name].new_rows.items() if decided(key, {row: why})), UNREACHED) == UNREACHED:
                problems.append(f"{bank}/{name}.{key}: {source} leads to it")
    return problems


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--built", type=Path, default=ROOT / "out")
    built = parser.parse_args(argv).built
    load()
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
            source, table = source_table(name, reference) if rule else None, Table.parse(name, path.read_text("latin-1"))
            problems += [f"{bank}/{p}" for p in gate(name, rule, source, d2r_table(name, bank), table, reference.reads)]
    problems += unreached(reference, built)
    problems += skill_damage.check(reference, built)
    for problem in problems[:60]:
        print(problem)
    print(f"{'FAIL' if problems else 'PASS'}: {count} table(s), {len(problems)} open difference(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
