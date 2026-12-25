"""Skills, missiles and skill descriptions: 1.06b's damage, mana, mastery and aura values, no synergies, no casting delays.

1.06b keeps in code what D2R writes as formulas in skills.txt, so the numbers come from the 1.06b table (`Param1` is the
1.06b cell) and SKILL holds the formulas that differ, each from the 1.06b function named beside it. A level adds the same
amount at every level (D2Common 0x6fdce140, 0x6fdce2c0): D2R's five level brackets all get the one 1.06b cell.
"""
import re

from rules import CODING, UNREACHED, Row, Rule, port

GOLEM_LIFE = "skill('Golem Mastery'.lvl)*skill('Golem Mastery'.par1)"  # 1.06b's % per level (D2Game 0x6fd41aa0)
SYNERGY = re.compile(r"skill\('[^']+'\.blvl\)")
ALWAYS_ONE = {"20", "49", "53"}  # their missiles do at least 1 lightning damage at every level (D2Game 0x6fcce505)
ELEMENT = {"": "", "0": "", "1": "fire", "2": "ltng", "3": "mag", "4": "cold", "5": "pois"}


def number(value: str) -> int:
    return int(value or 0)


def blank(*columns: str) -> dict[str, str]:
    return dict.fromkeys(columns, "")


def mastery(base: int, **more: str) -> dict[str, str]:
    """D2Common 0x6fdceee0: attack rating +8% a level and damage +5% from the same base; 2% critical hit a level."""
    return {"passivecalc1": f"{base}+(lvl-1)*8", "passivecalc2": f"{base}+(lvl-1)*5", "passivecalc3": "lvl*2"} | more


def golem(damage: str = "") -> dict[str, str]:
    """D2Game 0x6fd41aa0: damage grows with the golem's own level, no attack rating or defense bonus."""
    return {"calc1": GOLEM_LIFE, "passivestat3": "damagepercent", "passivecalc3": damage or "0",
            **blank("passivestat2", "passivecalc2", "passivestat4", "passivecalc4")}


def area(radius: str) -> str:
    """D2R's radius for a 1.06b one: 1.06b keeps a target at dx2+dy2 <= 3*r2 (D2Common 0x6fdd498e), D2R at r2 (0x3b2b98).

    26/15 is the square root of 3; the result covers the subtiles closest to 1.06b's (test_area_radius).
    """
    return f"({radius}*26+7)/15"


# skills whose aurarangecalc is the radius of 1.06b's unit search (D2Common ordinal 10396 with its default filter)
AREA = {"8", "17", "26", "34", "35", "42", "53", "55", "56", "171", "121",
        "66", "71", "72", "74", "76", "77", "81", "82", "86", "87", "91",  # curses 0x6fd468f0, Corpse Explosion 0x6fd41730
        "98", "99", "100", "102", "103", "104", "105", "108", "109", "110", "113", "114", "115", "118", "119", "120", "122",
        "123", "124", "125"}  # auras 0x6fd46ba0
NO_MAX_RESIST = blank("aurastat2", "aurastatcalc2", "passivestat1", "passivecalc1")
NO_ATTACK_BONUS = blank("passivestat1", "passivecalc1", "passivestat2", "passivecalc2")

