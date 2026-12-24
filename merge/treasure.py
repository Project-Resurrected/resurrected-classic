"""1.06b's monster drops as D2R treasure classes. ports/drops.py adds the classes, ports/monsters.py points monsters at them.

1.06b has no nested classes: D2Game rolls each drop in code (0x6fcd4e90), and a class is only a list of up to 30 items,
all equally likely (0x6fcc9f70).
  * A plain monster drops one item at 20% plus its own SpawnPctBonus, 90% at most: 5% of them from MonsterGood of the act
    (of the difficulty from Nightmare on), the others from one of its own four classes. An item more than 2 levels above
    the monster becomes a random one of its type the monster is high enough for (0x6fcd5860); from MonsterGood it is lost
    when more than 3 above.
  * A champion, 40 times in 100, and a unique or act boss always drop a magic item from Magic Weapons, Armor or Misc of the
    act; what cannot be magic falls too and brings another pick (0x6fcd5ac0). The other champions drop five times the gold
    and what a plain monster drops. All of them add a healing potion of the act (0x6fccda70).
  * The seven monsters of BOSSES add an item from their own class (0x6fcd5fe0). It is magic, but Blood Raven's only while her
    quest is open: superior on later kills (0x6fd5ee50, 0x6fcd610d), which part `itemquality` decides.
The quality, the exceptional versions and the bonus for more players are the game's part (issue #14): it takes a class with
Magic 1024 for an elite's.
"""
from __future__ import annotations

import re
from collections import Counter
from functools import lru_cache
from math import lcm

from reference import Reference, Table, d2r_table

COLUMNS = ["Treasure Class", "Picks", "Magic", "NoDrop"] + [f"{part}{i}" for i in range(1, 11) for part in ("Item", "Prob")]
DIFFICULTIES = ("", "(N)", "(H)")
GOOD, HARD_GOOD, MAGIC = 64, 69, 36  # rows of 1.06b's treasureclass: MonsterGood of Act n is 64 + n, the magic lists 36 + 3 per act
BOSSES = {156: (1, 58), 267: (1, 59), 211: (2, 61), 250: (2, 60), 242: (3, 62), 256: (4, 63), 243: (4, 64)}  # act, own class (0x6fd5ee50)
ACTS = {"Andarielq": 1, "Griswold": 1, "Smith": 1, "Countess": 1, "Cow": 1, "Cow King": 1, "Radament": 2, "Summoner": 2,
        "Flying Scimitar": 2, "Council": 3, "Haphesto": 4, "Trapped Soul": 4, "ROP": 4}


def rows(table: Table) -> list[dict[str, str]]:
    return [{c.lower(): v for c, v in reversed(list(zip(table.header, row)))} for row in table.records()]


def named_act(name: str) -> int | None:
    """The act a D2R treasure class name belongs to."""
    act = re.match(r"Act (\d)", name)
    return min(4, int(act[1])) if act else ACTS.get(name)


