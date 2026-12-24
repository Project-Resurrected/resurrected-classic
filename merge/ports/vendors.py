"""Vendor prices and the gamble list: 1.06b has the first in code and D2R's list has rows to disable, so both are a patch."""
from rules import patched, port

port({}, patched("030-vendors.json"))