# 1.06b skill id: D2R column -> value, where the cell is not simply 1.06b's
SKILL: dict[str, dict[str, str]] = {
    # Amazon
    "8": {"aurastatcalc1": "-dm12"},
    "12": {"calc1": "ln12", "calc5": ""},
    "17": {"aurastatcalc1": "ln12", **blank("aurastat2", "aurastatcalc2")},  # 0x6fd38cb0: speed only
    "19": {"calc2": "par3", "calc3": "par4", **blank(  # misses like any hit and does not slow
        "alwayshit", "auralencalc", "auratargetstate", "aurastat1", "aurastatcalc1", "aurastat2", "aurastatcalc2", "aurastat3",
        "aurastatcalc3")},
    "24": {"calc1": "par1"},  # 0x6fd391e0
    "26": {"calc1": "ln34", "calc3": "1"},  # D2R's calc1 is the most arrows, calc3 the fewest
    "27": {"Param2": "5"},  # the blast, 3 in 1.06b (0x6fccfa20)
    "28": {"calc1": "", "calc3": "100", **blank(  # 0x6fd398f0: the caster's full life, no resistances
        "aurastat1", "aurastatcalc1", "aurastat2", "aurastatcalc2", "aurastat3", "aurastatcalc3", "aurastat4", "aurastatcalc4")},
    "32": {  # 0x6fd399e0
        "calc1": "par1*(lvl-1)", "aurastat1": "damagepercent", "aurastatcalc1": "par2*(lvl-1)",
        "aurastat2": "item_tohit_percent", "aurastatcalc2": "par4*(lvl-1)",
        "passivestat1": "skill_armor_percent", "passivecalc1": "par3*(lvl-1)", **blank(
            "aurastat3", "aurastatcalc3", "aurastat4", "aurastatcalc4", "aurastat5", "aurastatcalc5", "aurastat6", "aurastatcalc6",
            "passivestat2", "passivecalc2", "sumskill1", "sumsk1calc", "sumskill2", "sumsk2calc", "sumskill3", "sumsk3calc",
            "sumskill4", "sumsk4calc", "tohitcalc")},
    "31": {"Param1": "9"},  # 5 in 1.06b, 0x6fccf2d0
    "34": {"calc1": area("par1")},  # the first jump, 0x6fd397e0
    # Sorceress
    "38": {"calc1": "ln12"},
    "45": {"ELen": "75", "ELevLen1": "5", "ELevLen2": "5", "ELevLen3": "5"},  # Param1 and Param2, 0x6fccfb20
    "46": blank("passivestat1", "passivecalc1"),
    "47": {"Param1": "5"},  # the missile's Param1, 3 in 1.06b (0x6fcceee0)
    "49": {"seqtrans": "SQ"}, "53": {"seqtrans": "SQ", "calc1": "par2"},  # 0x6fd483e0
    "52": {"Param3": "33"},  # a third for missiles, 0x6fdcf2e0
    "57": {"Param7": "26"},  # radius, 15 in 1.06b (0x6fd479e0)
    "58": {"calc1": "dm34", "calc2": "par5*4"},  # 0x6fd48820: mana per damage in quarters, D2R's in sixteenths
    "61": {"passivecalc1": "dm12"},
    # 0x6fd47dd0: no limit on heads; 99 is out of reach. Fire Mastery is the caster's only (0x6fd48950).
    "62": {"Param3": "99", **blank("passivestat1", "passivecalc1", "passivestat2", "passivecalc2", "sumskill2", "sumsk2calc",
                                   "sumskill3", "sumsk3calc")},
    "63": {"passivestat1": "", "passivecalc1": "dm12"},  # 0x6fd44180: less mana for the Lightning tab, no damage
    "65": {"passivecalc1": "dm12"},
    # Necromancer
    "67": {"calc1": "ln12"},
    "70": {"petmax": "lvl", **blank("calc1", "aurastat1", "aurastatcalc1", "aurastat2", "aurastatcalc2", "aurastat3",
                                    "aurastatcalc3"),
           "passivestat4": "velocitypercent", "passivecalc4": "100"},  # 0x6fd42340: speed 200%, limit 0x6fceaa60
    "72": {"aurastatcalc1": "-par5"},
    "74": {"Param5": "50"},  # 0x6fd41730: half physical, half fire
    "75": golem("par2*(lvl-1)") | {"calc1": f"(100+(par1*(lvl-1)))*(100+{GOLEM_LIFE})/100-100", "Param8": "",
                                   **blank("aurastat1", "aurastatcalc1")},
    "76": {"calc2": "ln56/10", "calc3": "ln56/10"},  # 0x6fd43c20: a tenth on a cursed player; mercenaries: iron_maiden_merc.cpp
    "80": {"petmax": "lvl", **blank("calc1", "aurastat1", "aurastatcalc1", "passivestat1", "passivecalc1"),
           "sumsk1calc": "skill('Skeleton Mastery'.lvl)+1"},  # 0x6fd3e9f0: the level of the mage's missile
    "85": golem("par4*(lvl-1)"),
    "87": blank("aurastat4", "aurastatcalc4"),
    "90": {"calc1": GOLEM_LIFE, "Param8": "", "aurastat1": "thorns_percent",
           "aurastatcalc1": "(lvl < 2) ? 0 : (par1+(lvl-2)*par2)", **blank(  # the state's level is the skill's minus 1
               "aurastat2", "aurastatcalc2", "passivestat2", "passivecalc2", "passivestat3", "passivecalc3", "passivestat4",
               "passivecalc4")},
    "91": {"aurastat5": "magicresist", "aurastatcalc5": "-dm56"},  # 0x6fd43250
    "94": golem("ln34") | {"aurastatcalc2": "100", "Param7": "20", "sumsk1calc": "min(ln56,20)", **blank(
        "aurastat3", "aurastatcalc3", "aurastat4", "aurastatcalc4", "srvmissilea")} | {
            "calc2": "100", "calc3": "100", "calc4": "10"},  # the death blast's damage and radius, 6 in 1.06b (0x6fcdc1d0)
    "95": {"calc1": "par1", "aurastatcalc1": "100+lvl*skill('Skeleton Mastery'.par2)", "passivestat2": "maxhp",
           "passivecalc2": "lvl*skill('Skeleton Mastery'.par1)*256"},  # 0x6fd42000: Revive's own level
    # Paladin
    "96": {"calc2": "par3"},
    "99": {"aurastatcalc1": "ln34*256"},
    "100": NO_MAX_RESIST, "105": NO_MAX_RESIST, "110": NO_MAX_RESIST,
    "102": NO_ATTACK_BONUS, "114": NO_ATTACK_BONUS, "118": NO_ATTACK_BONUS,
    "103": blank("aurastat1", "aurastatcalc1"),
    "106": {"calc1": "ln56", "calc2": ""},
    "108": blank("passivestat1", "passivecalc1"),
    "109": blank("aurastat2", "aurastatcalc2"), "120": blank("aurastat2", "aurastatcalc2"),
    "112": {"EType": "", "Param1": "8"},  # 0x6fccfb40: physical, all of Concentration (D2R counts eighths)
    # 1.06b has 1 mana in the row and never takes it: no charge for periodic skills (0x6fd4bb80), none in 0x6fd4a6b0
    "119": NO_ATTACK_BONUS | blank("passivestat3", "passivecalc3", "Param7") | {"mana": "0"},
    "121": {"TargetableOnly": "", "Param3": "1", "Param4": "2", "Param5": "6", "Param6": "2"},  # Holy Bolt's healing, 0x6fccf3b0
    "122": blank("aurastat3", "aurastatcalc3", "passivestat1", "passivecalc1"),
    "123": {"aurastatcalc2": "-dm34", "aurastatcalc3": "-dm34", "aurastatcalc4": "-dm34"},
    # Barbarian
    "126": {"tohitcalc": ""},
    "127": mastery(28, passiveitype="swor"), "128": mastery(28), "129": mastery(28), "134": mastery(30), "136": mastery(30),
    "135": mastery(30) | blank("passivestat3", "passivecalc3", "passivestat4", "passivecalc4", "passivestat5", "passivecalc5",
                               "passivestat6", "passivecalc6"),  # 0x6fd44e20: no critical hit on a missile
    "130": {"Param1": "12", "Param2": "2"},  # D2R takes Param1 off again; 2 a level is 1.06b's Param1 (0x6fd3a190)
    "133": {"calc1": "", "Param1": "50", "Param5": "50"},
    "139": {"calc1": "", "tohitcalc": "", "ELen": "30", "ELevLen1": "5", "ELevLen2": "5", "ELevLen3": "5"},  # Param1 and 2
    "140": {"calc1": ""},
    "144": {"aurastatcalc1": "ln12", **blank("calc1", "calc4")},
    "147": {"auralencalc": "ln12", "aurastatcalc2": "dm34", **blank("calc1", "calc4")},
    "149": {"aurastatcalc1": "dm34", "aurastatcalc2": "dm34", "aurastatcalc3": "dm34"},
    "150": {"calc1": "par3", **blank("aurastat1", "aurastatcalc1", "aurastat2", "aurastatcalc2", "aurastat3", "aurastatcalc3",
                                     "aurastat4", "aurastatcalc4")},
    "152": {"Param1": "56", "Param2": "10", "ToHit": "56", "LevToHit": "16"},  # 0x6fd3c050: twice a mastery of base 28
    "155": {"Param3": "1"},
}
SKILL["177"] = {"Param4": "22"}  # 10 in 1.06b (0x6fd3f770); both games add 2 a level, 22 is closest over levels 1 to 5
SKILL["194"] = {"ELen": "150"}  # Diablo's cold: 1.06b's Param2
# D2R's leaps read their arc from these cells; 1.06b's distances for them are the same or in code
SKILL["132"], SKILL["143"] = {"Param5": "8", "calc1": area("ln34")}, {"Param1": "", "Param2": "", "Param5": "12", "Param6": ""}
for leap in ("132", "143"):
    SKILL[leap]["Param7"] = "100"  # the run velocity as it is (0x6fd3ad84), 175% in D2R
