"""Weapon bases: damage, requirements, sockets and vendor stock."""
from rules import (CODING, ITEM_KEPT, ITEM_NEW, NOT_ITEMS, Rule, absent, drops, gamble_cost, levelreq, port, stock, thrown, two_hand)


def bonus(column):
    """1.06b only asks whether it is set, for 1% damage a point (D2Common 0x6fd1bd80); D2R's is hundredths of that."""
    return lambda src, d2r: "100" if src[column] not in ("", "0") else ""


def minstack(src, d2r):
    """1.06b makes one throwing potion at a time (D2Common 0x6fccbbe0); D2R rolls from here up to nearly maxstack."""
    return "1" if src["type"] == "38" else src["minstack"]


def cost(src, d2r):
    """1.06b adds twice the price to a scepter, wand or staff, whatever skills it has (D2Common 0x6fdbe190)."""
    return int(src["cost"] or 0) * (3 if src["type"] in ("24", "25", "26") else 1)


port({
    "weapons": Rule(
        key=("code", "code"),
        cols={
            "mindam": "mindam", "maxdam": "maxdam",  # on two-handed weapons too: enhanced damage multiplies this pair
            "2handmindam": two_hand("2handmindam", "mindam"), "2handmaxdam": two_hand("2handmaxdam", "maxdam"),
            "minmisdam": thrown("minmisdam"), "maxmisdam": thrown("maxmisdam"),
            "rangeadder": "rangeadder",
            "rarity": "rarity",  # only weapon racks and armor stands read it (0x4445e0)
            "StrBonus": bonus("strbonus"), "DexBonus": bonus("dexbonus"),
            "levelreq": levelreq,
            "magic lvl": absent,  # 1.06b's item loader (D2Common 0x6fd8a520) knows no head start on affixes
            "PermStoreItem": absent,  # nor an endless supply of throwing potions
            "minstack": minstack,
            "level": drops("level"),
            "cost": cost, "gamble cost": gamble_cost(),
            **{c: c for c in ("reqstr", "reqdex", "durability", "nodurability", "hasinv", "gemsockets", "maxstack",
                              "NightmareUpgrade", "HellUpgrade")},
            **stock(HratliMagicLvl=absent),  # misspelt, so 1.06b never reads its value
        },
        kept=ITEM_KEPT | {
            "hit class": CODING, "missiletype": CODING,
            "1or2handed": "1.06b lets a Barbarian hold any two-handed sword in one hand (D2Common ordinal 10764), as D2R does",
            "group": NOT_ITEMS, "class": NOT_ITEMS, "range": NOT_ITEMS,
        },
        new=ITEM_NEW | {"spawnstack": "D2R's code does not read it for weapons (0x43f1b1)"},
    ),
})
