"""Enhanced damage leaves throw damage alone (D2Game 0x6fcce3ad); only superior throwing weapons can have both.

patches/021 empties the third target of both percentages. D2R stops at the first empty target and keeps an item's
percentage off the player as long as one is left (0x2fa430, op 13 at 0x2fa8c7), as on a sword.
"""
from rules import port

port({}, patched={("itemstatcost", stat, "op stat3") for stat in ("item_maxdamage_percent", "item_mindamage_percent")})
