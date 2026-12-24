"""Enhanced damage multiplies the one-hand pair only (D2Common 0x6fdd1d00); a thrown weapon's pair gets nothing (D2Game 0x6fcce3ad).

patches/021 empties the other targets of both percentages; part `basedamage` writes the two-hand pair. D2R keeps an item's
percentage off the player only while the target left has a value (0x2fa430, op 13 at 0x2fa8c7), so every two-handed weapon
needs 1.06b's one-hand pair too (weapons.py).
"""
from rules import port

port({}, patched={("itemstatcost", stat, f"op stat{n}")
                  for stat in ("item_maxdamage_percent", "item_mindamage_percent") for n in (2, 3)})
