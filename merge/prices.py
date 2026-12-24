"""What 1.06b's price code (D2Common 0x6fdbe190) asks for a unique or set item, from the reference tables."""
from __future__ import annotations

from merge_106b import as_dict

# itemstatcost.txt names the property of nearly every price row (WeirdCode). These have no row of their own name, or set
# several stats (0x6fdb9b50 damage, 0x6fdb99d0 and 0x6fdb9a90 all resistances, 0x6fdb9bc0 all five classes' skills).
STATS = {"ar08": (32,), "ar09": (33,), "dm02": (17, 18), "ra00": (39, 41, 43, 45), "ra01": (40, 42, 44, 46),
         "sk08": (83, 84, 85, 86, 87)}
SCALED = {28: 16}  # stamina regeneration: `sar eax, cl` with cl 100, which shifts by 4 (0x6fdbe0ce, table 0x6fdfb1d0)
STAVES = ("24", "25", "26")  # scepter, wand and staff: three times the price


class Prices:
    def __init__(self, reference):
        def rows(name):
            table = reference.table(name)
            return [as_dict(table, row) for row in table.records()]
        self.items = {row["code"]: row for name in ("weapons", "armor", "misc") for row in rows(name)}
        self.costs, self.stats = {}, dict(STATS)
        for row in rows("itemstatcost"):
            self.costs[int(row["id"])] = tuple(int(row[column] or 0) for column in ("add", "multiply", "divide"))
            if row["weirdcode"]:
                self.stats.setdefault(row["weirdcode"], (int(row["id"]),))

    def both(self, code: str, mods: list[tuple[str, str, str]], unique: bool, roll: float = 0.5) -> tuple[int, int]:
        """(1.06b's price, the base price D2R starts from) of an identified item. roll: 0 the lowest values, 1 the highest."""
        item = self.items[code]
        cost = int(item["cost"] or 0)
        price, bonus, values = cost, {}, {}
        for mod, least, most in mods:
            if not mod:
                continue
            least, most = abs(int(least or 0)), abs(int(most or 0))
            bonus[mod] = least + int(max(0, most - least - 1) * roll)  # 1.06b never rolls the listed maximum
            for stat in self.stats[mod]:
                values[stat] = values.get(stat, 0) + bonus[mod]  # two mods on one stat add up
        for stat, value in values.items():
            add, multiply, divide = self.costs[stat]
            if value:
                price += value // SCALED.get(stat, 1) * add + (cost * multiply // (4 * divide) if divide else 0)
        if item["type"] in STAVES:
            return 3 * price, 3 * cost
        least, most = int(item.get("minac") or 0), int(item.get("maxac") or 0)
        if not least:
            return price, cost
        rolled = least + int((most - least) * roll)
        # Enhanced defense puts the base above its maximum in both games, a unique's plain defense in 1.06b only (0x6fdb9460).
        ours = most + 1 if "ar02" in bonus else rolled
        theirs = most + 1 if "ar02" in bonus or unique and "ar00" in bonus else rolled
        defense = theirs + theirs * bonus.get("ar02", 0) // 100 + bonus.get("ar00", 0)
        return price * defense // least, cost * ours // least

    def add(self, code: str, mods: list[tuple[str, str, str]], unique: bool) -> str:
        """D2R's `cost add`. It prices no property of a unique or set item (0x36fddf, 0x370156 skip 0x36fcaf)."""
        theirs, ours = self.both(code, mods, unique)
        return str(theirs - ours)
