"""Monster, drop and mercenary ports. The comparisons need the 1.06b reference and D2R's tables, and are skipped without them."""
import sys
import unittest
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import merge_106b
import reference
import rules
from reference import Table
from rules import Rule

try:
    REFERENCE, MISSING = reference.Reference(), ""
    reference.d2r_table("monstats")
except Exception as error:  # noqa: BLE001 - whatever is missing, the reason is shown with the skip
    REFERENCE, MISSING = None, str(error)
rules.RULES or rules.load()
from ports import hirelings, monsters  # noqa: E402 - after load(), so nothing is ported twice
from treasure import BOSSES, DIFFICULTIES, drops, rows  # noqa: E402

BASE = {"HP": "HP", "AC": "AC", "Exp": "XP", "TH": "TH", "D": "DM"}


def d2r_reads(row: dict, monlvl: dict, column: str, difficulty: str) -> int:
    """What D2R makes of a monstats cell (0x3a26c0): the number itself with noRatio, else a percent of monlvl."""
    cell = int(row[f"{column}{difficulty}".lower()] or 0)
    if not -32768 <= cell <= 32767:
        raise ValueError(f"{row['id']} {column}{difficulty}: {cell} does not fit D2R's 16 bits")
    if row["noratio"] == "1":
        return cell
    base = next(level for part, level in BASE.items() if column.endswith(part))
    return int(monlvl[row[f"level{difficulty}".lower()]][f"{base}{difficulty}".lower()]) * cell // 100


class AddedRowTests(unittest.TestCase):
    def test_a_missing_row_is_added_and_the_gate_knows_it(self):
        import table_gate
        rule = Rule(key=("name", "name"), cols={"a": "a"}, added=True, new_rows={"*": "kept"})
        source, d2r = Table.parse("t", "name\ta\nnew\t5\n"), lambda: Table.parse("t", "name\ta\nold\t1\n")
        built = merge_106b.convert(rule, source, d2r())
        self.assertEqual(built.rows, [["old", "1"], ["new", "5"]])
        self.assertEqual(table_gate.gate("t", rule, source, d2r(), built), [])
        built.rows[1][1] = "6"
        self.assertEqual(len(table_gate.gate("t", rule, source, d2r(), built)), 1)


