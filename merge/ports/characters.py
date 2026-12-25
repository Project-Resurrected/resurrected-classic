"""The five classes: how fast they walk and run."""
from rules import ACT5, CODING, Rule, port

port({
    "charstats": Rule(
        key=("class", "class"),
        # A player moves at 75% of these before any bonus (D2Game 0x6fceb0a0); classic-rules' part `movespeed` sets the 75.
        cols={"WalkVelocity": "WalkVelocity", "RunVelocity": "RunVelocity"},
        kept={
            "tohitfactor": "a percentage in 1.06b (0x6fd1dbf0), points in D2R; part `attackrating` has 1.06b's",
            "percent*": "no code in 1.06b uses it", "item*loc": CODING,
            "startskill": "0 for every class in 1.06b; how D2R uses the Sorceress's and Necromancer's was not compared",
        },
        new={
            "stamina": "64 + half of strength and vitality in 1.06b (0x6fceb0a0): the same, but 91 for a Barbarian",
            "healthpotionpercent": "1.06b's numbers, there in code (D2Common 0x6fdc1860)",
            "manapotionpercent": "1.06b's numbers, there in code (D2Common 0x6fdc1890)",
            "item*quality": "plain items, as in 1.06b", "statperlevel": "5, as in 1.06b", "skillsperlevel": "1, as in 1.06b",
            "skill *": "wires D2R's common skills", **dict.fromkeys(("strallskills", "strskilltab?", "strclassonly"), "names in the item texts"),
            "lightradius": "not compared with 1.06b", "minimumcastingdelay": "not compared with 1.06b",
        },
        new_rows={"druid": ACT5, "assassin": ACT5, "warlock": ACT5},
    ),
})
