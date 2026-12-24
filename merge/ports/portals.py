"""Town portals: the cells patches/160-town-portals.json clears. The levels table itself is not ported here."""
from rules import port

LEVELS = (
    "Act 2 - Valley of the Kings", "Act 2 - Harem", "Act 2 - Corrupt Harem 1", "Act 2 - Basement 1",
    "Act 2 - Basement 2", "Act 2 - Basement 3", "Act 2 - Tomb Tal 1", "Act 2 - Tomb Tal 2",
    "Act 2 - Tomb Tal 3", "Act 2 - Tomb Tal 4", "Act 2 - Tomb Tal 5", "Act 2 - Tomb Tal 6",
    "Act 2 - Tomb Tal 7", "Act 2 - Duriel's Lair", "Act 2 - Arcane", "Act 3 - Mephisto 1",
    "Act 3 - Mephisto 2", "Act 3 - Mephisto 3",
)
port({}, patched={("levels", name, "QuestFlag") for name in LEVELS})
