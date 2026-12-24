"""Item quality odds. plugin/classic-rules/item_quality.cpp makes D2R read these rows and roll with them as 1.06b does."""
from rules import CODING, Rule, port

ODDS = ("unique", "rare", "set", "magic", "hiquality", "normal")

port({
    "itemratio": Rule(
        key=("function", "function"),
        cols={column: column for odds in ODDS for column in (odds, f"{odds}divisor")},
        new={"*min": "1.06b has no floor; its roll in D2R (0x444200) does not read these", "uber": CODING},
    ),
})