SKILL["143"] |= blank("srvmissilea", "cltmissilea")  # 0x6fd3b2e0 hits the target only; D2R's ring of missiles is the splash
SKILL["150"]["calc2"] = "ln12+1"  # 0x6fcd0a30 measures to the monster's edge (D2Common 0x6fdd9540), D2R 0x45f920 to its centre

FORMULAS = ["calc1", "calc2", "calc3", "calc4", "calc5", "auralencalc", "aurarangecalc", "petmax", "tohitcalc",
            *(f"aurastatcalc{i}" for i in range(1, 7)), *(f"passivecalc{i}" for i in range(1, 7)),
            *(f"sumsk{i}calc" for i in range(1, 5))]
WIRING = ["TargetableOnly", "seqtrans", "alwayshit", "auratargetstate", "passiveitype", "srvmissilea", "cltmissilea", "Param7", "Param8",
          *(f"aurastat{i}" for i in range(1, 7)), *(f"passivestat{i}" for i in range(1, 7)), *(f"sumskill{i}" for i in range(1, 5))]


def skill(column: str, otherwise):
    return lambda src, d2r: SKILL.get(src["id"], {}).get(column, otherwise(src, d2r))


def pulse(src: Row, d2r: Row) -> str:
    """1.06b's auras pulse every 75 frames (0x6fd45860). The part auralength sets how long an effect lasts."""
    return "75" if src["periodic"] == "1" and d2r["perdelay"] else d2r["perdelay"]


def no_synergy(column: str):
    return lambda src, d2r: SYNERGY.sub("0", d2r[column.lower()])


def aura_range(src: Row, d2r: Row) -> str:
    calc = no_synergy("aurarangecalc")(src, d2r)
    return area(calc) if src["id"] in AREA else calc


