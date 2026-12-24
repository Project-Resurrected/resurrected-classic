"""Which D2R-only skills and missiles a Classic monster, skill or missile leads to, through the tables' own references.

Starts at 1.06b's monsters, skills and missiles and follows every cell that names a skill, missile or summon. A row that
only D2R's code picks is not seen here.
"""
from __future__ import annotations

import re

from merge_106b import as_dict

REFERENCES = {
    "monstats": {"missiles": r"miss[acs]\w*", "skills": r"skill[1-8]"},
    "skills": {"missiles": r"(srv|clt)missile[a-d]?", "skills": r"sumskill\d", "monstats": "summon"},
    "missiles": {"missiles": r"explosionmissile|(clt)?(hit)?submissile\d", "skills": "skill"},
}
NAME = {"monstats": "id", "skills": "skill", "missiles": "missile"}
NUMBER = {"monstats": "*hcidx", "skills": "*id", "missiles": "*id"}


def reachable(tables, known: dict[str, set[str]]) -> dict[tuple[str, str], str]:
    """(table, number) -> what leads there, for every row outside `known`, the numbers 1.06b's own rows have."""
    rows = {name: {cells[NAME[name]].lower(): cells for row in reversed(list(table.records()))
                   if (cells := as_dict(table, row))[NAME[name]]} for name, table in tables.items()}
    todo = [(name, key, "1.06b") for name in rows for key, cells in rows[name].items() if cells[NUMBER[name]] in known[name]]
    seen, found = {(name, key) for name, key, _ in todo}, {}
    while todo:
        name, key, _ = todo.pop()
        for target, pattern in REFERENCES[name].items():
            for column, value in rows[name][key].items():
                there = (target, value.strip().lower())
                if re.fullmatch(pattern, column) and there[1] in rows[target] and there not in seen:
                    seen.add(there)
                    todo.append((*there, key))
                    number = rows[target][there[1]][NUMBER[target]]
                    if number not in known[target]:
                        found[target, number] = f"{name}.{key}"
    return found
