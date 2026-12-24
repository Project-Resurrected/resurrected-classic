"""Weapon bases."""
from rules import ACT5, CODING, M3, M6, NOT_ITEMS, Rule, absent, one_hand, port, thrown, two_hand

port({
    "weapons": Rule(
        key=("code", "code"),
        cols={
            "mindam": one_hand("mindam"), "maxdam": one_hand("maxdam"),
            "2handmindam": two_hand("2handmindam", "mindam"), "2handmaxdam": two_hand("2handmaxdam", "maxdam"),
            "minmisdam": thrown("minmisdam"), "maxmisdam": thrown("maxmisdam"),
            "rangeadder": "rangeadder",
            "levelreq": absent,  # 1.06b's item loader (D2Common 0x6fd8a520) has no level requirement on base items
        },
        kept={
            "type": CODING, "hit class": CODING, "ubercode": CODING, "name": CODING,
            "uniqueinvfile": "picture", "hasinv": CODING, "missiletype": CODING, "unique": CODING,
            "rarity": M6, "level": M6, "spawnable": M6, "cost": M6, "nightmareupgrade": M6, "hellupgrade": M6,
            "*min": M6, "*max": M6, "*magiclvl": M6,  # vendor stock
            "strbonus": M3, "dexbonus": M3, "reqstr": M3, "reqdex": M3, "1or2handed": M3, "gemsockets": M3,
            "durability": M3, "nodurability": M3, "minstack": M3, "maxstack": M3,
            "throwable": CODING, "bodyloc?": CODING, "sound": CODING,
            "completed": "development flag; unfinished rows still drop",
            "group": NOT_ITEMS, "class": NOT_ITEMS, "range": NOT_ITEMS,
        },
        new={
            "namestr": CODING, "normcode": CODING, "ultracode": CODING, "usesound": CODING, "dropsound": CODING,
            "dropsfxframe": CODING, "setinvfile": "picture", "questdiffcheck": CODING,
            "gamble cost": M6, "spawnstack": M6, "permstoreitem": M6, "hratli*": M6, "magic lvl": M3,
            "larzuk*": ACT5, "anya*": ACT5, "malah*": ACT5, "nameable": ACT5,
        },
    ),
})
