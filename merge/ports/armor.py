"""Armor, shield, glove, boot and belt bases."""
from rules import CODING, ITEM_KEPT, ITEM_NEW, PICTURE, Rule, absent, drops, gamble_cost, levelreq, port, stock


def cost(src, d2r):
    """1.06b's price is for the least defense the base can have (D2Common 0x6fdbe010), D2R's for the most (0x36f6aa)."""
    least = int(src["minac"] or 0)
    return int(src["cost"] or 0) * int(src["maxac"] or 0) // least if least else src["cost"]


port({
    "armor": Rule(
        key=("code", "code"),
        cols={
            "levelreq": levelreq, "magic lvl": absent, "PermStoreItem": absent,  # as in weapons.py
            "level": drops("level"), "rarity": "rarity",
            "cost": cost, "gamble cost": gamble_cost(share=2),
            **{c: c for c in ("minac", "maxac", "mindam", "maxdam", "block", "reqstr", "durability", "nodurability",
                              "hasinv", "gemsockets", "NightmareUpgrade", "HellUpgrade")},
            **stock(HratliMagicLvl=absent),
        },
        kept=ITEM_KEPT | {
            "belt": "1.06b has the belt sizes in code (D2Common 0x6fe02390); they are the ones D2R's column gives",
            "absorbs": "no code in 1.06b uses it",
            "bitfield1": CODING, "transform": PICTURE,
        },
        new=ITEM_NEW | {"strbonus": "Smite and kick damage, which belong to the skills: #8"},
    ),
})
