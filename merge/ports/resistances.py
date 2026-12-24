"""All resistances: 1.06b rolls each of the four on its own (property 41, D2Common 0x6fdb99d0).

D2R's function 3 repeats the first roll (0x3cfbd7) and function 1 makes a new one (0x3cf960). patches/020 changes them.
"""
from rules import port

port({}, patched={("properties", "res-all", f"func{n}") for n in (2, 3, 4)})
