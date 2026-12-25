"""Monsters, champions and uniques, super uniques, spawns per area, experience.

`noRatio` makes D2R take life, defence, experience, attack rating, damage and level straight from monstats, as 1.06b does
(D2R 0x3a26c0). D2R reads those cells as signed 16-bit numbers, so a monster with a larger one stays without the flag: its
cells are the nearest percents of monlvl.
"""
from fnmatch import fnmatchcase
from functools import lru_cache

from ai_cells import AIP
from reference import Table, d2r_table
from rules import CODING, ROW, Rule, always, patched, port
from treasure import DIFFICULTIES, drops, rows

HIT = 4  # 1.06b's hit roll takes four times a monster's attack rating (D2Game 0x6fd1dbf0)
FIELDS = {  # D2R column: 1.06b column, monlvl column, factor
    "MinHP": ("minhp", "HP", 1), "MaxHP": ("maxhp", "HP", 1), "AC": ("ac", "AC", 1), "Exp": ("exp", "XP", 1),
    **{f"{a}{d}": (f"{a.lower()}{s}", m, f) for a in ("A1", "A2", "S1")
       for d, s, m, f in (("MinD", "mind", "DM", 1), ("MaxD", "maxd", "DM", 1), ("TH", "tohit", "TH", HIT))},
}
ELEMENTS = {"1": "fire", "2": "ltng", "3": "mag", "4": "cold", "5": "pois", "6": "life", "7": "mana", "8": "stam", "9": "stun", "10": "rand"}
MODES = {"4": "A1", "5": "A2", "14": "A1"}  # 14, a sequence: D2R gives the claw viper's charge its A1 element
MAX_CELL = 32767
DIABLO, DOOM_KNIGHT, DECOY, IRON_WOLF = 243, 310, 356, 359


@lru_cache(maxsize=1)
def monlvl() -> dict[str, dict[str, str]]:
    return {r["level"]: r for r in rows(d2r_table("monlvl"))}


def number(value: str) -> int:
    return int(value or 0)


def absolute(src) -> bool:
    return max(number(src[f"{column}{d}"]) * factor for column, _, factor in FIELDS.values() for d in ("", "(n)", "(h)")) <= MAX_CELL