class Drops:
    """classes: the rows for D2R, a class before the ones that use it. monster(), unique(): a monster's class names."""

    def __init__(self, reference: Reference):
        self.classes: dict[str, dict[str, object]] = {}
        self._names: dict[tuple, str] = {}
        self.lists = [[r[f"code{i}"] for i in range(1, int(r["numcodes"] or 0) + 1)] for r in rows(reference.table("treasureclass"))]
        self.items = {r["code"]: r for name in ("misc", "armor", "weapons") for r in rows(reference.table(name)) if r["code"]}
        # A throwing potion (type 38) is a weapon that cannot be magic.
        self.magic = {r["code"] for name in ("armor", "weapons") for r in rows(reference.table(name)) if r["type"] != "38"} | {"rin", "amu"}
        self.percent = int(rows(reference.table("monitempercent"))[0]["treasureclasspercent"])
        self.acts = {}  # a monster's act: the first area that spawns it, else the act of its D2R class
        for area in rows(reference.table("levels")):
            for i in range(1, int(area["mtot"] or 0) + 1):
                self.acts.setdefault(int(area[f"m{i}"] or 0), int(area["act"] or 0) + 1)
        for number, monster in enumerate(rows(d2r_table("monstats"))):
            self.acts.setdefault(number, named_act(monster["treasureclass"]))

    def add(self, items, no_drop: int = 0, picks: int = 1, magic: bool = False) -> str:
        """The name of the class with these (item, weight) entries; more than D2R's 10 go into classes of their own."""
        items = list(items)
        if len(items) > 10:
            parts = [items[i:i + 10] for i in range(0, len(items), 10)]
            items = [(self.add(part), sum(weight for _, weight in part)) for part in parts]
        key = (tuple(items), no_drop, picks, magic)
        if key not in self._names:
            name = self._names[key] = f"Classic {len(self._names) + 1}"
            cells = {"Treasure Class": name, "Picks": picks, "Magic": 1024 if magic else "", "NoDrop": no_drop or ""}
            for i, (item, weight) in enumerate(items, 1):
                cells |= {f"Item{i}": item, f"Prob{i}": weight}
            self.classes[name] = cells
        return self._names[key]

    def base(self, number: int, level: int) -> str | None:
        """One of a plain monster's own classes, held to its level."""
        entries, lost = Counter(), 0
        for code in self.lists[number]:
            if int(self.items[code]["level"] or 0) <= level + 2:
                entries[code] += 1
                continue
            same = [c for c, r in self.items.items() if r["type"] == self.items[code]["type"] and r["spawnable"] == "1"
                    and r["quest"] in ("", "0") and int(r["level"] or 0) <= level]
            if same:
                entries[self.add([(c, 1) for c in same])] += 1
            else:
                lost += 1
        return self.add(entries.items(), lost) if entries else None

    def good(self, act: int, difficulty: int) -> int:
        return HARD_GOOD if difficulty else GOOD + act

    def plain(self, monster: dict[str, str], act: int, difficulty: int) -> str:
        own, column = [], DIFFICULTIES[difficulty].lower()
        for i in "1234":  # up to the first empty one
            if (number := int(monster[f"treasureclass{i}{column}"] or 0)) == 0:
                break
            own.append(number)
        if not own:
            return ""
        level = int(monster[f"level{column}"])
        good = Counter(c for c in self.lists[self.good(act, difficulty)] if int(self.items[c]["level"] or 0) <= level + 3)
        lost = len(self.lists[self.good(act, difficulty)]) - good.total()
        entries = Counter({self.add(good.items(), lost): 5 * len(own)})
        for number in own:
            entries[self.base(number, level)] += 95
        chance = min(90, self.percent + int(monster["spawnpctbonus"] or 0))
        return self.add(entries.items(), round(entries.total() * (100 - chance) / chance))

    def another(self, act: int) -> str:
        """Picks from the act's magic lists until the item can be magic."""
        lists = [[c for c in self.lists[MAGIC + 3 * (act - 1) + i]] for i in range(3)]
        weight, entries = lcm(*map(len, lists)), Counter()
        for codes in lists:
            for code in codes:
                if code in self.magic:
                    entries[code] += weight // len(codes)
        return self.add(entries.items())

    def certain(self, number: int, act: int) -> str:
        """One of an elite's lists: what cannot be magic brings another pick."""
        entries = Counter(c if c in self.magic else self.add([(c, 1), (self.another(act), 1)], picks=-2) for c in self.lists[number])
        return self.add(entries.items())

    def elite(self, act: int, difficulty: int, own: bool = True) -> str:
        entries = [(self.certain(self.good(act, difficulty), act), 15)]
        if own:
            entries += [(self.certain(MAGIC + 3 * (act - 1) + i, act), 95) for i in range(3)]
        return self.add(entries, 0 if own else 285, magic=True)  # a monster without classes has only the 5%

    def potion(self, act: int, difficulty: int) -> str:
        return f"hp{min(4, act + (2 if difficulty else 0))}"

    def unique(self, act: int, difficulty: int, monster: int | None = None, own: bool = True) -> str:
        entries = [(self.elite(act, difficulty, own), 1), (self.potion(act, difficulty), 1)]
        if monster in BOSSES:
            codes = Counter(c for c in self.lists[BOSSES[monster][1]] if c in self.magic)
            entries.append((self.add(codes.items(), magic=True), 1))
        return self.add(entries, picks=-len(entries))

    def champion(self, monster: dict[str, str], act: int, difficulty: int) -> str:
        plain = self.add([('"gld,mul=1280"', 1), (self.plain(monster, act, difficulty), 1)], picks=-2)
        either = self.add([(self.elite(act, difficulty), 40), (plain, 60)])
        return self.add([(either, 1), (self.potion(act, difficulty), 1)], picks=-2)

    def monster(self, number: int, monster: dict[str, str]) -> dict[str, str]:
        """The TreasureClass cells of a 1.06b monster."""
        cells = {}
        for difficulty, suffix in enumerate(DIFFICULTIES):
            if number in BOSSES:
                boss = self.unique(BOSSES[number][0], difficulty, number, monster["treasureclass1"] not in ("", "0"))
                names = (boss, boss, boss)
            elif (act := self.acts[number]) and (plain := self.plain(monster, act, difficulty)):
                names = (plain, self.champion(monster, act, difficulty), self.unique(act, difficulty))
            else:
                names = ("", "", "")
            cells |= dict(zip((f"TreasureClass{suffix}", f"TreasureClassChamp{suffix}", f"TreasureClassUnique{suffix}"), names))
            cells[f"TreasureClassQuest{suffix}"] = names[0] if number in BOSSES else ""
        return cells


@lru_cache(maxsize=1)
def drops(reference: Reference) -> tuple[Drops, list[dict[str, str]], dict[str, dict[str, str]]]:
    """The classes, each monster's cells and each super unique's, by row number and by D2R name."""
    made = Drops(reference)
    monsters = [made.monster(number, monster) for number, monster in enumerate(rows(reference.table("monstats")))]
    kinds = {r["id"].lower(): number for number, r in enumerate(rows(d2r_table("monstats")))}
    supers = {}
    for unique in rows(d2r_table("superuniques")):
        number, act = kinds.get(unique["class"].lower()), named_act(unique["tc"])
        if act:
            supers[unique["superunique"]] = {f"TC{suffix}": made.unique(act, difficulty, number)
                                             for difficulty, suffix in enumerate(DIFFICULTIES)}
    return made, monsters, supers
