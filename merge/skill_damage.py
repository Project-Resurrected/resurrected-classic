"""What every damage skill and missile does at levels 1, 10 and 20: 1.06b's own tables against the build's.

table_gate.py runs this. It works out both games' sums from their columns, so a wrong mapping in merge/ports/skills.py
shows here even though the gate, which asks that same port, is satisfied. Values are in 1/256 points, before resistances,
masteries and the player's gear.
"""
from __future__ import annotations

from merge_106b import as_dict
from reference import BANKS, Reference

from modkit.tsv import Table

LEVELS = (1, 10, 20)
BRACKETS = (8, 16, 22, 28)  # D2R's per-level cells: levels 2-8, 9-16, 17-22, 23-28, 29 on
LENGTH_BRACKETS = (8, 16)
FIRST_POINT = {93, 98, 205, 231, 232}  # 1.06b missiles whose lightning minimum is always 1 (D2Game 0x6fcce505)
# D2R-only missile: the 1.06b row that does the same monster's damage
SAME_DAMAGE = {643: ("skills", 48), 675: ("missiles", 144), 676: ("skills", 36), 677: ("skills", 15), 678: ("skills", 48),
               681: ("missiles", 240)}
IN_CODE = {45: (75, 5), 139: (30, 5), 194: (150, 0)}  # length from Param cells: Ice Blast, Stun, Diablo's cold

FREE = {119}  # Sanctuary: 1.06b's row has a cost that its code never takes (D2Game 0x6fd4bb80, 0x6fd4a6b0)


def num(cell: str) -> int:
    return int(cell.strip() or 0)


def bracketed(base: int, cells: list[int], level: int, limits: tuple[int, ...]) -> int:
    """D2R: each level adds the cell of the bracket it is in."""
    return base + sum(cells[sum(step > limit for limit in limits)] for step in range(2, level + 1))


def damage_106b(row: dict[str, str], level: int, first_point: bool = False, names=("mindam", "maxdam", "levdam", "elev", "elevlen")):
    low, high, lev, elev, elevlen = names
    shift, up = num(row["hitshift"]), level - 1
    sums = [(num(row[low]) + up * num(row[lev])) << shift, (num(row[high]) + up * num(row[lev])) << shift,
            (num(row["emin"]) + up * num(row[elev])) << shift, (num(row["emax"]) + up * num(row[elev])) << shift]
    if first_point:
        sums[2] = 256
    length = IN_CODE.get(num(row["id"])) if low == "mindam" else None
    base, step = length or (num(row["elen"]), num(row[elevlen]))
    return sums + [base + up * step]


def damage_d2r(row: dict[str, str], level: int, names=("mindam", "maxdam", "eminlev", "emaxlev")):
    low, high, elow, ehigh = names
    shift = num(row["hitshift"])
    pairs = ((low, "minlevdam"), (high, "maxlevdam"), ("emin", elow), ("emax", ehigh))
    sums = [bracketed(num(row[base]), [num(row[f"{lev}{i}"]) for i in range(1, 6)], level, BRACKETS) << shift for base, lev in pairs]
    return sums + [bracketed(num(row["elen"]), [num(row[f"elevlen{i}"]) for i in range(1, 4)], level, LENGTH_BRACKETS)]


def mana(row: dict[str, str], level: int) -> int:
    """The same in both games; the build's floor of one point is `minmana`."""
    return (num(row["mana"]) + (level - 1) * num(row["lvlmana"])) << num(row["manashift"])


def by_id(table: Table, column: str) -> dict[int, dict[str, str]]:
    rows: dict[int, dict[str, str]] = {}
    for row in table.records():
        cells = as_dict(table, row)
        if cells[column].strip():
            rows.setdefault(num(cells[column]), cells)
    return rows


def skills(source: Table, built: Table) -> list[str]:
    problems, new = [], by_id(built, "*id")
    lightning = {20, 49, 53}  # these fire the missiles 205, 98 and 93 of FIRST_POINT
    for i, old in by_id(source, "id").items():
        for level in LEVELS:
            for what, want, got in (("damage", damage_106b(old, level, i in lightning), damage_d2r(new[i], level)),
                                    ("mana", 0 if i in FREE else mana(old, level), mana(new[i], level))):
                if want != got:
                    problems.append(f"skills.{old['skill']}: {what} at level {level} is {got}, 1.06b {want}")
        if num(old["srcdam"]) in (1, 2) and num(new[i]["srcdam"]) not in (0, 64 * num(old["srcdam"])):
            problems.append(f"skills.{old['skill']}: weapon damage {new[i]['srcdam']}/128, 1.06b {old['srcdam']}/2")
        if any(new[i][c].strip() for c in ("dmgsympercalc", "edmgsympercalc", "elensympercalc", "localdelay", "globaldelay")):
            problems.append(f"skills.{old['skill']}: a synergy or a casting delay")
        problems += [f"skills.{old['skill']}.{c}: a synergy" for c, cell in new[i].items() if ".blvl)" in cell]
    return problems


MISSILE_CELLS = ("mindamage", "maxdamage", "levdamage", "elevel", "elevellen")


def missiles(source: Table, built: Table) -> list[str]:
    problems, new = [], by_id(built, "*id")
    for i, old in by_id(source, "id").items():
        if num(old["skill"]):  # does the skill's damage
            continue
        for level in LEVELS:
            want = damage_106b(old, level, i in FIRST_POINT, MISSILE_CELLS)
            got = damage_d2r(new[i], level, ("mindamage", "maxdamage", "minelev", "maxelev"))
            if want != got:
                problems.append(f"missiles.{old['missile']}: damage at level {level} is {got}, 1.06b {want}")
    return problems


def copies(reference: Reference, built: Table) -> list[str]:
    problems, new = [], by_id(built, "*id")
    for i, (name, same) in SAME_DAMAGE.items():
        old = by_id(reference.table(name), "id")[same]
        for level in LEVELS:
            want = damage_106b(old, level, names=MISSILE_CELLS) if name == "missiles" else damage_106b(old, level)
            got = damage_d2r(new[i], level, ("mindamage", "maxdamage", "minelev", "maxelev"))
            if want != got:
                problems.append(f"missiles.{new[i]['missile']}: damage at level {level} is {got}, 1.06b {want}")
    return problems


def check(reference: Reference, built) -> list[str]:
    problems = []
    for bank, folder in BANKS.items():
        for name, compare in (("skills", skills), ("missiles", missiles)):
            path = built / folder / f"{name}.txt"
            if path.is_file():
                table = Table.parse(name, path.read_text("latin-1"))
                problems += [f"{bank}/{p}" for p in compare(reference.table(name), table)]
                if name == "missiles":
                    problems += [f"{bank}/{p}" for p in copies(reference, table)]
    return problems
