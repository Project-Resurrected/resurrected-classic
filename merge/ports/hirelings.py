"""Mercenaries of Acts 1 to 3.

1.06b's generator (D2Common 0x6fdc2f60) draws life, defence, weapon and skill and adds up what each brings in levels and cost.
D2R's row has one start and a gain per level. The row's Level is the lowest a mercenary can have, its values are those of that
mercenary, and the gain leads to the best one at the highest level; #16's hook draws the level. The generator's tables are in
D2Common.dll, so they are read from the reference, not written down here.
"""
import struct
from itertools import product

from reference import COMMON, Table, d2r_table, patches_dir
from rules import ROW, Rule, port
from treasure import rows

BASE, STEPS = 0x6FDFD9C8, 0x6FDFDC28  # cost and level of a kind; what each difficulty adds
TRAITS = (  # first and number of choices of a kind, the choices, dwords in one
    (0x6FDFD93C, 0x6FDFD94C, 0x6FDFD9E8, 4),  # life: _, life, cost, level
    (0x6FDFD960, 0x6FDFD970, 0x6FDFDA48, 4),  # defence: _, defence, cost, level
    (0x6FDFD984, 0x6FDFD994, 0x6FDFDAA8, 6),  # weapon: _, _, least and most damage, cost, level
    (0x6FDFD9A8, 0x6FDFD9B8, 0x6FDFDB38, 5),  # skill: type, cost, level, skill level, string
)
MONSTER = (271, 338, 359)  # the monstats rows of the three kinds
SKILLS = {1: ("Fire Arrow",), 2: ("Cold Arrow",), 3: (), 4: ("Jab",), 5: (), 6: ("Charged Bolt", "Lightning"),
          7: ("Glacial Spike", "Chilling Armor", "Ice Blast"), 8: ("Inferno", "Fire Ball")}
TYPES = ((1, 2), (3, 4, 5), (8, 7, 6))  # 1.06b's skill types for D2R's hirelings of an act, in D2R's order
HIT = 4  # as for monsters: ports/monsters.py
COLUMNS = ["row", "Level", "HiringMaxLevelDifference", "Gold", "HP", "HP/Lvl", "Defense", "Def/Lvl", "Str", "Str/Lvl", "Dex", "Dex/Lvl",
           "AR", "AR/Lvl", "Dmg-Min", "Dmg-Max", "Dmg/Lvl", "HireDesc",
           *(f"Resist{e}{part}" for e in ("Fire", "Cold", "Lightning", "Poison") for part in ("", "/Lvl")),
           *(f"{part}{i}" for i in range(1, 7) for part in ("Skill", "Mode", "Chance", "ChancePerLvl", "Level", "LvlPerLvl"))]


def reader(image: bytes):
    """dwords(address, count) of a DLL loaded at its own base."""
    header = struct.unpack_from("<I", image, 0x3C)[0]
    count, optional = struct.unpack_from("<H", image, header + 6)[0], struct.unpack_from("<H", image, header + 20)[0]
    base = struct.unpack_from("<I", image, header + 52)[0]
    sections = [struct.unpack_from("<4I", image, header + 24 + optional + 40 * i + 8) for i in range(count)]

    def dwords(address: int, number: int) -> tuple[int, ...]:
        for _, start, size, raw in sections:
            if start <= address - base <= start + size - 4 * number:
                return struct.unpack_from(f"<{number}i", image, raw + address - base - start)
        raise ValueError(f"0x{address:x} is not in the file")
    return dwords


def recruits(dwords, kind: int):
    """(level, life, defence, least damage, most damage, cost) of every mercenary of a kind in Normal."""
    cost, level = dwords(BASE + 8 * kind, 2)
    choices = []
    for first, number, table, size in TRAITS:
        start, some = dwords(first + 4 * kind, 1)[0], max(1, dwords(number + 4 * kind, 1)[0])
        choices.append([dwords(table + 4 * size * (start + i), size) for i in range(some)])
    for life, armor, weapon, skill in product(*choices):
        yield (level + life[3] + armor[3] + weapon[5] + skill[2], life[1], armor[1], weapon[2], weapon[3],
               cost + life[2] + armor[2] + weapon[4] + skill[1])


