"""Speed bonuses on items in 1.06b's words, "Fast Cast Rate" and not "+10% Faster Cast Rate".

1.06b has three stats for each kind of speed (92 to 106), and its item text (D2Client 0x6fb9f6b0, table 0x6fc17578)
prints a fixed line for each one that is not zero, without a number. So the property picks the words, not the value: 20%
faster cast is "Fastest" from `ca02`. The same stat twice on an item gives one line, two stats give two.

D2R has one stat for each kind. It keeps the whole bonus, and its number on the advanced stats page. Each property also
sets a stat of its own, which nothing but the item text reads. Part `speedwords` leaves stats without a priority out of
that text.
"""
from modkit.tsv import Table
from reference import d2r_table
from rules import Rule, port

# D2R's properties <name>1 to <name>3 and its stat for all three; the lines, slowest first. D2R's own text for the middle
# one holds a number, so patches/090-speed-words.json brings that line without it.
KINDS = {
    "swing": ("item_fasterattackrate", ("ModStr4l", "ClassicSpeedAttack", "ModStr4n")),
    "move": ("item_fastermovevelocity", ("ModStr4r", "ClassicSpeedMove", "ModStr4t")),
    "balance": ("item_fastergethitrate", ("ModStr4o", "ClassicSpeedRecovery", "ModStr4q")),
    "block": ("item_fasterblockrate", ("ModStr4x", "ClassicSpeedBlock", "ModStr4z")),
    "cast": ("item_fastercastrate", ("ModStr4u", "ClassicSpeedCast", "ModStr4w")),
}
ONLY = "this port adds the speed words and compares nothing else in the table"
COPIED = ("Signed", "Send Bits", "1.09-Save Bits", "1.09-Save Add", "Save Bits", "Save Add", "descfunc", "*eol")
OWN = ("*ID", "descpriority", "descstrpos", "descstrneg")


def words(reference) -> Table:
    """The 15 new stats. Each is as wide in a save as the stat with the bonus, and has no price."""
    stats = d2r_table("itemstatcost")
    rows = []
    for name, (stat, lines) in KINDS.items():
        base = stats.need(stat)
        for n, line in enumerate(lines):
            priority = int(stats.get(base, "descpriority")) + n - 1  # D2R left both neighbours free
            rows.append([f"classic_{name}{n + 1}", *(stats.get(base, column) for column in COPIED),
                         str(len(stats.records()) + len(rows)), str(priority), line, line])
    return Table(stats.name, ["Stat", *COPIED, *OWN], rows)


def setters(reference) -> Table:
    return Table("properties", ["code", "func2", "stat2"],  # function 3 takes the value the first one rolled (0x3cfb60)
                 [[f"{name}{n}", "3", f"classic_{name}{n}"] for name in KINDS for n in (1, 2, 3)])


port({
    "itemstatcost": Rule(
        key=("Stat", "Stat"), source=words, added=True,
        cols={column: column for column in COPIED + OWN},
        new_rows={"*": ONLY},
        # The part's test is the priority. Requirements is D2R's only line without one, and stays the last.
        values={stat: {"descpriority": "0"} for stat, _ in KINDS.values()} | {"item_req_percent": {"descpriority": "1"}},
    ),
    "properties": Rule(
        key=("code", "code"), source=setters, cols={"func2": "func2", "stat2": "stat2"},
        new={"func1": ONLY, "stat1": ONLY}, new_rows={"*": ONLY},
    ),
})
