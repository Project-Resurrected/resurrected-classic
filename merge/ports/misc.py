"""Potions, scrolls, books, quivers, keys, jewelry and gems as items."""
from rules import CODING, ITEM_KEPT, ITEM_NEW, Rule, absent, gamble_cost, port, stock

# 1.06b has these amounts in code (D2Game 0x6fd3c9f0 healing, 0x6fd3cba0 mana), always spread over 128 frames.
POTIONS = {f"{kind}{size}": str(20 * size) for kind in ("hp", "mp") for size in range(1, 6)}
# 1.06b's antidote and thawing potions only cure, its stamina potion only fills up (0x6fd3c940, 0x6fd3c980, 0x6fd3c910).
# D2R refills stamina only while the bonus is above 0 (0x57fd80) and wants a duration, so both become the smallest there is.
CURES = {"yps": "", "wms": "", "vps": "1"}
BOOKS = ("tbk", "ibk")
# 1.06b prices these from books.txt or by the arrow and never reads their cost (D2Common 0x6fdbe190). D2R's cost cells are
# the same prices: BaseCost for a book, two charges for a scroll, 256 / 1024 gold an arrow.
PRICED_IN_CODE = BOOKS + ("tsc", "isc", "aqv", "cqv")


def amount(column):
    return lambda src, d2r: (POTIONS | CURES).get(src["code"], d2r[column])


def duration(src, d2r):
    return "128" if src["code"] in POTIONS else "1" if src["code"] in CURES else d2r["len"]


def unless_book(column, value):
    """Both games roll a new book's scrolls in their own code, from D2R's columns there."""
    return lambda src, d2r: d2r[column] if src["code"] in BOOKS else value(src, d2r)


port({
    "misc": Rule(
        key=("code", "code"),
        cols={
            "calc1": amount("calc1"), "len": duration,
            "calc2": lambda src, d2r: "" if src["code"] in CURES else d2r["calc2"],
            "spelldesccalc": lambda src, d2r: POTIONS.get(src["code"], d2r["spelldesccalc"]),
            "cost": lambda src, d2r: d2r["cost"] if src["code"] in PRICED_IN_CODE else src["cost"],
            "gamble cost": lambda src, d2r: gamble_cost()(src, d2r) if d2r["gamble cost"] else "",
            "rarity": "rarity",
            "levelreq": absent,  # 1.06b's gems have no level requirement
            "minstack": unless_book("minstack", lambda src, d2r: src["minstack"]),
            "spawnstack": unless_book("spawnstack", absent),
            **{c: c for c in ("maxstack", "autobelt", "PermStoreItem", "NightmareUpgrade", "HellUpgrade")},
            **stock(),
        },
        kept=ITEM_KEPT | {
            "level": "D2R also hides an item above the vendor's level from the shop, 1.06b does not; drops are #14",
            "hraltimagiclvl": "nothing here can be magic in a shop",
            "useable": CODING, "quest": CODING, "spellicon": CODING, "compactsave": "save format",
            "invheight": "an item neither game drops",
        },
        new=ITEM_NEW | {
            "hratlimagiclvl": "nothing here can be magic in a shop",
            "pspell": CODING, "state": CODING, "cstate?": CODING, "stat?": CODING, "calc?": CODING, "spelldesc*": CODING,
            "hasinv": "the item type allows no sockets", "gemsockets": "the item type allows no sockets",
            "uicatoverride": "D2R's shop and stash layout", "advancedstashstackable": "D2R's shop and stash layout",
            "multibuy": "D2R's shop: hold a key to fill up on potions and scrolls",
        },
    ),
})