@unittest.skipIf(REFERENCE is None, f"no reference: {MISSING}")
class MonsterTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        def built(name):
            return rows(merge_106b.convert(rules.RULES[name], merge_106b.source_table(name, REFERENCE), reference.d2r_table(name)))
        cls.old = rows(REFERENCE.table("monstats"))
        cls.new = built("monstats")[:len(cls.old)]
        cls.monlvl = {r["level"]: r for r in built("monlvl")}
        cls.classes = {r["treasure class"]: r for r in built("treasureclassex")}
        cls.hirelings = built("hireling")
        cls.codes = set(drops(REFERENCE)[0].items)

    def test_every_monster_has_the_stats_of_106b_in_every_difficulty(self):
        checked, scaled, errors = 0, set(), []
        for number, (old, new) in enumerate(zip(self.old, self.new)):
            for difficulty in DIFFICULTIES:
                self.assertEqual(new[f"level{difficulty}".lower()], old[f"level{difficulty}".lower()])
                for column, (was, base, factor) in monsters.FIELDS.items():
                    if number == monsters.DECOY and base == "HP":
                        continue  # the Decoy's life comes from its skill
                    want = int(old[f"{was}{difficulty}".lower()] or 0) * factor
                    got = d2r_reads(new, self.monlvl, column, difficulty)
                    checked += 1
                    if new["noratio"] == "1":
                        self.assertEqual(got, want, f"{new['id']} {column}{difficulty}")
                        continue
                    scaled.add(new["id"])
                    whole = int(self.monlvl[new[f"level{difficulty}".lower()]][f"{base}{difficulty}".lower()])
                    self.assertLessEqual(abs(got - want), whole / 200 + 1, f"{new['id']} {column}{difficulty}: {got}, 1.06b {want}")
                    if want:
                        errors.append((abs(got - want) / want, abs(got - want), f"{new['id']} {column}{difficulty}: {got}, 1.06b {want}"))
        self.assertLess(max(errors)[0], 0.02, max(errors)[2])
        self.assertEqual(checked, 3 * (13 * 410 - 2))
        self.assertEqual(scaled, {"andariel", "duriel", "mephisto", "diablo", "izual", "navi", "mephistospirit", "hephasto"})

    def chances(self, name: str) -> tuple[Fraction, dict[str, Fraction]]:
        """The chance that a class drops anything at all, and how many of each code it drops on average."""
        row = self.classes[name]
        items = [(row[f"item{i}"], int(row[f"prob{i}"])) for i in range(1, 11) if row[f"item{i}"]]
        nothing, picks = int(row["nodrop"] or 0), int(row["picks"])
        total, none, average = sum(w for _, w in items) + nothing, Fraction(nothing), {}
        if picks < 0:  # each entry as often as its weight says
            self.assertEqual(-picks, sum(w for _, w in items))
            total, none = 1, Fraction(1)
        for item, weight in items:
            some, inner = self.chances(item) if item in self.classes else (Fraction(1), {item: Fraction(1)})
            self.assertTrue(item in self.classes or item in self.codes or item == '"gld,mul=1280"', item)
            none = none * (1 - some) ** weight if picks < 0 else none + weight * (1 - some)
            for code, count in inner.items():
                average[code] = average.get(code, 0) + count * weight / total
        return 1 - none / total, average

    def test_a_plain_monster_drops_as_often_as_in_106b(self):
        for number, percent in ((5, 20), (40, 40), (345, 90)):  # Zombie, Specter, Council Member
            chance, _ = self.chances(self.new[number]["treasureclass"])
            self.assertLessEqual(chance, Fraction(percent + 1, 100))
            self.assertGreater(chance, Fraction(percent - 2, 100), self.new[number]["id"])  # lost items lower it a little

    def test_uniques_and_act_bosses_always_drop_and_add_a_potion(self):
        for number, new in enumerate(self.new):
            for difficulty in DIFFICULTIES:
                if name := new[f"treasureclassunique{difficulty}".lower()]:
                    chance, average = self.chances(name)
                    self.assertEqual(chance, 1, new["id"])
                    self.assertEqual(self.classes[self.classes[name]["item1"]]["magic"], "1024")
                    if number in BOSSES:
                        self.assertEqual(new[f"treasureclass{difficulty}".lower()], name)
                        self.assertEqual(self.classes[name]["picks"], "-3")

    def test_the_drop_hooks_find_their_classes(self):
        """What item_quality.cpp and drop_chance.cpp (#14) rely on."""
        for name, row in self.classes.items():
            if name.startswith("Classic "):
                self.assertIn(row["magic"], ("", "1024"), name)  # 1024 marks an elite's class
                self.assertEqual(row["rare"], "", name)  # the hook keeps its own mark there
                if row["nodrop"]:
                    self.assertEqual(row["picks"], "1", name)
        for number in BOSSES:
            for difficulty in DIFFICULTIES:
                row = self.classes[self.new[number][f"treasureclass{difficulty}".lower()]]
                elite, potion, extra = (row[f"item{i}"] for i in (1, 2, 3))
                self.assertEqual([self.classes[name]["magic"] for name in (elite, extra)], ["1024", "1024"])
                self.assertRegex(potion, r"^hp\d$")
        self.assertEqual([self.new[n]["id"] for n in (243, 256, 267)], ["diablo", "izual", "bloodraven"])

    def test_every_class_is_defined_before_it_is_used(self):
        seen = set()
        for name, row in self.classes.items():
            for i in range(1, 11):
                item = row[f"item{i}"]
                self.assertFalse(name.startswith("Classic ") and item.startswith("Classic ") and item not in seen, name)
            seen.add(name)

    def test_mercenaries_reach_the_highest_and_lowest_of_106b(self):
        dwords = hirelings.reader((reference.patches_dir() / reference.COMMON).read_bytes())
        for kind, first in enumerate((3, 9, 15)):
            row = next(r for r in self.hirelings if r["version"] == "0" and r["act"] == str(kind + 1))
            everyone = list(hirelings.recruits(dwords, kind))
            top = int(row["level"]) + int(row["hiringmaxleveldifference"]) - 1
            self.assertEqual((int(row["level"]), top), (first, max(r[0] for r in everyone)))
            life = int(row["hp"]) + (top - first) * int(row["hp/lvl"])
            self.assertEqual(int(row["hp"]), min(r[1] for r in everyone))
            self.assertLessEqual(abs(life - max(r[1] for r in everyone)), (top - first) / 2)


if __name__ == "__main__":
    unittest.main()