def skill_levels(dwords) -> dict[int, int]:
    first, number, table, size = TRAITS[3]
    return {row[0]: row[3] for row in (dwords(table + 4 * size * i, size) for i in range(12))}


def hireling(dwords, monster: dict[str, str], row: dict[str, str]) -> dict[str, object]:
    """The cells of one D2R row."""
    kind, difficulty = int(row["act"]) - 1, int(row["difficulty"]) - 1
    everyone = list(recruits(dwords, kind))
    low, high = ([edge(r[i] for r in everyone) for i in range(6)] for edge in (min, max))
    life, armor, levels, least, most, skill, cost = dwords(STEPS + 28 * difficulty, 7) if difficulty else (0, 0, 0, 1, 1, 0, 1)
    span = high[0] - low[0]
    first = {1: 0, 2: 22, 3: 46}[difficulty + 1] + (3, 9, 15)[kind]  # D2R's lowest Level of this kind and difficulty
    start = low[0] + levels
    level = start if int(row["level"]) == first else int(row["level"])  # nobody is hired from the higher ones
    gain = [round((high[i] - low[i]) / span) for i in range(3)]
    damage = round(4 * ((high[3] - low[3]) * least + (high[4] - low[4]) * most) / span)  # Dmg/Lvl counts eighths
    suffix = ("", "(n)", "(h)")[difficulty]
    number = TYPES[kind][int(row["id"]) % len(TYPES[kind])]
    out = {
        "Level": level, "HiringMaxLevelDifference": span + 1,
        "Gold": round((low[5] + high[5]) / 2 / (1 + 0.075 * span)) * cost,  # D2R adds 15% a level: right in the middle
        "HP": low[1] + life + gain[1] * (level - start), "HP/Lvl": gain[1],
        "Defense": low[2] + armor + gain[2] * (level - start), "Def/Lvl": gain[2],
        "AR": HIT * int(monster[f"a1tohit{suffix}"]),
        "Dmg-Min": low[3] * least + damage * (level - start) // 8, "Dmg-Max": low[4] * most + damage * (level - start) // 8, "Dmg/Lvl": damage,
        "HireDesc": f"strhirespecial{number if number < 3 else number - 1}" if number != 3 else "",
    }
    for element, column in (("Fire", "fire"), ("Cold", "cold"), ("Lightning", "light"), ("Poison", "poison")):
        out[f"Resist{element}"] = 100 if number == 5 and element == "Poison" else monster[f"{column}resist{suffix}"]
    taught = max(1, skill_levels(dwords)[number] + skill)  # D2R has no level 0
    old = {row[f"skill{i}"]: i for i in range(1, 7) if row[f"skill{i}"]}
    for i, name in enumerate(SKILLS[number], 1):
        out |= {f"Skill{i}": name, f"Level{i}": taught, **{f"{part}{i}": row[f"{part}{old[name]}".lower()] for part in ("Mode", "Chance")}}
    return out


def source(reference) -> Table:
    dwords = reader((patches_dir() / COMMON).read_bytes())  # Reference has checked its hash
    monsters = rows(reference.table("monstats"))
    table = Table("hireling", COLUMNS, [])
    for row in rows(d2r_table("hireling")):
        cells = [""] * len(COLUMNS)
        if row["version"] == "0" and row["act"] in ("1", "2", "3"):
            values = hireling(dwords, monsters[MONSTER[int(row["act"]) - 1]], row)
            cells = [str(values.get(c, "")) for c in COLUMNS]
            cells[0] = "x"
        table.rows.append(cells)
    return table


port({
    "hireling": Rule(
        key=(ROW, ROW),
        source=source,
        cols={column: column for column in COLUMNS[1:]},
        new={
            "hireling": "name", "id": "D2R's number", "class": "the same monsters", "act": "the same act", "difficulty": "the same difficulty",
            "seller": "the same seller", "name*": "name", "exp/lvl": "unused: #16 gives a mercenary no experience",
            "defaultchance": "how often it uses its skill: 1.06b's AI, #17", "resurrect*": "D2R revives; #16",
            "equivalentcharclass": "D2R's own",
        },
        new_rows={"*": "Act 5"},
    ),
})
