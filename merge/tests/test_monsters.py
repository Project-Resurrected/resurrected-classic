"""Monster, drop and mercenary ports. The comparisons need the 1.06b reference and D2R's tables, and are skipped without them."""
import sys
import unittest
from fractions import Fraction
from functools import cache
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import ai_cells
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
    @staticmethod
    def built(name):
        return merge_106b.convert(rules.RULES[name], merge_106b.source_table(name, REFERENCE), reference.d2r_table(name))

    @classmethod
    def setUpClass(cls):
        def built(name):
            return rows(cls.built(name))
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

    def test_poison_is_that_of_106b_with_the_hook_of_issue_12(self):
        # The cells hold 1.06b's numbers: damage as it is, 5 frames for each unit of length, one byte long (0x6fcd4c01).
        # D2R alone makes them x10 and x2 (0x5894bc). Lane #12's hook makes them x1 and x5: without it these monsters are wrong.
        damage, frames = 1, 5
        poisonous = [(old, new) for old, new in zip(self.old, self.new) if new["el1type"] == "pois"]
        self.assertEqual(len(poisonous), 16)
        for old, new in poisonous:
            for d in DIFFICULTIES:
                self.assertEqual(int(new[f"el1dur{d}".lower()]) * frames, int(old["eldur"]) % 256 * 5, new["id"])
                for end in ("MinD", "MaxD"):
                    got = d2r_reads(new, self.monlvl, f"El1{end}", d) * damage
                    self.assertLessEqual(abs(got - int(old[f"el{end}".lower()])), 0 if new["noratio"] == "1" else 1, new["id"])
        mummy = next(r for r in self.new if r["id"] == "mummy1")
        self.assertEqual([mummy[c] for c in ("el1mind", "el1maxd", "el1dur")], ["5", "10", "144"])  # 400 in the table

    def test_cells_are_cut_to_the_width_106b_keeps(self):
        stored = rows(merge_106b.source_table("monstats", REFERENCE))
        cut = {(new["id"], column): (old[column], kept[column]) for old, kept, new in zip(self.old, stored, self.new)
               for column in old if old[column] != kept[column]}
        self.assertEqual({column for _, column in cut}, {"eldur", "toblock", "aiparam1", "aiparam2", "aiparam3", "aiparam4"})
        self.assertEqual(cut["radament", "eldur"], ("1000", "232"))
        self.assertEqual(cut["rogue1", "toblock"], ("499", "243"))  # changes nothing: she has no shield, and 75 is the most
        self.assertTrue(all(int(was) % 256 == int(now) for was, now in cut.values()))
        self.assertEqual(stored[156]["fireresist"], "-50")  # one byte too, read with its sign (0x6fcd33a6)

    def test_crows_bring_their_nests_in_every_difficulty(self):
        areas = {row["id"]: row for row in rows(self.built("levels"))}
        found = {}
        for old in rows(REFERENCE.table("levels")):
            for i in range(1, 26):
                if old[f"s{i}"] not in ("", "0"):
                    crow, nest = self.new[int(old[f"m{i}"])], self.new[int(old[f"s{i}"])]
                    found[old["id"]] = nest["id"]
                    self.assertEqual((nest["spawn"], nest["placespawn"], nest["rarity"]), (crow["id"], "1", crow["rarity"]))
                    for group in ("mon", "nmon"):
                        self.assertIn(nest["id"], [areas[old["id"]][f"{group}{n}"] for n in range(1, 26)])
        self.assertEqual(found, {"4": "crownest1", "6": "crownest2", "43": "crownest3"})

    def test_rules_of_monster_combat(self):
        self.assertEqual({row["crit"] for row in self.new}, {"5"})
        constants = [row["constants"] for row in rows(self.built("monumod"))]
        self.assertEqual({constants[i] for i in (*range(16, 22), *range(28, 32))}, {"0"})  # part `enchanted` adds the damage
        looks = {row["id"].lower(): row for row in rows(self.built("monstats2"))}
        self.assertEqual({looks[row["monstatsex"].lower()]["soft"] for row in self.new}, {"1"})
        self.assertEqual({looks[f"maggotqueen{n}"]["corpsesel"] for n in range(1, 6)}, {"1"})
        for row in rows(self.built("difficultylevels")):
            self.assertEqual([row[c] for c in ("playerhitreactbuffervsplayer", "playerhitreactbuffervsmonster", "mercenarymaxstunlength",
                                               "monstercedamagepercent", "monsterfireenchantexplosiondamagepercent")],
                             ["0", "0", "250", "25", "800"])
            self.assertEqual(25 * 800 // 100, 200)  # a quarter of life x both: half of it for each kind of damage

    def test_elite_classes_have_the_shape_the_hook_of_issue_14_reads(self):
        # It takes a class with Magic 1024 for an elite's: item, then potion, then the boss's own item.
        used = {row[f"treasureclassunique{d}".lower()] for row in self.new for d in DIFFICULTIES} - {""}
        for name in used:
            row = self.classes[name]
            self.assertLess(int(row["picks"]), 0, name)
            parts = [self.classes.get(row[f"item{i}"]) for i in range(1, 4)]
            self.assertEqual(parts[0]["magic"], "1024", name)
            self.assertFalse(parts[1] and parts[1]["magic"] == "1024", name)  # the potion
            if row["item3"]:
                self.assertEqual(parts[2]["magic"], "1024", name)
        for name in {row[f"{kind}{d}".lower()] for row in self.new for kind in monsters.KINDS for d in DIFFICULTIES} - {""}:
            row = self.classes[name]
            self.assertIn(row["rare"], ("", "0"), name)
            if int(row["nodrop"] or 0):
                self.assertEqual(row["picks"], "1", name)

    def test_only_shields_diablo_and_the_first_doom_knight_block(self):
        self.assertEqual({r["id"]: r["shieldblockoverride"] for r in self.new if r["shieldblockoverride"]},
                         {"diablo": "1", "doomknight1": "1", "act3hire": "2"})
        self.assertEqual([self.new[monsters.DIABLO][f"toblock{d}".lower()] for d in DIFFICULTIES], ["52"] * 3)

    def aip(self, monster: str, difficulty: str = "") -> list[int]:
        row = next(r for r in self.new if r["id"] == monster)
        return [int(row[f"aip{n}{difficulty}".lower()] or 0) for n in range(1, 9)]

    def test_thinks_read_the_numbers_of_106b(self):
        self.assertEqual(self.aip("vampire1")[:5], [55, 20, 24, 0, 3])  # the parameters as they are, in every difficulty
        self.assertEqual(self.aip("vampire1", "(H)"), self.aip("vampire1"))
        self.assertEqual(self.aip("tentacle1")[:5], [70, 5, 600 & 255, 500 & 255, 20])  # one byte of each
        self.assertEqual([self.aip("maggotqueen1")[1], self.aip("maggotqueen2")[1]], [44, 19])
        self.assertEqual(self.aip("skeleton1")[:4], [60, 15, 75, 50])  # in another order
        self.assertEqual([self.aip("zombie1", d)[:2] for d in DIFFICULTIES], [[70, 10], [80, 15], [90, 20]])  # by difficulty
        self.assertEqual(self.aip("zombie4", "(H)")[:2], [100, 255])  # a row of its own
        self.assertEqual(self.aip("doomknight3", "(H)"), [6, 25, 500, 50, 80, 30, 30, 9])  # numbers 1.06b has in code
        self.assertEqual([self.aip("hellmeteor", d)[0] for d in DIFFICULTIES], [50, 50, 50])
        self.assertEqual(self.aip("iceglobe", "(H)")[:3], [25, 16, 18])
        self.assertEqual(self.aip("arach1")[1], 33)  # not named: D2R's

    def test_every_monster_with_a_think_of_its_own_gets_its_cells(self):
        d2r = rows(reference.d2r_table("monstats"))
        counts, stored = {}, rows(merge_106b.source_table("monstats", REFERENCE))
        for number, (old, was, new) in enumerate(zip(self.old, d2r, self.new)):
            old = stored[number]
            for d, name in enumerate(DIFFICULTIES):
                cells = ai_cells.think_cells(old, new, d)
                counts[new["ai"]] = len(cells)
                for n in range(1, 9):
                    column = f"aip{n}{name}".lower()
                    want = cells[n - 1] if n <= len(cells) and cells[n - 1] is not None else was[column]
                    self.assertEqual(int(new[column] or 0), int(want or 0), f"{new['id']} {column}")
                    self.assertLessEqual(int(new[column] or 0), 32767, new["id"])
        # What each `ai-*` part reads of its row (c->Aip(n) or a cell named in its file, plugin/classic-rules/ai_*.cpp)
        parts = {"SandRaider": 5, "PantherWoman": 5, "ClawViper": 5, "Vampire": 5, "PinHead": 5, "Tentacle": 5, "TentacleHead": 5,
                 "PantherJavelin": 5, "Arach": 5, "Regurgitator": 5, "Summoner": 5, "Vulture": 5, "GreaterMummy": 5, "ThornHulk": 4,
                 "MaggotLarva": 4, "FingerMage": 4, "HighPriest": 4, "ZakarumZealot": 4, "Fallen": 4, "Trap-RightArrow": 4,
                 "Trap-LeftArrow": 4, "WillOWisp": 3, "Brute": 3, "FallenShaman": 3, "ZakarumPriest": 3, "FetishShaman": 2, "SandMaggotQueen": 2,
                 "EvilHole": 2, "SkeletonMage": 1, "FrogDemon": 8, "OblivionKnight": 8, "CorruptArcher": 8, "Diablo": 0}
        self.assertEqual({ai: counts.get(ai) for ai in parts}, parts)
        self.assertEqual(set(ai_cells.SAME) - counts.keys(), set())  # no name of a think is misspelt
        self.assertEqual(set(ai_cells.THINKS) - counts.keys(), {"zombie4", "firetower"})
        self.assertLessEqual({"zombie4", "firetower"}, {row["id"] for row in self.new})

    def test_every_cell_a_think_of_d2r_reads_is_ported_or_left_for_a_reason(self):
        # The aips each think reads, from D2R's code (table 0x2396e90). An `ai-*` part replaces the think of those in `replaced`; the test above has their cells.
        reads = {
            "": "Idle NpcOutOfTown Npc Towner Vendor Diablo NpcStationary Navi BloodRaven TownRogue NecroPet JarJar BoneWall Hydra "
                "7TIllusion Griswold DarkWanderer Spirit Smith TrappedSoul Buffy",
            "12": "MaggotEgg SandMaggotQueen EvilHole Trap-Melee FetishBlowgun",
            "13": "FoulCrowNest Sarcophagus",
            "23": "GoodNpcRanged",
            "123": "Wraith Goatman Swarm HellMeteor ElementalBeast VileDog Trap-Missile Trap-Poison Trap-Nova InvisoSpawner MosquitoNest",
            "124": "Zombie QuillRat",
            "345": "Mosquito",
            "1234": "Skeleton Bighead Fallen SandLeaper GreaterMummy Andariel FlyingScimitar ZakarumZealot Hireable GargoyleTrap "
                    "DoomKnight QuillMother Trap-RightArrow Trap-LeftArrow",
            "12345": "BloodHawk CorruptRogue Baboon SandMaggot Scarab Mummy SkeletonBow Duriel DesertTurret",
            "123456": "Izual Megademon ArcaneTower",
            "1234567": "VileMother",
            "12345678": "CorruptArcher CorruptLancer AbyssKnight OblivionKnight",
        }
        replaced = set("Brute SandRaider FallenShaman ClawViper PantherWoman Vulture WillOWisp Arach ThornHulk Vampire BatDemon Fetish "
                       "MaggotLarva PinHead ZakarumPriest Mephisto FrogDemon Summoner Tentacle TentacleHead SkeletonMage FetishShaman "
                       "FingerMage Regurgitator HighPriest PantherJavelin".split())
        left = {
            "CorruptLancer": {8},  # empty, so its skill is never rolled; 1.06b has no such roll (0x6fd2f170)
            "Trap-Missile": {3}, "Trap-Poison": {3}, "Trap-Nova": {3},  # the wait between shots; one shot is all, as in 1.06b
            "DesertTurret": {1, 2, 3, 4, 5},  # turret1 to 3, which only idle in 1.06b (0x6fd27c10)
            "GoodNpcRanged": {2, 3},  # empty, so the town rogue casts nothing
            "Hireable": {1, 2, 3, 4},  # numbers of D2R's own mercenary code, which is kept
        }
        cells = {ai: {int(n) for n in numbers} for numbers, names in reads.items() for ai in names.split()}
        found = {}
        for old, new in zip(rows(merge_106b.source_table("monstats", REFERENCE)), self.new):
            if (ai := new["ai"]) and ai not in replaced:
                self.assertIn(ai, cells, new["id"])
                given = {n for n, value in enumerate(ai_cells.think_cells(old, new, 2), 1) if value is not None}
                found.setdefault(ai, set()).update(cells[ai] - given)
        self.assertEqual(found.keys(), cells.keys())
        self.assertEqual({ai: missing for ai, missing in found.items() if missing}, left)

    def test_bosses_cast_as_in_106b(self):
        row = {r["id"]: r for r in self.new}
        self.assertEqual((row["diablo"]["sk4mode"], row["diablo"]["sk7mode"]), ("S1", "S3"))
        self.assertEqual([row["duriel"][c] for c in ("skill4", "sk4lvl", "sk4mode")], ["Holy Freeze", "5", "NU"])
        self.assertEqual([row["izual"][f"aidel{d}".lower()] for d in DIFFICULTIES], ["16"] * 3)
        self.assertEqual([row["summoner"][f"skill{n}"] for n in range(1, 6)], ["Glacial Spike", "Frost Nova", "Fire Ball", "Fire Wall", "Weaken"])
        self.assertEqual([row["summoner"][f"sk{n}lvl"] for n in range(1, 6)], ["1", "3", "3", "3", "2"])
        self.assertEqual(row["summoner"]["sk4mode"], "SC")
        self.assertEqual([row["mephisto"][f"sk{n}lvl"] for n in (1, 2)], ["35", "10"])
        self.assertEqual([row[f"clawviper{n}"]["sk1lvl"] for n in range(1, 6)], ["1", "2", "3", "4", "5"])  # D2R's copy of the skill
        self.assertEqual([row[f"megademon{n}"]["sk1lvl"] for n in range(1, 4)], ["2", "3", "4"])

    @cache  # the classes share most of their parts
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
