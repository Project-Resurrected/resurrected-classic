"""The converter and its gate on small made-up tables: no game data and no reference files needed."""
import json
import re
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import merge_106b
import reference
import skill_damage
import table_gate
from ports import skills
from reach import reachable
from reference import Table
from rules import ROW, Rule, gamble_cost, levelreq, stock, two_hand

RULE = Rule(key=("code", "code"), cols={"dam": "dam"}, kept={"co*": "price"}, new={"new": "D2R"})
RULE_OWN = Rule(key=("code", "code"), cols={"dam": "dam"}, new_rows={"own": "D2R's copy"})


def source(dam="5", speed="1"):
    return Table.parse("t", f"name\tcode\tdam\tspeed\tcost\nAxe\taxe\t{dam}\t{speed}\t9\n")


def d2r():
    return Table.parse("t", "name\tcode\tversion\tdam\tspeed\tcost\tnew\n"
                            "Late Axe\taxe\t100\t8\t1\t3\tx\nAxe\taxe\t0\t7\t1\t3\tx\n")


def cube_recipes():
    ops = json.loads((reference.ROOT / "patches" / "020-cube.json").read_text("utf-8"))["ops"]
    return [op["set"] for op in ops if "numinputs" in op["set"]]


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

    def test_a_repeated_row_only_d2r_has_is_no_obstacle(self):
        twice = d2r()
        twice.rows += [["New", "new", "0", "1", "1", "1", ""], ["New", "new", "0", "1", "1", "1", ""]]
        rule = Rule(RULE.key, RULE.cols, RULE.kept, RULE.new, new_rows={"n*": "D2R's"}, kept_rows={"bo*": "1.06b's"})
        src = source()
        src.rows.append(["Bow", "bow", "5", "1", "9"])
        self.assertEqual(table_gate.gate("t", rule, src, twice, merge_106b.convert(rule, src, twice)), [])

    def test_skill_overrides_name_ported_columns(self):
        for table, cols in ((skills.SKILL, skills.SKILL_COLS), (skills.DESC, skills.DESC_COLS)):
            self.assertEqual({c for row in table.values() for c in row} - set(cols), set())

    def test_raise_skeleton_velocity_matches_106b(self):
        # 1.06b sets the stat to 200 (D2Game 0x6fd424c6);
        # D2R starts at 75 and adds the skill's passive.
        old = {"id": "70"}
        d2r = {"passivestat4": "", "passivecalc4": ""}
        self.assertEqual(skills.SKILL_COLS["passivestat4"](old, d2r), "velocitypercent")
        self.assertEqual(75 + int(skills.SKILL_COLS["passivecalc4"](old, d2r)), 200)

    def test_skill_formulas_lose_other_skills_only(self):
        cell = "ln12+skill('Stun'.blvl)*par8+skill('Golem Mastery'.lvl)"
        self.assertEqual(skills.no_synergy("calc1")({}, {"calc1": cell}), "ln12+0*par8+skill('Golem Mastery'.lvl)")

    def test_area_radius(self):
        def covered(square):
            return {(x, y) for x in range(-90, 91) for y in range(-90, 91) if x * x + y * y <= square}

        circles = [covered(r * r) for r in range(1, 90)]
        for old in (*range(1, 16), 20, 35, 49):  # 49: a level 20 aura
            wanted, ours = covered(3 * old * old), int(eval(skills.area(str(old)).replace("/", "//")))
            best = min(len(wanted ^ circle) for circle in circles)
            self.assertEqual(len(wanted ^ covered(ours * ours)), best, old)
        d2r = {"aurarangecalc": "ln12", "desccalca1": "ln12*2", "desccalcb1": "3", "desccalca2": "ln34", "desccalcb2": ""}
        might, inferno = {"id": "98"}, {"id": "41"}
        self.assertEqual(skills.SKILL_COLS["aurarangecalc"](might, d2r), "(ln12*26+7)/15")
        self.assertEqual(skills.SKILL_COLS["aurarangecalc"](inferno, d2r), "ln12")
        self.assertEqual([skills.DESC_COLS[c](might, d2r) for c in ("desccalca1", "desccalcb1", "desccalca2")],
                         ["(ln12*26+7)/15*2", "3", "ln34"])
        self.assertEqual(skills.DESC_COLS["desccalca1"](inferno, d2r), "ln12*2")

    def test_only_auras_pulse_every_75_frames(self):
        pulse = skills.SKILL_COLS["perdelay"]
        self.assertEqual(pulse({"id": "98", "periodic": "1"}, {"perdelay": "50"}), "75")
        self.assertEqual(pulse({"id": "127", "periodic": "1"}, {"perdelay": ""}), "")  # a mastery
        self.assertEqual(pulse({"id": "57", "periodic": "0"}, {"perdelay": "par3"}), "par3")  # Thunder Storm

    def test_cry_panels_match_their_rings(self):
        def reach(vel, accel, frames, faster=0):
            """Missiles start at 75% of their speed (D2Game 0x6fccdf39, D2R 0x53752c). Every fifth frame the acceleration is
            added; past the missile's own MaxVel it ends there (D2Common 0x6fdc99e0, D2R 0x3822d6)."""
            speed, travelled = (vel + faster) * 256 * 75 // 100, 0
            for frame in range(1, frames + 1):
                if frame % 5 == 0:
                    speed = max(0, speed + accel)
                    if speed > vel * 256:
                        speed, accel = vel * 256, 0
                travelled += speed / 4096
            return travelled + 1  # a monster's edge

        for level, real in ((1, 5.1), (20, 16.4)):  # what D2R's own step function gave in the review
            self.assertAlmostEqual(reach(12, -1000, 12, 2 * (level - 1)), real, delta=0.05)
        shown = skills.DESC["130"]["desccalca3"]
        self.assertEqual(shown, "((lvl<6) ? (4+lvl) : (11+((lvl-6)*3+4)/8))*2")
        for lvl in range(1, 21):
            howl = 4 + lvl if lvl < 6 else 11 + ((lvl - 6) * 3 + 4) // 8
            self.assertLess(abs(howl - reach(12, -1000, 12, 2 * (lvl - 1))), 1, lvl)
        # D2R's panels: Shout, Battle Orders and Battle Command 19, Battle Cry 5, War Cry 7
        for shown, ring in ((19, (30, -500, 15)), (5, (12, -1000, 12)), (7, (12, -600, 16))):
            self.assertLess(abs(shown - reach(*ring)), 1, ring)
        self.assertFalse([i for i in ("138", "146", "149", "154", "155") for c in ("desccalca3", "desccalca4", "desccalca5")
                          if skills.DESC.get(i, {}).get(c, "").endswith("*2")])

    def test_level_growth_in_both_games(self):
        self.assertEqual(skill_damage.bracketed(5, [1, 10, 100, 1000, 10000], 23, skill_damage.BRACKETS), 5 + 7 + 80 + 600 + 1000)
        old = {"id": "7", "hitshift": "8", "mindam": "1", "maxdam": "2", "levdam": "3", "emin": "4", "emax": "5", "elev": "6",
               "elen": "25", "elevlen": "2"}
        self.assertEqual(skill_damage.damage_106b(old, 2), [4 * 256, 5 * 256, 10 * 256, 11 * 256, 27])
        self.assertEqual(skill_damage.damage_106b(old, 2, first_point=True)[2], 256)

    def test_damage_pairs(self):
        src = {"2handed": "1", "mindam": "2", "2handmindam": "8"}
        pair = two_hand("2handmindam", "mindam")
        self.assertEqual(pair(src | {"type": "28"}, {}), "8")
        self.assertEqual(pair(src | {"type": "27"}, {}), "2")  # a bow shoots with the one-hand pair
        self.assertEqual(pair(src | {"type": "28", "2handed": "0"}, {}), "")

    def test_only_an_exceptional_base_needs_a_level(self):
        base = {"ubercode": "0", "quest": "0", "unique": "1", "type": "28"}  # unique plays no part
        self.assertEqual(levelreq(base, {}), "25")
        for other in ({"ubercode": "9ha"}, {"quest": "2"}, {"type": "38"}):  # normal, quest, throwing potion
            self.assertEqual(levelreq(base | other, {}), "")

    def test_gamble_price(self):
        self.assertEqual(gamble_cost()({"cost": "1800"}, {}), 48000)
        self.assertEqual(gamble_cost(share=2)({"cost": "100"}, {}), 2750)
        self.assertEqual(gamble_cost()({"cost": "50000"}, {}), 800000)  # 1.06b's most

    def test_vendor_stock(self):
        cols = stock(HratliMagicLvl="given")
        src = {"spawnable": "1", "hraltimax": "4", "charsimin": "2"}
        self.assertEqual(cols["HratliMax"](src, {}), "4")  # 1.06b's spelling
        self.assertEqual(cols["CharsiMin"](src, {}), "2")
        self.assertEqual(cols["CharsiMin"](src | {"spawnable": "0"}, {}), "")
        self.assertEqual(cols["HratliMagicLvl"], "given")

    def test_cube_recipes_count_their_inputs(self):
        """D2R never matches a recipe whose numinputs is not the sum of its inputs."""
        for cells in cube_recipes():
            inputs = [value for column, value in cells.items() if column.startswith("input ") and value]
            amounts = [int(m[1]) if (m := re.search(r"qty=(\d+)", value)) else 1 for value in inputs]
            self.assertEqual(sum(amounts), int(cells["numinputs"]), cells["description"])

    def test_cube_recipes_take_an_exact_stack_of_throwing_potions(self):
        """D2R tests op only on input 1, and counts a stack as one item."""
        amounts = {}
        for cells in cube_recipes():
            if any(cells.get(f"input {n}", "").strip('"')[:3] in ("opl", "opm", "ops", "gpl", "gpm", "gps") for n in range(1, 8)):
                self.assertEqual((cells["op"], cells["param"]), ("18", "70"), cells["description"])
                amounts[cells["input 1"]] = cells["value"]
        self.assertEqual(amounts, {"opm": "4", "gps": "1"})

    def test_cube_recipes_name_the_right_affix(self):
        """D2R counts pre= and suf= from 1."""
        try:
            affixes = {"pre": reference.d2r_table("magicprefix"), "suf": reference.d2r_table("magicsuffix")}
        except reference.BaselineError as error:
            self.skipTest(str(error))
        found = 0
        for cells in cube_recipes():
            for kind, number in re.findall(r"(pre|suf)=(\d+)", cells.get("output", "")):
                name = affixes[kind].rows[int(number) - 1][0]
                self.assertIn(f" {name} ", cells["description"].split("->")[1] + " ")
                found += 1
        self.assertEqual(found, 8)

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

    def test_poison_total_and_duration(self):
        """Both games: the cell is life per frame in 1/256 points, the length in frames, 25 a second, and nothing scales
        them (1.06b D2Game 0x6fd46d90, 0x6fcd2a00, 0x6fd1c990; D2R 0x437d00, 0x465d60, 0x4518c0)."""
        skills = {  # EMin, EMax, a level, hit shift, length, a level: (points, seconds) at level 1 and 20
            "Poison Javelin": ((32, 48, 16, 0, 75, 0), (9, 14, 3), (98, 103, 3)),
            "Plague Javelin": ((32, 48, 16, 0, 75, 0), (9, 14, 3), (98, 103, 3)),
            "Poison Dagger": ((18, 40, 3, 0, 100, 25), (7, 15, 4), (168, 217, 23)),
            "Poison Explosion": ((4, 8, 0, 4, 100, 20), (25, 50, 4), (120, 240, 19.2)),
            "Poison Nova": ((4, 6, 0, 4, 200, 20), (50, 75, 8), (145, 217, 23.2)),
            "Mummy1": ((9, 9, 3, 1, 100, 0), (7, 7, 4), (51, 51, 4)),
            "AndyPoisonBolt": ((32, 64, 32, 0, 800, 0), (100, 200, 32), (2000, 2100, 32)),
            "UndeadMissile1": ((4, 6, 1, 0, 350, 0), (5, 8, 14), (31, 34, 14)),
        }
        for name, ((low, high, step, shift, length, longer), *totals) in skills.items():
            old = {"id": "0", "mindam": "", "maxdam": "", "levdam": "", "emin": str(low), "emax": str(high), "elev": str(step),
                   "hitshift": str(shift), "elen": str(length), "elevlen": str(longer)}
            new = {**dict.fromkeys(("mindam", "maxdam", *(f"m{m}levdam{i}" for m in ("in", "ax") for i in range(1, 6))), ""),
                   **old, **{f"e{m}lev{i}": str(step) for m in ("min", "max") for i in range(1, 6)},
                   **{f"elevlen{i}": str(longer) for i in range(1, 4)}}
            for level, want in zip((1, 20), totals):
                for *_, least, most, frames in (skill_damage.damage_106b(old, level), skill_damage.damage_d2r(new, level)):
                    self.assertEqual((least * frames // 256, most * frames // 256, frames / 25), want, (name, level))

    def test_reach_follows_a_monster_to_a_row_only_d2r_has(self):
        tables = {"monstats": Table.parse("monstats", "Id\t*hcIdx\tMissA1\tSkill1\nimp\t0\t\tNewSkill\nguest\t9\tGuestShot\t\n"),
                  "skills": Table.parse("skills", "skill\t*Id\tsrvmissilea\tsummon\nNewSkill\t300\tNewMaker\t\n"),
                  "missiles": Table.parse("missiles", "Missile\t*ID\tSubMissile1\tSkill\nNewMaker\t600\tNewFire\t\n"
                                                      "NewFire\t601\t\t\nGuestShot\t602\t\t\n")}
        found = reachable(tables, {"monstats": {"0"}, "skills": {"1"}, "missiles": {"1"}})
        self.assertEqual(set(found), {("skills", "300"), ("missiles", "600"), ("missiles", "601")})

    def test_a_row_only_d2r_has_takes_its_values_and_the_gate_holds_them(self):
        rule = Rule(key=("code", "code"), cols={"dam": "dam"}, kept={"co*": "price"}, new={"new": "D2R"},
                    new_rows={"own": "D2R's copy"}, values={"own": {"dam": "5"}})
        both = Table.parse("t", "name\tcode\tversion\tdam\tspeed\tcost\tnew\nAxe\taxe\t0\t7\t1\t3\tx\nOwn\town\t0\t9\t1\t3\tx\n")
        built = merge_106b.convert(rule, source(), Table.parse("t", both.text()))
        self.assertEqual(table_gate.gate("t", rule, source(), both, built), [])
        self.assertEqual(table_gate.gate("t", rule, source(), both, merge_106b.convert(RULE_OWN, source(), Table.parse("t", both.text()))),
                         ["t.own.dam: 1.06b '5', build '9'"])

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

    def test_our_texts_exist_in_every_language_with_the_same_numbers(self):
        ops = json.loads((reference.ROOT / "patches" / "080-texts.json").read_text("utf-8"))["ops"]
        for op in ops:
            self.assertEqual(len(op["text"]), 13, op["key"])
            self.assertEqual(len({tuple(re.findall(r"%[+]?[a-z%]", text)) for text in op["text"].values()}), 1, op["key"])
        used = {value for cells in skills.DESC.values() for value in cells.values() if value.startswith("Classic")}
        self.assertEqual(used, {op["key"] for op in ops if op["key"].startswith("Classic")})

    def test_a_skill_that_always_hits_draws_no_attack_rating(self):
        for skill, cells in skills.DESC.items():
            if "StrSkillAlwaysHits" in cells.values():
                self.assertEqual((skills.SKILL.get(skill, {}).get("ToHit", ""), cells["descatt"]), ("", ""), skill)
                text = next(column for column, value in cells.items() if value == "StrSkillAlwaysHits")
                for part in ("textb", "calca", "calcb"):  # D2R's own row may hold them for another kind of line
                    self.assertEqual(cells[text.replace("texta", part)], "", skill)


if __name__ == "__main__":
    unittest.main()