def cell(src, value: int, base: str, difficulty: str) -> int:
    """The number D2R needs in the cell to give the monster this value."""
    if absolute(src) or not value:
        return value
    whole = int(monlvl()[src[f"level{difficulty.lower()}"]][f"{base}{difficulty}".lower()])
    up = -(-value * 100 // whole)
    return min(up, up - 1, key=lambda percent: abs(whole * percent // 100 - value))  # the game drops the fraction


def stat(column: str, base: str, factor: int, difficulty: str):
    def take(src, d2r):
        if src[ROW] == str(DECOY) and base == "HP":
            return d2r[f"min{base}{difficulty}".lower()]
        return cell(src, number(src[f"{column}{difficulty.lower()}"]) * factor, base, difficulty)
    return take


def element(part: str, difficulty: str = ""):
    """1.06b has one element for all difficulties (D2Game 0x6fcd49b0); D2R's second and third ones are its own."""
    def take(src, d2r):
        if (mode := MODES.get(src["elmode"])) is None:
            return ""
        if part in ("mind", "maxd"):
            return cell(src, number(src[f"el{part}"]), "DM", difficulty)
        return {"mode": mode, "type": ELEMENTS[src["eltype"]]}.get(part, src.get(f"el{part}"))
    return take


@lru_cache(maxsize=1)
def skill_names() -> list[str]:
    return [r["skill"] for r in rows(d2r_table("skills"))]


COPIES = {"SerpentCharge": "Charge", "MegademonInferno": "FetishInferno"}  # D2R's own rows, with 1.06b's values from ports/skills.py


def skill_level(slot: int):
    """1.06b's level where D2R's slot has the same skill (the numbers of 1.06b's skills are D2R's row numbers)."""
    def take(src, d2r):
        skill, name = number(src[f"skill{slot}"]), d2r[f"skill{slot}"]
        return src[f"skill{slot}lvl"] if skill and skill_names()[skill] == COPIES.get(name, name) else d2r[f"sk{slot}lvl"]
    return take


def only(monster: str, column: str, value: str):
    return lambda src, d2r: value if d2r["id"] == monster else d2r[column.lower()]


# 1.06b stores a cell in the width its loader gives the column (D2Common 0x6fd95710, Fog.dll 0x6ff69a0f): these monstats columns in
# four bytes, every other number in one, of which only the low byte is left. In levels, superuniques and treasureclass
# (0x6fd90e10, 0x6fd98e30, 0x6fd98730) no value is too large for its column.
WIDE = ("a[12]*", "s1*", "m??hp*", "ac", "ac(*", "exp*", "miss*", "skill[1-5]", "velocity", "run", "damageregen", "baseid", "size[xy]",
        "hittest*")


def stored(column: str, value: str) -> str:
    if value.isdigit() and int(value) > 0xFF and not any(fnmatchcase(column, wide) for wide in WIDE):
        return str(int(value) & 0xFF)
    return value


def corpse_source(reference):
    """1.06b's `soft` and `corpsesel` by the id of the monster's row in monstats2."""
    pairs = zip(rows(reference.table("monstats")), rows(d2r_table("monstats")))
    return Table("monstats2", ["id", "soft", "corpsesel"], [[new["monstatsex"], old["soft"], old["corpsesel"]] for old, new in pairs])


def monster_source(reference):
    """1.06b's monstats with the treasure classes of merge/treasure.py."""
    table = reference.table("monstats")
    cells = drops(reference)[1]
    names = [name for name in cells[0]]
    return Table(table.name, ["row"] + table.header + [f"tc {n}" for n in names],  # some 1.06b rows have no name: count them too
                 [["x"] + [stored(column.lower(), value) for column, value in zip(table.header, row)] + [c[n] for n in names] for row, c in zip(table.records(), cells)])


RESISTANCES = {"ResDm": "damageresist", "ResMa": "magicresist", "ResFi": "fireresist", "ResLi": "lightresist",
               "ResCo": "coldresist", "ResPo": "poisonresist"}
KINDS = ("TreasureClass", "TreasureClassChamp", "TreasureClassUnique", "TreasureClassQuest")
MOVED = ("restore", "pixheight", "compositedeath", "shadow", "is*", "mode*", "basew", "totalpieces", "hd", "tr", "lg", "[rl][ah]",
         "sh", "s[1-8]", "overlayheight", "height", "size[xy]", "bloodlocal", "light", "nouniqueshift", "neversel", "nomap", "meleerng",
         "a1move", "s[1-4]move", "cmove", "hittest*", "nogfxhittest")
AI = "1.06b has no such column; #17 read its thinks and names no other value"
SKILLS = "the same skills, by name; D2R's own copies of some, which its thinks and skill code are built on. The level of a bolt's copy "\
         "has no say: 1.06b makes the missile at the monster's own level (0x6fd3e9f0), and so does the part monsterbolts (#29)"
MISSILES = "the same missiles; traps have their own copies, megademons cast their fire as a skill"
CLASSIC_OFF = "Terror Zones and Heralds, which D2R keeps out of Classic games"
CODE = "1.06b has it in code; D2R's Classic value"

port({
    "monstats": Rule(
        key=(ROW, ROW),
        source=monster_source,
        cols={
            "noRatio": lambda src, d2r: "1" if absolute(src) else "",
            **{f"{name}{d}": stat(*field, d) for name, field in FIELDS.items() for d in DIFFICULTIES},
            **{f"Level{d}": f"level{d}" for d in DIFFICULTIES},
            **{f"{name}{d}": f"{column}{d}" for name, column in RESISTANCES.items() for d in DIFFICULTIES},
            "El1Mode": element("mode"), "El1Type": element("type"),
            **{f"El1{p}{d}": element(p.lower(), d) for p in ("Pct", "MinD", "MaxD", "Dur") for d in DIFFICULTIES},
            **{f"El{n}{p}{d}": always("") for n in "23" for p in ("Pct", "MinD", "MaxD", "Dur") for d in DIFFICULTIES},
            **{f"El{n}{p}": always("") for n in "23" for p in ("Mode", "Type")},
            # Leech has no difficulty divisor and no undead exception (D2Game 0x6fd1cc00).
            **{f"Drain{d}": always("100") for d in DIFFICULTIES},
            # Chill slows every monster by half in every difficulty (0x6fd1ca90).
            **{f"coldeffect{d}": always("-50") for d in DIFFICULTIES},
            # A monster blocks with a shield in hand, Diablo and the first Doom Knight without one, the iron wolf never
            # (0x6fcd39e0). D2R tests the same (0x347df9, 1 and 2 in the second cell), so the others' chance does nothing.
            **{f"ToBlock{d}": "toblock" for d in DIFFICULTIES},
            # One hit in twenty of any monster, mercenary or pet doubles, melee and missiles, all damage but burning
            # (0x6fcd4d80). D2R's 0x5889e0 is the same code with this cell for the chance; it leaves 132 of these monsters out.
            "Crit": always("5"),
            "ShieldBlockOverride": lambda src, d2r: {DIABLO: "1", DOOM_KNIGHT: "1", IRON_WOLF: "2"}.get(int(src[ROW]), ""),
            "Velocity": "velocity", "Run": "run", "MinGrp": "mingrp", "MaxGrp": "maxgrp",
            **{f"Party{m}": (lambda c: lambda src, d2r: src[f"{c}grp"] if d2r["minion1"] == d2r["id"] else d2r[f"party{c}"])(m.lower())
               for m in ("Min", "Max")},
            "DamageRegen": "damageregen", "lUndead": "elundead", "hUndead": "ehundead", "demon": "edemon",
            **{f"{kind}{d}": f"tc {kind}{d}" for kind in KINDS for d in DIFFICULTIES},
            **AIP,
            **{f"aidel{d}": only("izual", f"aidel{d}", "16") for d in DIFFICULTIES},  # 0x6fd35710
            **{f"Sk{slot}lvl": skill_level(slot) for slot in (1, 2, 3, 5)},
            "Sk4mode": only("diablo", "sk4mode", "S1"),  # his fire wall, in mode 8 (0x6fd33e60)
            # Duriel's aura is the paladin's, skill 114 at level 5 (0x6fd30b00); D2R's monster has a skill of its own. The Summoner
            # casts the sorceress's Fire Wall, skill 51 at level 3; D2R gives him the Ghoul Lords' at level 7.
            "Skill4": lambda src, d2r: {"duriel": "Holy Freeze", "summoner": "Fire Wall"}.get(d2r["id"], d2r["skill4"]),
            "Sk4lvl": lambda src, d2r: {"duriel": "5", "summoner": src["skill4lvl"]}.get(d2r["id"]) or skill_level(4)(src, d2r),
        },
        kept={
            "elmode": CODING, "eltype": CODING, "elpct": CODING, "elmind": CODING, "elmaxd": CODING, "eldur": CODING,
            "elover": "picture", "a[12]tohit*": CODING, "s1tohit*": CODING, "tc *": CODING, "treasureclass[1-4]*": CODING,
            "damageresist*": CODING, "magicresist*": CODING, "fireresist*": CODING, "lightresist*": CODING,
            "coldresist*": CODING, "poisonresist*": CODING,
            "spawnpctbonus": "in the NoDrop of the monster's treasure class", "heart": "never drops: monitempercent is 0",
            "bodypart": "never drops: monitempercent is 0",
            "rarity": "D2R's Classic value is 1.06b's plus one, which is how 1.06b weighs it (D2Common 0x6fdc36d0)",
            "e[lh]undead": CODING, "edemon": CODING, "eflying": CODING, "eopendoors": CODING, "emagicusing": "not read by 1.06b's game code",
            "eboss": "D2R also counts Radament and Griswold as bosses", "esmall": CODING, "elarge": CODING, "espawncol": CODING,
            "aiparam*": "in aip1 to aip8: ai_cells.py", "skill*": SKILLS, "miss*": MISSILES, "switch": CODING, "is*": CODING,
            "opendoors": CODING, "nevercount": "one town rogue",
            "intown": "Andariel and Tyrael only: no difference in play", "align": "bone prison and wall: #8",
            "splgetmodechart": "Diablo's clone, which 1.06b never spawns", "level*": CODING,
            "namco": CODING, "descriptor": CODING, "code": CODING, "spawned": CODING, "class": CODING, "type": CODING, "deathdamage": CODING,
            "beta": "development flag", "baseid": CODING, "clientonly": CODING,
            ROW: "the row's number", "spawncomponents": CODING, "comment": "note", "killable": "differs only on rows neither game spawns",
            **dict.fromkeys(MOVED, "the same values in D2R's monstats2, but for one Unraveler's looks and rows never spawned"),
            **dict.fromkeys(("hitclass", "bleed", "light[rgb]"), "sound or picture"),
            "soft": "in monstats2, below", "corpsesel": "in monstats2, below",
            **dict.fromkeys(("deadcollision", "unflatdead", "a2move"), "differs only on turrets, town folk and rows never spawned"),
        },
        new={
            "id": CODING, "baseid": CODING, "nextinclass": CODING, "translvl": CODING, "namestr": CODING, "monstatsex": CODING,
            "monprop": "no Classic monster has one that acts", "montype": CODING, "descstr": CODING, "enabled": CODING,
            "rangedtype": CODING, "placespawn": CODE, "spawn*": CODE, "minion[12]": CODE, "setboss": CODE, "bossxfer": CODE,
            "monsound": "sound", "umonsound": "sound", "threat": AI, "aidist*": AI,
            "ai": "the name of the think; 1.06b has the list in code (0x6fd6d6c8)", "skill*": SKILLS, "sk[1-8]*": SKILLS, "isspawn": CODING, "npc": CODING, "inventory": CODING,
            "flying": CODING, "opendoors": CODING, "boss": CODING, "switchai": CODING,
            "primeevil": "the four act bosses, as 1.06b's code names them (0x6fd1be60)",
            "noaura": "Conviction and the like: not read in 1.06b", "nomultishot": "not read in 1.06b", "zoo": "development flag",
            "deathdmg": CODING, "cannotdesecrate": CLASSIC_OFF, "cannotherald": CLASSIC_OFF,
            "treasureclassdesecrated*": CLASSIC_OFF, "treasureclassherald*": CLASSIC_OFF,
            "tcquest*": "the quest that chooses TreasureClassQuest, which holds the same class here",
            "splclientend": CODING, "*armitemtype": "what a mercenary may hold: #16", "cannotusetwohandeditems": "what a mercenary may hold: #16",
        },
    ),
    "monstats2": Rule(
        key=("id", "Id"),
        source=corpse_source,
        # Whose corpse serves Find Potion and Grim Ward (D2Common 0x6fdce730, D2R 0x33a510) and feeds the Corpulents (0x6fd339d0).
        # Every monster's in 1.06b; D2R leaves out 142: skeletons, wraiths, skeleton mages, Thorned Hulks and so on.
        # A corpse must also be selectable: D2R's maggot queens are not.
        cols={"soft": "soft", "corpseSel": "corpsesel"},
        new={"*": "looks, sizes and modes: 1.06b's monstats has the same values"},
        new_rows={"*": "a look no 1.06b monster has"},
    ),
    "monlvl": Rule(
        key=("level", "level"),
        source=lambda reference: d2r_table("monlvl"),
        # D2R reads the L- columns in some kinds of game (0x3a26c0). The same values in both keep the bosses without noRatio right.
        cols={f"L-{base}{d}": f"{base}{d}" for base in ("AC", "TH", "HP", "DM", "XP") for d in DIFFICULTIES},
    ),
    "monumod": Rule(
        key=(ROW, ROW),
        source=lambda reference: Table("monumod", ["row", "constants"], [[str(i), str(CONSTANTS.get(i, ""))] for i in range(32)]),
        cols={
            "constants": lambda src, d2r: src["constants"] or d2r["constants"],
            # Magic Resistant comes in Normal too (0x6fcdbc70); the part `magicres` keeps it out of Act I.
            "upick": lambda src, d2r: "6" if src["row"] == "8" else d2r["upick"],
        },
        kept={ROW: "the row's number"},
        new={"uniquemod": CODING, "id": CODING, "enabled": CODING, "xfer": CODE, "champion": CODE, "fpick": CODE, "exclude[12]": CODE,
             "cpick*": CODE, "upick (*)": CODE},
        new_rows={"*": "the constants there stay D2R's: ports/monsters.py, CONSTANTS"},
    ),
    "superuniques": Rule(
        key=("name", "superunique"),
        cols={
            **{f"TC{d}": f"tc{d}" for d in DIFFICULTIES}, "MinGrp": "mingrp", "MaxGrp": "maxgrp",
            **{f"Mod{i}": f"mod{i}" for i in "123"},
        },
        source=lambda reference: with_supers(reference),
        kept={"class": CODING, "name": CODING, ROW: "the row's number"},
        new={"superunique": CODING, "hcidx": CODING, "monsound": "sound", "autopos": CODE, "stacks": CODE, "replaceable": CODE,
             "utrans*": "picture", "tc desecrated": CLASSIC_OFF, "tc(n) desecrated": CLASSIC_OFF, "tc(h) desecrated": CLASSIC_OFF},
    ),
    "levels": Rule(
        key=("id", "id"),
        cols={
            **{f"{column}{d}": column.lower() for column in ("MonUMin", "MonUMax") for d in DIFFICULTIES},
            # The first Harem has a density in 1.06b but no monster to spawn; D2R's 0 says the same.
            **{f"MonDen{d}": lambda src, d2r: src["monden"] if d2r["mon1"] else d2r["monden"] for d in DIFFICULTIES},
            **{f"{group}{i}": (lambda g, n: lambda src, d2r: spawn(src, d2r, g, n))(group, i)
               for group in ("mon", "nmon", "umon") for i in range(1, 6)},
        },
        kept={
            # 1.06b picks crows and puts a nest (the s column) in their place on 21 rolls in 100 (D2Game 0x6fcd4815). D2R names the
            # nest and takes its `spawn` on the other 79 (0x419fdc), so the lists say the same.
            "m[0-9]*": "same monsters; D2R names the crows' nests instead", "u[0-9]*": "same monsters",
            "s[0-9]*": "the crows' nests, which D2R has in the mon and nmon columns", "c[0-9]*": CODING, "ca[0-9]": CODING, "cd[0-9]": CODING,
            "mtot": "both games pick 3 kinds of monster in an area (D2Common 0x6fdc36d0)", "utot": CODING, "monlvl[123]": CODING,
            "size[xy]": "map layout: Tristram and Upper Kurast's neighbour are drawn larger in D2R", ROW: "the row's number",
            "offsety": "where the cow level lies in the world: no difference in play", "monden": "the empty first Harem",
            "obj*": "the same in the bank a Classic character uses; D2R's other bank empties two areas of the Swampy Pit",
             "monwndr": "the empty first Harem", "beta": "development flag",
            "entryfile": CODING, "isinside": "read by neither: D2R keeps it as a note",
        },
        new={
            "questflag*": "the cow level's Terror's End check: #16", "size*": "the same size in every difficulty",
            "teleport": "D2R's switch for the spell", "levelgroup": "names", "levelentry": "names",
            **dict.fromkeys(("blankscreen", "floorfilter", "drawedges"), "picture"),
            "monlvl*": "D2R takes a Classic monster's level from monstats (0x543b50)", "nummon": "3, as in 1.06b's code",
            "mon[0-9]*": CODING, "nmon[0-9]*": CODING, "umon[0-9]*": CODING, "cmon*": CODING, "cpct*": CODING, "camt*": CODING,
            "preventtownportal": "#16",
        },
    ),
    "experience": Rule(
        key=("level", "level"),
        cols={"ExpRatio": lambda src, d2r: d2r["expratio"] if src["level"].lower() == "maxlvl" else share(int(src["level"]))},
        kept={ROW: "the row's number"},
        new={"druid": "not in Classic", "assassin": "not in Classic", "warlock": "not in Classic"},
    ),
}, patched=patched("110-enchanted-constants.json"))

# Life in hundredths on top: minion x2, champion x4, unique x8 in every difficulty (0x6fcdb910). `strong` and `champion` double
# attack rating and damage, not on minions (table 0x6fd5f478, 0x6fcdc250). D2R 0x495500 and 0x4961f0 read 10 to 15; the part
# `championdamage` keeps a champion's lowest damage. 16 to 21 and 28 to 33 are the shares of a level table that D2R adds for an
# element: 1.06b adds the monster's own damage instead, in the part `enchanted`. patches/110 has 32 and 33, and 34, the chance
# of a Cursed unique's curse.
CONSTANTS = {1: 100, 2: 100, 3: 100, 4: 300, 5: 300, 6: 300, 7: 700, 8: 700, 9: 700, 10: 100, 11: 100, 12: 0, 13: 100, 14: 0, 15: 100,
             **dict.fromkeys((*range(16, 22), *range(28, 32)), 0)}


def share(level: int) -> int:
    """Parts of 1024 of a kill's experience: a half, third, quarter and fifth above level 75, 80, 85 and 90 (0x6fd1eb00)."""
    return round(1024 / (1 + sum(level > step for step in (75, 80, 85, 90))))


def with_supers(reference):
    table = reference.table("superuniques")
    cells = {name.lower(): c for name, c in drops(reference)[2].items()}
    suffixes = [f"TC{d}" for d in DIFFICULTIES]
    return Table(table.name, table.header + suffixes,
                 [row + [cells[table.get(row, "name").lower()][s] for s in suffixes] for row in table.records()])


@lru_cache(maxsize=1)
def kinds() -> list[str]:
    return [r["id"] for r in rows(d2r_table("monstats"))]


def spawn(src, d2r, group: str, place: int) -> str:
    """Durance of Hate 1 and 2 have the fifth Fallen in 1.06b; every other area has the same monsters in D2R."""
    if src["id"] not in ("100", "101"):
        return d2r[f"{group}{place}"]
    return kinds()[int(src[f"{'u' if group == 'umon' else 'm'}{place}"])]
