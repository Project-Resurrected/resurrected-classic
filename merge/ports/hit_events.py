"""The item events patches/130-melee-hit-events.json empties. The itemstatcost table itself is not ported here."""
from rules import patched, port

port({}, patched=patched("130-melee-hit-events.json"))
