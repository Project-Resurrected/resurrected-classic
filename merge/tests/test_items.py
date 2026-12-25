"""Item mods and affixes. The classes that need the 1.06b reference or D2R's tables are skipped where those are missing."""
import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import merge_106b
from prices import Prices
from properties import PROPERTY, mod
from reference import BaselineError, Reference, d2r_table
from rules import RULES, load, requirement

load()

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

    def test_every_value_fits_its_save_field(self):
        """A value the save cannot hold comes back as another number."""
        properties = {row["code"]: row for row in dicts(d2r_table("properties"))}
        stats = {row["stat"]: row for row in dicts(d2r_table("itemstatcost"))}
        for name, codes in (("magicprefix", "mod{}code"), ("magicsuffix", "mod{}code"), ("uniqueitems", "prop{}"),
                            ("setitems", "prop{}"), ("qualityitems", "mod{}code")):
            built, rule = build(name), RULES[name]
            for row in merge_106b.classic_rows(rule, built).values():
                cells = merge_106b.as_dict(built, row)
                for n in range(1, 11):
                    if not (code := cells.get(codes.format(n))):
                        continue
                    prefix = "mod%d" % n if codes.startswith("mod") else ""
                    for end in ("min", "max"):
                        value = int(cells[f"{prefix}{end}" if prefix else f"{end}{n}"])
                        for stat in filter(None, (properties[code][f"stat{k}"] for k in range(1, 8))):
                            bits, add = (int(stats[stat][c] or 0) for c in ("save bits", "save add"))
                            self.assertIn(value + add, range(2 ** bits), f"{name} {row[0]} {code} {value}")


# 1.06b's picker, D2Common 0x6fdba0f0: the item type each affix column stands for. `weapon` and `armor` are every other
# weapon and armour type.
TYPES_106B = {"2": "shield", "24": "scepter", "25": "wand", "26": "staff", "27": "bow", "35": "bow", "15": "boots",
              "16": "gloves", "19": "belt", "10": "ring", "12": "amulet"}


def build(name, bank="base"):
    rule = RULES[name]
    return merge_106b.convert(rule, merge_106b.source_table(name, REFERENCE), d2r_table(name, bank))


