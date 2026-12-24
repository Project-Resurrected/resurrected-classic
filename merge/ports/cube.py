"""Horadric Cube: 1.06b has its recipes in code, so patches/020-cube.json carries them."""
from rules import patched, port

port({}, patched("020-cube.json"))
