"""Write the 1.06b rules into D2R's tables: generated/data/global/excel/ and its base/ folder (git-ignored).

    python merge/merge_106b.py

Only version 0 rows change: they are the ones a Classic character uses, from base/. The other bank gets the same values
because modkit validates it. The loot filter reads its tables from the installed mod, so the ones no rule ports yet are
added to base/ as D2R has them. Run the gate (table_gate.py) after a build.
"""
from __future__ import annotations

import shutil

from reference import BANKS, ROOT, Reference, d2r_table
from rules import ROW, RULES, Row, Rule, add_rows, decided, load

OUT = ROOT / "generated"
FILTER_TABLES = ("weapons", "armor", "misc", "itemtypes", "itemstatcost", "skills")  # what the loot filter reads


def as_dict(table, row: list[str]) -> Row:
    return {name.lower(): value for name, value in reversed(list(zip(table.header, row)))}  # the first of a repeated name


def numbered(table):
    """(row as a dict that also holds its number, row) for each record."""
    for number, row in enumerate(table.records()):
        yield as_dict(table, row) | {ROW: str(number) if row[0] else ""}, row


def classic_rows(rule: Rule, target) -> dict[str, list[str]]:
    """The rows a Classic character uses, by lower-case key. In a table without versions they end at "Expansion"."""
    classic = {}
    end = next((row for row in target.rows if not target.is_record(row)), None)
    last = len(target.rows) if end is None or target.has_col("version") else target.rows.index(end)
    for cells, row in list(numbered(target))[:last]:
        if cells.get("version", "0") in ("", "0") and cells[rule.key[1].lower()]:
            key = cells[rule.key[1].lower()].lower()
            if key in classic and not decided(key, rule.new_rows):  # nothing is ported to a row only D2R has
                raise ValueError(f"{target.name}: two Classic rows for {key!r}")
            classic[key] = row
    return classic


def pairs(rule: Rule, source, target):
    """(1.06b row as a dict, D2R row) for each 1.06b row, D2R row None when it has none."""
    classic = classic_rows(rule, target)
    for cells, _ in numbered(source):
        key = cells[rule.key[0].lower()]
        if key and key != "xxx":
            yield cells, classic.get(key.lower())


def expected(rule: Rule, source: Row, d2r: Row) -> dict[str, str]:
    return {column: str(take(source, d2r) if callable(take) else source[take.lower()])
            for column, take in rule.cols.items()}


def off_rows(rule: Rule, target) -> list[list[str]]:
    return [row for row in target.records() if rule.off and target.get(row, "version") == "1"]


def convert(rule: Rule, source, target):
    """D2R's table with the rule applied. A 1.06b row D2R lacks must be named in rule.kept_rows."""
    add_rows(rule, source, target)
    for cells, row in pairs(rule, source, target):
        if row is None:
            if not decided(cells[rule.key[0].lower()], rule.kept_rows):
                raise KeyError(f"{target.name}: D2R has no Classic row for {cells[rule.key[0].lower()]!r}")
            continue
        target.update(row, expected(rule, cells, as_dict(target, row)))
    for row in off_rows(rule, target):
        target.update(row, rule.off)
    classic = classic_rows(rule, target)
    for key, cells in rule.values.items():
        target.update(classic[key], cells)
    return target


def source_table(name: str, reference: Reference):
    rule = RULES[name]
    return rule.source(reference) if rule.source else reference.table(name)


def main() -> None:
    load()
    reference = Reference()
    if OUT.exists():
        shutil.rmtree(OUT)
    for name, rule in RULES.items():
        source = source_table(name, reference)
        for bank, folder in BANKS.items():
            path = OUT / folder / f"{name}.txt"
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(convert(rule, source, d2r_table(name, bank)).text().encode("latin-1"))
    unported = [name for name in FILTER_TABLES if name not in RULES]
    for name in unported:
        (OUT / BANKS["base"] / f"{name}.txt").write_bytes(d2r_table(name).text().encode("latin-1"))
    print(f"wrote {len(RULES)} table(s), and {len(unported)} unchanged for the loot filter, to {OUT}")


if __name__ == "__main__":
    main()