def param(column: str):
    """Attack, throw and the monster and item skills (156 on) keep D2R's: there the cells hold other things."""
    return lambda src, d2r: src[column] if 5 < int(src["id"]) < 156 else d2r[column]


def weapon_damage(src: Row, d2r: Row) -> str:
    """1.06b counts halves of the weapon's damage and D2R 1/128ths. 1.06b's melee never reads the cell (D2Game 0x6fd1dfa0)."""
    return str(64 * int(src["srcdam"])) if src["srcdam"] in ("1", "2") and number(d2r["srcdam"]) else d2r["srcdam"]


def lightning(column: str, value: str):
    return lambda src, d2r: value if src["id"] in ALWAYS_ONE else src[column]


def skill_element(src: Row, d2r: Row) -> str:
    return "mag" if src["skill"] == "Telekinesis" else d2r["etype"]


def spread(column: str, take, count: int = 5) -> dict:
    return {f"{column}{i}": take for i in range(1, count + 1)}


SKILL_COLS = {
    **{c: skill(c, no_synergy(c)) for c in FORMULAS},
    "aurarangecalc": skill("aurarangecalc", aura_range), "perdelay": pulse,
    **{c: skill(c, lambda src, d2r, c=c.lower(): d2r[c]) for c in WIRING},
    **{c: skill(c, param(c.lower())) for c in (f"Param{i}" for i in range(1, 7))},
    **{c: skill(c, lambda src, d2r, c=c.lower(): src[c]) for c in ("ToHit", "LevToHit", "ELen", "mana")},
    **{c: c for c in ("manashift", "lvlmana", "interrupt", "InTown", "AttackNoMana", "UseAttackRate", "HitShift", "MinDam",
                      "MaxDam", "EMax")},
    **dict.fromkeys(("DmgSymPerCalc", "EDmgSymPerCalc", "ELenSymPerCalc", "localdelay", "globaldelay"), lambda src, d2r: ""),
    "EMin": lightning("emin", "1"), **spread("EMinLev", lightning("elev", "0")), **spread("EMaxLev", "ELev"),
    **spread("MinLevDam", "LevDam"), **spread("MaxLevDam", "LevDam"),
    **{c: skill(c, lambda src, d2r: src["elevlen"]) for c in ("ELevLen1", "ELevLen2", "ELevLen3")},
    "SrcDam": weapon_damage, "EType": skill("EType", skill_element),
}

# ---- missiles

NOT_CONVERTED = {"12", "27", "40", "205"}  # Fire, Magic and Cold Arrow, Lightning Bolt: physical damage stays physical
OWN_DAMAGE = {"215", "231", "232"}  # the bolts of Charged Strike, Lightning Fury and Lightning Strike


def missile(take, always_one: str | None = None):
    """A missile that names a skill does the skill's damage in both games, so its own cells do not matter."""
    def cell(column):
        def value(src: Row, d2r: Row) -> str:
            if number(src["skill"]):
                return d2r[column.lower()]
            return always_one if always_one is not None and src["id"] in OWN_DAMAGE - {"215"} else take(src)
        return value
    return cell


def reach(src: Row, d2r: Row) -> str:
    return f"{src['range']} +  (lvl *  {src['levrange']})" if number(src["levrange"]) else src["range"]


def keep_unless(ids, column: str, value: str = ""):
    return lambda src, d2r: value if src["id"] in ids else d2r[column]


def missile_element(src: Row, d2r: Row) -> str:
    return d2r["etype"] if number(src["skill"]) or d2r["etype"] == "frze" else ELEMENT[src["etype"]]


