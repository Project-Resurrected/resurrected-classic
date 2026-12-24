"""The converter and its gate on small made-up tables: no game data and no reference files needed."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import merge_106b
import reference
import table_gate
from reference import Table
from rules import ROW, Rule, one_hand, two_hand

RULE = Rule(key=("code", "code"), cols={"dam": "dam"}, kept={"co*": "price"}, new={"new": "D2R"})


def source(dam="5", speed="1"):
    return Table.parse("t", f"name\tcode\tdam\tspeed\tcost\nAxe\taxe\t{dam}\t{speed}\t9\n")


def d2r():
    return Table.parse("t", "name\tcode\tversion\tdam\tspeed\tcost\tnew\n"
                            "Late Axe\taxe\t100\t8\t1\t3\tx\nAxe\taxe\t0\t7\t1\t3\tx\n")


class MergeTests(unittest.TestCase):
    def gate(self, built, src=None):
        return table_gate.gate("t", RULE, src or source(), d2r(), built)

    def test_only_the_classic_row_changes_and_the_gate_passes(self):
        built = merge_106b.convert(RULE, source(), d2r())
        self.assertEqual([r[3] for r in built.rows], ["8", "5"])
        self.assertEqual(self.gate(built), [])

    def test_gate_names_a_wrong_cell(self):
        built = merge_106b.convert(RULE, source(), d2r())
        built.rows[1][3] = "6"
        self.assertEqual(len(self.gate(built)), 1)
        self.assertIn("t.axe.dam", self.gate(built)[0])

    def test_gate_names_a_change_no_rule_claims(self):
        for row, column in ((0, 3), (1, 6)):  # the expansion row, and a column 1.06b does not have
            built = merge_106b.convert(RULE, source(), d2r())
            built.rows[row][column] = "z"
            self.assertEqual(len(self.gate(built)), 1)

    def test_gate_names_a_reference_column_nobody_decided_on(self):
        src = source(speed="4")
        problems = self.gate(merge_106b.convert(RULE, src, d2r()), src)
        self.assertEqual(len(problems), 1)
        self.assertIn("t.axe.speed", problems[0])

    def test_a_row_d2r_lacks_stops_the_merge(self):
        src = Table.parse("t", "name\tcode\tdam\nBow\tbow\t5\n")
        with self.assertRaises(KeyError):
            merge_106b.convert(RULE, src, d2r())

    def test_two_classic_rows_for_one_key_stop_the_merge(self):
        twice = d2r()
        twice.rows.append(list(twice.rows[1]))
        with self.assertRaisesRegex(ValueError, "two Classic rows"):
            merge_106b.convert(RULE, source(), twice)

    def test_a_reference_row_wider_than_its_header_is_refused(self):
        with self.assertRaisesRegex(reference.BaselineError, "more cells"):
            reference.clean(Table.parse("t", "name\tcode\nAxe\taxe\tx\n"))

    def test_damage_pairs(self):
        src = {"2handed": "1", "mindam": "2", "2handmindam": "8"}
        self.assertEqual(one_hand("mindam")(src, {"1or2handed": "1"}), "2")
        self.assertEqual(one_hand("mindam")(src, {"1or2handed": ""}), "")
        pair = two_hand("2handmindam", "mindam")
        self.assertEqual(pair(src | {"type": "28"}, {}), "8")
        self.assertEqual(pair(src | {"type": "27"}, {}), "2")  # a bow shoots with the one-hand pair
        self.assertEqual(pair(src | {"type": "28", "2handed": "0"}, {}), "")

    def test_gate_names_columns_and_rows_only_one_side_has(self):
        built = merge_106b.convert(RULE, source(), d2r())
        rule = Rule(RULE.key, RULE.cols, RULE.kept)
        self.assertEqual(table_gate.gate("t", rule, source(), d2r(), built),
                         ["t.axe.new: only D2R has it ('x'), no rule"])
        src = Table.parse("t", "name\tcode\tdam\tspeed\tcost\told\nAxe\taxe\t5\t1\t3\t2\n")
        self.assertIn("t.old", self.gate(built, src)[0])
        self.assertEqual(table_gate.gate("t", RULE, src, d2r(), built, reads=lambda column: False), [])
        problems = self.gate(d2r(), Table.parse("t", "name\tcode\tdam\n"))
        self.assertEqual(problems, ["t.axe: Classic row 1.06b does not have, no rule"])

    def test_gate_names_an_extra_cell(self):
        built = merge_106b.convert(RULE, source(), d2r())
        built.rows[1].append("9")
        self.assertEqual(len(self.gate(built)), 1)

    def test_rows_by_number_and_version_1_rows_off(self):
        rule = Rule(key=(ROW, ROW), cols={"dam": "dam"}, kept_rows={"1": "blank in D2R", "2": "expansion"}, off={"dam": "0"})
        src = Table.parse("t", "name\tdam\nAxe\t5\nOld\t6\nMace\t7\n")
        before = Table.parse("t", "name\tversion\tdam\nAxe\t0\t1\n\t\t\nExpansion\t\t\nMace\t100\t3\nAxe\t1\t4\n")
        built = merge_106b.convert(rule, src, Table.parse("t", before.text()))
        self.assertEqual([row[2] for row in built.rows], ["5", "", "", "3", "0"])
        self.assertEqual(table_gate.gate("t", rule, src, before, built), [])
        built.rows[4][2] = "4"
        self.assertIn("still on", table_gate.gate("t", rule, src, before, built)[0])

    def test_without_versions_classic_rows_end_at_expansion(self):
        table = Table.parse("t", "name\tdam\nAxe\t1\nExpansion\t\nOrb\t2\n")
        self.assertEqual(list(merge_106b.classic_rows(Rule(("name", "name"), {}), table)), ["axe"])

    def test_another_version_is_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / "a.mpq").write_bytes(b"not 1.06b")
            with self.assertRaisesRegex(reference.BaselineError, "SHA-256 differs"):
                reference.verify(Path(tmp), {"a.mpq": "0" * 64})
            with self.assertRaisesRegex(reference.BaselineError, "missing"):
                reference.verify(Path(tmp), {"b.mpq": "0" * 64})


if __name__ == "__main__":
    unittest.main()
