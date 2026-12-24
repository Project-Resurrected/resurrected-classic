"""Item mods and affixes. The classes that need the 1.06b reference or D2R's tables are skipped where those are missing."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import merge_106b
from properties import PROPERTY, mod
from reference import BaselineError, Reference, d2r_table

try:
    REFERENCE = Reference()
    d2r_table("properties")
except (BaselineError, OSError) as missing:
    REFERENCE = None
    print(f"test_items: tests on real tables skipped: {missing}", file=sys.stderr)


def dicts(table):
    return [merge_106b.as_dict(table, row) for row in table.records()]


class ModTests(unittest.TestCase):
    def cell(self, code, least, most):
        cols = mod("m", ("c", "p", "min", "max"))
        return [take({"mcode": code, "mmin": least, "mmax": most}, {}) for take in cols.values()]

    def test_the_listed_maximum_never_rolls(self):
        self.assertEqual(self.cell("ht00", "10", "20"), ["att", "", "10", "19"])
        self.assertEqual(self.cell("ar05", "-25", "-40"), ["dmg-ac", "", "-25", "-39"])
        self.assertEqual(self.cell("ht00", "15", "15"), ["att", "", "15", "15"])

    def test_switches_limits_and_empty_slots(self):
        self.assertEqual(self.cell("hw00", "50", "50"), ["howl", "", "128", "128"])
        self.assertEqual(self.cell("dc03", "50", "300"), ["cold-len", "", "50", "255"])
        self.assertEqual(self.cell("", "0", "0"), ["", "", "", ""])
        with self.assertRaises(KeyError):
            self.cell("zz99", "1", "1")


@unittest.skipUnless(REFERENCE, "needs the 1.06b reference and D2R's tables")
class PropertyTests(unittest.TestCase):
    def test_d2r_keeps_the_property_numbers(self):
        self.assertEqual([row["code"] for row in dicts(d2r_table("properties"))][:121], list(PROPERTY.values()))


if __name__ == "__main__":
    unittest.main()