def blast(src: Row, d2r: Row) -> str:
    """Potions, Desert Mage fireballs and hell meteors: 1.06b's radius is the missile's Param1 (0x6fccf0e0, 0x6fcceee0, 0x6fcd28b0)."""
    return str((int(src["param1"]) * 26 + 7) // 15) if src["id"] in {"44", "45", "46", "283", "336"} else d2r["shitpar1"]


def own(column: str, **always_one):
    return missile(lambda src: src[column], **always_one)


MISSILE_COLS = {
    **{c: c for c in ("Vel", "MaxVel", "ToHit", "Pierce", "GetHit", "KnockBack", "ReturnFire", "AlwaysExplode", "LastCollide",
                      "CollideKill", "CollideType", "Size")},
    "Range": reach, "VelLev": lambda src, d2r: "",
    "HitShift": own("hitshift")("HitShift"),
    "NoMultiShot": lambda src, d2r: "1" if number(src["explosion"]) or src["id"] == "327" else "",  # 0x6fcdce30
    "SrcDamage": missile(lambda src: {"2": "128", "1": "64"}.get(src["srcdamage"], src["srcdamage"]))("SrcDamage"),
    "MinDamage": own("mindamage")("MinDamage"), "MaxDamage": own("maxdamage")("MaxDamage"),
    **{c: own("levdamage")(c) for c in (*spread("MinLevDam", 0), *spread("MaxLevDam", 0))},
    "EType": missile_element,
    "EMin": own("emin", always_one="1")("EMin"), "EMax": own("emax")("EMax"), "ELen": own("elen")("ELen"),
    **{c: own("elevel", always_one="0")(c) for c in spread("MinELev", 0)}, **{c: own("elevel")(c) for c in spread("MaxELev", 0)},
    **{c: own("elevellen")(c) for c in spread("ELevLen", 0, 3)},
    "Skill": keep_unless(OWN_DAMAGE, "skill"),
    "DmgSymPerCalc": lambda src, d2r: "", "EDmgSymPerCalc": lambda src, d2r: "",
    "pSrvDmgFunc": keep_unless(NOT_CONVERTED, "psrvdmgfunc"), "DmgCalc1": keep_unless(NOT_CONVERTED, "dmgcalc1"),
    "dParam1": keep_unless(NOT_CONVERTED, "dparam1"),
    "dParam2": keep_unless(NOT_CONVERTED | {"92"}, "dparam2"),  # 0x6fccfb40: half as much again to undead, not to demons
    "sHitPar1": blast, "pSrvHitFunc": keep_unless({"129"}, "psrvhitfunc"),  # 1.06b's vampire fireball hits one target
    "sHitPar2": keep_unless({"55", "234"}, "shitpar2", "1"), "Holy": keep_unless({"234"}, "holy", "1"),  # undead only, 0x6fccf3b0
}

# ---- descriptions: the same numbers as above

NO_COMMENT = blank("descline3", "descline4", "dsc2line1")
NO_MONSTER_STATS = blank("dsc2line1", "dsc2line2")  # defense and attack rating D2R wrote into the text


def always_hits(line: str = "dsc2line1") -> dict[str, str]:
    """A missile that hits without a roll (ToHit 0): say so as D2R does for Guided Arrow, and draw no attack rating."""
    return {"descatt": "", line: "18", line.replace("line", "texta"): "StrSkillAlwaysHits",
            **blank(*(line.replace("line", part) for part in ("textb", "calca", "calcb")))}  # calc A would colour the text


def one_text(key: str) -> dict[str, str]:
    """Another of D2R's own texts for the skill, which says no more than the build does."""
    return {"str short": key, "str long": key}


HOLY_FIRE = "(ln56 < 20) ? sklvl('Holy Fire'.ln56.{0}) : sklvl('Holy Fire'.par7.{0})"  # the golem's level is at most 20
DESC: dict[str, dict[str, str]] = {
    "7": always_hits(), "15": always_hits(), "16": always_hits(), "21": always_hits(), "25": always_hits(),
    "31": always_hits("dsc2line2"),
    "8": {"desccalca2": "-dm12"}, "12": {"desccalca2": "ln12", "dsc2line1": ""},
    "11": always_hits() | {"descline5": "74", "desctexta5": "WeapDamsk", "desccalca5": "50"},
    "17": {"descline2": "", "desccalca3": "ln12"},
    "19": {"descatt": "1", "desccalca1": "par3", "desctexta2": "StrSkill22", "desccalca2": "toht", "dsc2line2": "", "dsc2line3": ""},
    "20": {"dsc2line2": ""}, "24": {"desccalca3": "par1"}, "26": {"desccalca2": "ln34"},
    "27": always_hits("dsc2line2") | {"dsc2line1": "74", "dsc2texta1": "WeapDamsk", "dsc2textb1": "", "dsc2calca1": "50", "dsc2calcb1": ""},
    "28": {"descline3": ""}, "32": {"descline4": "74", "desccalca4": "par4*(lvl-1)"},
    "38": {"desccalca3": "ln12"}, "43": {"desctexta1": "StrSkill39"}, "46": {"descline3": ""}, "53": {"desccalca3": "par2"},
    "58": {"desccalca2": "dm34", "dsc2calca2": "par5*100/4"}, "61": {"desccalca1": "dm12"},
    "62": {"desccalca2": "edmn", "desccalcb2": "edmx", "dsc2line2": ""},
    "59": {"dsc2line2": "75", "dsc2texta2": "StrSkill4", "dsc2textb2": "", "dsc2calca2": "pnma", "dsc2calcb2": "pxma"},  # it deals both
    "63": one_text("skillld63") | {"descline1": "74", "desctexta1": "ClassicManaCostPercent", "desccalca1": "-dm12"},
    "65": {"desccalca1": "dm12"},
    "67": {"desccalca3": "ln12"}, "69": {"desccalca3": "lvl", **blank("descline1", "descline2", "descline4")},
    "70": {"desccalca2": "lvl", "desccalca6": "0", **blank("descline3", "descline4", "descline5")}, "72": {"desccalca3": "-par5"},
    "75": {"descline3": "", "descline4": "", "desccalca5": SKILL["75"]["calc1"], **NO_MONSTER_STATS},
    "79": {"descline2": ""}, "80": {"desccalca2": "lvl", "descline3": "", "descline4": ""},
    "85": {"desccalca4": GOLEM_LIFE, **NO_MONSTER_STATS}, "87": {"dsc2line3": "", "dsc2calca4": "-par5"},
    "90": {"desccalca2": SKILL["90"]["aurastatcalc1"], "dsc2calca5": GOLEM_LIFE, **blank("descline1", "dsc2line2", "dsc2line4")},
    "91": one_text("skillsd91"),  # 0x6fd43250: no maximum resistance is lowered
    "94": NO_MONSTER_STATS | {"desccalca2": HOLY_FIRE.format("edmn"), "desccalcb2": HOLY_FIRE.format("edmx"), "descline3": "",
                              "dsc2line1": "34", "dsc2texta1": "StrSkill4", "dsc2calca1": "", "dsc2calca3": GOLEM_LIFE},
    "95": {"dsc2calca3": SKILL["95"]["aurastatcalc1"], "dsc2calca4": "par1"},
    "96": {"dsc2calca1": "par3"}, "99": {"desctexta1": "StrSkill3", "desccalca3": "ln34"},  # both for one pulse
    "101": one_text("skillsd101"),
    "100": blank("descline2", "descline3"), "105": blank("descline2", "descline3"), "110": blank("descline2", "descline3"),
    "102": one_text("skillsd102") | blank("descline3", "dsc2line1"), "118": one_text("skillld118") | blank("descline3", "dsc2line1"),
    "119": {"descline3": "", "dsc2line1": ""},
    "103": {"descline2": ""}, "106": {"descline1": "", "desccalca3": "ln56"}, "108": {"descline2": "", "desctexta3": "StrSkill22"},
    "109": {"dsc2line1": ""}, "120": {"dsc2line1": ""}, "112": {"desctexta2": "StrSkill4", "desccalca2": "pnma", "desccalcb2": "pxma"},
    "114": one_text("skillsd114") | NO_COMMENT,
    "122": one_text("skillld122") | blank("descline3", "descline4"), "123": {"desccalca2": "-dm34"},
    "133": {"desccalca1": "usmc"},  # both hands are one use: 0x43b3e0 charges the mana once, for Frenzy too
    "135": blank("descline1", "descline2", "descline3", "descline4"), "139": {"dsc2line2": ""}, "140": {"descline1": ""},
    "132": {"desccalca1": area("ln34") + "*2"}, "143": {"descline3": ""}, "144": {"desccalca1": "ln12", "descline2": "", "dsc2line2": ""},
    "147": {"desccalca2": "15*(par4-par3)/100+par3", "desccalcb2": "dm34", "dsc2calca2": "ln12", "descline3": "", "dsc2line3": "",
            "dsc2calca1": "usmc"},
    "149": {"desccalca2": "dm34", "desccalca3": "dm34", "desccalca4": "dm34"}, "150": {"descline1": "", "dsc2line3": ""},
    "152": {"dsc2line2": "74", "dsc2texta2": "StrSkill37", "dsc2calca2": "-par5"},  # damage taken
}


# A cry is a ring of missiles in both games, and a level of Howl makes its ring faster, not longer-lived (D2Game 0x6fd3a190,
# D2R 0x553de1). test_cry_panels_match_their_rings follows the rings; D2R's numbers for the other cries fit within a subtile.
for _id, _cells in {
        "130": {"desccalca3": "((lvl<6) ? 4+lvl : 11+((lvl-6)*3+4)/8)*2"},
        "143": {"descline4": "", "str long": "skillsd143"}, "150": {"desccalca2": "(ln12+1)*2"}}.items():
    DESC[_id] = DESC.get(_id, {}) | _cells


def desc_line(line: str):
    """Drop the casting delay, D2R's physical-to-element conversion, and an attack rating bonus 1.06b does not give."""
    text, calc = line.replace("line", "texta"), line.replace("line", "calca")

    def value(src: Row, d2r: Row) -> str:
        gone = d2r[text].startswith(("StrSkillCastingDelay", "Convphy2")) or (
            d2r[calc] == "toht" and not number(expected_skill(src, d2r, "ToHit")) and not number(expected_skill(src, d2r, "LevToHit")))
        return DESC.get(src["id"], {}).get(line, "" if gone else d2r[line])
    return value


def desc_calc(column: str):
    def value(src: Row, d2r: Row) -> str:
        calc = no_synergy(column)(src, d2r)
        if src["id"] not in AREA or "calca" not in column or d2r[column.replace("calca", "calcb")] != "3":
            return calc
        radius = calc.removesuffix("*2")  # a line over 3 is the radius in yards; it shows what the area covers
        return area(radius) + calc[len(radius):]
    return value


def expected_skill(src: Row, d2r: Row, column: str) -> str:
    return SKILL_COLS[column](src, d2r)


LINES = [f"descline{i}" for i in range(1, 7)] + [f"dsc2line{i}" for i in range(1, 6)]
CALCS = [line.replace("line", part) for line in LINES for part in ("calca", "calcb")] + ["ddam calc1", "ddam calc2"]
TEXTS = [line.replace("line", part) for line in LINES for part in ("texta", "textb")]


def desc(column: str, otherwise):
    return lambda src, d2r: DESC.get(src["id"], {}).get(column, otherwise(src, d2r))


DESC_COLS = {
    **{c: c for c in ("SkillPage", "SkillRow", "SkillColumn", "IconCel")},
    **{c: desc_line(c) for c in LINES}, **{c: desc(c, desc_calc(c)) for c in CALCS},
    **{c: desc(c, lambda src, d2r, c=c: d2r[c]) for c in (*TEXTS, "descatt", "str short", "str long")},
    **{f"dsc3line{i}": (lambda src, d2r: "") for i in range(1, 8)},  # "receives bonuses from"
}

ENGINE = "wires the row to D2R's own functions; 1.06b does this in code"
LOOKS = "picture, sound or animation"
MOVED = "D2R has the value in another column, which `cols` takes"
SAME = "1.06b's rule under another name; compared, the same for every class skill"
STATE = "D2R's own flag; the rule is 1.06b's"
NOT_READ = "D2R's functions do not use it here"
DEVELOPMENT = "development flag"
SUNDER = "sunder charms, which Classic does not have"

SKILL_KEPT = {
    "id": MOVED, "levdam": MOVED, "elev": MOVED, "elevlen": MOVED, "skill": "D2R's name for Sword Mastery is Blade Mastery",
    "charclass": CODING, "anim": CODING, "monanim": CODING, "range": CODING, "open": DEVELOPMENT, "beta": DEVELOPMENT,
    "ingame": "D2R leaves out the monster skills without it", "classreq": SAME, "itemclass?": SAME, "leftskl": SAME,
    "searchmonsternear": SAME, "selectdead": SAME, "skillpage": "in skilldesc", "skillrow": "in skilldesc",
    "skillcolumn": "in skilldesc", "iconcel": "in skilldesc", "shiver": LOOKS, "periodic": STATE, "passive": STATE,
    "lineofsight": "Leap and Leap Attack need D2R's check to land", "searchenemyxy": "Fend finds its targets through it",
    "targetableonly": "only Fist of the Heavens differs, set in SKILL",
}
SKILL_NEW = {
    **dict.fromkeys(("skilldesc", "srv*", "clt*", "prg*", "summon", "summode", "pettype", "aitype", "finishing", "immediate", "repeat",
                     "warp", "hitclass", "hitflags", "resultflags", "kick", "auraevent*", "aurafilter", "aurastate", "aura", "passivestate",
                     "scroll", "usemanaondo", "startmana", "selectproc", "seqinput", "stsuccessonly", "decquant", "noammo",
                     "weapsel", "tgtplacecheck"), ENGINE),
    **dict.fromkeys(("*overlay", "*overlay?", "*sound", "*sound ?", "stsoundclass", "stsounddelay", "weaponsnd"), LOOKS),
    **dict.fromkeys(("itypea?", "itypeb?", "etypea?", "leftskill", "rightskill", "searchenemynear", "targetcorpse", "targetitem"), SAME),
    **dict.fromkeys(("item*", "cost mult", "cost add"), "skills on items and charges, which 1.06b has none of"),
    **dict.fromkeys(("keepcursorstateonkill", "continuecastunselected", "clearselectedonhold"), "how D2R reads the mouse"),
    **{f"passivestat{i}": SUNDER for i in range(7, 15)}, **{f"passivecalc{i}": SUNDER for i in range(7, 15)},
    "maxlvl": "1.06b has no cell for it", "minmana": "1 in both, 0 for Magic Arrow and Inferno (D2Game 0x6fd44180)",
    "enhanceable": "the ten skills + to skills never raises are 1.06b's (D2Common 0x6fdcf570)", "restrict": "shape shifting", "param9": NOT_READ, "param1[01]": NOT_READ,
}
MISSILE_KEPT = {
    "id": MOVED, "levdamage": MOVED, "elevel": MOVED, "elevellen": MOVED, "levrange": MOVED, "missile": CODING, "open": DEVELOPMENT,
    "beta": DEVELOPMENT, "flicker": LOOKS, "light": LOOKS, "initsteps": LOOKS, "specialsetup": "how 1.06b throws potions; D2R has its own",
    "neverdup": "1.06b's Multiple Shots asks explosion instead (0x6fcdce30)", "qty": "1.06b's ammunition counter",
    "collision": "D2R's missiles take no room on the map", "candestroy": "nothing shoots missiles down",
    "param1": "a flicker radius, or a blast radius D2R keeps in sHitPar1 or the skill", "param2": NOT_READ,
}
MISSILE_NEW = {
    **dict.fromkeys(("pclt*", "psrv*", "clt*", "chitpar?", "submissile?", "hitsubmissile?", "explosionmissile", "missileskill",
                     "resultflags", "hitflags", "srvcalc1", "param[345]", "shitpar[13]", "shitcalc1", "damagerate", "applymastery",
                     "nouniquemod", "clientcol", "town", "srctown", "canslow"), ENGINE),
    **dict.fromkeys(("anim*", "zoffset", "*sound", "progoverlay"), LOOKS),
}
DESC_NEW = {
    "dsc3*": "their lines are off", "desc*": "which damage box the panel draws", "listrow": LOOKS, "hireableiconcel": LOOKS,
    "str *": "names and texts", "skilldesc": "the row's name",
}

MONSTER_SKILLS = """Fire Hit,UnHolyBolt,SkeletonRaise,MaggotEgg,ShamanFire,Magott*,AndrialSpray,Jump,Swarm Move,Nest,Quick Strike,
Vampire*,GargoyleTrap,SpiderLay,Submerge,Fetish*,ZakarumHeal,Emerge,Resurrect,Bestow,MissileSkill1,Mon*,Prime*,Diab*,
FingerMageSpider,PoisonBallTrap,AndyPoisonBolt,HireableMissile,DesertTurret,ArcaneTower,Mosquito,CursedBallTrap*,HellMeteor,
RegurgitatorEat,QueenDeath""".replace("\n", "").split(",")

# ---- rows only D2R has: its own copy of a 1.06b skill or missile for one monster

def element(name: str, shift: int, low: int, high: int, step: int, length: int = 0) -> dict[str, str]:
    """1.06b's damage of a row, the same step at every level."""
    return {"EType": name, "HitShift": str(shift), "EMin": str(low), "EMax": str(high), "ELen": str(length or ""),
            **dict.fromkeys(spread("MinELev", 0), str(step)), **dict.fromkeys(spread("MaxELev", 0), str(step))}


NOVA = element("ltng", 8, 1, 20, 7)
OWN_SKILLS = {
    # Countess: her walls burn as long as a vampire's, only the middle one is CountessFirewall (0x6fd3f180)
    "321": {"srvmissilea": "vampirefirewallmaker", "cltmissilea": "vampirefirewallmaker"},
    "352": {"calc1": "ln34", "calc2": "par1", "Param3": "100", "Param4": "25"},  # claw vipers cast Charge itself (0x6fd4af20)
}
OWN_MISSILES = {
    "643": NOVA,  # 0x6fd3f540: the lightning spire fires missile 90
    "656": {"sHitPar1": "5"},  # 0x6fcceee0: the radius is Exploding Arrow's Param1, 3
    "657": {"sHitPar1": "9"},  # 0x6fccf2d0: Freezing Arrow's Param1, 5
    "675": element("fire", 0, 512, 1024, 512),  # 0x6fd400b0: megademons breathe FetishInferno1
    "676": element("fire", 7, 6, 12, 3),  # the trap's MissA1 is Fire Bolt's missile
    "677": element("pois", 0, 32, 48, 16, 75),  # the trap's MissA1 is Poison Javelin's cloud
    "678": NOVA,  # the trap casts Nova
    "681": element("fire", 2, 14, 18, 6),  # 0x6fcd00d0: the vampire's meteor leaves MeteorFire
}
BOLT = "casts a 1.06b missile, which is ported; the hook monsterbolts gives it the monster's level"
EVENT = "Uber Diablo, whom 1.06b does not have"
NEW_SKILLS = {
    "319": "missile 675 carries the damage", "327": "raises a corpse like Resurrect, no numbers", "33[2-6]": BOLT,
    "337": "Hydra gives the level", "338": "Raise Skeletal Mage gives the level", "346": "1.06b's Mephisto never casts it (0x6fd33a00, #17)",
    "349": EVENT, "353": "missile 678 carries the damage", "365": "1.06b's Duriel uses Holy Freeze itself (0x6fd30b00, #17)",
    "366": "the cells are 1.06b's Leap already", **dict.fromkeys(OWN_SKILLS, "1.06b's values below"), "[2-9]??": UNREACHED,
}
NEW_MISSILES = {
    "653": "no longer used: skill 321", "67[0-4]": EVENT,
    "679": "skill 346", "68[23]": "the weapon's damage like 1.06b's Multiple Shot missiles", "685": "Leap Attack's own damage",
    **dict.fromkeys(OWN_MISSILES, "1.06b's values below"), "[3-9]??": UNREACHED,
}

KEPT_DESC = {"Sword Mastery": "D2R calls it Blade Mastery; the text shows the computed values", **dict.fromkeys(MONSTER_SKILLS, "a monster's")}

port({
    "skills": Rule(key=("id", "*id"), cols=SKILL_COLS, kept=SKILL_KEPT, new=SKILL_NEW, new_rows=NEW_SKILLS,
                   values=OWN_SKILLS),
    "missiles": Rule(key=("id", "*id"), cols=MISSILE_COLS, kept=MISSILE_KEPT, new=MISSILE_NEW, new_rows=NEW_MISSILES,
                     values=OWN_MISSILES),
    "skilldesc": Rule(key=("skill", "skilldesc"), source=lambda reference: reference.table("skills"), cols=DESC_COLS, new=DESC_NEW,
                      kept={"*": "in the skills rule"}, kept_rows=KEPT_DESC, new_rows={"*": "of a skill 1.06b does not have"}),
})