@unittest.skipUnless(REFERENCE, "needs the 1.06b reference and D2R's tables")
class AffixPoolTests(unittest.TestCase):
    """Every affix of every base item at every item level, by 1.06b's rule on its tables and by D2R's on the built ones."""

    @classmethod
    def setUpClass(cls):
        parents = {row["code"]: (row["equiv1"], row["equiv2"]) for row in dicts(d2r_table("itemtypes"))}

        def family(kind):
            return {kind}.union(*(family(parent) for parent in parents.get(kind, ()) if parent)) if kind else set()

        cls.bases = {}  # (1.06b column, D2R types) -> a base item of that kind
        for table in ("weapons", "armor", "misc"):
            d2r = {row["code"]: row for row in dicts(d2r_table(table)) if row["version"] in ("", "0")}
            for row in dicts(REFERENCE.table(table)):
                if row["code"] not in d2r or "1" in (row["stackable"], row["throwable"]):
                    continue  # stackable items carry no affix in either game (0x6fdba0f0, D2R 0x3d424b)
                column = TYPES_106B.get(row["type"], {"weapons": "weapon", "armor": "armor"}.get(table))
                if column:
                    now = d2r[row["code"]]
                    cls.bases[column, frozenset(family(now["type"]) | family(now["type2"]))] = row["name"]

    def pool_106b(self, rows, column):
        """Row number -> (lowest item level, required level)."""
        return {number: (int(row["level"]) - 2, max(1, int(row["level"]) * 3 // 4)) for number, row in enumerate(rows)
                if row["spawnable"] == "1" and row[column] == "1"}

    def pool_built(self, rows, kinds):
        """D2R's picker (0x58c940, 0x3d4220). The affix level is 1.06b's; the hook that sets it is issue #14."""
        pool, shares = {}, set()
        for number, row in enumerate(rows):
            if (row["spawnable"] != "1" or not int(row["frequency"] or 0) or int(row["version"] or 0) >= 100
                    or {row[f"etype{n}"] for n in range(1, 6)} & kinds
                    or not {row[f"itype{n}"] for n in range(1, 8)} & kinds):
                continue
            self.assertEqual((row["rare"], row["classspecific"], row["maxlevel"]), ("1", "", ""))
            pool[number] = int(row["level"]) - 2, int(row["levelreq"])
            shares.add(row["frequency"])
        self.assertLessEqual(len(shares), 1)
        return pool

    def test_the_pools_are_equal(self):
        self.assertGreaterEqual({column for column, _ in self.bases}, {"weapon", "armor", *TYPES_106B.values()})
        rolled = {}
        for name in ("magicprefix", "magicsuffix"):
            rows, old, rolled[name] = dicts(build(name)), dicts(REFERENCE.table(name)), set()
            for (column, kinds), base in self.bases.items():
                ours, theirs = self.pool_built(rows, kinds), self.pool_106b(old, column)
                for item_level in range(1, 100):
                    now, then = ({number: required for number, (lowest, required) in pool.items() if lowest <= item_level}
                                 for pool in (ours, theirs))
                    self.assertEqual(now, then, f"{name} {base} {item_level}")
                    rolled[name] |= now.keys()
        self.assertEqual({name: len(rows) for name, rows in rolled.items()}, {"magicprefix": 86, "magicsuffix": 108})

    def test_mods_match_d2rs_own_classic_rows(self):
        """D2R's version 0 rows came from the same game, so they check the property mapping from outside. The maximum is
        left out: the port lowers it on purpose."""
        def mods(row):
            return [(row[f"mod{n}code"], row[f"mod{n}param"] or "0", row[f"mod{n}min"] or "0") for n in (1, 2, 3)]

        different, compared = set(), 0
        for name in ("magicprefix", "magicsuffix"):
            for ours, theirs in zip(dicts(build(name)), dicts(d2r_table(name)), strict=True):
                if theirs["version"] == "0" and theirs["mod1code"]:
                    compared += 1
                    different |= {(ours["name"], a, b) for a, b in zip(mods(ours), mods(theirs)) if a != b}
        self.assertEqual(compared, 86 + 108)
        self.assertEqual(different, set())

    def test_affix_ids_stay(self):
        for name in ("magicprefix", "magicsuffix", "uniqueitems", "setitems", "sets"):
            self.assertEqual([row[0] for row in build(name).rows], [row[0] for row in d2r_table(name).rows])


@unittest.skipUnless(REFERENCE, "needs the 1.06b reference and D2R's tables")
class UniqueTests(unittest.TestCase):
    def test_mods_past_the_count_are_left_out(self):
        rows = {row["index"]: row for row in dicts(build("uniqueitems"))}
        self.assertEqual([rows["SuperKhalimFlail"][f"prop{n}"] for n in (4, 5, 6)], ["att", "manasteal", ""])


def patched(patch, table, key, bank):
    """D2R's row with the changes of a patches/ file. The gate lets those cells change; it does not ask that they do."""
    ops = json.loads((merge_106b.ROOT / "patches" / patch).read_text("utf-8"))["ops"]
    row = next(row for row in d2r_table(table, bank).records() if row[0] == key)
    return merge_106b.as_dict(d2r_table(table, bank), row) | next(op["set"] for op in ops if op["key"] == key)


@unittest.skipUnless(REFERENCE, "needs the 1.06b reference and D2R's tables")
class PatchTests(unittest.TestCase):
    def test_each_of_the_four_rolls(self):
        """D2R's function 1 rolls, function 3 repeats the first roll."""
        for bank in merge_106b.BANKS:
            row = patched("020-resistances.json", "properties", "res-all", bank)
            self.assertEqual([(row[f"func{n}"], row[f"stat{n}"]) for n in range(1, 6)],
                             [("1", "fireresist"), ("1", "lightresist"), ("1", "coldresist"), ("1", "poisonresist"), ("", "")])

    def test_enhanced_damage_multiplies_the_one_hand_pair_only(self):
        for bank in merge_106b.BANKS:
            for end in ("min", "max"):
                row = patched("021-enhanced-damage.json", "itemstatcost", f"item_{end}damage_percent", bank)
                self.assertEqual([row[f"op stat{n}"] for n in (1, 2, 3)], [f"{end}damage", "", ""])

    def test_effects_of_a_hit_are_for_melee_only(self):
        for bank in merge_106b.BANKS:
            for stat in ("knockback", "howl", "stupidity", "freeze", "slow", "damagetomana"):
                row = patched("130-melee-hit-events.json", "itemstatcost", f"item_{stat}", bank)
                self.assertEqual([row["itemevent1"], row["itemevent2"], row["itemeventfunc2"]],
                                 ["damagedinmelee" if stat == "damagetomana" else "domeleedamage", "", ""])

    def test_a_cursed_unique_curses_on_half_of_its_hits(self):
        rows = [row[0] for row in d2r_table("monumod").records()]
        self.assertEqual(rows.index("ai_after_death"), 34)  # the constant the loader reads
        for bank in merge_106b.BANKS:
            self.assertEqual(patched("110-enchanted-constants.json", "monumod", "ai_after_death", bank)["constants"], "50")

    def test_every_two_handed_weapon_has_a_one_hand_pair(self):
        weapons = [row for row in dicts(build("weapons")) if row["2handed"] == "1" and row.get("version") in (None, "", "0")]
        self.assertFalse([row["name"] for row in weapons if int(row["mindam"] or 0) < 1 or int(row["maxdam"] or 0) < 1])
        pairs = {row["code"]: [int(row[c]) for c in ("mindam", "maxdam", "2handmindam", "2handmaxdam")] for row in weapons}
        # Great Sword, Great Maul, Bardiche, Claymore, Hunter's Bow: the bases of plugin/tests/base_damage_test.cpp
        self.assertEqual([pairs[c] for c in ("gsd", "gma", "bar", "clm", "hbw")],
                         [[12, 18, 25, 42], [35, 55, 35, 55], [1, 25, 1, 27], [5, 12, 13, 30], [2, 7, 2, 7]])


# 1.06b's item text, D2Client 0x6fc17578: the string (ModStr<key>) of each speed stat, 92 to 106.
SPEED_STRINGS = dict(zip(range(92, 107), "4l 4m 4n 4r 4s 4t 4o 4p 4q 4x 4y 4z 4u 4v 4w".split()))


@unittest.skipUnless(REFERENCE, "needs the 1.06b reference and D2R's tables")
class SpeedWordTests(unittest.TestCase):
    def test_each_property_has_its_words_and_keeps_its_bonus(self):
        codes = {int(row["id"]): row["weirdcode"] for row in dicts(REFERENCE.table("itemstatcost"))}
        ops = json.loads((merge_106b.ROOT / "patches" / "090-speed-words.json").read_text("utf-8"))["ops"]
        middle = {op["key"]: op["text"] for op in ops if len(op["text"]) > 1}
        for bank in merge_106b.BANKS:
            stats = {row["stat"]: row for row in dicts(build("itemstatcost", bank))}
            properties = {row["code"]: row for row in dicts(build("properties", bank))}
            # Both D2R and the loader list a stat on items when it has a text function; plugin/classic-ui/speed_words.cpp
            # gives these ids D2R's back.
            stock = {row["stat"]: row for row in dicts(d2r_table("itemstatcost", bank))}
            silent = [row for row in stats.values() if not row["descfunc"] and stock.get(row["stat"], {}).get("descfunc")]
            self.assertEqual([(row["*id"], stock[row["stat"]]["descfunc"], row["advdisplay"]) for row in silent],
                             [(n, "19", "2") for n in ("93", "96", "99", "102", "105")])
            texts = []
            for number, key in SPEED_STRINGS.items():
                row = properties[PROPERTY[codes[number]]]
                self.assertEqual((row["func1"], row["func2"], row["func3"]), ("8", "3", ""))
                bonus, words = stats[row["stat1"]], stats[row["stat2"]]
                for column in ("save bits", "save add"):
                    self.assertEqual(words[column], bonus[column])
                self.assertEqual(words["descfunc"], "19")
                self.assertFalse(words["add"] or words["multiply"] or words["advdisplay"])
                if number % 3 == 0:  # the middle one, whose line in D2R has a number
                    self.assertEqual(bonus["descstrpos"], f"ModStr{key}")
                    self.assertEqual(len(middle[words["descstrpos"]]), 13)
                    self.assertNotIn("%", "".join(middle[words["descstrpos"]].values()))
                else:
                    self.assertEqual(words["descstrpos"], f"ModStr{key}")
                texts.append(words["descstrpos"])
            self.assertEqual(len(set(texts)), 15)
            used = [row["descpriority"] for row in stats.values() if row["descfunc"] and 135 <= int(row["descpriority"]) <= 149]
            self.assertEqual(sorted(used), [str(n) for n in range(135, 150)])


@unittest.skipUnless(REFERENCE, "needs the 1.06b reference and D2R's tables")
class PriceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.prices = Prices(REFERENCE)
        cls.items = []  # name, base, mods, unique, cost add
        for row in dicts(merge_106b.source_table("uniqueitems", REFERENCE)):
            mods = [[row[f"itemmod{n}{part}"] for part in ("code", "min", "max")] for n in range(1, 11)]
            cls.items.append((row["name"], row["code"], mods, True, int(row["price"])))
        for name, row in zip(dicts(d2r_table("setitems")), dicts(merge_106b.source_table("setitems", REFERENCE))):
            mods = [[row[f"mod{n}{part}"] for part in ("code", "min", "max")] for n in (1, 2)]
            cls.items.append((name["index"], row["item"], mods, False, int(row["price"])))
        cls.bases = {row["code"]: row for table in ("weapons", "armor", "misc") for row in dicts(build(table))
                     if row.get("version") in (None, "", "0")}

    def test_worked_by_hand(self):
        prices = {name: self.prices.both(base, mods, unique)[0] for name, base, mods, unique, _ in self.items}
        # base + for each stat value * Add + base * Multiply / (4 * Divide)
        self.assertEqual(prices["Bonesob"], 1670 + 2 * (200 * 25 + 1252) + (40 * 500 + 626) + 2 * (30 * 11 + 626))
        self.assertEqual(prices["Vidala's Snare"], 2400 + (15 * 9 + 900) + (20 * 11 + 900))
        # stamina regeneration 25 counts as 25 >> 4
        self.assertEqual(prices["Steeldriver"], 3215 + (50 * 34 + 1205) + (30 * 25 + 1205) + (1 * 500 + 1205))
        # 10 to all resistances and 20 to poison: one stat of 30, not two of 10 and 20
        self.assertEqual(prices["The Chieftan"], 1262 + 2 * (100 * 25 + 946) + 3 * (10 * 11 + 473) + (30 * 11 + 473) + (10 * 25 + 473))
        # a buckler, 4 to 6 defense: a unique with plain defense starts at 7, plus 40. All of it times 47 / 4
        self.assertEqual(prices["Pelta Lunata"],
                         (68 + (40 * 300 + 25) + (10 * 9 + 25) + (2 * 100 + 25) + (10 * 9 + 25)) * 47 // 4)

    def test_every_unique_and_set_item(self):
        """D2R: cost * defense / most defense, and `cost add` on top. Within 1% or 25 gold at average rolls."""
        self.assertEqual(len(self.items), 191)
        for name, base, mods, unique, add in self.items:
            row = self.bases[base]
            price, _ = self.prices.both(base, mods, unique)
            cost, least, most = int(row["cost"] or 0), int(row.get("minac") or 0), int(row.get("maxac") or 0)
            if least:
                defense = most + 1 if any(mod[0] == "ar02" for mod in mods) else (least + most) // 2
                cost = cost * defense // most
            self.assertGreaterEqual(add, 0, name)
            self.assertAlmostEqual(cost + add, price, delta=max(25, price // 100), msg=name)


class ReasonTests(unittest.TestCase):
    def test_no_column_waits_for_a_port(self):
        """A difference that stays needs its reason, not a promise."""
        waiting = [f"{table}.{column}: {reason}" for table, rule in RULES.items()
                   for reasons in (rule.kept, rule.new, rule.kept_rows, rule.new_rows)
                   for column, reason in reasons.items() if "not ported yet" in reason]
        self.assertEqual(waiting, [])


@unittest.skipUnless(REFERENCE, "needs the 1.06b reference and D2R's tables")
class SetTests(unittest.TestCase):
    def test_set_items_line_up_with_d2rs(self):
        """They are written by number, so the base item has to be D2R's own."""
        ours, theirs = dicts(build("setitems")), dicts(d2r_table("setitems"))
        self.assertEqual([row["item"] for row in ours], [row["item"] for row in theirs])

    def test_a_set_wins_as_often_as_in_106b(self):
        """The picker, D2Common 0x6fdc23e0, run from every start."""
        rows = dicts(merge_106b.source_table("setitems", REFERENCE))
        sets = dicts(REFERENCE.table("setitems"))
        wins = {}
        for start in range(len(sets)):
            for base in {row["item"] for row in rows}:
                order = [(start + step) % len(sets) for step in range(len(sets))]
                last = [n for n in order if base in [sets[n][f"item{k}"] for k in range(1, 7)]][-1]
                wins[last, base] = wins.get((last, base), 0) + 1
        numbers = [n for n, row in enumerate(sets) for _ in range(int(row["numitems"]))]
        self.assertEqual([int(row["gap"]) for row in rows],
                         [wins[number, row["item"]] for number, row in zip(numbers, rows)])


class RequirementTests(unittest.TestCase):
    def test_three_quarters(self):
        self.assertEqual([requirement("level")({"level": n}, {}) for n in ("1", "4", "5", "90")], ["1", "3", "3", "67"])


if __name__ == "__main__":
    unittest.main()
