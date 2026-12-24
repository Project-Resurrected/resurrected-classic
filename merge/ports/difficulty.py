"""Difficulty levels: only the gamble odds so far."""
from rules import Rule, port

ELSEWHERE = "combat and resistances: #11"

port({
    "difficultylevels": Rule(
        key=("name", "name"),
        cols={  # parts of 100,000, each its own share (D2R 0x541ab0); 1.06b has them in code (D2Game 0x6fd23ce0)
            "GambleRare": lambda src, d2r: "6990", "GambleSet": lambda src, d2r: "5000", "GambleUnique": lambda src, d2r: "3000",
        },
        kept={"*": ELSEWHERE},
        new={"gambleuber": "D2R never upgrades a gamble in a Classic game (0x541b28)",
             "gambleultra": "D2R never upgrades a gamble in a Classic game (0x541b28)", "*": ELSEWHERE},
    ),
})
