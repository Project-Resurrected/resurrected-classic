"""Difficulty levels: gamble odds, leech, and damage between players, pets, mercenaries and act bosses."""
from rules import Rule, always, port

UNREAD = "1.06b has no such column and its code has not been read for it"

port({
    "difficultylevels": Rule(
        key=("name", "name"),
        cols={  # parts of 100,000, each its own share (D2R 0x541ab0); 1.06b has them in code (D2Game 0x6fd23ce0)
            "GambleRare": lambda src, d2r: "6990", "GambleSet": lambda src, d2r: "5000", "GambleUnique": lambda src, d2r: "3000",
            "LifeStealDivisor": always("1"), "ManaStealDivisor": always("1"),  # none in 1.06b (0x6fd1cc00)
            # A player takes half from players and their pets; act bosses hit pets ten times as hard (0x6fd1be60). A mercenary
            # carries the pet flag (0x6fcd3c00).
            "PlayerDamagePercentVSPlayer": always("50"), "PetDamagePercentVSPlayer": always("50"),
            "MercenaryDamagePercentVSPlayer": always("50"), "MercenaryDamagePercentVSMercenary": always("100"),
            "MercenaryDamagePercentVSBoss": always("100"),
            "PrimeEvilDamagePercentVSPet": always("1000"), "PrimeEvilDamagePercentVSMercenary": always("1000"),
            "ChampionDamageBonus": always("100"), "UniqueDamageBonus": always("100"),  # scales monumod's constants: none in 1.06b
            "StaticFieldMin": always("0"),  # 1.06b's skill has no floor but one point (skills.txt, Param3)
        },
        kept={
            "resistpenalty": "a Classic character uses ResistPenaltyNonExpansion, which holds 1.06b's numbers",
            "ubercodeodds*": "exceptional drops: #14's hook has 1.06b's odds",
        },
        new={"gambleuber": "D2R never upgrades a gamble in a Classic game (0x541b28)",
             "gambleultra": "D2R never upgrades a gamble in a Classic game (0x541b28)",
             "resistpenaltynonexpansion": "1.06b's resistpenalty, the same numbers",
             "playerdamagepercentvsmercenary": "100: no cut, as in 1.06b (0x6fd1be60)",
             "playerdamagepercentvsprimeevil": "100: no cut, as in 1.06b (0x6fd1be60)",
             "primeevildamagepercentvsplayer": "100: no cut, as in 1.06b (0x6fd1be60)",
             "resistfloor": "D2R's own; the bank a Classic character uses leaves it empty",
             "playerhitreactbuffer*": UNREAD, "mercenarymaxstunlength": UNREAD, "monstercedamagepercent": UNREAD,
             "monsterfireenchantexplosiondamagepercent": UNREAD},
    ),
})
