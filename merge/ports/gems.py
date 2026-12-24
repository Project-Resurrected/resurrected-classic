"""What a gem gives in a weapon, a helm and a shield. Every value is fixed: minimum and maximum are the same."""
from rules import CODING, Rule, port

port({
    "gems": Rule(
        key=("code", "code"),
        cols={f"{item}Mod{n}{end}": f"{item}Mod{n}{end}" for item in ("weapon", "helm", "shield") for n in (1, 2, 3)
              for end in ("Min", "Max")},
        kept={"*code": CODING, "name": CODING, "nummods": CODING, "*offset": "0 in every gem"},
        new_rows={"r[0-9][0-9]": "runes do not exist in a Classic game"},
    ),
})
