"""The chest classes give every item of a 1.06b list its share, and NoDrop that of an item 1.06b does not have."""
import sys
import unittest
from collections import Counter
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from ports.chests import classes, rows  # noqa: E402
from reference import Reference  # noqa: E402
from rules import RULES, SPAWNABLE, load  # noqa: E402

try:
    REFERENCE, MISSING = Reference(), ""
except Exception as error:  # noqa: BLE001 - whatever is missing, the reason is shown with the skip
    REFERENCE, MISSING = None, str(error)


class ChestClasses(unittest.TestCase):
    def test_shares(self):
        codes = ["gld"] * 7 + ["hp1"] * 2 + [f"i{n}" for n in range(20)] + ["bqv"]
        made = {row[0]: {"bqv": int(row[2] or 0)} | {row[i]: int(row[i + 1]) for i in range(3, 23, 2) if row[i]}
                for row in rows("chest", codes, set(codes) - {"bqv"})}
        self.assertEqual("chest", list(made)[-1])  # after its parts

        def shares(name, share=Fraction(1)):
            if name not in made:
                return Counter({name: share})
            total = sum(made[name].values())
            return sum((shares(item, share * weight / total) for item, weight in made[name].items()), Counter())

        self.assertEqual({code: Fraction(count, 30) for code, count in Counter(codes).items()}, {code: share for code, share in shares("chest").items() if share})

    @unittest.skipIf(MISSING, MISSING)
    def test_a_boss_bonus_always_gives_an_item(self):
        made = {row[0]: row for row in classes(REFERENCE).records()}
        for boss in ("Duriel", "Mephisto", "Diablo"):  # 22 items each, no NoDrop
            row = made[f"Classic bonus {boss}"]
            self.assertEqual(("1", "0", 22), (row[1], row[2], sum(int(row[i]) for i in range(4, 23, 2) if row[i])))
            codes = [part[i] for part in map(made.get, filter(None, row[3:23:2])) for i in range(3, 23, 2) if part[i]]
            self.assertEqual(22, len(set(codes)))
            self.assertIn("rin", codes)

    def test_racks(self):
        load()
        for name in {"weapons", "armor", "misc"} & RULES.keys():
            self.assertEqual("rarity", RULES[name].cols.get("rarity"), f"{name}: stands and racks weigh their items by it")
            self.assertEqual(SPAWNABLE, RULES[name].kept.get("spawnable"), name)


if __name__ == "__main__":
    unittest.main()
