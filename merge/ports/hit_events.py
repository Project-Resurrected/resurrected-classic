"""The item events patches/130-melee-hit-events.json empties. The itemstatcost table itself is not ported here."""
from rules import port

port({}, patched={("itemstatcost", stat, column) for stat in ("item_openwounds", "item_crushingblow")
                  for column in ("itemevent1", "itemeventfunc1", "itemevent2", "itemeventfunc2")})
