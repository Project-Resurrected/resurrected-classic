"""Horadric Cube: 1.06b has its recipes in code, so patches/020-cube.json carries them; claim the cells it sets."""
import json

from reference import ROOT
from rules import port

OPS = json.loads((ROOT / "patches" / "020-cube.json").read_text("utf-8"))["ops"]

port({}, {("cubemain", op["set"].get("description", op["key"]), column) for op in OPS for column in op["set"]})
